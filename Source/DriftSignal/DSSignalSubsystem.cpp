// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSSignalSubsystem.h"
#include "DSSignalRules.h"
#include "DSSignalSaveGame.h"
#include "DSSignalZone.h"
#include "DSSignalData.h"
#include "DriftSignal.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace DSSignal
{
	const FString SaveSlot = TEXT("DriftSignalSignals");
	constexpr int32 SaveUserIndex = 0;

	EDSEndingState ToEnding(bool bReady, bool bDismissed)
	{
		if (!bReady)
		{
			return EDSEndingState::Idle;
		}
		return bDismissed ? EDSEndingState::Dismissed : EDSEndingState::Showing;
	}

	void ApplyEnding(EDSEndingState State, bool& bReady, bool& bDismissed)
	{
		bReady = State != EDSEndingState::Idle;
		bDismissed = State == EDSEndingState::Dismissed;
	}
}

void UDSSignalSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadLockedIds();
}

void UDSSignalSubsystem::RegisterZone(ADSSignalZone* Zone)
{
	if (Zone != nullptr)
	{
		Zones.AddUnique(Zone);
	}
}

void UDSSignalSubsystem::UnregisterZone(ADSSignalZone* Zone)
{
	Zones.Remove(Zone);
}

void UDSSignalSubsystem::NotifyLocked(FName SignalId)
{
	if (SignalId.IsNone() || LockedIds.Contains(SignalId))
	{
		return;
	}

	LockedIds.Add(SignalId);
	SaveLockedIds();
	for (const ADSSignalZone* Zone : Zones)
	{
		if (Zone == nullptr || Zone->GetSignalId() != SignalId || Zone->SignalData == nullptr)
		{
			continue;
		}
		if (Zone->SignalData->bIsLastTransmission)
		{
			const EDSEndingState Next = FDSSignalRules::NoteNewLock(DSSignal::ToEnding(bEndingReady, bEndingDismissed), true);
			DSSignal::ApplyEnding(Next, bEndingReady, bEndingDismissed);
			EndingText = Zone->SignalData->TransmissionText;
			EndingVoiceSeconds = Zone->SignalData->LockFragment != nullptr ? Zone->SignalData->LockFragment->GetDuration() : 0.0f;
			if (EndingText.IsEmpty())
			{
				EndingText = FText::FromString(TEXT("LAST TRANSMISSION — message goes here"));
			}
		}
	}
	OnAnySignalLocked.Broadcast(SignalId);
	BroadcastIfAllLocked();
}

int32 UDSSignalSubsystem::GetSignalCount() const
{
	TArray<FName> Ids;
	Ids.Reserve(Zones.Num());
	for (const ADSSignalZone* Zone : Zones)
	{
		if (Zone != nullptr)
		{
			Ids.Add(Zone->GetSignalId());
		}
	}
	return FDSSignalRules::Count(Ids, LockedIds).Registered;
}

int32 UDSSignalSubsystem::GetLockedCount() const
{
	TArray<FName> Ids;
	Ids.Reserve(Zones.Num());
	for (const ADSSignalZone* Zone : Zones)
	{
		if (Zone != nullptr)
		{
			Ids.Add(Zone->GetSignalId());
		}
	}
	return FDSSignalRules::Count(Ids, LockedIds).Locked;
}

bool UDSSignalSubsystem::CanLockZone(const ADSSignalZone* Zone) const
{
	if (Zone == nullptr || Zone->SignalData == nullptr || !Zone->SignalData->bIsLastTransmission)
	{
		return true;
	}

	int32 Others = 0;
	int32 OthersLocked = 0;
	for (const ADSSignalZone* Other : Zones)
	{
		if (Other == nullptr || Other == Zone || Other->GetSignalId().IsNone())
		{
			continue;
		}
		++Others;
		if (IsLocked(Other->GetSignalId()))
		{
			++OthersLocked;
		}
	}
	return FDSSignalRules::CanLockLastTransmission(Others, OthersLocked);
}

int32 UDSSignalSubsystem::GetSignalsLeftBefore(const ADSSignalZone* Zone) const
{
	if (Zone == nullptr || Zone->SignalData == nullptr || !Zone->SignalData->bIsLastTransmission)
	{
		return 0;
	}

	int32 Left = 0;
	for (const ADSSignalZone* Other : Zones)
	{
		if (Other != nullptr && Other != Zone && !Other->GetSignalId().IsNone() && !IsLocked(Other->GetSignalId()))
		{
			++Left;
		}
	}
	return Left;
}

bool UDSSignalSubsystem::IsLocked(FName SignalId) const
{
	return !SignalId.IsNone() && LockedIds.Contains(SignalId);
}

void UDSSignalSubsystem::SetObservedSignal(FName SignalId, float Clarity)
{
	ObservedSignalId = SignalId;
	ObservedClarity = Clarity;
}

void UDSSignalSubsystem::ClearObservedSignal(FName SignalId)
{
	if (!SignalId.IsNone() && ObservedSignalId == SignalId)
	{
		ObservedSignalId = NAME_None;
		ObservedClarity = 0.0f;
	}
}

bool UDSSignalSubsystem::IsClosestOccupiedZone(const ADSSignalZone* Zone, const AActor* Pawn) const
{
	if (Zone == nullptr || Pawn == nullptr)
	{
		return false;
	}

	const float Mine = FVector::DistSquared(Zone->GetActorLocation(), Pawn->GetActorLocation());
	int32 ZoneIndex = INDEX_NONE;
	for (int32 Index = 0; Index < Zones.Num(); ++Index)
	{
		if (Zones[Index].Get() == Zone)
		{
			ZoneIndex = Index;
			break;
		}
	}

	for (int32 Index = 0; Index < Zones.Num(); ++Index)
	{
		const ADSSignalZone* Other = Zones[Index].Get();
		if (Other == nullptr || Other == Zone || !Other->ContainsActor(Pawn))
		{
			continue;
		}
		const float Theirs = FVector::DistSquared(Other->GetActorLocation(), Pawn->GetActorLocation());
		const bool bOtherWins = Index < ZoneIndex ? Theirs <= Mine : Theirs < Mine;
		if (bOtherWins)
		{
			return false;
		}
	}
	return true;
}

void UDSSignalSubsystem::SilenceZones()
{
	for (ADSSignalZone* Zone : Zones)
	{
		if (Zone != nullptr)
		{
			Zone->Silence();
		}
	}
}

ADSSignalZone* UDSSignalSubsystem::GetObservedZone() const
{
	if (ObservedSignalId.IsNone())
	{
		return nullptr;
	}

	for (ADSSignalZone* Zone : Zones)
	{
		if (Zone != nullptr && Zone->GetSignalId() == ObservedSignalId)
		{
			return Zone;
		}
	}
	return nullptr;
}

void UDSSignalSubsystem::DismissEnding()
{
	const EDSEndingState Next = FDSSignalRules::Dismiss(DSSignal::ToEnding(bEndingReady, bEndingDismissed));
	DSSignal::ApplyEnding(Next, bEndingReady, bEndingDismissed);
}

void UDSSignalSubsystem::ResetAllSignals()
{
	LockedIds.Reset();
	DSSignal::ApplyEnding(FDSSignalRules::Reset(), bEndingReady, bEndingDismissed);
	EndingText = FText::GetEmpty();
	EndingVoiceSeconds = 0.0f;
	ObservedSignalId = NAME_None;
	ObservedClarity = 0.0f;
	UGameplayStatics::DeleteGameInSlot(DSSignal::SaveSlot, DSSignal::SaveUserIndex);

	for (ADSSignalZone* Zone : Zones)
	{
		if (Zone != nullptr)
		{
			Zone->SetLockedState(false);
		}
	}
}

ADSSignalZone* UDSSignalSubsystem::GetRegisteredZone(int32 Index) const
{
	return Zones.IsValidIndex(Index) ? Zones[Index].Get() : nullptr;
}

void UDSSignalSubsystem::UnlockAllExceptLast()
{
	for (ADSSignalZone* Zone : Zones)
	{
		if (Zone == nullptr || Zone->SignalData == nullptr || Zone->SignalData->bIsLastTransmission)
		{
			continue;
		}
		const FName Id = Zone->GetSignalId();
		if (Id.IsNone())
		{
			continue;
		}
		if (!LockedIds.Contains(Id))
		{
			LockedIds.Add(Id);
		}
		Zone->SetLockedState(true);
	}
	SaveLockedIds();
}

void UDSSignalSubsystem::GetLockedDisplayNames(TArray<FString>& OutNames) const
{
	OutNames.Reset();
	for (const ADSSignalZone* Zone : Zones)
	{
		if (Zone == nullptr || Zone->SignalData == nullptr || !IsLocked(Zone->GetSignalId()))
		{
			continue;
		}
		const FString Name = Zone->SignalData->DisplayName.ToString();
		OutNames.Add(Name.IsEmpty() ? Zone->GetSignalId().ToString() : Name);
	}
}

void UDSSignalSubsystem::LoadLockedIds()
{
	LockedIds.Reset();
	if (!UGameplayStatics::DoesSaveGameExist(DSSignal::SaveSlot, DSSignal::SaveUserIndex))
	{
		return;
	}

	USaveGame* Loaded = UGameplayStatics::LoadGameFromSlot(DSSignal::SaveSlot, DSSignal::SaveUserIndex);
	const UDSSignalSaveGame* Save = Cast<UDSSignalSaveGame>(Loaded);
	if (Save == nullptr)
	{
		return;
	}

	for (const FName& SignalId : Save->LockedSignalIds)
	{
		LockedIds.AddUnique(SignalId);
	}
}

void UDSSignalSubsystem::SaveLockedIds() const
{
	USaveGame* Created = UGameplayStatics::CreateSaveGameObject(UDSSignalSaveGame::StaticClass());
	UDSSignalSaveGame* Save = Cast<UDSSignalSaveGame>(Created);
	if (Save == nullptr)
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("Could not create the signal save game."));
		return;
	}

	Save->LockedSignalIds = LockedIds;
	if (!UGameplayStatics::SaveGameToSlot(Save, DSSignal::SaveSlot, DSSignal::SaveUserIndex))
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("Could not save locked signals to slot %s."), *DSSignal::SaveSlot);
	}
}

void UDSSignalSubsystem::BroadcastIfAllLocked()
{
	int32 Count = 0;
	for (const ADSSignalZone* Zone : Zones)
	{
		if (Zone == nullptr || Zone->GetSignalId().IsNone())
		{
			continue;
		}
		++Count;
		if (!LockedIds.Contains(Zone->GetSignalId()))
		{
			return;
		}
	}

	if (Count > 0)
	{
		OnAllSignalsLocked.Broadcast();
	}
}

bool UDSSignalSubsystem::IsAnyFragmentPlaying() const
{
	for (const ADSSignalZone* Zone : Zones)
	{
		if (Zone != nullptr && Zone->IsFragmentPlaying())
		{
			return true;
		}
	}
	return false;
}

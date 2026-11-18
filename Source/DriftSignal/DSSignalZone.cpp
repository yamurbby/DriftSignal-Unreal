// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSSignalZone.h"
#include "DSClarityMath.h"
#include "DSDriftComponent.h"
#include "DSSignalData.h"
#include "DSSignalSubsystem.h"
#include "DSVehiclePawn.h"
#include "Components/AudioComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/Engine.h"

ADSSignalZone::ADSSignalZone()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	SetRootComponent(Trigger);
	Trigger->SetSphereRadius(Radius);
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionObjectType(ECC_WorldDynamic);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Trigger->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Overlap);
	Trigger->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
	Trigger->SetGenerateOverlapEvents(true);

	StaticAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("StaticAudio"));
	StaticAudio->SetupAttachment(Trigger);
	StaticAudio->bAutoActivate = false;
	StaticAudio->bAllowSpatialization = true;

	ClearAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("ClearAudio"));
	ClearAudio->SetupAttachment(Trigger);
	ClearAudio->bAutoActivate = false;
	ClearAudio->bAllowSpatialization = true;
}

void ADSSignalZone::BeginPlay()
{
	Super::BeginPlay();
	Trigger->SetSphereRadius(Radius);

	if (SignalData != nullptr)
	{
		StaticAudio->SetSound(SignalData->StaticSound);
		ClearAudio->SetSound(SignalData->ClearSound);
	}

	if (UDSSignalSubsystem* Signals = GetWorld()->GetSubsystem<UDSSignalSubsystem>())
	{
		Signals->RegisterZone(this);
		if (Signals->IsLocked(GetSignalId()))
		{
			bLocked = true;
			Clarity = 1.0f;
		}
	}
}

void ADSSignalZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UDSSignalSubsystem* Signals = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UDSSignalSubsystem>() : nullptr)
	{
		Signals->ClearObservedSignal(GetSignalId());
		Signals->UnregisterZone(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ADSSignalZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ADSVehiclePawn* Player = FindPlayerInside();
	UDSSignalSubsystem* Signals = GetWorld()->GetSubsystem<UDSSignalSubsystem>();
	if (Player == nullptr || SignalData == nullptr)
	{
		bWasSpinning = false;
		if (Signals != nullptr)
		{
			Signals->ClearObservedSignal(GetSignalId());
		}
		if (StaticAudio->IsPlaying())
		{
			StaticAudio->Stop();
		}
		if (!bLocked && ClearAudio->IsPlaying())
		{
			ClearAudio->Stop();
		}
		return;
	}

	const UDSDriftComponent* Drift = Player->Drift.Get();
	if (!bLocked && Drift != nullptr)
	{
		FDSClarityInput Input;
		Input.DeltaTime = DeltaSeconds;
		Input.bIsDrifting = Drift->bIsDrifting;
		Input.bIsSpinning = Drift->bIsSpinning;
		Input.CurrentBand = Drift->CurrentBand;
		Input.RequiredBand = SignalData->RequiredBand;
		Input.LockSeconds = SignalData->LockSeconds;
		Input.DecayPerSecond = SignalData->ClarityDecayPerSecond;
		Input.WrongBandRate = SignalData->WrongBandRate;
		Input.SpinPenalty = SignalData->SpinPenalty;
		Input.bSpinStarted = Drift->bIsSpinning && !bWasSpinning;
		bWasSpinning = Drift->bIsSpinning;
		Clarity = FDSClarityMath::Step(Clarity, Input);
		if (Clarity >= 1.0f)
		{
			Lock();
		}
	}

	if (Signals != nullptr)
	{
		Signals->SetObservedSignal(GetSignalId(), Clarity);
	}
	ApplyAudio();
	DrawSignalDebug();
}

FName ADSSignalZone::GetSignalId() const
{
	return SignalData != nullptr ? SignalData->SignalId : NAME_None;
}

ADSVehiclePawn* ADSSignalZone::FindPlayerInside() const
{
	TArray<AActor*> Overlapping;
	Trigger->GetOverlappingActors(Overlapping, ADSVehiclePawn::StaticClass());
	return Overlapping.Num() > 0 ? Cast<ADSVehiclePawn>(Overlapping[0]) : nullptr;
}

void ADSSignalZone::ApplyAudio()
{
	if (bLocked)
	{
		if (StaticAudio->IsPlaying())
		{
			StaticAudio->Stop();
		}
		ClearAudio->SetVolumeMultiplier(1.0f);
		if (SignalData->ClearSound != nullptr && !ClearAudio->IsPlaying())
		{
			ClearAudio->Play();
		}
		return;
	}

	StaticAudio->SetVolumeMultiplier(1.0f - Clarity);
	ClearAudio->SetVolumeMultiplier(Clarity);
	if (SignalData->StaticSound != nullptr && !StaticAudio->IsPlaying())
	{
		StaticAudio->Play();
	}
	if (SignalData->ClearSound != nullptr && Clarity > 0.0f && !ClearAudio->IsPlaying())
	{
		ClearAudio->Play();
	}
	if (Clarity <= 0.0f && ClearAudio->IsPlaying())
	{
		ClearAudio->Stop();
	}
}

void ADSSignalZone::DrawSignalDebug() const
{
	if (GEngine == nullptr || SignalData == nullptr)
	{
		return;
	}

	const TCHAR* BandName = TEXT("None");
	switch (SignalData->RequiredBand)
	{
	case EDSDriftBand::Shallow: BandName = TEXT("SHALLOW"); break;
	case EDSDriftBand::Mid: BandName = TEXT("MID"); break;
	case EDSDriftBand::Deep: BandName = TEXT("DEEP"); break;
	default: break;
	}

	const FString Message = FString::Printf(
		TEXT("DS v11 SIGNAL %s need %s clarity %d%%"),
		*SignalData->DisplayName.ToString(),
		BandName,
		FMath::RoundToInt(Clarity * 100.0f));
	GEngine->AddOnScreenDebugMessage(0xD51F9, 0.0f, FColor::Green, Message);
}

void ADSSignalZone::Lock()
{
	if (bLocked)
	{
		return;
	}

	bLocked = true;
	Clarity = 1.0f;
	OnSignalLocked.Broadcast(GetSignalId());
	if (UDSSignalSubsystem* Signals = GetWorld()->GetSubsystem<UDSSignalSubsystem>())
	{
		Signals->NotifyLocked(GetSignalId());
	}
}

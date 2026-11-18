// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSDriftComponent.h"
#include "DSDriftAssistComponent.h"
#include "DSSignalData.h"
#include "DSSignalSubsystem.h"
#include "DSSignalZone.h"
#include "DSVehiclePawn.h"
#include "DSVehicleTuning.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "DriftSignal.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Archive.h"

static TAutoConsoleVariable<int32> CVarDSDriftDebug(
	TEXT("ds.DriftDebug"),
	0,
	TEXT("Temporary drift readout. 0 hides it. With ds.HUD 1 it stays hidden unless this is 1."),
	ECVF_Default);

static TAutoConsoleVariable<int32> CVarDSTelemetry(
	TEXT("ds.Telemetry"),
	1,
	TEXT("Write Saved/Telemetry/drift_<timestamp>.csv while playing. 0 stops and flushes the file."),
	ECVF_Default);

namespace DSDrift
{
	/** 1 km/h = 100000/3600 cm/s. Display and tuning use km/h; the actor velocity is cm/s. */
	constexpr float CmPerSecPerKmh = 100000.0f / 3600.0f;

	/** Bump this whenever UDSDriftComponent behavior changes, so the on-screen line shows which build is running. */
	extern const TCHAR* DebugBuildTag = TEXT("v11");

	/** One sample each 1/20 second. */
	constexpr float TelemetryIntervalSeconds = 1.0f / 20.0f;

	bool AngleInBand(const FDSDriftAngleBand& Band, float AbsoluteAngleDegrees, float PaddingDegrees)
	{
		if (Band.MinAngleDegrees > Band.MaxAngleDegrees)
		{
			return false;
		}

		return AbsoluteAngleDegrees >= Band.MinAngleDegrees - PaddingDegrees
			&& AbsoluteAngleDegrees <= Band.MaxAngleDegrees + PaddingDegrees;
	}

	const TCHAR* BandName(EDSDriftBand Band)
	{
		switch (Band)
		{
		case EDSDriftBand::Shallow: return TEXT("SHALLOW");
		case EDSDriftBand::Mid: return TEXT("MID");
		case EDSDriftBand::Deep: return TEXT("DEEP");
		default: return TEXT("None");
		}
	}
}

UDSDriftComponent::UDSDriftComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

UDSDriftComponent::~UDSDriftComponent()
{
	CloseTelemetry();
}

void UDSDriftComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	SessionTime += DeltaTime;

	const ADSVehiclePawn* Vehicle = Cast<ADSVehiclePawn>(GetOwner());
	const UDSVehicleTuning* Tuning = Vehicle != nullptr ? Vehicle->Tuning.Get() : nullptr;
	AActor* Owner = GetOwner();
	if (Vehicle == nullptr || Tuning == nullptr || Owner == nullptr)
	{
		ClearState();
		NoteSessionState();
		NoteSignalTime(DeltaTime);
		DrawDebug();
		DrawSessionSummary();
		UpdateTelemetry(DeltaTime);
		return;
	}

	const FVector Velocity = Owner->GetVelocity();
	const FVector HorizontalVelocity(Velocity.X, Velocity.Y, 0.0f);
	SpeedKmh = HorizontalVelocity.Size() / DSDrift::CmPerSecPerKmh;

	const bool bTooSlowForSlip = SpeedKmh < Tuning->DriftLowSpeedGripKmh;
	const bool bTooSlowToSpin = SpeedKmh < Tuning->SpinReportMinSpeedKmh;
	SlipAngleDegrees = 0.0f;
	if (!bTooSlowForSlip && !HorizontalVelocity.IsNearlyZero())
	{
		FVector Forward = Owner->GetActorForwardVector();
		Forward.Z = 0.0f;
		if (!Forward.IsNearlyZero())
		{
			const FVector VelocityDirection = HorizontalVelocity.GetSafeNormal();
			Forward = Forward.GetSafeNormal();
			const float Dot = FMath::Clamp(FVector::DotProduct(Forward, VelocityDirection), -1.0f, 1.0f);
			const float AbsoluteDegrees = FMath::RadiansToDegrees(FMath::Acos(Dot));
			const float Side = FVector::CrossProduct(Forward, VelocityDirection).Z;
			SlipAngleDegrees = FMath::IsNearlyZero(Side) ? AbsoluteDegrees : AbsoluteDegrees * FMath::Sign(Side);
		}
	}

	bool bMovingBackward = false;
	bool bReverseGear = false;
	if (!bTooSlowForSlip)
	{
		if (!HorizontalVelocity.IsNearlyZero())
		{
			FVector Forward = Owner->GetActorForwardVector();
			Forward.Z = 0.0f;
			if (!Forward.IsNearlyZero())
			{
				bMovingBackward = FVector::DotProduct(Forward, HorizontalVelocity) < 0.0f;
			}
		}

		if (const UChaosVehicleMovementComponent* Movement = Vehicle->GetChaosVehicleMovement().Get())
		{
			bReverseGear = Movement->GetCurrentGear() < 0 || Movement->GetTargetGear() < 0;
		}
	}

	const float AbsoluteAngle = FMath::Abs(SlipAngleDegrees);
	bIsSpinning = !bTooSlowForSlip && !bTooSlowToSpin && AbsoluteAngle > Tuning->DriftSpinAngleDegrees;
	const bool bCanDrift = !bTooSlowForSlip && !bTooSlowToSpin && !bMovingBackward && !bReverseGear && !bIsSpinning;

	const bool bDriftingBefore = bIsDrifting;
	if (!bCanDrift)
	{
		bIsDrifting = false;
	}
	else if (bIsDrifting)
	{
		bIsDrifting = SpeedKmh >= Tuning->DriftExitSpeedKmh && AbsoluteAngle >= Tuning->DriftExitAngleDegrees;
	}
	else
	{
		bIsDrifting = SpeedKmh >= Tuning->DriftEnterSpeedKmh && AbsoluteAngle >= Tuning->DriftEnterAngleDegrees;
	}

	const EDSDriftBand PreviousBand = CurrentBand;
	CurrentBand = bIsDrifting ? SelectBand(AbsoluteAngle, Tuning) : EDSDriftBand::None;

	if (bIsDrifting != bDriftingBefore)
	{
		if (bIsDrifting)
		{
			OnDriftStarted.Broadcast();
		}
		else
		{
			OnDriftEnded.Broadcast();
		}
	}

	if (CurrentBand != PreviousBand)
	{
		OnDriftBandChanged.Broadcast(CurrentBand);
	}

	DrawDebug();
	NoteSessionState();
	NoteSignalTime(DeltaTime);
	DrawSessionSummary();
	UpdateTelemetry(DeltaTime);
}

void UDSDriftComponent::ClearState()
{
	const bool bDriftingBefore = bIsDrifting;
	const EDSDriftBand PreviousBand = CurrentBand;

	SlipAngleDegrees = 0.0f;
	SpeedKmh = 0.0f;
	bIsDrifting = false;
	bIsSpinning = false;
	CurrentBand = EDSDriftBand::None;

	if (bDriftingBefore)
	{
		OnDriftEnded.Broadcast();
	}
	if (PreviousBand != EDSDriftBand::None)
	{
		OnDriftBandChanged.Broadcast(EDSDriftBand::None);
	}
}

EDSDriftBand UDSDriftComponent::SelectBand(float AbsoluteAngleDegrees, const UDSVehicleTuning* Tuning) const
{
	const float Padding = FMath::Max(0.0f, Tuning->DriftBandHysteresisDegrees);
	const FDSDriftAngleBand* HeldBand = nullptr;
	switch (CurrentBand)
	{
	case EDSDriftBand::Shallow: HeldBand = &Tuning->ShallowBand; break;
	case EDSDriftBand::Mid: HeldBand = &Tuning->MidBand; break;
	case EDSDriftBand::Deep: HeldBand = &Tuning->DeepBand; break;
	default: break;
	}

	if (HeldBand != nullptr && DSDrift::AngleInBand(*HeldBand, AbsoluteAngleDegrees, Padding))
	{
		return CurrentBand;
	}

	if (DSDrift::AngleInBand(Tuning->DeepBand, AbsoluteAngleDegrees, 0.0f))
	{
		return EDSDriftBand::Deep;
	}
	if (DSDrift::AngleInBand(Tuning->MidBand, AbsoluteAngleDegrees, 0.0f))
	{
		return EDSDriftBand::Mid;
	}
	if (DSDrift::AngleInBand(Tuning->ShallowBand, AbsoluteAngleDegrees, 0.0f))
	{
		return EDSDriftBand::Shallow;
	}
	return EDSDriftBand::None;
}

bool DSShouldShowLegacyDebug()
{
	int32 HUD = 1;
	if (IConsoleVariable* HUDVar = IConsoleManager::Get().FindConsoleVariable(TEXT("ds.HUD")))
	{
		HUD = HUDVar->GetInt();
	}
	if (HUD != 0)
	{
		return CVarDSDriftDebug.GetValueOnGameThread() != 0;
	}
	return true;
}

void UDSDriftComponent::DrawDebug() const
{
	if (GEngine == nullptr || !DSShouldShowLegacyDebug())
	{
		return;
	}

	const ADSVehiclePawn* Vehicle = Cast<ADSVehiclePawn>(GetOwner());
	const UDSVehicleTuning* Tuning = Vehicle != nullptr ? Vehicle->Tuning.Get() : nullptr;
	const TCHAR* TuningText = Tuning != nullptr ? TEXT("") : TEXT("  no tuning");
	const TCHAR* StateText = bIsDrifting ? TEXT("DRIFT") : (bIsSpinning ? TEXT("SPIN") : TEXT("grip"));
	const bool bOverBand = Tuning != nullptr && FMath::Abs(SlipAngleDegrees) > Tuning->DeepBand.MaxAngleDegrees;
	const TCHAR* BandText = bOverBand ? TEXT("OVER") : DSDrift::BandName(CurrentBand);
	const FString Message = FString::Printf(
		TEXT("DS %s  slip %+.1f deg   %.0f km/h   %s   %s%s    (ds.DriftDebug 0 hides this)"),
		DSDrift::DebugBuildTag,
		SlipAngleDegrees,
		SpeedKmh,
		StateText,
		BandText,
		TuningText);

	GEngine->AddOnScreenDebugMessage(0xD51F7, 0.0f, FColor::Cyan, Message);
}

void UDSDriftComponent::BeginPlay()
{
	Super::BeginPlay();
	if (CVarDSTelemetry.GetValueOnGameThread() != 0)
	{
		OpenTelemetry();
	}
}

void UDSDriftComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CloseTelemetry();
	Super::EndPlay(EndPlayReason);
}

void UDSDriftComponent::NoteSessionState()
{
	MaxAbsSlipDegrees = FMath::Max(MaxAbsSlipDegrees, FMath::Abs(SlipAngleDegrees));

	if (!bWasDrifting && bIsDrifting)
	{
		++DriftsStarted;
		DriftStartTime = SessionTime;
		DriftEntrySpeedKmh = SpeedKmh;
		DriftMaxAbsSlipDegrees = FMath::Abs(SlipAngleDegrees);
		bDriftOpen = true;
	}
	else if (bDriftOpen && bIsDrifting)
	{
		DriftMaxAbsSlipDegrees = FMath::Max(DriftMaxAbsSlipDegrees, FMath::Abs(SlipAngleDegrees));
	}
	else if (bWasDrifting && !bIsDrifting)
	{
		const float Duration = SessionTime - DriftStartTime;
		LongestCompletedDrift = FMath::Max(LongestCompletedDrift, Duration);
		DriftMaxAbsSlipDegrees = FMath::Max(DriftMaxAbsSlipDegrees, FMath::Abs(SlipAngleDegrees));
		bDriftOpen = false;
		CompletedDriftDurations.Add(Duration);
		const TCHAR* EndState = bIsSpinning ? TEXT("SPIN") : TEXT("grip");
		if (bIsSpinning)
		{
			++Spins;
		}
		else
		{
			++DriftsEndedClean;
		}

		UE_LOG(LogDriftSignal, Log, TEXT("Drift %d  %.2fs  entry %.0f km/h  exit %.0f km/h  max slip %.0f deg  end %s"),
			DriftsStarted,
			Duration,
			DriftEntrySpeedKmh,
			SpeedKmh,
			DriftMaxAbsSlipDegrees,
			EndState);
	}

	bWasDrifting = bIsDrifting;
}

float UDSDriftComponent::LongestDriftSeconds() const
{
	float Longest = LongestCompletedDrift;
	if (bDriftOpen)
	{
		Longest = FMath::Max(Longest, SessionTime - DriftStartTime);
	}
	return Longest;
}

const TCHAR* UDSDriftComponent::StateLabel() const
{
	if (bIsDrifting)
	{
		return TEXT("DRIFT");
	}
	if (bIsSpinning)
	{
		return TEXT("SPIN");
	}
	return TEXT("grip");
}

const TCHAR* UDSDriftComponent::BandLabel(const UDSVehicleTuning* Tuning) const
{
	if (Tuning != nullptr && FMath::Abs(SlipAngleDegrees) > Tuning->DeepBand.MaxAngleDegrees)
	{
		return TEXT("OVER");
	}
	return DSDrift::BandName(CurrentBand);
}

void UDSDriftComponent::DrawSessionSummary() const
{
	if (GEngine == nullptr || !DSShouldShowLegacyDebug())
	{
		return;
	}

	const FString Message = FString::Printf(
		TEXT("DS %s  started %d  clean %d  spins %d  longest %.1fs  max slip %.0f deg"),
		DSDrift::DebugBuildTag,
		DriftsStarted,
		DriftsEndedClean,
		Spins,
		LongestDriftSeconds(),
		MaxAbsSlipDegrees);
	GEngine->AddOnScreenDebugMessage(0xD51F8, 0.0f, FColor::White, Message);
}

void UDSDriftComponent::UpdateTelemetry(float DeltaTime)
{
	const bool bEnabled = CVarDSTelemetry.GetValueOnGameThread() != 0;
	if (!bEnabled)
	{
		if (TelemetryWriter)
		{
			CloseTelemetry();
		}
		return;
	}

	if (!TelemetryWriter)
	{
		OpenTelemetry();
	}
	if (!TelemetryWriter)
	{
		return;
	}

	TelemetryAccumulator += DeltaTime;
	if (TelemetryAccumulator < DSDrift::TelemetryIntervalSeconds)
	{
		return;
	}

	TelemetryAccumulator = FMath::Min(TelemetryAccumulator - DSDrift::TelemetryIntervalSeconds, DSDrift::TelemetryIntervalSeconds);

	const ADSVehiclePawn* Vehicle = Cast<ADSVehiclePawn>(GetOwner());
	UChaosWheeledVehicleMovementComponent* Movement = Vehicle != nullptr ? Vehicle->GetChaosVehicleMovement().Get() : nullptr;
	const UDSDriftAssistComponent* Assist = Vehicle != nullptr ? Vehicle->DriftAssist.Get() : nullptr;
	const UDSVehicleTuning* Tuning = Vehicle != nullptr ? Vehicle->Tuning.Get() : nullptr;
	const float Steer = Movement != nullptr ? Movement->GetSteeringInput() : 0.0f;
	const float Throttle = Movement != nullptr ? Movement->GetThrottleInput() : 0.0f;
	const int32 Handbrake = (Movement != nullptr && Movement->GetHandbrakeInput()) ? 1 : 0;
	const float AssistAccel = Assist != nullptr ? Assist->GetLastYawAcceleration() : 0.0f;
	const float TargetDegrees = Assist != nullptr ? Assist->GetTargetAngleDegrees() : 0.0f;
	FName SignalId = NAME_None;
	float SignalClarity = 0.0f;
	if (const UWorld* World = GetWorld())
	{
		if (const UDSSignalSubsystem* Signals = World->GetSubsystem<UDSSignalSubsystem>())
		{
			SignalId = Signals->GetObservedSignalId();
			SignalClarity = Signals->GetObservedClarity();
		}
	}

	const FVector Location = GetOwner() != nullptr ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
	constexpr float MetersPerCentimetre = 0.01f;

	WriteTelemetryLine(FString::Printf(
		TEXT("%.3f,%.2f,%.2f,%s,%s,%.3f,%.3f,%d,%.3f,%d,%.2f,%s,%.3f,%.2f,%.2f\n"),
		SessionTime,
		SpeedKmh,
		SlipAngleDegrees,
		StateLabel(),
		BandLabel(Tuning),
		Steer,
		Throttle,
		Handbrake,
		AssistAccel,
		bDriftOpen ? DriftsStarted : 0,
		TargetDegrees,
		*SignalId.ToString(),
		SignalClarity,
		Location.X * MetersPerCentimetre,
		Location.Y * MetersPerCentimetre));
}

void UDSDriftComponent::OpenTelemetry()
{
	const FString Directory = FPaths::ProjectSavedDir() / TEXT("Telemetry");
	IFileManager::Get().MakeDirectory(*Directory, true);

	const FString Stamp = FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
	const FString Path = Directory / FString::Printf(TEXT("drift_%s.csv"), *Stamp);
	TelemetryCsvPath = Path;
	TelemetryWriter = IFileManager::Get().CreateFileWriter(*Path);
	TelemetryAccumulator = 0.0f;
	if (!TelemetryWriter)
	{
		TelemetryCsvPath.Empty();
		UE_LOG(LogDriftSignal, Warning, TEXT("Could not open drift telemetry file %s"), *Path);
		return;
	}

	WriteTelemetryLine(TEXT("time,speed_kmh,slip_deg,state,band,steer_input,throttle_input,handbrake,assist_accel,drift_id,target_deg,signal_id,clarity,pos_x,pos_y\n"));
	UE_LOG(LogDriftSignal, Log, TEXT("Drift telemetry: %s"), *Path);
}

void UDSDriftComponent::CloseTelemetry()
{
	if (!TelemetryWriter)
	{
		return;
	}

	TelemetryWriter->Flush();
	delete TelemetryWriter;
	TelemetryWriter = nullptr;

	if (!TelemetryCsvPath.IsEmpty())
	{
		const FString CsvPath = TelemetryCsvPath;
		TelemetryCsvPath.Empty();
		WriteSessionSummary(CsvPath);
	}
}

UDSDriftComponent::FDSSignalVisit& UDSDriftComponent::FindSignalVisit(FName Id)
{
	for (FDSSignalVisit& Visit : SignalVisits)
	{
		if (Visit.Id == Id)
		{
			return Visit;
		}
	}

	FDSSignalVisit& Added = SignalVisits.AddDefaulted_GetRef();
	Added.Id = Id;
	Added.Name = Id.ToString();
	Added.RequiredBand = TEXT("None");
	return Added;
}

void UDSDriftComponent::NoteSignalTime(float DeltaTime)
{
	if (DeltaTime <= 0.0f)
	{
		return;
	}

	if (bIsDrifting)
	{
		const int32 BandIndex = FMath::Clamp(static_cast<int32>(CurrentBand), 0, 3);
		DriftBandSeconds[BandIndex] += DeltaTime;
	}

	UDSSignalSubsystem* Signals = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	if (Signals == nullptr)
	{
		return;
	}

	for (int32 Index = 0; Index < Signals->GetRegisteredZoneCount(); ++Index)
	{
		const ADSSignalZone* Zone = Signals->GetRegisteredZone(Index);
		if (Zone == nullptr || Zone->GetSignalId().IsNone())
		{
			continue;
		}

		FDSSignalVisit& Visit = FindSignalVisit(Zone->GetSignalId());
		if (Zone->SignalData != nullptr)
		{
			const FString Display = Zone->SignalData->DisplayName.ToString();
			Visit.Name = Display.IsEmpty() ? Zone->GetSignalId().ToString() : Display;
			Visit.RequiredBand = DSDrift::BandName(Zone->SignalData->RequiredBand);
		}

		if (Zone->IsLocked())
		{
			if (!Visit.bLocked)
			{
				Visit.bLocked = true;
				Visit.LockSessionTime = Visit.bSeenUnlocked ? SessionTime : -1.0f;
			}
		}
		else
		{
			Visit.bSeenUnlocked = true;
		}
	}

	const ADSSignalZone* Observed = Signals->GetObservedZone();
	if (Observed == nullptr || Observed->GetSignalId().IsNone())
	{
		return;
	}

	FDSSignalVisit& Visit = FindSignalVisit(Observed->GetSignalId());
	Visit.InsideSeconds += DeltaTime;
	Visit.MaxClarity = FMath::Max(Visit.MaxClarity, Observed->GetClarity());
	if (bIsDrifting)
	{
		Visit.DriftingSeconds += DeltaTime;
		const EDSDriftBand Required = Observed->SignalData != nullptr ? Observed->SignalData->RequiredBand : EDSDriftBand::None;
		if (CurrentBand != Required)
		{
			Visit.WrongBandSeconds += DeltaTime;
		}
	}
}

void UDSDriftComponent::WriteSessionSummary(const FString& CsvPath)
{
	TArray<float> Durations = CompletedDriftDurations;
	if (bDriftOpen)
	{
		Durations.Add(FMath::Max(0.0f, SessionTime - DriftStartTime));
	}
	Durations.Sort();
	float Median = 0.0f;
	if (Durations.Num() > 0)
	{
		const int32 Mid = Durations.Num() / 2;
		Median = (Durations.Num() % 2) == 1 ? Durations[Mid] : 0.5f * (Durations[Mid - 1] + Durations[Mid]);
	}

	TArray<FString> Lines;
	Lines.Add(TEXT("DRIFT//SIGNAL session"));
	Lines.Add(FString::Printf(TEXT("length %.1fs"), SessionTime));
	Lines.Add(FString::Printf(TEXT("drifts %d  clean %d  spins %d"), DriftsStarted, DriftsEndedClean, Spins));
	Lines.Add(FString::Printf(TEXT("drift duration  median %.2fs  max %.2fs"), Median, LongestDriftSeconds()));
	Lines.Add(FString::Printf(
		TEXT("drifting  SHALLOW %.1fs  MID %.1fs  DEEP %.1fs  other %.1fs"),
		DriftBandSeconds[static_cast<int32>(EDSDriftBand::Shallow)],
		DriftBandSeconds[static_cast<int32>(EDSDriftBand::Mid)],
		DriftBandSeconds[static_cast<int32>(EDSDriftBand::Deep)],
		DriftBandSeconds[static_cast<int32>(EDSDriftBand::None)]));

	if (SignalVisits.Num() == 0)
	{
		Lines.Add(TEXT("signals  none registered"));
	}
	for (const FDSSignalVisit& Visit : SignalVisits)
	{
		const float WrongShare = Visit.DriftingSeconds > 0.0f ? Visit.WrongBandSeconds / Visit.DriftingSeconds : 0.0f;
		FString LockText = TEXT("locked no");
		if (Visit.bLocked && Visit.LockSessionTime < 0.0f)
		{
			LockText = TEXT("locked yes (already saved)");
		}
		else if (Visit.bLocked)
		{
			LockText = FString::Printf(TEXT("locked yes at %.1fs"), Visit.LockSessionTime);
		}
		Lines.Add(FString::Printf(TEXT("%s  need %s"), *Visit.Name, *Visit.RequiredBand));
		Lines.Add(FString::Printf(
			TEXT("  inside %.1fs  drifting %.1fs  max clarity %.0f%%  %s  wrong-band %.0f%%"),
			Visit.InsideSeconds,
			Visit.DriftingSeconds,
			Visit.MaxClarity * 100.0f,
			*LockText,
			WrongShare * 100.0f));
	}

	const FString SummaryPath = FPaths::GetPath(CsvPath) / (FPaths::GetBaseFilename(CsvPath).Replace(TEXT("drift_"), TEXT("summary_")) + TEXT(".txt"));
	FString Block;
	for (const FString& Line : Lines)
	{
		Block += Line;
		Block += TEXT("\n");
	}
	if (!FFileHelper::SaveStringToFile(Block, *SummaryPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("Could not write session summary %s"), *SummaryPath);
	}

	UE_LOG(LogDriftSignal, Log, TEXT("Session summary: %s"), *SummaryPath);
	for (const FString& Line : Lines)
	{
		UE_LOG(LogDriftSignal, Log, TEXT("%s"), *Line);
	}

#if !UE_BUILD_SHIPPING
	const FString PlaytestPath = FPaths::ProjectDir() / TEXT("Documentation/PLAYTEST_LOG.md");
	FString Existing;
	const bool bHadLog = FFileHelper::LoadFileToString(Existing, *PlaytestPath) && !Existing.IsEmpty();
	FString Playtest = bHadLog ? Existing : FString(TEXT("# Playtest log\n\nEach entry is appended when an Editor or Development session ends.\n\n"));
	if (!Playtest.EndsWith(TEXT("\n")))
	{
		Playtest += TEXT("\n");
	}
	Playtest += FString::Printf(TEXT("## %s  %s  %s\n\n"),
		*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M")),
		DSDrift::DebugBuildTag,
		TEXT(DS_GIT_HASH));
	Playtest += Block;
	Playtest += TEXT("\n");
	if (FFileHelper::SaveStringToFile(Playtest, *PlaytestPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogDriftSignal, Log, TEXT("Playtest log: %s"), *PlaytestPath);
	}
	else
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("Could not append the playtest log %s"), *PlaytestPath);
	}
#endif
}

void UDSDriftComponent::WriteTelemetryLine(const FString& Line)
{
	if (!TelemetryWriter)
	{
		return;
	}

	const FTCHARToUTF8 Utf8(*Line);
	TelemetryWriter->Serialize(const_cast<ANSICHAR*>(Utf8.Get()), Utf8.Length());
}

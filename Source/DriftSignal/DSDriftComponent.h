// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DSDriftComponent.generated.h"

class FArchive;

class UDSVehicleTuning;

namespace DSDrift
{
	/** Bump the definition in DSDriftComponent.cpp when drift behavior changes. */
	extern const TCHAR* DebugBuildTag;
}

UENUM(BlueprintType)
enum class EDSDriftBand : uint8
{
	None,
	Shallow,
	Mid,
	Deep
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDSDriftStateSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDSDriftBandSignature, EDSDriftBand, NewBand);

/**
 * Reads slip angle and speed each tick. No assist and no score.
 * Slip angle is the angle on the ground plane between the actor forward vector and velocity.
 * Positive degrees means the velocity points to the right of the nose.
 */
UCLASS(ClassGroup=(DriftSignal), meta=(BlueprintSpawnableComponent))
class UDSDriftComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UDSDriftComponent();
	virtual ~UDSDriftComponent() override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Signed slip angle, degrees. Zero when horizontal speed is too small to define a direction. */
	UPROPERTY(BlueprintReadOnly, Category="Drift")
	float SlipAngleDegrees = 0.0f;

	/** Horizontal speed, kilometres per hour. */
	UPROPERTY(BlueprintReadOnly, Category="Drift")
	float SpeedKmh = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category="Drift")
	bool bIsDrifting = false;

	/** Absolute slip is above the tuning spin angle. Not a drift. */
	UPROPERTY(BlueprintReadOnly, Category="Drift")
	bool bIsSpinning = false;

	UPROPERTY(BlueprintReadOnly, Category="Drift")
	EDSDriftBand CurrentBand = EDSDriftBand::None;

	UPROPERTY(BlueprintAssignable, Category="Drift")
	FDSDriftStateSignature OnDriftStarted;

	UPROPERTY(BlueprintAssignable, Category="Drift")
	FDSDriftStateSignature OnDriftEnded;

	UPROPERTY(BlueprintAssignable, Category="Drift")
	FDSDriftBandSignature OnDriftBandChanged;

private:

	void ClearState();
	EDSDriftBand SelectBand(float AbsoluteAngleDegrees, const UDSVehicleTuning* Tuning) const;
	void NoteSessionState();
	void DrawDebug() const;
	void DrawSessionSummary() const;
	void UpdateTelemetry(float DeltaTime);
	void OpenTelemetry();
	void CloseTelemetry();
	void WriteTelemetryLine(const FString& Line);
	void NoteSignalTime(float DeltaTime);
	void WriteSessionSummary(const FString& CsvPath);
	const TCHAR* StateLabel() const;
	const TCHAR* BandLabel(const UDSVehicleTuning* Tuning) const;
	float LongestDriftSeconds() const;

	struct FDSSignalVisit
	{
		FName Id;
		FString Name;
		FString RequiredBand;
		float InsideSeconds = 0.0f;
		float DriftingSeconds = 0.0f;
		float WrongBandSeconds = 0.0f;
		float MaxClarity = 0.0f;
		bool bLocked = false;
		bool bSeenUnlocked = false;
		float LockSessionTime = -1.0f;
	};

	FDSSignalVisit& FindSignalVisit(FName Id);

	float SessionTime = 0.0f;
	float TelemetryAccumulator = 0.0f;
	float DriftStartTime = 0.0f;
	float DriftEntrySpeedKmh = 0.0f;
	float DriftMaxAbsSlipDegrees = 0.0f;
	float LongestCompletedDrift = 0.0f;
	float MaxAbsSlipDegrees = 0.0f;
	int32 DriftsStarted = 0;
	int32 DriftsEndedClean = 0;
	int32 Spins = 0;
	bool bWasDrifting = false;
	bool bDriftOpen = false;
	FArchive* TelemetryWriter = nullptr;
	FString TelemetryCsvPath;
	TArray<float> CompletedDriftDurations;
	float DriftBandSeconds[4] = {};
	TArray<FDSSignalVisit> SignalVisits;
};

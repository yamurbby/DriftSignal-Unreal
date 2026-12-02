// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DSTitleStage.generated.h"

class UArrowComponent;
class UAudioComponent;
class UCameraComponent;
class UDSProceduralRadio;
class ADSSignalZone;

/**
 * The live scene behind the title screen. Place one in the level: the camera component is the title view,
 * CarSpot is where the player's car waits (on its wheels, facing the arrow), ColumnSpot gets a look-only signal
 * column with its dashed ring. While the title is up the camera drifts slowly and a quiet radio static plays.
 * The controller switches the view here on the title and blends back to the car on TUNE IN.
 */
UCLASS()
class ADSTitleStage : public AActor
{
	GENERATED_BODY()

public:

	ADSTitleStage();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Title view. Its placed transform is the middle of the slow drift. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Title")
	TObjectPtr<UCameraComponent> Camera;

	/** Where the car waits on the title screen. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Title")
	TObjectPtr<UArrowComponent> CarSpot;

	/** Where the look-only signal column stands. Keep it clear of the car and right of the menu text. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Title")
	TObjectPtr<USceneComponent> ColumnSpot;

	/** Camera slide, in camera-local centimetres, from one end of the drift to the other. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Title|Camera")
	FVector DriftOffset = FVector(0.0f, 120.0f, 0.0f);

	/** Camera yaw swing, degrees, end to end. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Title|Camera")
	float DriftYawDegrees = 1.5f;

	/** Seconds for one pass from one end to the other (then it eases back). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Title|Camera", meta=(ClampMin="1.0"))
	float DriftSeconds = 30.0f;

	/** Seconds for the view to blend from the title camera to the car's camera on TUNE IN. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Title|Camera", meta=(ClampMin="0.0"))
	float BlendToCarSeconds = 1.6f;

	/** Ground ring radius of the look-only column, centimetres. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Title|Column", meta=(ClampMin="100.0"))
	float ColumnRingRadius = 450.0f;

	/** Radio static volume on the title. 0 turns it off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Title|Audio", meta=(ClampMin="0.0", ClampMax="1.0"))
	float StaticVolume = 0.12f;

	/** How much tone shows through the static (the radio's clarity), 0..1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Title|Audio", meta=(ClampMin="0.0", ClampMax="1.0"))
	float StaticClarity = 0.1f;

	/** Turns the drift and the static on or off. The controller calls it on entering and leaving the title. */
	void SetTitleActive(bool bActive);

	/** Car spot with its yaw, for ADriftSignalPlayerController::PlaceCar. */
	FTransform GetCarTransform() const;

private:

	UPROPERTY(VisibleAnywhere, Category="Title|Audio")
	TObjectPtr<UAudioComponent> StaticAudio;

	UPROPERTY(Transient)
	TObjectPtr<UDSProceduralRadio> Radio;

	UPROPERTY(Transient)
	TObjectPtr<ADSSignalZone> Column;

	FTransform CameraHome;
	float Clock = 0.0f;
	bool bActive = false;

	void SpawnColumn();
};

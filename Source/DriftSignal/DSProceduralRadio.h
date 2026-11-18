// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "DSProceduralRadio.generated.h"

class UAudioComponent;
class USoundWaveProcedural;

/**
 * Mono radio voice with no sound asset. Static and a wobbling tone are mixed from clarity,
 * then queued into a USoundWaveProcedural. The zone owns this object.
 */
UCLASS()
class UDSProceduralRadio : public UObject
{
	GENERATED_BODY()

public:

	void Start(UAudioComponent* Output, FName SignalId);
	void Stop();
	void Update(float DeltaSeconds, float Clarity, float Volume);
	void BeginChirp();

	bool IsRunning() const { return bRunning; }

private:

	static constexpr int32 SampleRateHz = 22050;
	static constexpr float ChirpSeconds = 0.4f;
	static constexpr float WobbleHz = 3.5f;
	static constexpr float WobbleDepthHz = 8.0f;
	static constexpr int32 MaxQueuedMilliseconds = 80;

	UPROPERTY()
	TObjectPtr<USoundWaveProcedural> Wave;

	UPROPERTY()
	TObjectPtr<UAudioComponent> Output;

	FRandomStream Noise;
	float CarrierHz = 520.0f;
	double CarrierPhase = 0.0;
	double WobblePhase = 0.0;
	double ChirpPhase = 0.0;
	float NoiseState = 0.0f;
	float ChirpLeft = 0.0f;
	bool bRunning = false;

	void QueueFrame(float DeltaSeconds, float Clarity);
};

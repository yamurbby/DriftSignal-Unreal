// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSProceduralRadio.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"

void UDSProceduralRadio::Start(UAudioComponent* InOutput, FName SignalId)
{
	if (InOutput == nullptr || bRunning)
	{
		return;
	}

	Output = InOutput;
	if (Wave == nullptr)
	{
		Wave = NewObject<USoundWaveProcedural>(this);
		Wave->SetSampleRate(SampleRateHz);
		Wave->NumChannels = 1;
		Wave->bLooping = true;
		Wave->Duration = 10000.0f;
		Wave->SoundGroup = SOUNDGROUP_Default;

		const uint32 Hash = GetTypeHash(SignalId);
		CarrierHz = 440.0f + static_cast<float>(Hash % 221);
		Noise.Initialize(static_cast<int32>(Hash));
	}

	Output->SetSound(Wave);
	Output->bAllowSpatialization = false;
	Output->Play();
	bRunning = true;
}

void UDSProceduralRadio::Stop()
{
	if (Output != nullptr && Output->IsPlaying())
	{
		Output->Stop();
	}
	if (Wave != nullptr)
	{
		Wave->ResetAudio();
	}
	bRunning = false;
}

void UDSProceduralRadio::BeginChirp()
{
	ChirpLeft = ChirpSeconds;
}

void UDSProceduralRadio::Update(float DeltaSeconds, float Clarity, float Volume)
{
	if (Output == nullptr || Wave == nullptr)
	{
		return;
	}

	if (Volume <= 0.01f)
	{
		if (bRunning)
		{
			Stop();
		}
		return;
	}

	if (!bRunning)
	{
		Output->SetSound(Wave);
		Output->Play();
		bRunning = true;
	}

	Output->SetVolumeMultiplier(FMath::Clamp(Volume, 0.0f, 1.0f));
	QueueFrame(DeltaSeconds, FMath::Clamp(Clarity, 0.0f, 1.0f));
}

void UDSProceduralRadio::QueueFrame(float DeltaSeconds, float Clarity)
{
	// Game thread only. QueueAudio copies into a TQueue and ResetAudio sets a flag the audio thread consumes.
	if (!bRunning || Wave == nullptr)
	{
		return;
	}

	const int32 QueuedBudget = SampleRateHz * 2 * MaxQueuedMilliseconds / 1000;
	if (Wave->GetAvailableAudioByteCount() >= QueuedBudget)
	{
		return;
	}

	const int32 SampleCount = FMath::Clamp(FMath::RoundToInt(SampleRateHz * DeltaSeconds), 64, 1024);
	TArray<int16> Samples;
	Samples.SetNumUninitialized(SampleCount);

	const double CarrierStep = (2.0 * UE_DOUBLE_PI) / static_cast<double>(SampleRateHz);
	const double WobbleStep = CarrierStep * WobbleHz;
	const float NoiseFollow = 1.0f - FMath::Exp(-2.0f * UE_PI * 1600.0f / static_cast<float>(SampleRateHz));
	const float StaticGain = (1.0f - Clarity) * 0.35f;
	const float ToneGain = Clarity * 0.45f;

	for (int32 Index = 0; Index < SampleCount; ++Index)
	{
		const float White = Noise.FRandRange(-1.0f, 1.0f);
		NoiseState += NoiseFollow * (White - NoiseState);

		WobblePhase += WobbleStep;
		const float Frequency = CarrierHz + WobbleDepthHz * FMath::Sin(static_cast<float>(WobblePhase));
		CarrierPhase += CarrierStep * Frequency;
		const float Tone = FMath::Sin(static_cast<float>(CarrierPhase));

		float Chirp = 0.0f;
		if (ChirpLeft > 0.0f)
		{
			const float Through = 1.0f - (ChirpLeft / ChirpSeconds);
			const float ChirpHz = FMath::Lerp(320.0f, 980.0f, Through);
			ChirpPhase += CarrierStep * ChirpHz;
			Chirp = FMath::Sin(static_cast<float>(ChirpPhase)) * FMath::Sin(Through * UE_PI) * 0.4f;
			ChirpLeft = FMath::Max(0.0f, ChirpLeft - (1.0f / static_cast<float>(SampleRateHz)));
		}

		const float Mixed = FMath::Clamp(NoiseState * StaticGain + Tone * ToneGain + Chirp, -1.0f, 1.0f);
		Samples[Index] = static_cast<int16>(Mixed * 32767.0f);
	}

	Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), SampleCount * sizeof(int16));
}

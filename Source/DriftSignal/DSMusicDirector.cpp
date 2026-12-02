// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSMusicDirector.h"
#include "DSMusicSettings.h"
#include "DSSignalSubsystem.h"
#include "DSSignalZone.h"
#include "DriftSignal.h"
#include "DriftSignalPlayerController.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Sound/SoundBase.h"

ADSMusicDirector::ADSMusicDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ADSMusicDirector::BeginPlay()
{
	Super::BeginPlay();

	Stems.Reset();
	LayerGains.Reset();
	if (Settings == nullptr)
	{
		return;
	}

	for (const FDSMusicLayer& Layer : Settings->Layers)
	{
		UAudioComponent* Stem = nullptr;
		if (Layer.Sound != nullptr)
		{
			Stem = NewObject<UAudioComponent>(this);
			Stem->bAutoActivate = false;
			Stem->bAllowSpatialization = false;
			Stem->SetupAttachment(RootComponent);
			Stem->SetSound(Layer.Sound);
			Stem->RegisterComponent();
			Stem->SetVolumeMultiplier(0.0f);
			if (!Layer.Sound->IsLooping())
			{
				UE_LOG(LogDriftSignal, Warning, TEXT("Music stem %s does not loop; the director restarts all stems when they end."), *Layer.Sound->GetName());
			}
		}
		Stems.Add(Stem);
		LayerGains.Add(0.0f);
	}

	// Start in one frame so the stems share a start time.
	StartAllStems();
}

void ADSMusicDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (UAudioComponent* Stem : Stems)
	{
		if (Stem != nullptr)
		{
			Stem->Stop();
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ADSMusicDirector::StartAllStems()
{
	for (UAudioComponent* Stem : Stems)
	{
		if (Stem != nullptr)
		{
			Stem->Play();
		}
	}
}

float ADSMusicDirector::TargetDuck() const
{
	const UDSSignalSubsystem* Signals = GetWorld()->GetSubsystem<UDSSignalSubsystem>();
	if (Signals == nullptr)
	{
		return 1.0f;
	}
	if (Signals->IsAnyFragmentPlaying())
	{
		return Settings->FragmentShare;
	}
	const ADSSignalZone* Zone = Signals->GetObservedZone();
	if (Zone != nullptr && !Zone->IsLocked())
	{
		return Settings->InZoneShare;
	}
	return 1.0f;
}

void ADSMusicDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Settings == nullptr || Stems.Num() == 0)
	{
		return;
	}

	// Non-looping stems all end together; start them again together. One stem stopping alone means it is out of sync.
	int32 Playing = 0;
	int32 WithSound = 0;
	for (const UAudioComponent* Stem : Stems)
	{
		if (Stem != nullptr)
		{
			++WithSound;
			Playing += Stem->IsPlaying() ? 1 : 0;
		}
	}
	if (WithSound > 0 && Playing == 0)
	{
		StartAllStems();
	}
	else if (Playing < WithSound && !bWarnedOutOfSync)
	{
		bWarnedOutOfSync = true;
		UE_LOG(LogDriftSignal, Warning, TEXT("A music stem stopped while others play. Check Looping and Virtualization Mode (Play When Silent) on the stems."));
	}

	const UDSSignalSubsystem* Signals = GetWorld()->GetSubsystem<UDSSignalSubsystem>();
	const int32 Locked = Signals != nullptr ? Signals->GetLockedCount() : 0;

	const float DuckRate = Settings->DuckFadeSeconds > 0.0f ? 1.0f / Settings->DuckFadeSeconds : 1000.0f;
	Duck = FMath::FInterpConstantTo(Duck, TargetDuck(), DeltaSeconds, DuckRate);

	const bool bEnding = Signals != nullptr && Signals->IsEndingReady();
	const float EndingTarget = bEnding ? Settings->EndingShare : 1.0f;
	const float EndingRate = Settings->EndingFadeSeconds > 0.0f ? 1.0f / Settings->EndingFadeSeconds : 1000.0f;
	EndingGain = FMath::FInterpConstantTo(EndingGain, EndingTarget, DeltaSeconds, EndingRate);

	const ADriftSignalPlayerController* Menu = Cast<ADriftSignalPlayerController>(GetWorld()->GetFirstPlayerController());
	const bool bTitle = Menu != nullptr && (Menu->GetMenuMode() == EDSMenuMode::Title || Menu->GetMenuMode() == EDSMenuMode::Frequencies);

	const float LayerRate = Settings->LayerFadeSeconds > 0.0f ? 1.0f / Settings->LayerFadeSeconds : 1000.0f;
	for (int32 Index = 0; Index < Stems.Num() && Index < Settings->Layers.Num(); ++Index)
	{
		UAudioComponent* Stem = Stems[Index];
		if (Stem == nullptr)
		{
			continue;
		}
		const FDSMusicLayer& Layer = Settings->Layers[Index];
		const float Target = bEnding ? 1.0f
			: bTitle ? (Index == 0 ? Settings->TitleFirstStemShare : 0.0f)
			: (Locked >= Layer.LocksNeeded ? 1.0f : 0.0f);
		LayerGains[Index] = FMath::FInterpConstantTo(LayerGains[Index], Target, DeltaSeconds, LayerRate);
		Stem->SetVolumeMultiplier(Settings->MasterVolume * Layer.Volume * LayerGains[Index] * Duck * EndingGain);
	}
}

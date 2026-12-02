// Copyright Epic Games, Inc. All Rights Reserved.


#include "DriftSignalPlayerController.h"
#include "DSHUD.h"
#include "DriftSignalPawn.h"
#include "DriftSignalUI.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputCoreTypes.h"
#include "DSSignalSubsystem.h"
#include "DSSignalZone.h"
#include "DSGrayboxBuilder.h"
#include "DSTitleStage.h"
#include "EngineUtils.h"
#include "DSScriptedInputComponent.h"
#include "HAL/IConsoleManager.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Blueprint/UserWidget.h"
#include "DriftSignal.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/PlayerStart.h"
#include "Widgets/Input/SVirtualJoystick.h"

void ADriftSignalPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// BP_VehicleAdvGameMode does not serialize a HUD class, so the game mode default is enough.
	// This still replaces a HUD if a Blueprint player controller calls the parent BeginPlay.
	if (IsLocalController())
	{
		ClientSetHUD(ADSHUD::StaticClass());
		bShouldPerformFullTickWhenPaused = true;
		EnsureDefaultGraphicsOnFirstRun();
		OpenTitle();
	}
	
	// ensure we're attached to the vehicle pawn so that World Partition streaming works correctly
	bAttachToPawn = true;
}

void ADriftSignalPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	
	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Contexts
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}

			if (bUseSteeringWheelControls)
			{
				Subsystem->AddMappingContext(SteeringWheelInputMappingContext, 0);
			}
		}

		EnsureMenuInput();
		if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
		{
			EnhancedInput->BindAction(MenuUpAction, ETriggerEvent::Started, this, &ADriftSignalPlayerController::MenuUp);
			EnhancedInput->BindAction(MenuDownAction, ETriggerEvent::Started, this, &ADriftSignalPlayerController::MenuDown);
			EnhancedInput->BindAction(MenuAcceptAction, ETriggerEvent::Started, this, &ADriftSignalPlayerController::MenuAccept);
			EnhancedInput->BindAction(MenuBackAction, ETriggerEvent::Started, this, &ADriftSignalPlayerController::MenuBack);
			EnhancedInput->BindAction(ScanAction, ETriggerEvent::Started, this, &ADriftSignalPlayerController::ScanSignal);
			EnhancedInput->BindAction(RespawnAction, ETriggerEvent::Started, this, &ADriftSignalPlayerController::RespawnCar);
		}
	}

	// only spawn UI on local player controllers
	if (IsLocalPlayerController())
	{
		if (ShouldUseTouchControls())
		{
			// spawn the mobile controls widget
			MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

			if (MobileControlsWidget)
			{
				// add the controls to the player screen
				MobileControlsWidget->AddToPlayerScreen(0);

			} else {

				UE_LOG(LogDriftSignal, Error, TEXT("Could not spawn mobile controls widget."));

			}
		}
		

		// The template gear/speed widget stays off while the radio HUD is the one on screen.
		int32 RadioHUD = 1;
		if (const IConsoleVariable* HUDVar = IConsoleManager::Get().FindConsoleVariable(TEXT("ds.HUD")))
		{
			RadioHUD = HUDVar->GetInt();
		}
		if (RadioHUD == 0)
		{
			VehicleUI = CreateWidget<UDriftSignalUI>(this, VehicleUIClass);
			if (VehicleUI)
			{
				VehicleUI->AddToPlayerScreen(0);
			}
		}
	}
}

void ADriftSignalPlayerController::Tick(float Delta)
{
	Super::Tick(Delta);

	// The last transmission locked: take the player to the ending screens.
	if (MenuMode == EDSMenuMode::Playing && GetWorld() != nullptr)
	{
		if (const UDSSignalSubsystem* Signals = GetWorld()->GetSubsystem<UDSSignalSubsystem>())
		{
			if (Signals->IsEndingReady())
			{
				OpenEnding();
			}
		}
	}

	// Possession resets the view to the car; keep the title camera while the title is up.
	if (IsTitleMode())
	{
		if (ADSTitleStage* Stage = FindTitleStage())
		{
			if (GetViewTarget() != Stage)
			{
				SetViewTarget(Stage);
			}
		}
	}

	if (IsValid(VehiclePawn) && IsValid(VehicleUI))
	{
		VehicleUI->UpdateSpeed(VehiclePawn->GetChaosVehicleMovement()->GetForwardSpeed());
		VehicleUI->UpdateGear(VehiclePawn->GetChaosVehicleMovement()->GetCurrentGear());
	}
}

void ADriftSignalPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// get a pointer to the controlled pawn
	VehiclePawn = CastChecked<ADriftSignalPawn>(InPawn);

	// subscribe to the pawn's OnDestroyed delegate
	VehiclePawn->OnDestroyed.AddDynamic(this, &ADriftSignalPlayerController::OnPawnDestroyed);

	// BeginPlay may open the title before the car is possessed; put it on the stage now.
	if (IsTitleMode())
	{
		EnterTitleStage();
	}
}

void ADriftSignalPlayerController::OnPawnDestroyed(AActor* DestroyedPawn)
{
	// find the player start
	TArray<AActor*> ActorList;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), ActorList);

	if (ActorList.Num() > 0)
	{
		// spawn a vehicle at the player start
		const FTransform SpawnTransform = ActorList[0]->GetActorTransform();

		if (ADriftSignalPawn* RespawnedVehicle = GetWorld()->SpawnActor<ADriftSignalPawn>(VehiclePawnClass, SpawnTransform))
		{
			// possess the vehicle
			Possess(RespawnedVehicle);
		}
	}
}

bool ADriftSignalPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}

int32 ADriftSignalPlayerController::GetMenuOptionCount() const
{
	switch (MenuMode)
	{
	case EDSMenuMode::Title: return 3;
	case EDSMenuMode::Frequencies: return 1;
	case EDSMenuMode::Credits: return 1;
	case EDSMenuMode::Ending: return 1;
	case EDSMenuMode::Pause: return 5;
	case EDSMenuMode::Graphics: return 3;
	case EDSMenuMode::ResetConfirm: return 2;
	default: return 0;
	}
}

void ADriftSignalPlayerController::EnsureMenuInput()
{
	if (MenuUpAction != nullptr)
	{
		return;
	}

	auto MakeAction = [this](const TCHAR* Name)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = EInputActionValueType::Boolean;
		return Action;
	};

	MenuUpAction = MakeAction(TEXT("MenuUp"));
	MenuDownAction = MakeAction(TEXT("MenuDown"));
	MenuAcceptAction = MakeAction(TEXT("MenuAccept"));
	MenuBackAction = MakeAction(TEXT("MenuBack"));
	ScanAction = MakeAction(TEXT("ScanSignal"));
	RespawnAction = MakeAction(TEXT("RespawnCar"));

	MenuContext = NewObject<UInputMappingContext>(this, TEXT("MenuContext"));
	MenuContext->MapKey(MenuUpAction, EKeys::Up);
	MenuContext->MapKey(MenuDownAction, EKeys::Down);
	MenuContext->MapKey(MenuAcceptAction, EKeys::Enter);

	PauseContext = NewObject<UInputMappingContext>(this, TEXT("PauseContext"));
	PauseContext->MapKey(MenuBackAction, EKeys::Escape);
	PauseContext->MapKey(ScanAction, ScanKey);
	PauseContext->MapKey(RespawnAction, RespawnKey);

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(PauseContext, 20);
	}
}

void ADriftSignalPlayerController::SetDrivingEnabled(bool bEnabled)
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (Subsystem == nullptr)
	{
		return;
	}

	auto SetContexts = [Subsystem](const TArray<UInputMappingContext*>& Contexts, bool bAdd)
	{
		for (UInputMappingContext* Context : Contexts)
		{
			if (Context == nullptr)
			{
				continue;
			}
			if (bAdd)
			{
				Subsystem->AddMappingContext(Context, 0);
			}
			else
			{
				Subsystem->RemoveMappingContext(Context);
			}
		}
	};

	SetContexts(DefaultMappingContexts, bEnabled);
	if (!ShouldUseTouchControls())
	{
		SetContexts(MobileExcludedMappingContexts, bEnabled);
	}
	if (bUseSteeringWheelControls && SteeringWheelInputMappingContext != nullptr)
	{
		if (bEnabled)
		{
			Subsystem->AddMappingContext(SteeringWheelInputMappingContext, 0);
		}
		else
		{
			Subsystem->RemoveMappingContext(SteeringWheelInputMappingContext);
		}
	}

	if (bEnabled)
	{
		if (bMenuContextApplied && MenuContext != nullptr)
		{
			Subsystem->RemoveMappingContext(MenuContext);
			bMenuContextApplied = false;
		}
	}
	else if (!bMenuContextApplied && MenuContext != nullptr)
	{
		Subsystem->AddMappingContext(MenuContext, 10);
		bMenuContextApplied = true;
		if (UChaosWheeledVehicleMovementComponent* Movement = VehiclePawn != nullptr ? VehiclePawn->GetChaosVehicleMovement() : nullptr)
		{
			Movement->SetThrottleInput(0.0f);
			Movement->SetBrakeInput(0.0f);
			Movement->SetSteeringInput(0.0f);
			Movement->SetHandbrakeInput(false);
		}
	}

	if (!bEnabled)
	{
		if (UWorld* World = GetWorld())
		{
			if (UDSSignalSubsystem* Signals = World->GetSubsystem<UDSSignalSubsystem>())
			{
				Signals->SilenceZones();
			}
		}
	}
}

void ADriftSignalPlayerController::OpenTitle()
{
	SetPause(false);
	MenuMode = EDSMenuMode::Title;
	MenuSelection = 0;
	SetDrivingEnabled(false);
	EnterTitleStage();
}

ADSTitleStage* ADriftSignalPlayerController::FindTitleStage()
{
	if (!bTitleStageSearched && GetWorld() != nullptr)
	{
		bTitleStageSearched = true;
		for (TActorIterator<ADSTitleStage> It(GetWorld()); It; ++It)
		{
			TitleStage = *It;
			break;
		}
	}
	return TitleStage.Get();
}

void ADriftSignalPlayerController::EnterTitleStage()
{
	ADSTitleStage* Stage = FindTitleStage();
	if (Stage == nullptr)
	{
		return;
	}
	const FTransform Spot = Stage->GetCarTransform();
	PlaceCar(Spot.GetLocation(), Spot.Rotator());
	SetViewTarget(Stage);
	Stage->SetTitleActive(true);
}

void ADriftSignalPlayerController::OpenPause()
{
	if (MenuMode != EDSMenuMode::Playing)
	{
		return;
	}
	MenuMode = EDSMenuMode::Pause;
	MenuSelection = 0;
	SetDrivingEnabled(false);
	SetPause(true);
}

void ADriftSignalPlayerController::CloseMenuToDriving()
{
	if (IsTitleMode())
	{
		if (ADSTitleStage* Stage = FindTitleStage())
		{
			Stage->SetTitleActive(false);
			if (GetPawn() != nullptr)
			{
				SetViewTargetWithBlend(GetPawn(), Stage->BlendToCarSeconds, VTBlend_EaseInOut, 2.0f);
			}
		}
	}
	SetPause(false);
	MenuMode = EDSMenuMode::Playing;
	MenuSelection = 0;
	SetDrivingEnabled(true);
}

float ADriftSignalPlayerController::RealNow() const
{
	return GetWorld() != nullptr ? GetWorld()->GetRealTimeSeconds() : 0.0f;
}

void ADriftSignalPlayerController::GetEndingTypingWindow(float& OutStart, float& OutEnd) const
{
	const UDSSignalSubsystem* Signals = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	const float Voice = Signals != nullptr ? Signals->GetEndingVoiceSeconds() : 0.0f;
	if (Voice > EndingVoiceLeadSeconds + 0.5f)
	{
		// The voice starts with the lock; type along with it and finish when it ends.
		OutStart = EndingVoiceLeadSeconds;
		OutEnd = Voice;
		return;
	}
	const int32 Chars = Signals != nullptr ? Signals->GetEndingText().ToString().Len() : 0;
	OutStart = EndingFadeSeconds;
	OutEnd = EndingFadeSeconds + Chars / FMath::Max(1.0f, EndingCharsPerSecond);
}

float ADriftSignalPlayerController::GetEndingMessageSeconds() const
{
	float Start = 0.0f;
	float End = 0.0f;
	GetEndingTypingWindow(Start, End);
	return End;
}

int32 ADriftSignalPlayerController::GetEndingRevealedChars(float Elapsed) const
{
	const UDSSignalSubsystem* Signals = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	if (Signals == nullptr)
	{
		return 0;
	}
	const FString Text = Signals->GetEndingText().ToString();
	float Start = 0.0f;
	float End = 0.0f;
	GetEndingTypingWindow(Start, End);
	if (Elapsed <= Start)
	{
		return 0;
	}
	if (Elapsed >= End || End <= Start)
	{
		return Text.Len();
	}

	// Each character costs 1; a full stop, question or exclamation mark, or line break adds the sentence pause,
	// a comma the comma pause, so the letters hold where a speaker breathes.
	auto Weight = [this](TCHAR Char)
	{
		if (Char == TEXT('.') || Char == TEXT('!') || Char == TEXT('?') || Char == TEXT('\n'))
		{
			return 1.0f + EndingSentencePauseChars;
		}
		if (Char == TEXT(',') || Char == TEXT(';') || Char == TEXT(':'))
		{
			return 1.0f + EndingCommaPauseChars;
		}
		return 1.0f;
	};
	float Total = 0.0f;
	for (const TCHAR Char : Text)
	{
		Total += Weight(Char);
	}
	const float Target = Total * (Elapsed - Start) / (End - Start);
	float Sum = 0.0f;
	for (int32 Index = 0; Index < Text.Len(); ++Index)
	{
		Sum += Weight(Text[Index]);
		if (Sum > Target)
		{
			return Index;
		}
	}
	return Text.Len();
}

void ADriftSignalPlayerController::OpenEnding()
{
	SetPause(false);
	MenuMode = EDSMenuMode::Ending;
	MenuSelection = 0;
	EndingPhase = 0;
	EndingPhaseStartedAt = RealNow();
	SetDrivingEnabled(false);
}

void ADriftSignalPlayerController::EndingAccept()
{
	const float Elapsed = RealNow() - EndingPhaseStartedAt;
	if (Elapsed < EndingInputGraceSeconds)
	{
		return;
	}
	if (EndingPhase == 0)
	{
		if (Elapsed < GetEndingMessageSeconds())
		{
			// First Enter while typing shows the whole message.
			EndingPhaseStartedAt = RealNow() - GetEndingMessageSeconds();
			return;
		}
		EndingPhase = 1;
		EndingPhaseStartedAt = RealNow();
		return;
	}
	if (Elapsed < EndingSummaryHoldSeconds)
	{
		return;
	}

	if (UDSSignalSubsystem* Signals = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UDSSignalSubsystem>() : nullptr)
	{
		Signals->DismissEnding();
	}
	OpenCredits(true);
}

void ADriftSignalPlayerController::OpenCredits(bool bAfterEnding)
{
	bCreditsReturnToDriving = false;
	(void)bAfterEnding;
	SetDrivingEnabled(false);
	MenuMode = EDSMenuMode::Credits;
	MenuSelection = 0;
	EndingPhaseStartedAt = RealNow();
}

void ADriftSignalPlayerController::CloseCredits()
{
	// Enter or Esc skips the roll; a press left over from the 5/5 screen does not.
	if (RealNow() - EndingPhaseStartedAt < EndingInputGraceSeconds)
	{
		return;
	}
	FinishCredits();
}

void ADriftSignalPlayerController::FinishCredits()
{
	if (MenuMode == EDSMenuMode::Credits)
	{
		OpenTitle();
	}
}

void ADriftSignalPlayerController::MenuUp()
{
	const int32 Count = GetMenuOptionCount();
	if (Count <= 0)
	{
		return;
	}
	MenuSelection = (MenuSelection - 1 + Count) % Count;
}

void ADriftSignalPlayerController::MenuDown()
{
	const int32 Count = GetMenuOptionCount();
	if (Count <= 0)
	{
		return;
	}
	MenuSelection = (MenuSelection + 1) % Count;
}

void ADriftSignalPlayerController::MenuAccept()
{
	UDSSignalSubsystem* Signals = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	switch (MenuMode)
	{
	case EDSMenuMode::Title:
		if (MenuSelection == 0)
		{
			CloseMenuToDriving();
		}
		else if (MenuSelection == 1)
		{
			MenuMode = EDSMenuMode::Frequencies;
			MenuSelection = 0;
		}
		else
		{
			UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
		}
		break;
	case EDSMenuMode::Frequencies:
		MenuMode = EDSMenuMode::Title;
		MenuSelection = 1;
		break;
	case EDSMenuMode::Credits:
		CloseCredits();
		break;
	case EDSMenuMode::Ending:
		EndingAccept();
		break;
	case EDSMenuMode::Pause:
		if (MenuSelection == 0)
		{
			CloseMenuToDriving();
		}
		else if (MenuSelection == 1)
		{
			MenuMode = EDSMenuMode::Graphics;
			MenuSelection = 0;
		}
		else if (MenuSelection == 2)
		{
			MenuMode = EDSMenuMode::ResetConfirm;
			MenuSelection = 1;
		}
		else if (MenuSelection == 3)
		{
			OpenTitle();
		}
		else
		{
			UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
		}
		break;
	case EDSMenuMode::Graphics:
		ApplyGraphicsLevel(MenuSelection);
		MenuMode = EDSMenuMode::Pause;
		MenuSelection = 1;
		break;
	case EDSMenuMode::ResetConfirm:
		if (MenuSelection == 0 && Signals != nullptr)
		{
			Signals->ResetAllSignals();
		}
		MenuMode = EDSMenuMode::Pause;
		MenuSelection = 2;
		break;
	default:
		break;
	}
}

void ADriftSignalPlayerController::MenuBack()
{
	switch (MenuMode)
	{
	case EDSMenuMode::Playing:
		OpenPause();
		break;
	case EDSMenuMode::Frequencies:
		MenuMode = EDSMenuMode::Title;
		MenuSelection = 1;
		break;
	case EDSMenuMode::Credits:
		CloseCredits();
		break;
	case EDSMenuMode::Graphics:
	case EDSMenuMode::ResetConfirm:
		MenuMode = EDSMenuMode::Pause;
		MenuSelection = 0;
		break;
	case EDSMenuMode::Pause:
		CloseMenuToDriving();
		break;
	default:
		break;
	}
}

void ADriftSignalPlayerController::ApplyGraphicsLevel(int32 Level)
{
	UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
	if (Settings == nullptr)
	{
		return;
	}
	Settings->SetOverallScalabilityLevel(FMath::Clamp(Level, 0, 2));
	Settings->ApplySettings(false);
	Settings->SaveSettings();
	GConfig->SetBool(TEXT("DriftSignal.Menu"), TEXT("bGraphicsChosen"), true, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void ADriftSignalPlayerController::EnsureDefaultGraphicsOnFirstRun()
{
	bool bChosen = false;
	GConfig->GetBool(TEXT("DriftSignal.Menu"), TEXT("bGraphicsChosen"), bChosen, GGameUserSettingsIni);
	if (!bChosen)
	{
		ApplyGraphicsLevel(FirstRunGraphicsLevel);
	}
}

void ADriftSignalPlayerController::PlaceCar(const FVector& Location, const FRotator& Rotation)
{
	if (VehiclePawn == nullptr)
	{
		return;
	}
	VehiclePawn->SetActorLocationAndRotation(Location, FRotator(0.0f, Rotation.Yaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
	if (UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(VehiclePawn->GetRootComponent()))
	{
		Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Body->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	}
	if (UChaosWheeledVehicleMovementComponent* Movement = VehiclePawn->GetChaosVehicleMovement())
	{
		Movement->SetThrottleInput(0.0f);
		Movement->SetBrakeInput(0.0f);
		Movement->SetSteeringInput(0.0f);
		Movement->SetHandbrakeInput(false);
	}
}

void ADriftSignalPlayerController::DS_Goto(int32 SignalNumber)
{
	UWorld* World = GetWorld();
	UDSSignalSubsystem* Signals = World != nullptr ? World->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	ADSSignalZone* Zone = Signals != nullptr ? Signals->GetRegisteredZone(SignalNumber - 1) : nullptr;
	if (Zone == nullptr)
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("ds.Goto %d: no signal. Registered count is %d."), SignalNumber, Signals != nullptr ? Signals->GetRegisteredZoneCount() : 0);
		return;
	}
	PlaceCar(Zone->GetActorLocation(), Zone->GetActorRotation());
	UE_LOG(LogDriftSignal, Log, TEXT("ds.Goto %d -> %s"), SignalNumber, *Zone->GetSignalId().ToString());
}

void ADriftSignalPlayerController::DS_ResetSignals()
{
	if (UWorld* World = GetWorld())
	{
		if (UDSSignalSubsystem* Signals = World->GetSubsystem<UDSSignalSubsystem>())
		{
			Signals->ResetAllSignals();
			UE_LOG(LogDriftSignal, Log, TEXT("ds.ResetSignals cleared the save and unlocked beacons."));
		}
	}
}

void ADriftSignalPlayerController::DS_UnlockAll()
{
	if (UWorld* World = GetWorld())
	{
		if (UDSSignalSubsystem* Signals = World->GetSubsystem<UDSSignalSubsystem>())
		{
			Signals->UnlockAllExceptLast();
			UE_LOG(LogDriftSignal, Log, TEXT("ds.UnlockAll locked every signal except the last transmission."));
		}
	}
}

void ADriftSignalPlayerController::DS_Respawn()
{
	// ADSVehiclePawn overrides this to respawn on the nearest road (UDSRecoveryComponent).
	if (VehiclePawn != nullptr)
	{
		VehiclePawn->DoResetVehicle();
	}
}

void ADriftSignalPlayerController::RespawnCar()
{
	if (MenuMode != EDSMenuMode::Playing)
	{
		return;
	}
	if (VehiclePawn != nullptr)
	{
		VehiclePawn->DoResetVehicle();
	}
}

void ADriftSignalPlayerController::ScanSignal()
{
	if (MenuMode != EDSMenuMode::Playing)
	{
		return;
	}
	UWorld* World = GetWorld();
	UDSSignalSubsystem* Signals = World != nullptr ? World->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	if (ADSSignalZone* Zone = Signals != nullptr ? Signals->GetObservedZone() : nullptr)
	{
		Zone->BeginScan();
	}
}

void ADriftSignalPlayerController::DS_Play()
{
	if (MenuMode != EDSMenuMode::Playing)
	{
		CloseMenuToDriving();
	}
	UE_LOG(LogDriftSignal, Log, TEXT("ds.Play closed the menu."));
}

#if !UE_BUILD_SHIPPING

static void DSConsoleEnter(const TArray<FString>& Args, UWorld* World)
{
	(void)Args;
	if (ADriftSignalPlayerController* Controller = World != nullptr ? Cast<ADriftSignalPlayerController>(World->GetFirstPlayerController()) : nullptr)
	{
		Controller->DS_Enter();
	}
}

static void DSConsolePlay(const TArray<FString>& Args, UWorld* World)
{
	(void)Args;
	if (ADriftSignalPlayerController* Controller = World != nullptr ? Cast<ADriftSignalPlayerController>(World->GetFirstPlayerController()) : nullptr)
	{
		Controller->DS_Play();
	}
}

static void DSConsoleGoto(const TArray<FString>& Args, UWorld* World)
{
	ADriftSignalPlayerController* Controller = World != nullptr ? Cast<ADriftSignalPlayerController>(World->GetFirstPlayerController()) : nullptr;
	if (Controller == nullptr || Args.Num() < 1)
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("ds.Goto N   N is the signal number, starting at 1."));
		return;
	}
	Controller->DS_Goto(FCString::Atoi(*Args[0]));
}

static void DSConsoleReset(const TArray<FString>& Args, UWorld* World)
{
	(void)Args;
	if (ADriftSignalPlayerController* Controller = World != nullptr ? Cast<ADriftSignalPlayerController>(World->GetFirstPlayerController()) : nullptr)
	{
		Controller->DS_ResetSignals();
	}
}

static void DSConsoleUnlock(const TArray<FString>& Args, UWorld* World)
{
	(void)Args;
	if (ADriftSignalPlayerController* Controller = World != nullptr ? Cast<ADriftSignalPlayerController>(World->GetFirstPlayerController()) : nullptr)
	{
		Controller->DS_UnlockAll();
	}
}

static void DSConsoleLock(const TArray<FString>& Args, UWorld* World)
{
	(void)Args;
	UDSSignalSubsystem* Signals = World != nullptr ? World->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	ADSSignalZone* Zone = Signals != nullptr ? Signals->GetObservedZone() : nullptr;
	if (Zone == nullptr)
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("ds.Lock: the car is not inside a signal zone."));
		return;
	}
	if (Zone->IsSignalTooWeak())
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("ds.Lock: %s is too weak while other signals are open."), *Zone->GetSignalId().ToString());
		return;
	}
	Zone->Lock();
	UE_LOG(LogDriftSignal, Log, TEXT("ds.Lock locked %s as a real lock (fragment, music, save)."), *Zone->GetSignalId().ToString());
}

static void DSConsoleRespawn(const TArray<FString>& Args, UWorld* World)
{
	(void)Args;
	if (ADriftSignalPlayerController* Controller = World != nullptr ? Cast<ADriftSignalPlayerController>(World->GetFirstPlayerController()) : nullptr)
	{
		Controller->DS_Respawn();
	}
}

static void DSConsoleDrive(const TArray<FString>& Args, UWorld* World)
{
	APlayerController* Controller = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = Controller != nullptr ? Controller->GetPawn() : nullptr;
	if (Pawn == nullptr)
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("ds.Drive: no player pawn."));
		return;
	}
	UDSScriptedInputComponent* Script = Pawn->FindComponentByClass<UDSScriptedInputComponent>();
	if (Args.Num() == 1 && Args[0].Equals(TEXT("stop"), ESearchCase::IgnoreCase))
	{
		if (Script != nullptr)
		{
			Script->Stop();
		}
		return;
	}
	if (Args.Num() == 0 || Args.Num() % 4 != 0)
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("ds.Drive Throttle Steer Handbrake Seconds [...repeat]   e.g. ds.Drive 1 0 0 2.2  1 1 1 0.4  0.8 M 0 6   (Steer S/M/D holds that band; ds.Drive stop)"));
		return;
	}

	TArray<FDSScriptedInputStep> Steps;
	for (int32 Index = 0; Index + 3 < Args.Num(); Index += 4)
	{
		FDSScriptedInputStep Step;
		Step.Throttle = FCString::Atof(*Args[Index]);
		// A steering of S, M or D holds that band with keyboard-style -1/0/+1 steering.
		const FString SteerArg = Args[Index + 1].ToUpper();
		if (SteerArg.StartsWith(TEXT("S")))
		{
			Step.HoldBand = EDSDriftBand::Shallow;
		}
		else if (SteerArg.StartsWith(TEXT("M")))
		{
			Step.HoldBand = EDSDriftBand::Mid;
		}
		else if (SteerArg.StartsWith(TEXT("D")))
		{
			Step.HoldBand = EDSDriftBand::Deep;
		}
		else
		{
			Step.Steering = FCString::Atof(*SteerArg);
		}
		Step.bHandbrake = FCString::Atof(*Args[Index + 2]) > 0.5f;
		Step.Seconds = FMath::Max(FCString::Atof(*Args[Index + 3]), 0.0f);
		Steps.Add(Step);
	}
	if (Script == nullptr)
	{
		Script = NewObject<UDSScriptedInputComponent>(Pawn, TEXT("DSScriptedInput"));
		Script->RegisterComponent();
	}
	Script->Play(Steps);
}

static FAutoConsoleCommandWithWorldAndArgs GDSDrive(TEXT("ds.Drive"), TEXT("Play timed vehicle inputs: Throttle Steer Handbrake Seconds, repeated. 'ds.Drive stop' ends it."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DSConsoleDrive));
static FAutoConsoleCommandWithWorldAndArgs GDSGoto(TEXT("ds.Goto"), TEXT("Teleport the car to signal N (1-based) and zero its velocity."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DSConsoleGoto));
static FAutoConsoleCommandWithWorldAndArgs GDSReset(TEXT("ds.ResetSignals"), TEXT("Clear the signal save and turn beacons orange."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DSConsoleReset));
static FAutoConsoleCommandWithWorldAndArgs GDSUnlock(TEXT("ds.UnlockAll"), TEXT("Lock every signal except the last transmission."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DSConsoleUnlock));
static FAutoConsoleCommandWithWorldAndArgs GDSLock(TEXT("ds.Lock"), TEXT("Lock the signal the car is in, as a real lock: fragment, music layer, save."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DSConsoleLock));
static FAutoConsoleCommandWithWorldAndArgs GDSPlay(TEXT("ds.Play"), TEXT("Close the title or pause menu and drive, as if TUNE IN was picked."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DSConsolePlay));
static FAutoConsoleCommandWithWorldAndArgs GDSEnter(TEXT("ds.Enter"), TEXT("Press Enter in the open menu or ending screen."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DSConsoleEnter));
static FAutoConsoleCommandWithWorldAndArgs GDSRespawn(TEXT("ds.Respawn"), TEXT("Put the car upright on the nearest road, or at the player start."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DSConsoleRespawn));

#endif

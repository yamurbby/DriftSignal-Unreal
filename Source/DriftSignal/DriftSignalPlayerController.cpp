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
		EnsureLowGraphicsOnFirstRun();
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
		

		// spawn the UI widget and add it to the viewport
		VehicleUI = CreateWidget<UDriftSignalUI>(this, VehicleUIClass);

		if (VehicleUI)
		{
			VehicleUI->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogDriftSignal, Error, TEXT("Could not spawn vehicle UI widget."));

		}
	}
}

void ADriftSignalPlayerController::Tick(float Delta)
{
	Super::Tick(Delta);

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

	MenuContext = NewObject<UInputMappingContext>(this, TEXT("MenuContext"));
	MenuContext->MapKey(MenuUpAction, EKeys::Up);
	MenuContext->MapKey(MenuDownAction, EKeys::Down);
	MenuContext->MapKey(MenuAcceptAction, EKeys::Enter);

	PauseContext = NewObject<UInputMappingContext>(this, TEXT("PauseContext"));
	PauseContext->MapKey(MenuBackAction, EKeys::Escape);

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
}

void ADriftSignalPlayerController::OpenTitle()
{
	SetPause(false);
	MenuMode = EDSMenuMode::Title;
	MenuSelection = 0;
	SetDrivingEnabled(false);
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
	SetPause(false);
	MenuMode = EDSMenuMode::Playing;
	MenuSelection = 0;
	SetDrivingEnabled(true);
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

void ADriftSignalPlayerController::EnsureLowGraphicsOnFirstRun()
{
	bool bChosen = false;
	GConfig->GetBool(TEXT("DriftSignal.Menu"), TEXT("bGraphicsChosen"), bChosen, GGameUserSettingsIni);
	if (!bChosen)
	{
		ApplyGraphicsLevel(0);
	}
}

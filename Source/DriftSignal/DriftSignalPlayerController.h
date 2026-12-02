// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "GameFramework/PlayerController.h"
#include "DriftSignalPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
class ADriftSignalPawn;
class UDriftSignalUI;

/** Title and pause screens. Playing means the car receives its normal mappings. */
UENUM()
enum class EDSMenuMode : uint8
{
	Playing,
	Title,
	Frequencies,
	Pause,
	Graphics,
	ResetConfirm,
	Credits,
	/** Last transmission locked: the message types out, then the 5/5 screen. Enter moves on. */
	Ending
};

/**
 *  Vehicle Player Controller class
 *  Handles input mapping and user interface
 */
UCLASS(abstract, Config="Game")
class ADriftSignalPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category ="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** If true, the optional steering wheel input mapping context will be registered */
	UPROPERTY(EditAnywhere, Category = "Input|Steering Wheel Controls")
	bool bUseSteeringWheelControls = false;

	/** Optional Input Mapping Context to be used for steering wheel input.
	 *  This is added alongside the default Input Mapping Context and does not block other forms of input.
	 */
	UPROPERTY(EditAnywhere, Category = "Input|Steering Wheel Controls", meta = (EditCondition = "bUseSteeringWheelControls"))
	UInputMappingContext* SteeringWheelInputMappingContext;

	/** Type of vehicle to automatically respawn when it's destroyed */
	UPROPERTY(EditAnywhere, Category="Vehicle|Respawn")
	TSubclassOf<ADriftSignalPawn> VehiclePawnClass;

	/** Pointer to the controlled vehicle pawn */
	TObjectPtr<ADriftSignalPawn> VehiclePawn;

	/** Type of the UI to spawn */
	UPROPERTY(EditAnywhere, Category="Vehicle|UI")
	TSubclassOf<UDriftSignalUI> VehicleUIClass;

	/** Scans the signal zone the car is in. Mapped in the always-on context; ignored outside driving. */
	UPROPERTY(EditDefaultsOnly, Category="Input")
	FKey ScanKey = EKeys::E;

	/** Puts the car back on the nearest road (UDSRecoveryComponent). Mapped in the always-on context; ignored outside driving. Backspace (template reset) does the same. */
	UPROPERTY(EditDefaultsOnly, Category="Input")
	FKey RespawnKey = EKeys::R;

	/** Graphics level (0 Low, 1 Medium, 2 High) applied when the player has never picked one in the menu. */
	UPROPERTY(EditDefaultsOnly, Category="Menu", meta=(ClampMin="0", ClampMax="2"))
	int32 FirstRunGraphicsLevel = 1;

	/** Pointer to the UI widget */
	UPROPERTY()
	TObjectPtr<UDriftSignalUI> VehicleUI;
		
protected:

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Input setup */
	virtual void SetupInputComponent() override;

public:

	/** True while the level has a title stage, so the HUD can skip its own fade (the camera blends instead). */
	bool HasTitleStage() const { return TitleStage.IsValid(); }

	/** Update vehicle UI on tick */
	virtual void Tick(float Delta) override;

	EDSMenuMode GetMenuMode() const { return MenuMode; }
	int32 GetMenuSelection() const { return MenuSelection; }
	int32 GetMenuOptionCount() const;

	void DS_Goto(int32 SignalNumber);
	void DS_ResetSignals();
	void DS_UnlockAll();
	void DS_Respawn();
	void DS_Play();
	/** Same as pressing Enter in a menu (dev console ds.Enter, for checks without a keyboard). */
	void DS_Enter() { MenuAccept(); }

	/** Seconds the ending takes to darken and blur before the message types out. */
	UPROPERTY(EditDefaultsOnly, Config, Category="Ending", meta=(ClampMin="0.0"))
	float EndingFadeSeconds = 2.0f;

	/** Typing speed of the last transmission message. */
	UPROPERTY(EditDefaultsOnly, Config, Category="Ending", meta=(ClampMin="1.0"))
	float EndingCharsPerSecond = 25.0f;

	/** With a voice on the last transmission: seconds after the lock before the first letter shows (the voice's lead-in). */
	UPROPERTY(EditDefaultsOnly, Config, Category="Ending", meta=(ClampMin="0.0"))
	float EndingVoiceLeadSeconds = 0.3f;

	/** Extra typing weight, in characters, for the pause after a full stop and after a comma, so the text waits where the voice pauses. */
	UPROPERTY(EditDefaultsOnly, Config, Category="Ending", meta=(ClampMin="0.0"))
	float EndingSentencePauseChars = 8.0f;

	UPROPERTY(EditDefaultsOnly, Config, Category="Ending", meta=(ClampMin="0.0"))
	float EndingCommaPauseChars = 4.0f;

	/** The 5/5 screen stays at least this long; Enter before it is ignored, so a quick double press cannot skip it. */
	UPROPERTY(EditDefaultsOnly, Config, Category="Ending", meta=(ClampMin="0.0"))
	float EndingSummaryHoldSeconds = 4.0f;

	/** Enter is ignored this long after any ending screen or the credits open (a press meant for the screen before). */
	UPROPERTY(EditDefaultsOnly, Config, Category="Ending", meta=(ClampMin="0.0"))
	float EndingInputGraceSeconds = 0.6f;

	/** The credits roll has left the screen: back to the title. */
	void FinishCredits();

	/** Characters of the message shown Elapsed seconds into the ending. */
	int32 GetEndingRevealedChars(float Elapsed) const;

	/** 0: the message, 1: the 5/5 screen. */
	int32 GetEndingPhase() const { return EndingPhase; }
	/** Real time (unpaused) when the current ending phase began. */
	float GetEndingPhaseStartedAt() const { return EndingPhaseStartedAt; }
	/** Seconds from the phase start until the whole message is shown. */
	float GetEndingMessageSeconds() const;

	/** Shows the credits roll. After the ending it returns to driving; from the title it returns to the title. */
	void OpenCredits(bool bAfterEnding);

protected:

	/** Pawn setup */
	virtual void OnPossess(APawn* InPawn) override;

	/** Handles pawn destruction and respawning */
	UFUNCTION()
	void OnPawnDestroyed(AActor* DestroyedPawn);

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;

	void EnsureMenuInput();
	void SetDrivingEnabled(bool bEnabled);
	void OpenTitle();
	void OpenPause();
	void CloseMenuToDriving();
	void MenuUp();
	void MenuDown();
	void MenuAccept();
	void MenuBack();
	void ScanSignal();
	void RespawnCar();
	void ApplyGraphicsLevel(int32 Level);
	void EnsureDefaultGraphicsOnFirstRun();
	void PlaceCar(const FVector& Location, const FRotator& Rotation);

	EDSMenuMode MenuMode = EDSMenuMode::Title;
	bool bCreditsReturnToDriving = false;

	int32 EndingPhase = 0;
	float EndingPhaseStartedAt = 0.0f;
	void OpenEnding();
	/** When the message starts and finishes typing, seconds after the lock: the voice's length when there is one, else fade plus characters per second. */
	void GetEndingTypingWindow(float& OutStart, float& OutEnd) const;
	void EndingAccept();
	float RealNow() const;

	/** Title scene in the level (ADSTitleStage), found once; null in levels without one. */
	TWeakObjectPtr<class ADSTitleStage> TitleStage;
	bool bTitleStageSearched = false;
	class ADSTitleStage* FindTitleStage();
	/** Puts the car on the stage's spot and starts the stage's drift and static. */
	void EnterTitleStage();
	bool IsTitleMode() const { return MenuMode == EDSMenuMode::Title || MenuMode == EDSMenuMode::Frequencies; }
	void CloseCredits();
	int32 MenuSelection = 0;

	UPROPERTY()
	TObjectPtr<UInputAction> MenuUpAction;

	UPROPERTY()
	TObjectPtr<UInputAction> MenuDownAction;

	UPROPERTY()
	TObjectPtr<UInputAction> MenuAcceptAction;

	UPROPERTY()
	TObjectPtr<UInputAction> MenuBackAction;

	UPROPERTY()
	TObjectPtr<UInputAction> ScanAction;

	UPROPERTY()
	TObjectPtr<UInputAction> RespawnAction;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> MenuContext;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> PauseContext;

	bool bMenuContextApplied = false;
};

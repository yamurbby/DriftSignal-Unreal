// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSHUD.h"
#include "DriftSignal.h"
#include "DriftSignalPlayerController.h"
#include "DSDriftComponent.h"
#include "DSSignalData.h"
#include "DSSignalSubsystem.h"
#include "DSSignalZone.h"
#include "DSVehiclePawn.h"
#include "DSHUDMinimap.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"

static TAutoConsoleVariable<int32> CVarDSHUD(
	TEXT("ds.HUD"),
	1,
	TEXT("Radio HUD. 0 hides it. While this is 1, the cyan drift line and the session summary stay hidden unless ds.DriftDebug is 1."),
	ECVF_Default);

namespace DSHUDColors
{
	const FLinearColor Blue(0.20f, 0.62f, 1.0f, 1.0f);
	const FLinearColor BlueDim(0.20f, 0.62f, 1.0f, 0.35f);
	const FLinearColor Text(0.86f, 0.88f, 0.95f, 1.0f);
	constexpr float LockMessageSeconds = 2.0f;
	constexpr float DriftFlashSeconds = 0.35f;
	constexpr float TopMargin = 24.0f;
	constexpr float RightMargin = 28.0f;
	constexpr float CmPerSecondToKmh = 0.036f;
}

namespace DSHUDDraw
{
	const TCHAR* BandLabel(EDSDriftBand Band)
	{
		switch (Band)
		{
		case EDSDriftBand::Shallow: return TEXT("SHALLOW");
		case EDSDriftBand::Mid: return TEXT("MID");
		case EDSDriftBand::Deep: return TEXT("DEEP");
		default: return TEXT("");
		}
	}
}

void ADSHUD::DrawHUD()
{
	Super::DrawHUD();

	if (CVarDSHUD.GetValueOnGameThread() == 0 || Canvas == nullptr)
	{
		return;
	}

	UFont* Font = UEngine::GetSmallFont();
	if (Font == nullptr)
	{
		return;
	}

	if (ADriftSignalPlayerController* MenuController = Cast<ADriftSignalPlayerController>(GetOwningPlayerController()))
	{
		if (MenuController->GetMenuMode() != EDSMenuMode::Playing)
		{
			DrawMenuOverlay(Font, MenuController);
			return;
		}
	}

	// Layout was drawn for a 148 px tall panel; K scales every offset to PanelHeight.
	const float PanelW = FMath::Min(PanelWidth, Canvas->SizeX * 0.6f);
	const float PanelH = FMath::Max(PanelHeight, 48.0f);
	const float K = PanelH / 148.0f;
	const float PanelX = (Canvas->SizeX - PanelW) * 0.5f;
	const float PanelY = Canvas->SizeY - PanelH - PanelBottomMargin;

	const ADSVehiclePawn* Vehicle = Cast<ADSVehiclePawn>(GetOwningPawn());
	const UDSDriftComponent* Drift = Vehicle != nullptr ? Vehicle->Drift.Get() : nullptr;
	const EDSDriftBand CurrentBand = Drift != nullptr ? Drift->CurrentBand : EDSDriftBand::None;

	UWorld* World = GetWorld();
	UDSSignalSubsystem* Signals = World != nullptr ? World->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	const ADSSignalZone* Zone = Signals != nullptr ? Signals->GetObservedZone() : nullptr;
	const UDSSignalData* SignalData = Zone != nullptr ? Zone->SignalData.Get() : nullptr;
	const float Clarity = Zone != nullptr ? Zone->GetClarity() : 0.0f;
	const bool bLocked = Zone != nullptr && Zone->IsLocked();
	const EDSDriftBand RequiredBand = SignalData != nullptr ? SignalData->RequiredBand : EDSDriftBand::None;
	// The target band and waveform appear only once the zone is scanned (or already locked).
	const bool bRevealed = Zone != nullptr && SignalData != nullptr && (Zone->IsScanned() || bLocked);
	// The last transmission refuses the scan until every other signal is locked; the panel says so instead.
	const bool bTooWeak = Zone != nullptr && Zone->IsSignalTooWeak();
	const bool bNeedsScan = Zone != nullptr && !Zone->IsScanned() && !bLocked && !bTooWeak;

	// Inside a signal zone the panel is fully up; outside it fades to PanelOutsideZoneOpacity.
	const float Opacity = Zone != nullptr ? 1.0f : FMath::Clamp(PanelOutsideZoneOpacity, 0.0f, 1.0f);
	auto Faded = [Opacity](FLinearColor Color) { Color.A *= Opacity; return Color; };
	const FLinearColor Accent = Faded(AccentColor);
	const FLinearColor AccentDim = Faded(FLinearColor(AccentColor.R, AccentColor.G, AccentColor.B, AccentColor.A * 0.35f));
	const FLinearColor TextColor = Faded(DSHUDColors::Text);

	if (Opacity > KINDA_SMALL_NUMBER)
	{
		DrawRect(Faded(PanelColor), PanelX, PanelY, PanelW, PanelH);

		const EDSDriftBand Slots[3] = { EDSDriftBand::Shallow, EDSDriftBand::Mid, EDSDriftBand::Deep };
		const float SlotGap = 12.0f * K;
		const float Inset = 14.0f * K;
		const float SlotW = (PanelW - Inset * 2.0f - SlotGap * 2.0f) / 3.0f;
		const float SlotH = 36.0f * K;
		const float SlotY = PanelY + Inset;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const float SlotX = PanelX + Inset + Index * (SlotW + SlotGap);
			const bool bLit = CurrentBand == Slots[Index];
			const bool bRequired = bRevealed && RequiredBand == Slots[Index];
			if (bLit)
			{
				DrawRect(AccentDim, SlotX, SlotY, SlotW, SlotH);
			}
			if (bRequired)
			{
				const FLinearColor Mark = Faded(SignalColor);
				DrawLine(SlotX, SlotY, SlotX + SlotW, SlotY, Mark, 2.0f);
				DrawLine(SlotX, SlotY + SlotH, SlotX + SlotW, SlotY + SlotH, Mark, 2.0f);
				DrawLine(SlotX, SlotY, SlotX, SlotY + SlotH, Mark, 2.0f);
				DrawLine(SlotX + SlotW, SlotY, SlotX + SlotW, SlotY + SlotH, Mark, 2.0f);
			}

			const FString Label = DSHUDDraw::BandLabel(Slots[Index]);
			float TextW = 0.0f;
			float TextH = 0.0f;
			GetTextSize(Label, TextW, TextH, Font, 1.0f);
			DrawText(Label, bLit ? Accent : TextColor, SlotX + (SlotW - TextW) * 0.5f, SlotY + (SlotH - TextH) * 0.5f, Font, 1.0f, false);
		}

		if (bTooWeak && !Zone->IsScanned())
		{
			// Steady, not pulsing: nothing to press yet.
			const FString Line = Zone->GetWeakSignalPrompt().ToString();
			float LineW = 0.0f;
			float LineH = 0.0f;
			GetTextSize(Line, LineW, LineH, Font, 1.2f);
			DrawText(Line, Faded(SignalColor), (Canvas->SizeX - LineW) * 0.5f, PanelY + PanelH - 30.0f * K - LineH * 0.5f, Font, 1.2f, false);
		}
		else if (bNeedsScan)
		{
			// Before the scan: the prompt sits where the waveform will be.
			const FString Prompt = Zone->GetScanPrompt().ToString();
			float PromptW = 0.0f;
			float PromptH = 0.0f;
			GetTextSize(Prompt, PromptW, PromptH, Font, 1.4f);
			const float Pulse = 0.65f + 0.35f * FMath::Sin((World != nullptr ? World->GetTimeSeconds() : 0.0f) * 4.0f);
			FLinearColor PromptColor = Accent;
			PromptColor.A *= Pulse;
			DrawText(Prompt, PromptColor, (Canvas->SizeX - PromptW) * 0.5f, PanelY + PanelH - 30.0f * K - PromptH * 0.5f, Font, 1.4f, false);
		}
		else if (bRevealed)
		{
			const float WaveY = PanelY + 86.0f * K - 6.0f;
			const float WaveH = 28.0f * K;
			const float WaveX0 = PanelX + 16.0f * K;
			const float WaveX1 = PanelX + PanelW - 16.0f * K;
			const float MidY = WaveY + WaveH * 0.5f;
			const int32 Steps = 48;
			const float Time = World != nullptr ? World->GetTimeSeconds() : 0.0f;
			float PreviousX = WaveX0;
			float PreviousY = MidY;
			for (int32 Step = 0; Step <= Steps; ++Step)
			{
				const float Alpha = static_cast<float>(Step) / static_cast<float>(Steps);
				const float X = FMath::Lerp(WaveX0, WaveX1, Alpha);
				const float Sine = FMath::Sin((Alpha * 4.0f + Time * 1.5f) * 2.0f * PI);
				const float Noise = FMath::FRandRange(-1.0f, 1.0f);
				const float Mixed = FMath::Lerp(Noise, Sine, FMath::Clamp(Clarity, 0.0f, 1.0f));
				const float Y = MidY - Mixed * (WaveH * 0.5f);
				if (Step > 0)
				{
					DrawLine(PreviousX, PreviousY, X, Y, Accent, 1.5f);
				}
				PreviousX = X;
				PreviousY = Y;
			}

			const int32 ClarityPercent = FMath::RoundToInt(FMath::Clamp(Clarity, 0.0f, 1.0f) * 100.0f);
			const FString Caption = FString::Printf(TEXT("%s   %d%%"), *SignalData->DisplayName.ToString(), ClarityPercent);
			DrawText(Caption, TextColor, PanelX + 16.0f * K, PanelY + PanelH - 20.0f, Font, 1.0f, false);
		}
	}

	if (bLocked)
	{
		if (!bSawLocked)
		{
			LockMessageEndsAt = (World != nullptr ? World->GetTimeSeconds() : 0.0f) + DSHUDColors::LockMessageSeconds;
		}
		bSawLocked = true;
	}
	else
	{
		bSawLocked = false;
	}

	const float Now = World != nullptr ? World->GetTimeSeconds() : 0.0f;
	const bool bDriftingNow = Drift != nullptr && Drift->bIsDrifting && !Drift->bIsSpinning;
	const bool bSpinningNow = Drift != nullptr && Drift->bIsSpinning;
	if (bDriftingNow && !bSawDrifting)
	{
		DriftFlashEndsAt = Now + DSHUDColors::DriftFlashSeconds;
	}
	bSawDrifting = bDriftingNow;

	if (bDriftingNow || bSpinningNow)
	{
		const FString StateText = bSpinningNow
			? TEXT("SPIN")
			: FString::Printf(TEXT("DRIFT  %.0f"), FMath::Abs(Drift->SlipAngleDegrees));
		const FLinearColor StateColor = bSpinningNow ? WarningColor : DSHUDColors::Blue;
		const float StateScale = Now < DriftFlashEndsAt ? 2.4f : 1.8f;
		float StateW = 0.0f;
		float StateH = 0.0f;
		GetTextSize(StateText, StateW, StateH, Font, StateScale);
		const float StateY = PanelY - StateH - (Now < LockMessageEndsAt ? 48.0f : 16.0f);
		if (Now < DriftFlashEndsAt)
		{
			DrawRect(DSHUDColors::BlueDim, (Canvas->SizeX - StateW) * 0.5f - 12.0f, StateY - 4.0f, StateW + 24.0f, StateH + 8.0f);
		}
		DrawText(StateText, StateColor, (Canvas->SizeX - StateW) * 0.5f, StateY, Font, StateScale, false);
	}

	if (Now < LockMessageEndsAt)
	{
		const FString LockedText = TEXT("SIGNAL LOCKED");
		float TextW = 0.0f;
		float TextH = 0.0f;
		GetTextSize(LockedText, TextW, TextH, Font, 1.4f);
		DrawText(LockedText, SignalColor, (Canvas->SizeX - TextW) * 0.5f, PanelY - TextH - 12.0f, Font, 1.4f, false);
	}

	if (bShowMinimap)
	{
		FDSMinimapStyle Style;
		Style.SizePixels = MinimapSize;
		Style.MarginPixels = MinimapMargin;
		Style.RotationDegrees = MinimapRotationDegrees;
		Style.Panel = PanelColor;
		Style.Road = MinimapRoadColor;
		Style.Building = MinimapBuildingColor;
		Style.OpenSignal = SignalColor;
		Style.LockedSignal = AccentColor;
		Style.Car = DSHUDColors::Text;
		DSMinimap::Draw(Canvas, World, GetOwningPawn(), Style);
	}
	const float FrequencyY = bShowSpeed ? DrawSpeed(Font) : DSHUDColors::TopMargin;
	DrawFrequencyCount(Font, Signals, FrequencyY);
	DrawSignalTooWeak(Font, Zone, Signals);
	DrawLastTransmission(Font, Signals, Now);
}

void ADSHUD::DrawMenuOverlay(UFont* Font, ADriftSignalPlayerController* Controller)
{
	if (Font == nullptr || Controller == nullptr || Canvas == nullptr)
	{
		return;
	}

	const EDSMenuMode Mode = Controller->GetMenuMode();
	const float Dim = Mode == EDSMenuMode::Title || Mode == EDSMenuMode::Frequencies ? 0.55f : 0.72f;
	DrawRect(FLinearColor(0.02f, 0.01f, 0.05f, Dim), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);

	const float CenterX = Canvas->SizeX * 0.5f;
	float CursorY = Canvas->SizeY * 0.22f;
	auto DrawLine = [&](const FString& Text, float Scale, const FLinearColor& Color, bool bSelected)
	{
		float TextW = 0.0f;
		float TextH = 0.0f;
		GetTextSize(Text, TextW, TextH, Font, Scale);
		const float X = CenterX - TextW * 0.5f;
		if (bSelected)
		{
			DrawRect(DSHUDColors::BlueDim, X - 18.0f, CursorY - 6.0f, TextW + 36.0f, TextH + 12.0f);
			DrawText(Text, DSHUDColors::Blue, X, CursorY, Font, Scale, false);
		}
		else
		{
			DrawText(Text, Color, X, CursorY, Font, Scale, false);
		}
		CursorY += TextH + 16.0f;
	};

	const int32 Selected = Controller->GetMenuSelection();
	if (Mode == EDSMenuMode::Title || Mode == EDSMenuMode::Frequencies)
	{
		DrawLine(TEXT("DRIFT//SIGNAL"), 2.6f, SignalColor, false);
		DrawLine(TEXT("Every turn leaves a signal."), 1.15f, DSHUDColors::Text, false);
		CursorY += 18.0f;
	}
	else if (Mode == EDSMenuMode::Pause || Mode == EDSMenuMode::Graphics || Mode == EDSMenuMode::ResetConfirm)
	{
		DrawLine(TEXT("PAUSED"), 2.2f, SignalColor, false);
		CursorY += 12.0f;
	}

	if (Mode == EDSMenuMode::Title)
	{
		DrawLine(TEXT("TUNE IN"), 1.35f, DSHUDColors::Text, Selected == 0);
		DrawLine(TEXT("FREQUENCIES"), 1.35f, DSHUDColors::Text, Selected == 1);
		DrawLine(TEXT("QUIT"), 1.35f, DSHUDColors::Text, Selected == 2);
	}
	else if (Mode == EDSMenuMode::Frequencies)
	{
		TArray<FString> Names;
		if (const UWorld* World = GetWorld())
		{
			if (const UDSSignalSubsystem* Signals = World->GetSubsystem<UDSSignalSubsystem>())
			{
				Signals->GetLockedDisplayNames(Names);
				DrawLine(FString::Printf(TEXT("%d / %d"), Signals->GetLockedCount(), Signals->GetSignalCount()), 1.2f, SignalColor, false);
			}
		}
		if (Names.Num() == 0)
		{
			DrawLine(TEXT("No frequencies locked."), 1.15f, DSHUDColors::Text, false);
		}
		for (const FString& Name : Names)
		{
			DrawLine(Name, 1.15f, DSHUDColors::Text, false);
		}
		CursorY += 8.0f;
		DrawLine(TEXT("BACK"), 1.35f, DSHUDColors::Text, true);
	}
	else if (Mode == EDSMenuMode::Pause)
	{
		DrawLine(TEXT("RESUME"), 1.35f, DSHUDColors::Text, Selected == 0);
		DrawLine(TEXT("GRAPHICS"), 1.35f, DSHUDColors::Text, Selected == 1);
		DrawLine(TEXT("RESET SIGNALS"), 1.35f, DSHUDColors::Text, Selected == 2);
		DrawLine(TEXT("QUIT TO TITLE"), 1.35f, DSHUDColors::Text, Selected == 3);
		DrawLine(TEXT("QUIT"), 1.35f, DSHUDColors::Text, Selected == 4);
	}
	else if (Mode == EDSMenuMode::Graphics)
	{
		int32 Current = 0;
		if (const UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
		{
			Current = Settings->GetOverallScalabilityLevel();
		}
		const TCHAR* Labels[3] = { TEXT("LOW"), TEXT("MEDIUM"), TEXT("HIGH") };
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const FString Label = Index == Current
				? FString::Printf(TEXT("%s   current"), Labels[Index])
				: FString(Labels[Index]);
			DrawLine(Label, 1.35f, DSHUDColors::Text, Selected == Index);
		}
	}
	else if (Mode == EDSMenuMode::ResetConfirm)
	{
		DrawLine(TEXT("Clear every locked signal?"), 1.2f, DSHUDColors::Text, false);
		DrawLine(TEXT("YES"), 1.35f, DSHUDColors::Text, Selected == 0);
		DrawLine(TEXT("NO"), 1.35f, DSHUDColors::Text, Selected == 1);
	}

	const FString Stamp = FString::Printf(TEXT("%s \u00B7 %s"), DSDrift::DebugBuildTag, TEXT(DS_GIT_HASH));
	float StampW = 0.0f;
	float StampH = 0.0f;
	GetTextSize(Stamp, StampW, StampH, Font, 0.85f);
	const FLinearColor StampColor(DSHUDColors::Text.R, DSHUDColors::Text.G, DSHUDColors::Text.B, 0.45f);
	DrawText(Stamp, StampColor, 18.0f, Canvas->SizeY - StampH - 16.0f, Font, 0.85f, false);
}

float ADSHUD::DrawSpeed(UFont* Font)
{
	const APawn* Car = GetOwningPawn();
	UFont* BigFont = UEngine::GetLargeFont();
	if (Car == nullptr || Font == nullptr || BigFont == nullptr)
	{
		return DSHUDColors::TopMargin;
	}

	const float Kmh = Car->GetVelocity().Size() * DSHUDColors::CmPerSecondToKmh;
	const FString Number = FString::FromInt(FMath::RoundToInt(Kmh));
	const FString Unit = TEXT("KM/H");
	float NumberW = 0.0f;
	float NumberH = 0.0f;
	float UnitW = 0.0f;
	float UnitH = 0.0f;
	GetTextSize(Number, NumberW, NumberH, BigFont, SpeedTextScale);
	GetTextSize(Unit, UnitW, UnitH, Font, 1.0f);

	const float Right = Canvas->SizeX - DSHUDColors::RightMargin;
	const float Top = DSHUDColors::TopMargin;
	DrawText(Unit, DSHUDColors::Text, Right - UnitW, Top + NumberH - UnitH * 1.6f, Font, 1.0f, false);
	DrawText(Number, DSHUDColors::Text, Right - UnitW - 8.0f - NumberW, Top, BigFont, SpeedTextScale, false);

	const float BarY = Top + NumberH + 4.0f;
	const float BarW = FMath::Min(SpeedBarWidth, Canvas->SizeX * 0.3f);
	const float Fill = FMath::Clamp(Kmh / SpeedBarMaxKmh, 0.0f, 1.0f);
	DrawRect(DSHUDColors::BlueDim, Right - BarW, BarY, BarW, 3.0f);
	DrawRect(AccentColor, Right - BarW, BarY, BarW * Fill, 3.0f);
	return BarY + 14.0f;
}

void ADSHUD::DrawFrequencyCount(UFont* Font, const UDSSignalSubsystem* Signals, float Y)
{
	if (Signals == nullptr || Font == nullptr)
	{
		return;
	}

	const FString Line = FString::Printf(TEXT("FREQUENCIES %d/%d"), Signals->GetLockedCount(), Signals->GetSignalCount());
	float TextW = 0.0f;
	float TextH = 0.0f;
	GetTextSize(Line, TextW, TextH, Font, 1.15f);
	DrawText(Line, SignalColor, Canvas->SizeX - TextW - DSHUDColors::RightMargin, Y, Font, 1.15f, false);
}

void ADSHUD::DrawSignalTooWeak(UFont* Font, const ADSSignalZone* Zone, const UDSSignalSubsystem* Signals)
{
	if (Font == nullptr || Zone == nullptr || Signals == nullptr || Zone->SignalData == nullptr)
	{
		return;
	}
	if (!Zone->SignalData->bIsLastTransmission || Zone->IsLocked() || Signals->CanLockZone(Zone))
	{
		return;
	}

	const FVector Screen = Project(Zone->GetActorLocation() + FVector(0.0f, 0.0f, 400.0f), false);
	if (Screen.Z <= 0.0f)
	{
		return;
	}

	const FString Line = TEXT("SIGNAL TOO WEAK");
	float TextW = 0.0f;
	float TextH = 0.0f;
	GetTextSize(Line, TextW, TextH, Font, 1.2f);
	DrawText(Line, SignalColor, Screen.X - TextW * 0.5f, Screen.Y - TextH - 8.0f, Font, 1.2f, false);
}

void ADSHUD::DrawLastTransmission(UFont* Font, UDSSignalSubsystem* Signals, float Now)
{
	if (Font == nullptr || Signals == nullptr)
	{
		return;
	}
	if (!Signals->IsEndingReady())
	{
		EndingShownAt = -1.0f;
		bEndingDismissed = false;
		return;
	}
	if (bEndingDismissed)
	{
		return;
	}

	if (EndingShownAt < 0.0f)
	{
		EndingShownAt = Now;
	}

	const float Elapsed = FMath::Max(0.0f, Now - EndingShownAt);
	const float Fade = FMath::Clamp(Elapsed / 2.0f, 0.0f, 1.0f);
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.92f * Fade), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);

	const FString Full = Signals->GetEndingText().ToString();
	const int32 Revealed = FMath::Clamp(FMath::FloorToInt(Elapsed * 25.0f), 0, Full.Len());

	TArray<FString> Lines;
	FString Line;
	for (int32 Index = 0; Index < Full.Len(); ++Index)
	{
		const TCHAR Char = Full[Index];
		if (Char == '\n' || (Line.Len() >= 46 && Char == ' '))
		{
			Lines.Add(Line);
			Line.Reset();
			continue;
		}
		Line.AppendChar(Char);
	}
	Lines.Add(Line);

	const float LineH = 28.0f;
	float BlockH = Lines.Num() * LineH;
	const bool bDone = Fade >= 1.0f && Revealed >= Full.Len();
	if (bDone)
	{
		BlockH += LineH * 2.0f;
	}
	float CursorY = (Canvas->SizeY - BlockH) * 0.5f;
	int32 Used = 0;
	for (const FString& Wrapped : Lines)
	{
		if (Used >= Revealed)
		{
			break;
		}
		const int32 Take = FMath::Min(Wrapped.Len(), Revealed - Used);
		const FString Shown = Wrapped.Left(Take);
		float TextW = 0.0f;
		float TextH = 0.0f;
		GetTextSize(Shown, TextW, TextH, Font, 1.35f);
		DrawText(Shown, DSHUDColors::Text, (Canvas->SizeX - TextW) * 0.5f, CursorY, Font, 1.35f, false);
		Used += Wrapped.Len();
		CursorY += LineH;
	}

	if (!bDone)
	{
		return;
	}

	const FString Prompt = TEXT("Press Enter to continue");
	float PromptW = 0.0f;
	float PromptH = 0.0f;
	GetTextSize(Prompt, PromptW, PromptH, Font, 1.0f);
	DrawText(Prompt, DSHUDColors::Blue, (Canvas->SizeX - PromptW) * 0.5f, CursorY + 12.0f, Font, 1.0f, false);

	if (APlayerController* Controller = GetOwningPlayerController())
	{
		if (Controller->WasInputKeyJustPressed(EKeys::Enter))
		{
			bEndingDismissed = true;
			Signals->DismissEnding();
		}
	}
}

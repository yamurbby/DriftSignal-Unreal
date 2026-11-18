// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSHUD.h"
#include "DSDriftComponent.h"
#include "DSSignalData.h"
#include "DSSignalSubsystem.h"
#include "DSSignalZone.h"
#include "DSVehiclePawn.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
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
	const FLinearColor Panel(0.04f, 0.02f, 0.10f, 0.72f);
	const FLinearColor Blue(0.20f, 0.62f, 1.0f, 1.0f);
	const FLinearColor BlueDim(0.20f, 0.62f, 1.0f, 0.35f);
	const FLinearColor Orange(1.0f, 0.42f, 0.08f, 1.0f);
	const FLinearColor Text(0.86f, 0.88f, 0.95f, 1.0f);
	constexpr float LockMessageSeconds = 2.0f;
	constexpr float DriftFlashSeconds = 0.35f;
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

	const float PanelW = FMath::Min(720.0f, Canvas->SizeX * 0.72f);
	const float PanelH = 148.0f;
	const float PanelX = (Canvas->SizeX - PanelW) * 0.5f;
	const float PanelY = Canvas->SizeY - PanelH - 36.0f;
	DrawRect(DSHUDColors::Panel, PanelX, PanelY, PanelW, PanelH);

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

	const EDSDriftBand Slots[3] = { EDSDriftBand::Shallow, EDSDriftBand::Mid, EDSDriftBand::Deep };
	const float SlotGap = 12.0f;
	const float SlotW = (PanelW - 28.0f - SlotGap * 2.0f) / 3.0f;
	const float SlotH = 36.0f;
	const float SlotY = PanelY + 14.0f;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const float SlotX = PanelX + 14.0f + Index * (SlotW + SlotGap);
		const bool bLit = CurrentBand == Slots[Index];
		const bool bRequired = SignalData != nullptr && RequiredBand == Slots[Index];
		if (bLit)
		{
			DrawRect(DSHUDColors::BlueDim, SlotX, SlotY, SlotW, SlotH);
		}
		if (bRequired)
		{
			DrawLine(SlotX, SlotY, SlotX + SlotW, SlotY, DSHUDColors::Orange, 2.0f);
			DrawLine(SlotX, SlotY + SlotH, SlotX + SlotW, SlotY + SlotH, DSHUDColors::Orange, 2.0f);
			DrawLine(SlotX, SlotY, SlotX, SlotY + SlotH, DSHUDColors::Orange, 2.0f);
			DrawLine(SlotX + SlotW, SlotY, SlotX + SlotW, SlotY + SlotH, DSHUDColors::Orange, 2.0f);
		}

		const FString Label = DSHUDDraw::BandLabel(Slots[Index]);
		float TextW = 0.0f;
		float TextH = 0.0f;
		GetTextSize(Label, TextW, TextH, Font, 1.0f);
		const FLinearColor LabelColor = bLit ? DSHUDColors::Blue : DSHUDColors::Text;
		DrawText(Label, LabelColor, SlotX + (SlotW - TextW) * 0.5f, SlotY + (SlotH - TextH) * 0.5f, Font, 1.0f, false);
	}

	if (SignalData != nullptr)
	{
		const float WaveY = PanelY + 86.0f;
		const float WaveH = 28.0f;
		const float WaveX0 = PanelX + 16.0f;
		const float WaveX1 = PanelX + PanelW - 16.0f;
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
				DrawLine(PreviousX, PreviousY, X, Y, DSHUDColors::Blue, 1.5f);
			}
			PreviousX = X;
			PreviousY = Y;
		}

		const int32 ClarityPercent = FMath::RoundToInt(FMath::Clamp(Clarity, 0.0f, 1.0f) * 100.0f);
		const FString Caption = FString::Printf(TEXT("%s   %d%%"), *SignalData->DisplayName.ToString(), ClarityPercent);
		DrawText(Caption, DSHUDColors::Text, PanelX + 16.0f, PanelY + PanelH - 28.0f, Font, 1.0f, false);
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
		const FLinearColor StateColor = bSpinningNow ? DSHUDColors::Orange : DSHUDColors::Blue;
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
		DrawText(LockedText, DSHUDColors::Orange, (Canvas->SizeX - TextW) * 0.5f, PanelY - TextH - 12.0f, Font, 1.4f, false);
	}

	DrawFrequencyCount(Font, Signals);
	DrawSignalTooWeak(Font, Zone, Signals);
	DrawLastTransmission(Font, Signals, Now);
}

void ADSHUD::DrawFrequencyCount(UFont* Font, const UDSSignalSubsystem* Signals)
{
	if (Signals == nullptr || Font == nullptr)
	{
		return;
	}

	const FString Line = FString::Printf(TEXT("FREQUENCIES %d/%d"), Signals->GetLockedCount(), Signals->GetSignalCount());
	float TextW = 0.0f;
	float TextH = 0.0f;
	GetTextSize(Line, TextW, TextH, Font, 1.15f);
	DrawText(Line, DSHUDColors::Orange, Canvas->SizeX - TextW - 28.0f, 24.0f, Font, 1.15f, false);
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
	DrawText(Line, DSHUDColors::Orange, Screen.X - TextW * 0.5f, Screen.Y - TextH - 8.0f, Font, 1.2f, false);
}

void ADSHUD::DrawLastTransmission(UFont* Font, UDSSignalSubsystem* Signals, float Now)
{
	if (Font == nullptr || Signals == nullptr || bEndingDismissed || !Signals->IsEndingReady())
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

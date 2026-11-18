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
#include "HAL/IConsoleManager.h"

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
	const UDSSignalSubsystem* Signals = World != nullptr ? World->GetSubsystem<UDSSignalSubsystem>() : nullptr;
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
}

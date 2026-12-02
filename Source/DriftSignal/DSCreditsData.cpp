// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSCreditsData.h"

// Starting text given by the owner (2026-12-02). Non-ASCII letters are escaped so the source stays plain ASCII.
UDSCreditsData::UDSCreditsData()
{
	const FString Name = TEXT("Yağmur Öztürk");
	Byline = FText::FromString(TEXT("A GAME BY YAĞMUR ÖZTÜRK"));

	auto Add = [this](const TCHAR* Heading, const FString& Text, int32 Column)
	{
		FDSCreditsEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.Heading = FText::FromString(Heading);
		Entry.Text = FText::FromString(Text);
		Entry.Column = Column;
	};
	Add(TEXT("DESIGN · CODE · LEVEL"), Name, 0);
	Add(TEXT("MUSIC & VOICES"), TEXT("Generated with fal.ai"), 0);
	Add(TEXT("ENVIRONMENT ASSETS"), TEXT("Fab · Quixel Megascans"), 0);
	Add(TEXT("ENGINE"), TEXT("Unreal Engine 5"), 1);
	Add(TEXT("FONTS"), TEXT("Exo 2 \u00B7 Share Tech Mono (SIL Open Font License)"), 1);

	Closing = FText::FromString(TEXT("Thanks for tuning in."));
}

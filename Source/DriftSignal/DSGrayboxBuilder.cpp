// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSGrayboxBuilder.h"
#include "DSSignalData.h"
#include "DSSignalZone.h"
#include "DriftSignal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace DSGraybox
{
	constexpr float CentimetersPerMeter = 100.0f;
	const TCHAR* CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* MaterialPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
	const TCHAR* BaseColorName = TEXT("BaseColor");

	const TCHAR* PartName(EDSGrayboxPart Part)
	{
		switch (Part)
		{
		case EDSGrayboxPart::Ground: return TEXT("Ground");
		case EDSGrayboxPart::Water: return TEXT("Water");
		case EDSGrayboxPart::Road: return TEXT("Road");
		case EDSGrayboxPart::Curb: return TEXT("Curb");
		case EDSGrayboxPart::Building: return TEXT("Building");
		case EDSGrayboxPart::Container: return TEXT("Container");
		case EDSGrayboxPart::Rail: return TEXT("Rail");
		case EDSGrayboxPart::Marker: return TEXT("Marker");
		case EDSGrayboxPart::Summit: return TEXT("Summit");
		default: return TEXT("Part");
		}
	}
}

ADSGrayboxBuilder::ADSGrayboxBuilder()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	SetRootComponent(Root);

	PartMeshes.Reserve(PartCount);
	for (int32 Index = 0; Index < PartCount; ++Index)
	{
		const EDSGrayboxPart Part = static_cast<EDSGrayboxPart>(Index);
		UInstancedStaticMeshComponent* Mesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(DSGraybox::PartName(Part));
		Mesh->SetMobility(EComponentMobility::Static);
		Mesh->SetupAttachment(Root);
		if (Part == EDSGrayboxPart::Water)
		{
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		else
		{
			Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Mesh->SetCollisionObjectType(ECC_WorldStatic);
			Mesh->SetCollisionResponseToAllChannels(ECR_Block);
		}
		PartMeshes.Add(Mesh);
	}

	// The class default fills the arrays. An instance already received that copy, so do not append again.
	if (Boxes.Num() == 0)
	{
		ApplyDefaultLayout();
	}
}

void ADSGrayboxBuilder::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RebuildGeometry();
}

void ADSGrayboxBuilder::BeginPlay()
{
	Super::BeginPlay();
	ExpandSavedSignalDefaults();
	RebuildGeometry();
	SpawnSignals();
}

void ADSGrayboxBuilder::ExpandSavedSignalDefaults()
{
	// A builder already saved in the level keeps the pre-1.5 radii and First Contact at the origin.
	// Those exact values grow here. Any radius you edited is left alone. This does not write the map.
	for (FDSGrayboxSignal& Spot : Signals)
	{
		const float Old = Spot.RadiusMeters;
		if (FMath::IsNearlyEqual(Old, 40.0f) || FMath::IsNearlyEqual(Old, 35.0f)
			|| FMath::IsNearlyEqual(Old, 30.0f) || FMath::IsNearlyEqual(Old, 25.0f))
		{
			Spot.RadiusMeters = Old * 1.5f;
		}

		const bool bOldFirstContact = Spot.Name == TEXT("First Contact")
			&& Spot.LocationMeters.Equals(FVector(0.0f, 0.0f, 1.0f), 0.05f);
		if (bOldFirstContact)
		{
			Spot.LocationMeters.X = Spot.RadiusMeters + 8.0f;
		}
	}
}

void ADSGrayboxBuilder::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (ADSSignalZone* Zone : SpawnedZones)
	{
		if (IsValid(Zone))
		{
			Zone->Destroy();
		}
	}
	SpawnedZones.Reset();
	bSignalsSpawned = false;
	Super::EndPlay(EndPlayReason);
}

void ADSGrayboxBuilder::ApplyDefaultLayout()
{
	auto Box = [this](const TCHAR* Label, const FVector& Center, const FVector& Size, EDSGrayboxPart Part)
	{
		FDSGrayboxBox Item;
		Item.Label = Label;
		Item.CenterMeters = Center;
		Item.SizeMeters = Size;
		Item.Part = Part;
		Boxes.Add(Item);
	};

	auto Road = [this](const TCHAR* Label, const FVector& Start, const FVector& End, float Width, bool bRails)
	{
		FDSGrayboxRoad Item;
		Item.Label = Label;
		Item.StartMeters = Start;
		Item.EndMeters = End;
		Item.WidthMeters = Width;
		Item.bGuardRails = bRails;
		Roads.Add(Item);
	};

	Box(TEXT("Ground"), FVector(0.0f, 0.0f, -0.25f), FVector(700.0f, 500.0f, 0.5f), EDSGrayboxPart::Ground);
	Box(TEXT("Water"), FVector(0.0f, -230.0f, 0.04f), FVector(700.0f, 40.0f, 0.08f), EDSGrayboxPart::Water);
	Box(TEXT("Parking slab"), FVector(0.0f, 0.0f, 0.01f), FVector(100.0f, 100.0f, 0.02f), EDSGrayboxPart::Road);
	Box(TEXT("Player start marker"), FVector(0.0f, 16.0f, 1.52f), FVector(1.0f, 1.0f, 3.0f), EDSGrayboxPart::Marker);

	Box(TEXT("Curb west"), FVector(-50.0f, 0.0f, 0.22f), FVector(0.6f, 100.0f, 0.4f), EDSGrayboxPart::Curb);
	Box(TEXT("Curb north west"), FVector(-39.0f, 50.0f, 0.22f), FVector(22.0f, 0.6f, 0.4f), EDSGrayboxPart::Curb);
	Box(TEXT("Curb north east"), FVector(21.0f, 50.0f, 0.22f), FVector(58.0f, 0.6f, 0.4f), EDSGrayboxPart::Curb);
	Box(TEXT("Curb south west"), FVector(-30.0f, -50.0f, 0.22f), FVector(40.0f, 0.6f, 0.4f), EDSGrayboxPart::Curb);
	Box(TEXT("Curb south east"), FVector(30.0f, -50.0f, 0.22f), FVector(40.0f, 0.6f, 0.4f), EDSGrayboxPart::Curb);

	Box(TEXT("Warehouse B west 1"), FVector(69.5f, -30.0f, 6.0f), FVector(25.0f, 40.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Warehouse B west 2"), FVector(69.5f, -75.0f, 6.0f), FVector(25.0f, 40.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Warehouse B east"), FVector(110.5f, -75.0f, 6.0f), FVector(25.0f, 40.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Warehouse C north 1"), FVector(125.0f, -79.5f, 6.0f), FVector(40.0f, 25.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Warehouse C north 2"), FVector(175.0f, -79.5f, 6.0f), FVector(40.0f, 25.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Warehouse C south 1"), FVector(125.0f, -120.5f, 6.0f), FVector(40.0f, 25.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Warehouse C south 2"), FVector(175.0f, -120.5f, 6.0f), FVector(40.0f, 25.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Pier barrier"), FVector(0.0f, -207.25f, 0.4f), FVector(500.0f, 0.5f, 0.8f), EDSGrayboxPart::Curb);
	Box(TEXT("Summit"), FVector(-260.0f, 180.0f, 29.75f), FVector(30.0f, 30.0f, 0.5f), EDSGrayboxPart::Summit);

	Road(TEXT("Warehouse street A"), FVector(48.0f, 0.0f, 0.0f), FVector(90.0f, 0.0f, 0.0f), 16.0f, false);
	Road(TEXT("Warehouse street B"), FVector(90.0f, 0.0f, 0.0f), FVector(90.0f, -100.0f, 0.0f), 16.0f, false);
	Road(TEXT("Warehouse street C"), FVector(90.0f, -100.0f, 0.0f), FVector(200.0f, -100.0f, 0.0f), 16.0f, false);
	Road(TEXT("Port south"), FVector(120.0f, -20.0f, 0.0f), FVector(320.0f, -20.0f, 0.0f), 20.0f, false);
	Road(TEXT("Port north"), FVector(120.0f, 100.0f, 0.0f), FVector(320.0f, 100.0f, 0.0f), 20.0f, false);
	Road(TEXT("Port west"), FVector(130.0f, -10.0f, 0.0f), FVector(130.0f, 90.0f, 0.0f), 20.0f, false);
	Road(TEXT("Port east"), FVector(310.0f, -10.0f, 0.0f), FVector(310.0f, 90.0f, 0.0f), 20.0f, false);
	Road(TEXT("Warehouse to port"), FVector(200.0f, -100.0f, 0.0f), FVector(200.0f, -30.0f, 0.0f), 16.0f, false);
	Road(TEXT("Warehouse to pier"), FVector(200.0f, -100.0f, 0.0f), FVector(200.0f, -193.0f, 0.0f), 16.0f, false);
	Road(TEXT("Parking to pier"), FVector(0.0f, -50.0f, 0.0f), FVector(0.0f, -193.0f, 0.0f), 14.0f, false);
	Road(TEXT("Pier"), FVector(-250.0f, -200.0f, 0.0f), FVector(250.0f, -200.0f, 0.0f), 14.0f, false);
	Road(TEXT("Pier east to port"), FVector(250.0f, -193.0f, 0.0f), FVector(250.0f, -30.0f, 0.0f), 14.0f, false);
	Road(TEXT("West shore"), FVector(-250.0f, -193.0f, 0.0f), FVector(-250.0f, 60.0f, 0.0f), 12.0f, false);
	Road(TEXT("West to hill"), FVector(-250.0f, 60.0f, 0.0f), FVector(-60.0f, 60.0f, 0.0f), 12.0f, false);
	Road(TEXT("Parking to hill"), FVector(-18.0f, 50.0f, 0.0f), FVector(-60.0f, 60.0f, 0.0f), 12.0f, false);
	Road(TEXT("Hill 1"), FVector(-60.0f, 60.0f, 0.0f), FVector(-180.0f, 10.0f, 6.0f), 12.0f, true);
	Road(TEXT("Hill 2"), FVector(-180.0f, 10.0f, 6.0f), FVector(-40.0f, 100.0f, 12.0f), 12.0f, true);
	Road(TEXT("Hill 3"), FVector(-40.0f, 100.0f, 12.0f), FVector(-150.0f, 220.0f, 20.0f), 12.0f, true);
	Road(TEXT("Hill 4"), FVector(-150.0f, 220.0f, 20.0f), FVector(-246.0f, 185.0f, 30.0f), 12.0f, true);

	FDSGrayboxYard Yard;
	Yard.Label = TEXT("Port containers");
	Yard.OriginMeters = FVector(220.0f, 40.0f, 0.0f);
	Yard.SizeMeters = FVector(152.0f, 92.0f, 0.0f);
	Yard.BoxMeters = FVector(12.0f, 2.5f, 2.6f);
	Yard.AlleyMeters = 6.0f;
	Yard.GapAlongRowMeters = 2.0f;
	Yard.MinStack = 1;
	Yard.MaxStack = 3;
	Yard.BottomZMeters = 0.0f;
	Yards.Add(Yard);

	auto Signal = [this](const TCHAR* Name, const FVector& Location, float RadiusMeters, EDSDriftBand Band, bool bLast, const TCHAR* Transmission)
	{
		FDSGrayboxSignal Spot;
		Spot.Name = Name;
		Spot.LocationMeters = Location;
		Spot.RadiusMeters = RadiusMeters;
		Spot.RequiredBand = Band;
		Spot.LockSeconds = 2.0f;
		Spot.bIsLastTransmission = bLast;
		Spot.TransmissionText = FText::FromString(Transmission);
		Signals.Add(Spot);
	};

	Signal(TEXT("First Contact"), FVector(68.0f, 0.0f, 1.0f), 60.0f, EDSDriftBand::Deep, false, TEXT(""));
	Signal(TEXT("Harbor Static"), FVector(140.0f, -20.0f, 1.0f), 52.5f, EDSDriftBand::Mid, false, TEXT(""));
	Signal(TEXT("Concrete Echo"), FVector(90.0f, -100.0f, 1.0f), 45.0f, EDSDriftBand::Shallow, false, TEXT(""));
	Signal(TEXT("Switchback"), FVector(-40.0f, 100.0f, 12.0f), 45.0f, EDSDriftBand::Deep, false, TEXT(""));
	Signal(TEXT("LAST TRANSMISSION"), FVector(-260.0f, 180.0f, 31.0f), 37.5f, EDSDriftBand::Mid, true, TEXT("LAST TRANSMISSION — message goes here"));
}

void ADSGrayboxBuilder::RebuildGeometry()
{
	if (!EnsureMeshAndMaterials())
	{
		return;
	}

	for (UInstancedStaticMeshComponent* Mesh : PartMeshes)
	{
		if (Mesh != nullptr)
		{
			Mesh->ClearInstances();
		}
	}

	for (const FDSGrayboxBox& Box : Boxes)
	{
		AddPart(Box.Part, Box.CenterMeters, Box.SizeMeters, Box.Rotation);
	}
	for (const FDSGrayboxRoad& Road : Roads)
	{
		AddRoad(Road);
	}
	for (const FDSGrayboxYard& Yard : Yards)
	{
		AddYard(Yard);
	}

	RefreshLabels();
}

void ADSGrayboxBuilder::RefreshLabels()
{
	for (UTextRenderComponent* Label : SignalLabels)
	{
		if (Label != nullptr)
		{
			Label->DestroyComponent();
		}
	}
	SignalLabels.Empty();

	UFont* Font = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	for (const FDSGrayboxSignal& Spot : Signals)
	{
		UTextRenderComponent* Label = NewObject<UTextRenderComponent>(this, NAME_None, RF_Transient);
		if (Label == nullptr)
		{
			continue;
		}

		Label->SetMobility(EComponentMobility::Movable);
		Label->SetupAttachment(Root);
		Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Label->SetCastShadow(false);
		if (Font != nullptr)
		{
			Label->SetFont(Font);
		}
		Label->SetText(FText::FromString(Spot.Name));
		Label->SetWorldSize(180.0f);
		Label->SetHorizontalAlignment(EHTA_Center);
		Label->SetTextRenderColor(FColor(230, 240, 255));
		Label->SetRelativeLocation(Spot.LocationMeters * DSGraybox::CentimetersPerMeter + FVector(0.0f, 0.0f, 400.0f));
		Label->RegisterComponent();
		SignalLabels.Add(Label);
	}
}

void ADSGrayboxBuilder::SpawnSignals()
{
	UWorld* World = GetWorld();
	if (bSignalsSpawned || World == nullptr || !World->IsGameWorld())
	{
		return;
	}

	bSignalsSpawned = true;
	for (const FDSGrayboxSignal& Spot : Signals)
	{
		const FVector LocalCm = Spot.LocationMeters * DSGraybox::CentimetersPerMeter;
		const FTransform Transform(GetActorRotation(), GetActorTransform().TransformPosition(LocalCm));
		ADSSignalZone* Zone = World->SpawnActorDeferred<ADSSignalZone>(ADSSignalZone::StaticClass(), Transform, this);
		if (Zone == nullptr)
		{
			continue;
		}

		UDSSignalData* Data = NewObject<UDSSignalData>(Zone);
		const FString Id = Spot.Name.Replace(TEXT(" "), TEXT(""));
		Data->SignalId = FName(*Id);
		Data->DisplayName = FText::FromString(Spot.Name);
		Data->RequiredBand = Spot.RequiredBand;
		Data->LockSeconds = Spot.LockSeconds;
		Data->bIsLastTransmission = Spot.bIsLastTransmission;
		Data->TransmissionText = Spot.TransmissionText;
		Zone->SignalData = Data;
		Zone->Radius = Spot.RadiusMeters * DSGraybox::CentimetersPerMeter;
		Zone->FinishSpawning(Transform);
		SpawnedZones.Add(Zone);
	}
}

bool ADSGrayboxBuilder::EnsureMeshAndMaterials()
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, DSGraybox::CubePath);
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, DSGraybox::MaterialPath);
	if (Cube == nullptr || BaseMaterial == nullptr)
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("Graybox builder could not load %s or %s"), DSGraybox::CubePath, DSGraybox::MaterialPath);
		return false;
	}

	if (PartMaterials.Num() != PartCount)
	{
		PartMaterials.SetNum(PartCount);
	}

	for (int32 Index = 0; Index < PartMeshes.Num() && Index < PartCount; ++Index)
	{
		UInstancedStaticMeshComponent* Mesh = PartMeshes[Index];
		if (Mesh == nullptr)
		{
			continue;
		}

		if (Mesh->GetStaticMesh() != Cube)
		{
			Mesh->SetStaticMesh(Cube);
		}

		const EDSGrayboxPart Part = static_cast<EDSGrayboxPart>(Index);
		if (PartMaterials[Index] == nullptr)
		{
			PartMaterials[Index] = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			Mesh->SetMaterial(0, PartMaterials[Index]);
		}
		if (PartMaterials[Index] != nullptr)
		{
			PartMaterials[Index]->SetVectorParameterValue(DSGraybox::BaseColorName, ColorFor(Part));
		}
	}

	return true;
}

void ADSGrayboxBuilder::AddPart(EDSGrayboxPart Part, const FVector& CenterMeters, const FVector& SizeMeters, const FRotator& Rotation)
{
	const int32 Index = PartIndex(Part);
	if (!PartMeshes.IsValidIndex(Index) || PartMeshes[Index] == nullptr)
	{
		return;
	}
	if (SizeMeters.X <= 0.0f || SizeMeters.Y <= 0.0f || SizeMeters.Z <= 0.0f)
	{
		return;
	}

	const FVector CenterCm = CenterMeters * DSGraybox::CentimetersPerMeter;
	const FTransform Instance(Rotation, CenterCm, SizeMeters);
	PartMeshes[Index]->AddInstance(Instance, false);
}

void ADSGrayboxBuilder::AddRoad(const FDSGrayboxRoad& Road)
{
	const FVector Delta = Road.EndMeters - Road.StartMeters;
	const float Length = Delta.Size();
	if (Length < KINDA_SMALL_NUMBER || Road.WidthMeters <= 0.0f || Road.ThicknessMeters <= 0.0f)
	{
		return;
	}

	const FRotator Rotation = Delta.Rotation();
	const FVector Up = FRotationMatrix(Rotation).GetUnitAxis(EAxis::Z);
	const FVector Right = FRotationMatrix(Rotation).GetUnitAxis(EAxis::Y);
	const FVector Midpoint = (Road.StartMeters + Road.EndMeters) * 0.5f;
	const FVector RoadCenter = Midpoint - Up * (Road.ThicknessMeters * 0.5f);
	AddPart(EDSGrayboxPart::Road, RoadCenter, FVector(Length, Road.WidthMeters, Road.ThicknessMeters), Rotation);

	if (!Road.bGuardRails || Road.RailHeightMeters <= 0.0f || Road.RailThicknessMeters <= 0.0f)
	{
		return;
	}

	const float Side = (Road.WidthMeters + Road.RailThicknessMeters) * 0.5f;
	const FVector RailCenter = Midpoint + Up * (Road.RailHeightMeters * 0.5f);
	const FVector RailSize(Length, Road.RailThicknessMeters, Road.RailHeightMeters);
	AddPart(EDSGrayboxPart::Rail, RailCenter + Right * Side, RailSize, Rotation);
	AddPart(EDSGrayboxPart::Rail, RailCenter - Right * Side, RailSize, Rotation);
}

void ADSGrayboxBuilder::AddYard(const FDSGrayboxYard& Yard)
{
	if (Yard.BoxMeters.X <= 0.0f || Yard.BoxMeters.Y <= 0.0f || Yard.BoxMeters.Z <= 0.0f)
	{
		return;
	}

	const float PitchX = Yard.BoxMeters.X + FMath::Max(0.0f, Yard.GapAlongRowMeters);
	const float PitchY = Yard.BoxMeters.Y + FMath::Max(0.0f, Yard.AlleyMeters);
	const float FirstX = Yard.OriginMeters.X - Yard.SizeMeters.X * 0.5f + Yard.BoxMeters.X * 0.5f;
	const float FirstY = Yard.OriginMeters.Y - Yard.SizeMeters.Y * 0.5f + Yard.BoxMeters.Y * 0.5f;
	const float LastX = Yard.OriginMeters.X + Yard.SizeMeters.X * 0.5f - Yard.BoxMeters.X * 0.5f;
	const float LastY = Yard.OriginMeters.Y + Yard.SizeMeters.Y * 0.5f - Yard.BoxMeters.Y * 0.5f;
	const int32 StackSpan = FMath::Max(1, Yard.MaxStack - Yard.MinStack + 1);

	int32 Row = 0;
	for (float Y = FirstY; Y <= LastY + KINDA_SMALL_NUMBER; Y += PitchY, ++Row)
	{
		int32 Column = 0;
		for (float X = FirstX; X <= LastX + KINDA_SMALL_NUMBER; X += PitchX, ++Column)
		{
			const int32 Stack = Yard.MinStack + ((Row + Column) % StackSpan);
			for (int32 Level = 0; Level < Stack; ++Level)
			{
				const FVector Center(X, Y, Yard.BottomZMeters + (static_cast<float>(Level) + 0.5f) * Yard.BoxMeters.Z);
				AddPart(EDSGrayboxPart::Container, Center, Yard.BoxMeters, FRotator::ZeroRotator);
			}
		}
	}
}

FLinearColor ADSGrayboxBuilder::ColorFor(EDSGrayboxPart Part) const
{
	switch (Part)
	{
	case EDSGrayboxPart::Ground: return GroundColor;
	case EDSGrayboxPart::Water: return WaterColor;
	case EDSGrayboxPart::Road: return RoadColor;
	case EDSGrayboxPart::Curb: return CurbColor;
	case EDSGrayboxPart::Building: return BuildingColor;
	case EDSGrayboxPart::Container: return ContainerColor;
	case EDSGrayboxPart::Rail: return RailColor;
	case EDSGrayboxPart::Marker: return MarkerColor;
	case EDSGrayboxPart::Summit: return SummitColor;
	default: return RoadColor;
	}
}

int32 ADSGrayboxBuilder::PartIndex(EDSGrayboxPart Part)
{
	return static_cast<int32>(Part);
}

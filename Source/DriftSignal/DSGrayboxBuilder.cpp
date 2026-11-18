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
	WarnSignalsOffPads();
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

	auto Pad = [this](const TCHAR* Label, const FVector& Surface, const FVector2D& Size, float Thickness, bool bRails, EDSGrayboxPart Part)
	{
		FDSGrayboxPad Item;
		Item.Label = Label;
		Item.CenterMeters = Surface;
		Item.SizeMeters = Size;
		Item.ThicknessMeters = Thickness;
		Item.bEdgeRails = bRails;
		Item.Part = Part;
		Pads.Add(Item);
	};

	// Every signal sits on a flat pad, and roads only connect pads. Sketch: Documentation/M3_GRAYBOX.md.
	Box(TEXT("Ground"), FVector(0.0f, 0.0f, -0.25f), FVector(700.0f, 500.0f, 0.5f), EDSGrayboxPart::Ground);
	Box(TEXT("Water"), FVector(0.0f, -230.0f, 0.04f), FVector(700.0f, 40.0f, 0.08f), EDSGrayboxPart::Water);
	Box(TEXT("Player start marker"), FVector(0.0f, 16.0f, 1.52f), FVector(1.0f, 1.0f, 3.0f), EDSGrayboxPart::Marker);

	Box(TEXT("Warehouse west"), FVector(26.5f, -92.5f, 6.0f), FVector(33.0f, 65.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Warehouse east"), FVector(111.0f, -75.5f, 6.0f), FVector(68.0f, 35.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Warehouse south"), FVector(89.0f, -148.5f, 6.0f), FVector(118.0f, 43.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Warehouse C"), FVector(291.0f, -100.0f, 6.0f), FVector(58.0f, 100.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Pier barrier"), FVector(0.0f, -207.25f, 0.4f), FVector(500.0f, 0.5f, 0.8f), EDSGrayboxPart::Curb);

	constexpr float GroundPadSurface = 0.02f;
	constexpr float GroundPadThickness = 0.02f;
	constexpr float RaisedPadThickness = 0.5f;
	Pad(TEXT("First Contact pad"), FVector(35.0f, 0.0f, GroundPadSurface), FVector2D(130.0f, 110.0f), GroundPadThickness, false, EDSGrayboxPart::Road);
	Pad(TEXT("Harbor pad"), FVector(182.0f, 40.0f, GroundPadSurface), FVector2D(84.0f, 100.0f), GroundPadThickness, false, EDSGrayboxPart::Road);
	Pad(TEXT("Concrete Echo pad"), FVector(195.0f, -110.0f, GroundPadSurface), FVector2D(90.0f, 100.0f), GroundPadThickness, false, EDSGrayboxPart::Road);
	Pad(TEXT("Hill base"), FVector(60.0f, 77.5f, GroundPadSurface), FVector2D(40.0f, 45.0f), GroundPadThickness, false, EDSGrayboxPart::Road);
	Pad(TEXT("Hairpin 1"), FVector(-185.0f, 105.0f, 12.0f), FVector2D(50.0f, 80.0f), RaisedPadThickness, true, EDSGrayboxPart::Road);
	Pad(TEXT("Switchback landing"), FVector(5.0f, 150.0f, 19.2f), FVector2D(90.0f, 90.0f), RaisedPadThickness, true, EDSGrayboxPart::Road);
	Pad(TEXT("Summit"), FVector(-260.0f, 180.0f, 30.0f), FVector2D(80.0f, 80.0f), RaisedPadThickness, true, EDSGrayboxPart::Summit);

	Road(TEXT("Warehouse street A"), FVector(60.0f, -55.0f, 0.0f), FVector(60.0f, -125.0f, 0.0f), 30.0f, false);
	Road(TEXT("Warehouse street B"), FVector(45.0f, -110.0f, 0.0f), FVector(150.0f, -110.0f, 0.0f), 30.0f, false);
	Road(TEXT("Echo to port"), FVector(195.0f, -60.0f, 0.0f), FVector(195.0f, -30.0f, 0.0f), 20.0f, false);
	Road(TEXT("Echo to pier"), FVector(195.0f, -160.0f, 0.0f), FVector(195.0f, -193.0f, 0.0f), 20.0f, false);
	Road(TEXT("Parking to port"), FVector(100.0f, 30.0f, 0.0f), FVector(140.0f, 30.0f, 0.0f), 20.0f, false);
	Road(TEXT("Port south"), FVector(120.0f, -20.0f, 0.0f), FVector(320.0f, -20.0f, 0.0f), 20.0f, false);
	Road(TEXT("Port north"), FVector(120.0f, 100.0f, 0.0f), FVector(320.0f, 100.0f, 0.0f), 20.0f, false);
	Road(TEXT("Port west"), FVector(130.0f, -10.0f, 0.0f), FVector(130.0f, 90.0f, 0.0f), 20.0f, false);
	Road(TEXT("Port east"), FVector(310.0f, -10.0f, 0.0f), FVector(310.0f, 90.0f, 0.0f), 20.0f, false);
	Road(TEXT("Parking to pier"), FVector(0.0f, -55.0f, 0.0f), FVector(0.0f, -193.0f, 0.0f), 14.0f, false);
	Road(TEXT("Pier"), FVector(-250.0f, -200.0f, 0.0f), FVector(250.0f, -200.0f, 0.0f), 14.0f, false);
	Road(TEXT("Pier east to port"), FVector(250.0f, -193.0f, 0.0f), FVector(250.0f, -30.0f, 0.0f), 14.0f, false);
	Road(TEXT("West shore"), FVector(-250.0f, -193.0f, 0.0f), FVector(-250.0f, 62.0f, 0.0f), 12.0f, false);
	Road(TEXT("West road"), FVector(-250.0f, 62.0f, 0.0f), FVector(40.0f, 62.0f, 0.0f), 12.0f, false);
	// Every leg is 6% and ends on a flat pad. Those pads are the hairpins.
	Road(TEXT("Hill 1"), FVector(40.0f, 85.0f, 0.0f), FVector(-160.0f, 85.0f, 12.0f), 20.0f, true);
	Road(TEXT("Hill 2"), FVector(-160.0f, 130.0f, 12.0f), FVector(-40.0f, 130.0f, 19.2f), 20.0f, true);
	Road(TEXT("Hill 3"), FVector(-40.0f, 180.0f, 19.2f), FVector(-220.0f, 180.0f, 30.0f), 20.0f, true);

	FDSGrayboxYard Yard;
	Yard.Label = TEXT("Port containers");
	Yard.OriginMeters = FVector(262.0f, 40.0f, 0.0f);
	Yard.SizeMeters = FVector(68.0f, 92.0f, 0.0f);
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

	// Each ring is centered on its pad with at least 10 m to every edge. Radii avoid 25, 30, 35, and 40 m,
	// which ExpandSavedSignalDefaults still scales by 1.5.
	Signal(TEXT("First Contact"), FVector(48.0f, 0.0f, 1.0f), 38.0f, EDSDriftBand::Deep, false, TEXT(""));
	Signal(TEXT("Harbor Static"), FVector(182.0f, 40.0f, 1.0f), 32.0f, EDSDriftBand::Mid, false, TEXT(""));
	Signal(TEXT("Concrete Echo"), FVector(195.0f, -110.0f, 1.0f), 34.0f, EDSDriftBand::Shallow, false, TEXT(""));
	Signal(TEXT("Switchback"), FVector(5.0f, 150.0f, 20.2f), 34.0f, EDSDriftBand::Deep, false, TEXT(""));
	Signal(TEXT("LAST TRANSMISSION"), FVector(-260.0f, 180.0f, 31.0f), 29.0f, EDSDriftBand::Mid, true, TEXT("LAST TRANSMISSION — message goes here"));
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
	for (const FDSGrayboxPad& Pad : Pads)
	{
		AddPad(Pad);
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

void ADSGrayboxBuilder::AddPad(const FDSGrayboxPad& Pad)
{
	if (Pad.SizeMeters.X <= 0.0f || Pad.SizeMeters.Y <= 0.0f || Pad.ThicknessMeters <= 0.0f)
	{
		return;
	}

	const FVector& Surface = Pad.CenterMeters;
	const FVector SlabCenter(Surface.X, Surface.Y, Surface.Z - Pad.ThicknessMeters * 0.5f);
	AddPart(Pad.Part, SlabCenter, FVector(Pad.SizeMeters.X, Pad.SizeMeters.Y, Pad.ThicknessMeters), FRotator::ZeroRotator);

	if (!Pad.bEdgeRails || Pad.RailHeightMeters <= 0.0f || Pad.RailThicknessMeters <= 0.0f)
	{
		return;
	}

	const float HalfX = Pad.SizeMeters.X * 0.5f;
	const float HalfY = Pad.SizeMeters.Y * 0.5f;
	const float Tolerance = PadEdgeToleranceMeters;
	const float Thick = Pad.RailThicknessMeters;
	const float RailZ = Surface.Z + Pad.RailHeightMeters * 0.5f;

	// bAlongX: the edge runs along X at Y = Fixed. Otherwise it runs along Y at X = Fixed.
	// Inward moves the rail onto the slab so it does not hang past the edge.
	struct FEdge { bool bAlongX; float Fixed; float Min; float Max; float Inward; };
	const FEdge Edges[4] = {
		{ true, Surface.Y - HalfY, Surface.X - HalfX, Surface.X + HalfX, 1.0f },
		{ true, Surface.Y + HalfY, Surface.X - HalfX, Surface.X + HalfX, -1.0f },
		{ false, Surface.X - HalfX, Surface.Y - HalfY, Surface.Y + HalfY, 1.0f },
		{ false, Surface.X + HalfX, Surface.Y - HalfY, Surface.Y + HalfY, -1.0f },
	};

	for (const FEdge& Edge : Edges)
	{
		TArray<FVector2D> Gaps;
		for (const FDSGrayboxRoad& Road : Roads)
		{
			const FVector Ends[2] = { Road.StartMeters, Road.EndMeters };
			for (const FVector& End : Ends)
			{
				const float Across = Edge.bAlongX ? End.Y : End.X;
				const float Along = Edge.bAlongX ? End.X : End.Y;
				const bool bOnEdge = FMath::Abs(Across - Edge.Fixed) <= Tolerance
					&& FMath::Abs(End.Z - Surface.Z) <= Tolerance
					&& Along >= Edge.Min - Tolerance
					&& Along <= Edge.Max + Tolerance;
				if (bOnEdge)
				{
					Gaps.Add(FVector2D(Along - Road.WidthMeters * 0.5f, Along + Road.WidthMeters * 0.5f));
				}
			}
		}
		Gaps.Sort([](const FVector2D& A, const FVector2D& B) { return A.X < B.X; });

		auto AddSpan = [this, &Edge, &Pad, Thick, RailZ](float From, float To)
		{
			const float Length = To - From;
			if (Length <= KINDA_SMALL_NUMBER)
			{
				return;
			}
			const float Mid = (From + To) * 0.5f;
			const float Offset = Edge.Fixed + Edge.Inward * Thick * 0.5f;
			const FVector Center = Edge.bAlongX ? FVector(Mid, Offset, RailZ) : FVector(Offset, Mid, RailZ);
			const FVector Size = Edge.bAlongX
				? FVector(Length, Thick, Pad.RailHeightMeters)
				: FVector(Thick, Length, Pad.RailHeightMeters);
			AddPart(EDSGrayboxPart::Rail, Center, Size, FRotator::ZeroRotator);
		};

		float Cursor = Edge.Min;
		for (const FVector2D& Gap : Gaps)
		{
			AddSpan(Cursor, FMath::Min(Gap.X, Edge.Max));
			Cursor = FMath::Max(Cursor, Gap.Y);
		}
		AddSpan(Cursor, Edge.Max);
	}
}

void ADSGrayboxBuilder::WarnSignalsOffPads() const
{
	// A ring fits when one pad holds it with SignalPadMarginMeters to every edge, and the signal sits just above that pad.
	constexpr float MaxHeightAbovePadMeters = 3.0f;
	for (const FDSGrayboxSignal& Spot : Signals)
	{
		bool bFits = false;
		for (const FDSGrayboxPad& Pad : Pads)
		{
			const float RoomX = Pad.SizeMeters.X * 0.5f - SignalPadMarginMeters - Spot.RadiusMeters;
			const float RoomY = Pad.SizeMeters.Y * 0.5f - SignalPadMarginMeters - Spot.RadiusMeters;
			const float Height = Spot.LocationMeters.Z - Pad.CenterMeters.Z;
			if (FMath::Abs(Spot.LocationMeters.X - Pad.CenterMeters.X) <= RoomX + KINDA_SMALL_NUMBER
				&& FMath::Abs(Spot.LocationMeters.Y - Pad.CenterMeters.Y) <= RoomY + KINDA_SMALL_NUMBER
				&& Height >= -KINDA_SMALL_NUMBER
				&& Height <= MaxHeightAbovePadMeters)
			{
				bFits = true;
				break;
			}
		}

		if (!bFits)
		{
			UE_LOG(LogDriftSignal, Warning, TEXT("Graybox signal %s (radius %.1f m) is not inside a pad with %.1f m to each edge"),
				*Spot.Name, Spot.RadiusMeters, SignalPadMarginMeters);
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

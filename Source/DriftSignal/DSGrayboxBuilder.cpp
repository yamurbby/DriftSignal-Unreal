// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSGrayboxBuilder.h"
#include "DSSignalScanSettings.h"
#include "DSDistrictDresser.h"
#include "DSDistrictDressing.h"
#include "DSLookMaterials.h"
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
#include "Sound/SoundBase.h"

namespace DSGraybox
{
	constexpr float CentimetersPerMeter = 100.0f;
	const TCHAR* CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");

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
		case EDSGrayboxPart::Neon: return TEXT("Neon");
		case EDSGrayboxPart::LampPole: return TEXT("LampPole");
		case EDSGrayboxPart::LampHead: return TEXT("LampHead");
		case EDSGrayboxPart::Window: return TEXT("Window");
		case EDSGrayboxPart::Barrier: return TEXT("Barrier");
		case EDSGrayboxPart::Pillar: return TEXT("Pillar");
		case EDSGrayboxPart::Skyline: return TEXT("Skyline");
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
		const bool bNoCollision = Part == EDSGrayboxPart::Water || Part == EDSGrayboxPart::Skyline || IsEmissivePart(Part);
		if (bNoCollision)
		{
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh->SetCastShadow(false);
		}
		else
		{
			Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Mesh->SetCollisionObjectType(ECC_WorldStatic);
			Mesh->SetCollisionResponseToAllChannels(ECR_Block);
		}
		PartMeshes.Add(Mesh);
	}

	Dresser = CreateDefaultSubobject<UDSDistrictDresser>(TEXT("Dresser"));
	Dresser->SetupAttachment(Root);

	SignMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/DriftSignal/Materials/M_DS_NeonText.M_DS_NeonText")));
	ScanSettings = TSoftObjectPtr<UDSSignalScanSettings>(FSoftObjectPath(TEXT("/Game/DriftSignal/DA_SignalScan.DA_SignalScan")));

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
	// The ground stops at the pier edge (y -207.5). A quay wall drops to the sea, 1.5 m down, which runs to the horizon.
	Box(TEXT("Ground"), FVector(0.0f, 21.25f, -0.25f), FVector(700.0f, 457.5f, 0.5f), EDSGrayboxPart::Ground);
	Box(TEXT("Quay wall"), FVector(0.0f, -208.0f, -1.75f), FVector(700.0f, 1.0f, 3.5f), EDSGrayboxPart::Curb);
	Box(TEXT("Water"), FVector(0.0f, -700.0f, -1.5f), FVector(3000.0f, 985.0f, 0.1f), EDSGrayboxPart::Water);
	Box(TEXT("Player start marker"), FVector(0.0f, 16.0f, 1.52f), FVector(1.0f, 1.0f, 3.0f), EDSGrayboxPart::Marker);

	Box(TEXT("Warehouse west"), FVector(26.5f, -92.5f, 6.0f), FVector(33.0f, 65.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Warehouse east"), FVector(111.0f, -75.5f, 6.0f), FVector(68.0f, 35.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Warehouse south"), FVector(89.0f, -148.5f, 6.0f), FVector(118.0f, 43.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Warehouse C"), FVector(291.0f, -100.0f, 6.0f), FVector(58.0f, 100.0f, 12.0f), EDSGrayboxPart::Building);
	Box(TEXT("Pier barrier"), FVector(0.0f, -207.25f, 0.4f), FVector(500.0f, 0.5f, 0.8f), EDSGrayboxPart::Barrier);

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
	Signal(TEXT("LAST TRANSMISSION"), FVector(-260.0f, 180.0f, 31.0f), 29.0f, EDSDriftBand::Mid, true, TEXT("If you can hear this, the night shift is over.\nYou found every voice I left in this city.\nThe signal was never in the radio.\nIt was in the way you drove."));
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
			Mesh->SetVisibility(true);
		}
	}
	PartBoxes.Reset();
	PartBoxes.SetNum(PartCount);

	const UDSDistrictDressing& DressingToUse = ResolveDressing();
	const bool bHallMeshes = bUseDressing && UDSDistrictDresser::WillReplaceBuildings(DressingToUse);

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
	AddLamps();
	AddNeon();
	AddCurbs();
	AddSkyline();
	AddSignFrames();
	if (!bHallMeshes)
	{
		// The hall mesh carries its own doors and cladding.
		AddFacades();
	}
	AddSupports();

	if (Dresser != nullptr)
	{
		if (bUseDressing)
		{
			Dresser->Rebuild(*this, DressingToUse);
		}
		else
		{
			Dresser->Clear();
		}
	}

	RefreshLabels();
	RefreshSigns();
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
		// Editor aid only. In game a signal is found by its antenna, not by floating text.
		Label->SetHiddenInGame(true);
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
		Data->LockFragment = Spot.LockFragment.IsNull() ? nullptr : Spot.LockFragment.LoadSynchronous();
		Zone->SignalData = Data;
		Zone->Radius = Spot.RadiusMeters * DSGraybox::CentimetersPerMeter;
		Zone->ScanSettings = ScanSettings.IsNull() ? nullptr : ScanSettings.LoadSynchronous();
		Zone->FinishSpawning(Transform);
		SpawnedZones.Add(Zone);
	}
}

void ADSGrayboxBuilder::RefreshPartMeshList()
{
	TInlineComponentArray<UInstancedStaticMeshComponent*> Found(this);
	PartMeshes.SetNum(PartCount);
	for (int32 Index = 0; Index < PartCount; ++Index)
	{
		const FName Wanted(DSGraybox::PartName(static_cast<EDSGrayboxPart>(Index)));
		UInstancedStaticMeshComponent* Match = nullptr;
		for (UInstancedStaticMeshComponent* Mesh : Found)
		{
			if (Mesh != nullptr && Mesh->GetFName() == Wanted)
			{
				Match = Mesh;
				break;
			}
		}
		if (Match == nullptr)
		{
			UE_LOG(LogDriftSignal, Warning, TEXT("Graybox builder has no %s mesh component"), *Wanted.ToString());
		}
		PartMeshes[Index] = Match;
	}
}

bool ADSGrayboxBuilder::EnsureMeshAndMaterials()
{
	RefreshPartMeshList();

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, DSGraybox::CubePath);
	if (Cube == nullptr)
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("Graybox builder could not load %s"), DSGraybox::CubePath);
		return false;
	}

	// Project materials from EDITOR_STEPS_NIGHT.md when they exist, engine BasicShapeMaterial otherwise.
	// Neon without M_DS_Neon falls back to a flat blue BasicShapeMaterial, not EmissiveMeshMaterial,
	// so the builder never adds an instanced-mesh usage warning.
	UMaterialInterface* Neon = DSLook::LoadOptionalMaterial(DSLook::NeonPath);
	UMaterialInterface* Asphalt = DSLook::LoadLitMaterial(DSLook::WetAsphaltPath);
	UMaterialInterface* Concrete = DSLook::LoadLitMaterial(DSLook::ConcretePath);
	UMaterialInterface* Water = DSLook::LoadOptionalMaterial(DSLook::WaterPath);
	UMaterialInterface* Basic = DSLook::LoadBasicMaterial();
	if (Basic == nullptr)
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("Graybox builder could not load BasicShapeMaterial"));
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
		UMaterialInterface* Base = Basic;
		switch (Part)
		{
		case EDSGrayboxPart::Ground:
		case EDSGrayboxPart::Road:
			Base = Asphalt != nullptr ? Asphalt : Basic;
			break;
		case EDSGrayboxPart::Curb:
		case EDSGrayboxPart::Building:
		case EDSGrayboxPart::Rail:
		case EDSGrayboxPart::Summit:
		case EDSGrayboxPart::LampPole:
		case EDSGrayboxPart::Barrier:
		case EDSGrayboxPart::Pillar:
		case EDSGrayboxPart::Skyline:
			Base = Concrete != nullptr ? Concrete : Basic;
			break;
		case EDSGrayboxPart::Water:
			// M_DS_Water when it exists; the wet asphalt otherwise, so the sea still reflects.
			Base = Water != nullptr ? Water : (Asphalt != nullptr ? Asphalt : Basic);
			break;
		case EDSGrayboxPart::Neon:
		case EDSGrayboxPart::LampHead:
		case EDSGrayboxPart::Window:
			Base = Neon != nullptr ? Neon : Basic;
			break;
		default:
			break;
		}

		TObjectPtr<UMaterialInstanceDynamic>& Material = PartMaterials[Index];
		if (Material == nullptr || Material->Parent != Base)
		{
			Material = UMaterialInstanceDynamic::Create(Base, this);
		}
		// Every rebuild, so a material the dresser put on a part does not outlive the dressing.
		Mesh->SetMaterial(0, Material);
		if (Material != nullptr)
		{
			const bool bGlow = Neon != nullptr && Base == Neon;
			const FLinearColor Color = ColorFor(Part);
			if (bGlow)
			{
				const float Brightness = Part == EDSGrayboxPart::LampHead ? LampHeadBrightness
					: (Part == EDSGrayboxPart::Window ? WindowBrightness : NeonBrightness);
				Material->SetVectorParameterValue(DSLook::EmissiveColorParam, Color * Brightness);
			}
			else
			{
				// Project materials name it BaseColor. The engine BasicShapeMaterial names it Color.
				// Setting a name a material lacks does nothing, so both are set.
				Material->SetVectorParameterValue(DSLook::BaseColorParam, Color);
				Material->SetVectorParameterValue(DSLook::EmissiveColorParam, Color);
			}
			if (Part == EDSGrayboxPart::Ground)
			{
				Material->SetScalarParameterValue(DSLook::RoughnessParam, GroundRoughness);
			}
			else if (Part == EDSGrayboxPart::Road)
			{
				Material->SetScalarParameterValue(DSLook::RoughnessParam, RoadRoughness);
			}
			else if (Part == EDSGrayboxPart::Water)
			{
				Material->SetScalarParameterValue(DSLook::RoughnessParam, WaterRoughness);
			}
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

	if (PartBoxes.IsValidIndex(Index))
	{
		FDSPartBox& Placed = PartBoxes[Index].AddDefaulted_GetRef();
		Placed.CenterMeters = CenterMeters;
		Placed.SizeMeters = SizeMeters;
		Placed.Rotation = Rotation;
	}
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

bool ADSGrayboxBuilder::IsEmissivePart(EDSGrayboxPart Part)
{
	return Part == EDSGrayboxPart::Neon || Part == EDSGrayboxPart::LampHead || Part == EDSGrayboxPart::Window;
}

bool ADSGrayboxBuilder::IsLampBlocked(const FVector& PointMeters, int32 OwnRoadIndex, int32 OwnPadIndex) const
{
	constexpr float Slack = 0.5f;
	constexpr float SameLevelMeters = 3.0f;

	// Pads stay open for drifting. A lamp on a raised pad's own rail is allowed.
	for (int32 PadIndex = 0; PadIndex < Pads.Num(); ++PadIndex)
	{
		const FDSGrayboxPad& Pad = Pads[PadIndex];
		if (PadIndex == OwnPadIndex)
		{
			continue;
		}
		if (FMath::Abs(PointMeters.X - Pad.CenterMeters.X) <= Pad.SizeMeters.X * 0.5f + Slack
			&& FMath::Abs(PointMeters.Y - Pad.CenterMeters.Y) <= Pad.SizeMeters.Y * 0.5f + Slack
			&& FMath::Abs(PointMeters.Z - Pad.CenterMeters.Z) <= SameLevelMeters)
		{
			return true;
		}
	}

	for (const FDSGrayboxBox& Box : Boxes)
	{
		const bool bSolid = Box.Part == EDSGrayboxPart::Building || Box.Part == EDSGrayboxPart::Container || Box.Part == EDSGrayboxPart::Curb;
		if (!bSolid)
		{
			continue;
		}
		const FVector Local = Box.Rotation.UnrotateVector(PointMeters - Box.CenterMeters);
		if (FMath::Abs(Local.X) <= Box.SizeMeters.X * 0.5f + Slack && FMath::Abs(Local.Y) <= Box.SizeMeters.Y * 0.5f + Slack)
		{
			return true;
		}
	}

	for (const FDSGrayboxYard& Yard : Yards)
	{
		if (FMath::Abs(PointMeters.X - Yard.OriginMeters.X) <= Yard.SizeMeters.X * 0.5f + Slack
			&& FMath::Abs(PointMeters.Y - Yard.OriginMeters.Y) <= Yard.SizeMeters.Y * 0.5f + Slack)
		{
			return true;
		}
	}

	// Another road surface at the same height, such as a junction.
	for (int32 Index = 0; Index < Roads.Num(); ++Index)
	{
		if (Index == OwnRoadIndex)
		{
			continue;
		}
		const FDSGrayboxRoad& Road = Roads[Index];
		const FVector2D Start(Road.StartMeters.X, Road.StartMeters.Y);
		const FVector2D Span = FVector2D(Road.EndMeters.X, Road.EndMeters.Y) - Start;
		const float Length = Span.Size();
		if (Length < KINDA_SMALL_NUMBER)
		{
			continue;
		}
		const FVector2D Dir = Span / Length;
		const FVector2D Offset = FVector2D(PointMeters.X, PointMeters.Y) - Start;
		const float Along = FVector2D::DotProduct(Offset, Dir);
		const float Across = FMath::Abs(Offset.X * Dir.Y - Offset.Y * Dir.X);
		if (Along < -Slack || Along > Length + Slack || Across > Road.WidthMeters * 0.5f + Slack)
		{
			continue;
		}
		const float Alpha = FMath::Clamp(Along / Length, 0.0f, 1.0f);
		const float SurfaceZ = FMath::Lerp(Road.StartMeters.Z, Road.EndMeters.Z, Alpha);
		if (FMath::Abs(PointMeters.Z - SurfaceZ) <= SameLevelMeters)
		{
			return true;
		}
	}

	return false;
}

void ADSGrayboxBuilder::ComputeLamps(TArray<FDSLampPlacement>& OutLamps) const
{
	OutLamps.Reset();
	if (!bStreetLamps || LampSpacingMeters <= 0.0f)
	{
		return;
	}

	for (int32 RoadIndex = 0; RoadIndex < Roads.Num(); ++RoadIndex)
	{
		const FDSGrayboxRoad& Road = Roads[RoadIndex];
		const FVector Delta = Road.EndMeters - Road.StartMeters;
		const float Length2D = FVector2D(Delta.X, Delta.Y).Size();
		if (Length2D < LampSpacingMeters * 0.5f)
		{
			continue;
		}

		const FVector Dir = FVector(Delta.X, Delta.Y, 0.0f) / Length2D;
		const FVector Right(-Dir.Y, Dir.X, 0.0f);
		const float Lateral = Road.WidthMeters * 0.5f
			+ (Road.bGuardRails ? Road.RailThicknessMeters * 0.5f : LampClearanceMeters + LampPoleWidthMeters * 0.5f);

		int32 Step = 0;
		for (float Distance = LampSpacingMeters * 0.5f; Distance < Length2D; Distance += LampSpacingMeters, ++Step)
		{
			const float Side = (!bAlternateLampSides || Step % 2 == 0) ? 1.0f : -1.0f;
			const FVector OnRoad = Road.StartMeters + Delta * (Distance / Length2D);
			const FVector Base = OnRoad + Right * (Side * Lateral);
			if (IsLampBlocked(Base, RoadIndex))
			{
				continue;
			}

			FDSLampPlacement Lamp;
			Lamp.BaseMeters = Base;
			Lamp.HeadMeters = Base + FVector(0.0f, 0.0f, LampHeightMeters) - Right * (Side * LampReachMeters);
			Lamp.Yaw = FMath::RadiansToDegrees(FMath::Atan2(Right.Y, Right.X));
			OutLamps.Add(Lamp);
		}
	}

	if (PadLampSpacingMeters <= 0.0f)
	{
		return;
	}
	for (int32 PadIndex = 0; PadIndex < Pads.Num(); ++PadIndex)
	{
		const FDSGrayboxPad& Pad = Pads[PadIndex];
		const FVector2D Half = Pad.SizeMeters * 0.5f;
		// Ground pads: the pole stands just outside the edge. Raised pads: on the rail, just inside.
		const float Out = Pad.bEdgeRails ? -Pad.RailThicknessMeters * 0.5f : LampClearanceMeters + LampPoleWidthMeters * 0.5f;
		struct FEdge { FVector2D From; FVector2D To; FVector2D Outward; };
		const FEdge Edges[4] = {
			{ FVector2D(-Half.X, -Half.Y), FVector2D( Half.X, -Half.Y), FVector2D( 0.0f, -1.0f) },
			{ FVector2D( Half.X, -Half.Y), FVector2D( Half.X,  Half.Y), FVector2D( 1.0f,  0.0f) },
			{ FVector2D( Half.X,  Half.Y), FVector2D(-Half.X,  Half.Y), FVector2D( 0.0f,  1.0f) },
			{ FVector2D(-Half.X,  Half.Y), FVector2D(-Half.X, -Half.Y), FVector2D(-1.0f,  0.0f) },
		};
		for (const FEdge& Edge : Edges)
		{
			const float Length = FVector2D::Distance(Edge.From, Edge.To);
			const int32 Count = FMath::FloorToInt(Length / PadLampSpacingMeters);
			if (Count < 1)
			{
				continue;
			}
			// Even spacing with half a gap at each corner, so corners stay clear for road entries.
			const float Gap = Length / Count;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const FVector2D OnEdge = FMath::Lerp(Edge.From, Edge.To, (Gap * (Index + 0.5f)) / Length);
				const FVector2D Base2D = FVector2D(Pad.CenterMeters.X, Pad.CenterMeters.Y) + OnEdge + Edge.Outward * Out;
				const FVector Base(Base2D.X, Base2D.Y, Pad.CenterMeters.Z);
				if (IsLampBlocked(Base, INDEX_NONE, Pad.bEdgeRails ? PadIndex : INDEX_NONE))
				{
					continue;
				}
				const FVector Outward(Edge.Outward.X, Edge.Outward.Y, 0.0f);
				FDSLampPlacement Lamp;
				Lamp.BaseMeters = Base;
				Lamp.HeadMeters = Base + FVector(0.0f, 0.0f, LampHeightMeters) - Outward * LampReachMeters;
				Lamp.Yaw = FMath::RadiansToDegrees(FMath::Atan2(Outward.Y, Outward.X));
				OutLamps.Add(Lamp);
			}
		}
	}
}

void ADSGrayboxBuilder::AddLamps()
{
	TArray<FDSLampPlacement> Lamps;
	ComputeLamps(Lamps);

	constexpr float HeadThickness = 0.18f;
	constexpr float HeadWidth = 0.5f;
	for (const FDSLampPlacement& Lamp : Lamps)
	{
		const FVector PoleCenter = Lamp.BaseMeters + FVector(0.0f, 0.0f, LampHeightMeters * 0.5f);
		AddPart(EDSGrayboxPart::LampPole, PoleCenter, FVector(LampPoleWidthMeters, LampPoleWidthMeters, LampHeightMeters), FRotator::ZeroRotator);

		// The head runs from the pole top out over the road. Yaw lines its X up with the road normal.
		const FVector PoleTop = Lamp.BaseMeters + FVector(0.0f, 0.0f, LampHeightMeters);
		const FVector HeadCenter = (Lamp.HeadMeters + PoleTop) * 0.5f;
		const float HeadLength = LampReachMeters + LampPoleWidthMeters;
		AddPart(EDSGrayboxPart::LampHead, HeadCenter, FVector(HeadLength, HeadWidth, HeadThickness), FRotator(0.0f, Lamp.Yaw, 0.0f));
	}
}

void ADSGrayboxBuilder::AppendLampLightWorldPoints(TArray<FVector>& OutWorldPoints) const
{
	TArray<FDSLampPlacement> Lamps;
	ComputeLamps(Lamps);

	const FTransform& ToWorld = GetActorTransform();
	for (const FDSLampPlacement& Lamp : Lamps)
	{
		// Just under the head, so the spot light is not inside the mesh.
		const FVector LocalMeters = Lamp.HeadMeters - FVector(0.0f, 0.0f, 0.3f);
		OutWorldPoints.Add(ToWorld.TransformPosition(LocalMeters * DSGraybox::CentimetersPerMeter));
	}
}

void ADSGrayboxBuilder::AddNeon()
{
	const float T = NeonThicknessMeters;
	if (T <= 0.0f)
	{
		return;
	}

	if (bBuildingNeon)
	{
		for (const FDSGrayboxBox& Box : Boxes)
		{
			if (Box.Part != EDSGrayboxPart::Building)
			{
				continue;
			}
			const FVector Half = Box.SizeMeters * 0.5f;
			const float Z = Half.Z - FMath::Min(NeonBelowRoofMeters, Half.Z);
			const float OutX = Half.X + T * 0.5f;
			const float OutY = Half.Y + T * 0.5f;
			// Offsets in the box frame, then rotated with the box.
			const FVector Offsets[4] = { FVector(0.0f, OutY, Z), FVector(0.0f, -OutY, Z), FVector(OutX, 0.0f, Z), FVector(-OutX, 0.0f, Z) };
			const FVector Sizes[4] = {
				FVector(Box.SizeMeters.X + T * 2.0f, T, T), FVector(Box.SizeMeters.X + T * 2.0f, T, T),
				FVector(T, Box.SizeMeters.Y, T), FVector(T, Box.SizeMeters.Y, T) };
			for (int32 Side = 0; Side < 4; ++Side)
			{
				AddPart(EDSGrayboxPart::Neon, Box.CenterMeters + Box.Rotation.RotateVector(Offsets[Side]), Sizes[Side], Box.Rotation);
				if (bBuildingBaseNeon)
				{
					// Same strip at the foot of the wall, a hand above the ground.
					const FVector BaseOffset(Offsets[Side].X, Offsets[Side].Y, -Half.Z + BaseNeonHeightMeters);
					AddPart(EDSGrayboxPart::Neon, Box.CenterMeters + Box.Rotation.RotateVector(BaseOffset), Sizes[Side], Box.Rotation);
				}
			}
		}
	}

	if (bYardNeon)
	{
		constexpr float GroundGapMeters = 0.6f;
		for (const FDSGrayboxYard& Yard : Yards)
		{
			const float Z = Yard.BottomZMeters + T * 0.5f + 0.02f;
			const float OutX = Yard.SizeMeters.X * 0.5f + GroundGapMeters + T * 0.5f;
			const float OutY = Yard.SizeMeters.Y * 0.5f + GroundGapMeters + T * 0.5f;
			const FVector Center(Yard.OriginMeters.X, Yard.OriginMeters.Y, Z);
			AddPart(EDSGrayboxPart::Neon, Center + FVector(0.0f, OutY, 0.0f), FVector(OutX * 2.0f + T, T, T), FRotator::ZeroRotator);
			AddPart(EDSGrayboxPart::Neon, Center - FVector(0.0f, OutY, 0.0f), FVector(OutX * 2.0f + T, T, T), FRotator::ZeroRotator);
			AddPart(EDSGrayboxPart::Neon, Center + FVector(OutX, 0.0f, 0.0f), FVector(T, OutY * 2.0f, T), FRotator::ZeroRotator);
			AddPart(EDSGrayboxPart::Neon, Center - FVector(OutX, 0.0f, 0.0f), FVector(T, OutY * 2.0f, T), FRotator::ZeroRotator);
		}
	}
}

void ADSGrayboxBuilder::AddFacades()
{
	if (!bFacadeDetail)
	{
		return;
	}

	constexpr float WindowDepth = 0.06f;
	constexpr float DoorDepth = 0.12f;
	constexpr float DoorLampLength = 1.4f;
	constexpr float DoorLampHeight = 0.15f;
	constexpr float DoorLampDepth = 0.5f;

	int32 BuildingIndex = 0;
	for (const FDSGrayboxBox& Box : Boxes)
	{
		if (Box.Part != EDSGrayboxPart::Building)
		{
			continue;
		}
		++BuildingIndex;

		const FVector Half = Box.SizeMeters * 0.5f;
		const float Bottom = -Half.Z;

		// Faces in the box frame: 0 +Y and 1 -Y run along X; 2 +X and 3 -X run along Y.
		for (int32 Face = 0; Face < 4; ++Face)
		{
			const bool bAlongX = Face < 2;
			const float Sign = (Face % 2 == 0) ? 1.0f : -1.0f;
			const float Length = bAlongX ? Box.SizeMeters.X : Box.SizeMeters.Y;
			const float HalfDepth = bAlongX ? Half.Y : Half.X;

			// Places a box on this face. Along is the position along the wall, Up is from the building bottom,
			// Out is how far it stands off the wall.
			auto AddOnFace = [&](EDSGrayboxPart Part, float Along, float Up, float Width, float Height, float Out)
			{
				const float Normal = Sign * (HalfDepth + Out * 0.5f);
				const FVector Local = bAlongX
					? FVector(Along, Normal, Bottom + Up)
					: FVector(Normal, Along, Bottom + Up);
				const FVector Size = bAlongX ? FVector(Width, Out, Height) : FVector(Out, Width, Height);
				AddPart(Part, Box.CenterMeters + Box.Rotation.RotateVector(Local), Size, Box.Rotation);
			};

			const int32 Bays = FMath::Max(1, FMath::RoundToInt(Length / FMath::Max(PilasterSpacingMeters, 1.0f)));
			const float BayLength = Length / static_cast<float>(Bays);

			// Pilasters at both corners and between bays, full height.
			for (int32 Index = 0; Index <= Bays; ++Index)
			{
				const float Along = -Length * 0.5f + BayLength * static_cast<float>(Index);
				AddOnFace(EDSGrayboxPart::Building, Along, Half.Z, PilasterWidthMeters, Box.SizeMeters.Z, PilasterDepthMeters);
			}

			const bool bDoors = Length >= DoorMinWallMeters && DoorWidthMeters < BayLength - PilasterWidthMeters;
			const int32 Windows = FMath::Max(1, FMath::FloorToInt((BayLength - PilasterWidthMeters - 1.0f) / FMath::Max(WindowPitchMeters, 0.5f)));
			for (int32 Bay = 0; Bay < Bays; ++Bay)
			{
				const float BayCenter = -Length * 0.5f + BayLength * (static_cast<float>(Bay) + 0.5f);

				if (bDoors && Bay % 2 == 1 && DoorHeightMeters < Box.SizeMeters.Z)
				{
					AddOnFace(EDSGrayboxPart::Curb, BayCenter, DoorHeightMeters * 0.5f, DoorWidthMeters, DoorHeightMeters, DoorDepth);
					AddOnFace(EDSGrayboxPart::LampHead, BayCenter, DoorHeightMeters + 0.6f, DoorLampLength, DoorLampHeight, DoorLampDepth);
				}

				for (int32 Row = 0; Row < WindowRowHeightsMeters.Num(); ++Row)
				{
					const float Up = WindowRowHeightsMeters[Row];
					if (Up + WindowHeightMeters * 0.5f > Box.SizeMeters.Z - NeonBelowRoofMeters)
					{
						continue;
					}
					for (int32 Slot = 0; Slot < Windows; ++Slot)
					{
						// Fixed pattern so the same windows are lit every play.
						const uint32 Hash = HashCombine(HashCombine(GetTypeHash(BuildingIndex), GetTypeHash(Face * 131 + Row)), GetTypeHash(Bay * 977 + Slot));
						if (static_cast<float>(Hash % 1000u) >= WindowLitFraction * 1000.0f)
						{
							continue;
						}
						const float Along = BayCenter + (static_cast<float>(Slot) - static_cast<float>(Windows - 1) * 0.5f) * WindowPitchMeters;
						AddOnFace(EDSGrayboxPart::Window, Along, Up, WindowWidthMeters, WindowHeightMeters, WindowDepth);
					}
				}
			}
		}
	}
}

void ADSGrayboxBuilder::AddSupports()
{
	if (!bSupportPillars)
	{
		return;
	}

	const float Width = PillarWidthMeters;
	auto AddPillar = [this, Width](const FVector& TopMeters, float UndersideZ, int32 OwnRoadIndex)
	{
		const float Height = UndersideZ;
		if (Height < PillarMinHeightMeters)
		{
			return;
		}
		// Do not drop a pillar onto a ground-level road, pad, building, or yard.
		if (IsLampBlocked(FVector(TopMeters.X, TopMeters.Y, 0.0f), OwnRoadIndex))
		{
			return;
		}
		AddPart(EDSGrayboxPart::Pillar, FVector(TopMeters.X, TopMeters.Y, Height * 0.5f), FVector(Width, Width, Height), FRotator::ZeroRotator);
	};

	for (int32 RoadIndex = 0; RoadIndex < Roads.Num(); ++RoadIndex)
	{
		const FDSGrayboxRoad& Road = Roads[RoadIndex];
		const FVector Delta = Road.EndMeters - Road.StartMeters;
		const float Length2D = FVector2D(Delta.X, Delta.Y).Size();
		if (Length2D < KINDA_SMALL_NUMBER || FMath::Max(Road.StartMeters.Z, Road.EndMeters.Z) < PillarMinHeightMeters)
		{
			continue;
		}
		for (float Distance = PillarSpacingMeters * 0.5f; Distance < Length2D; Distance += PillarSpacingMeters)
		{
			const FVector Point = Road.StartMeters + Delta * (Distance / Length2D);
			AddPillar(Point, Point.Z - Road.ThicknessMeters, RoadIndex);
		}
	}

	for (const FDSGrayboxPad& Pad : Pads)
	{
		const float Underside = Pad.CenterMeters.Z - Pad.ThicknessMeters;
		if (Underside < PillarMinHeightMeters)
		{
			continue;
		}
		const float InX = FMath::Max(Pad.SizeMeters.X * 0.5f - PadPillarInsetMeters, 0.0f);
		const float InY = FMath::Max(Pad.SizeMeters.Y * 0.5f - PadPillarInsetMeters, 0.0f);
		const FVector Corners[5] = {
			Pad.CenterMeters + FVector(InX, InY, 0.0f), Pad.CenterMeters + FVector(-InX, InY, 0.0f),
			Pad.CenterMeters + FVector(InX, -InY, 0.0f), Pad.CenterMeters + FVector(-InX, -InY, 0.0f),
			Pad.CenterMeters };
		for (const FVector& Corner : Corners)
		{
			AddPillar(Corner, Underside, INDEX_NONE);
		}
	}
}

const UDSDistrictDressing& ADSGrayboxBuilder::ResolveDressing() const
{
	return Dressing != nullptr ? *Dressing : *GetDefault<UDSDistrictDressing>();
}

const TArray<FDSPartBox>& ADSGrayboxBuilder::GetPartBoxes(EDSGrayboxPart Part) const
{
	static const TArray<FDSPartBox> Empty;
	const int32 Index = PartIndex(Part);
	return PartBoxes.IsValidIndex(Index) ? PartBoxes[Index] : Empty;
}

UInstancedStaticMeshComponent* ADSGrayboxBuilder::GetPartMesh(EDSGrayboxPart Part) const
{
	const int32 Index = PartIndex(Part);
	return PartMeshes.IsValidIndex(Index) ? PartMeshes[Index].Get() : nullptr;
}

bool ADSGrayboxBuilder::FindNearestRoadPoint(const FVector& FromWorld, FVector& OutPoint, FVector& OutDirection) const
{
	const FTransform ToWorld = GetActorTransform();
	float BestDistSq = TNumericLimits<float>::Max();
	bool bFound = false;
	for (const FDSGrayboxRoad& Road : Roads)
	{
		const FVector Start = ToWorld.TransformPosition(Road.StartMeters * DSGraybox::CentimetersPerMeter);
		const FVector End = ToWorld.TransformPosition(Road.EndMeters * DSGraybox::CentimetersPerMeter);
		if (Start.Equals(End, 1.0f))
		{
			continue;
		}
		const FVector Point = FMath::ClosestPointOnSegment(FromWorld, Start, End);
		const float DistSq = FVector::DistSquared(FromWorld, Point);
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			OutPoint = Point;
			OutDirection = End - Start;
			bFound = true;
		}
	}
	return bFound;
}

void ADSGrayboxBuilder::GetLampPlacements(TArray<FDSLampPlacement>& OutLamps) const
{
	ComputeLamps(OutLamps);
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
	case EDSGrayboxPart::Neon: return NeonColor;
	case EDSGrayboxPart::LampPole: return LampPoleColor;
	case EDSGrayboxPart::LampHead: return LampHeadColor;
	case EDSGrayboxPart::Window: return WindowColor;
	case EDSGrayboxPart::Barrier: return CurbColor;
	case EDSGrayboxPart::Pillar: return CurbColor;
	case EDSGrayboxPart::Skyline: return SkylineColor;
	default: return RoadColor;
	}
}

int32 ADSGrayboxBuilder::PartIndex(EDSGrayboxPart Part)
{
	return static_cast<int32>(Part);
}

void ADSGrayboxBuilder::AddCurbs()
{
	if (!bRoadCurbs || CurbHeightMeters <= 0.0f || CurbWidthMeters <= 0.0f)
	{
		return;
	}
	constexpr float GroundLevelMeters = 0.5f;
	const float Step = FMath::Max(CurbSampleMeters, 0.5f);
	for (int32 RoadIndex = 0; RoadIndex < Roads.Num(); ++RoadIndex)
	{
		const FDSGrayboxRoad& Road = Roads[RoadIndex];
		if (Road.bGuardRails || FMath::Abs(Road.StartMeters.Z) > GroundLevelMeters || FMath::Abs(Road.EndMeters.Z) > GroundLevelMeters)
		{
			continue;
		}
		const FVector Delta = Road.EndMeters - Road.StartMeters;
		const float Length = FVector2D(Delta.X, Delta.Y).Size();
		if (Length < Step)
		{
			continue;
		}
		const FVector Dir(Delta.X / Length, Delta.Y / Length, 0.0f);
		const FVector Right(-Dir.Y, Dir.X, 0.0f);
		const float Offset = Road.WidthMeters * 0.5f + CurbWidthMeters * 0.5f;
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
		const float SurfaceZ = (Road.StartMeters.Z + Road.EndMeters.Z) * 0.5f;
		const int32 Samples = FMath::FloorToInt(Length / Step) + 1;

		for (int32 SideIndex = 0; SideIndex < 2; ++SideIndex)
		{
			const float Side = SideIndex == 0 ? 1.0f : -1.0f;
			// Runs of unblocked samples become one curb box each.
			int32 RunStart = INDEX_NONE;
			auto Flush = [&](int32 RunEnd)
			{
				if (RunStart != INDEX_NONE && RunEnd > RunStart)
				{
					const float From = RunStart * Step;
					const float To = FMath::Min(RunEnd * Step, Length);
					const FVector Mid = Road.StartMeters + Dir * ((From + To) * 0.5f) + Right * (Side * Offset);
					AddPart(EDSGrayboxPart::Curb, FVector(Mid.X, Mid.Y, SurfaceZ + CurbHeightMeters * 0.5f),
						FVector(To - From, CurbWidthMeters, CurbHeightMeters), FRotator(0.0f, Yaw, 0.0f));
				}
				RunStart = INDEX_NONE;
			};
			for (int32 Sample = 0; Sample < Samples; ++Sample)
			{
				const FVector Point = Road.StartMeters + Dir * (Sample * Step) + Right * (Side * Offset);
				const bool bBlocked = IsLampBlocked(FVector(Point.X, Point.Y, SurfaceZ), RoadIndex);
				if (!bBlocked && RunStart == INDEX_NONE)
				{
					RunStart = Sample;
				}
				else if (bBlocked && RunStart != INDEX_NONE)
				{
					Flush(Sample - 1);
				}
			}
			Flush(Samples - 1);
		}
	}
}

void ADSGrayboxBuilder::AddSkyline()
{
	if (!bSkyline || SkylineCards <= 0)
	{
		return;
	}
	constexpr float CardDepthMeters = 6.0f;
	constexpr float WindowDepthMeters = 0.2f;
	constexpr float GroundFloorMeters = 3.0f;
	int32 Placed = 0;
	for (int32 Try = 0; Try < SkylineCards * 4 && Placed < SkylineCards; ++Try)
	{
		auto Unit = [Try](uint32 Salt)
		{
			return static_cast<float>(HashCombine(GetTypeHash(Try * 7919 + 13), GetTypeHash(Salt)) % 10000u) / 10000.0f;
		};
		const float Angle = Unit(1) * 2.0f * UE_PI;
		const FVector Out(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
		if (Out.Y < SkylineMinDirectionY)
		{
			continue;
		}
		const float Radius = FMath::Lerp(SkylineMinRadiusMeters, SkylineMaxRadiusMeters, Unit(2));
		const float Width = FMath::Lerp(SkylineWidthMeters.X, SkylineWidthMeters.Y, Unit(3));
		const float Height = FMath::Lerp(SkylineHeightMeters.X, SkylineHeightMeters.Y, Unit(4) * Unit(5));
		// Card X runs along the horizon. With yaw = angle + 90, local +Y points back at the district.
		const FRotator Rotation(0.0f, FMath::RadiansToDegrees(Angle) + 90.0f, 0.0f);
		const FVector Center = Out * Radius + FVector(0.0f, 0.0f, Height * 0.5f);
		AddPart(EDSGrayboxPart::Skyline, Center, FVector(Width, CardDepthMeters, Height), Rotation);
		++Placed;

		const int32 Cols = FMath::FloorToInt(Width / FMath::Max(SkylineWindowPitchMeters.X, 0.5f));
		const int32 Rows = FMath::FloorToInt((Height - GroundFloorMeters - 1.0f) / FMath::Max(SkylineWindowPitchMeters.Y, 0.5f));
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			for (int32 Col = 0; Col < Cols; ++Col)
			{
				const uint32 Hash = HashCombine(GetTypeHash(Try), GetTypeHash(Row * 997 + Col));
				if (static_cast<float>(Hash % 1000u) >= SkylineWindowLitFraction * 1000.0f)
				{
					continue;
				}
				const FVector Local(
					-Width * 0.5f + (Col + 0.5f) * Width / Cols,
					CardDepthMeters * 0.5f + WindowDepthMeters * 0.5f,
					-Height * 0.5f + GroundFloorMeters + (Row + 0.5f) * SkylineWindowPitchMeters.Y);
				AddPart(EDSGrayboxPart::Window, Center + Rotation.RotateVector(Local),
					FVector(SkylineWindowMeters.X, WindowDepthMeters, SkylineWindowMeters.Y), Rotation);
			}
		}
	}
}

void ADSGrayboxBuilder::AddSignFrames()
{
	const float T = NeonThicknessMeters;
	if (T <= 0.0f)
	{
		return;
	}
	for (const FDSGrayboxSign& Sign : Signs)
	{
		if (!Sign.bFrame || Sign.Text.IsEmpty())
		{
			continue;
		}
		const float HalfW = Sign.Text.Len() * Sign.LetterHeightMeters * SignLetterWidthFactor * 0.5f + SignFramePaddingMeters;
		const float HalfH = Sign.LetterHeightMeters * 0.5f + SignFramePaddingMeters;
		const FRotator Rotation(0.0f, Sign.Yaw, 0.0f);
		// The frame lies in the sign's local YZ plane, just behind the text.
		const FVector Back(-0.05f, 0.0f, 0.0f);
		const FVector Offsets[4] = { FVector(0.0f, 0.0f, HalfH), FVector(0.0f, 0.0f, -HalfH), FVector(0.0f, HalfW, 0.0f), FVector(0.0f, -HalfW, 0.0f) };
		const FVector Sizes[4] = { FVector(T, HalfW * 2.0f + T, T), FVector(T, HalfW * 2.0f + T, T), FVector(T, T, HalfH * 2.0f), FVector(T, T, HalfH * 2.0f) };
		for (int32 Side = 0; Side < 4; ++Side)
		{
			AddPart(EDSGrayboxPart::Neon, Sign.LocationMeters + Rotation.RotateVector(Back + Offsets[Side]), Sizes[Side], Rotation);
		}
	}
}

void ADSGrayboxBuilder::RefreshSigns()
{
	for (UTextRenderComponent* Text : SignTexts)
	{
		if (Text != nullptr)
		{
			Text->DestroyComponent();
		}
	}
	SignTexts.Empty();

	UMaterialInterface* Material = SignMaterial.IsNull() ? nullptr : SignMaterial.LoadSynchronous();
	UFont* Font = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField"));
	for (const FDSGrayboxSign& Sign : Signs)
	{
		if (Sign.Text.IsEmpty())
		{
			continue;
		}
		UTextRenderComponent* Text = NewObject<UTextRenderComponent>(this, NAME_None, RF_Transient);
		if (Text == nullptr)
		{
			continue;
		}
		Text->SetMobility(EComponentMobility::Movable);
		Text->SetupAttachment(Root);
		Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Text->SetCastShadow(false);
		if (Font != nullptr)
		{
			Text->SetFont(Font);
		}
		if (Material != nullptr)
		{
			Text->SetTextMaterial(Material);
		}
		Text->SetText(FText::FromString(Sign.Text));
		Text->SetWorldSize(Sign.LetterHeightMeters * DSGraybox::CentimetersPerMeter);
		Text->SetHorizontalAlignment(EHTA_Center);
		Text->SetVerticalAlignment(EVRTA_TextCenter);
		Text->SetTextRenderColor(Sign.Color.ToFColor(true));
		Text->SetRelativeLocationAndRotation(Sign.LocationMeters * DSGraybox::CentimetersPerMeter, FRotator(0.0f, Sign.Yaw, 0.0f));
		Text->RegisterComponent();
		SignTexts.Add(Text);
	}
}

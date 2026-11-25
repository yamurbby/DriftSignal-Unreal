// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DSDriftComponent.h"
#include "GameFramework/Actor.h"
#include "DSGrayboxBuilder.generated.h"

class ADSSignalZone;
class UDSDistrictDresser;
class UDSDistrictDressing;
class UDSSignalScanSettings;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UTextRenderComponent;
class USoundBase;

/** Which instanced mesh a box uses. Water, Neon, LampHead, and Window have no collision. Everything else blocks.
 * Barrier is the pier edge and Pillar the hill supports, so the dresser can replace them on their own. */
UENUM(BlueprintType)
enum class EDSGrayboxPart : uint8
{
	Ground,
	Water,
	Road,
	Curb,
	Building,
	Container,
	Rail,
	Marker,
	Summit,
	Neon,
	LampPole,
	LampHead,
	Window,
	Barrier,
	Pillar,
	Skyline
};

/** One box. Center is the middle of the cube. Sizes are full extents, in meters. */
USTRUCT(BlueprintType)
struct FDSGrayboxBox
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FString Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FVector CenterMeters = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FVector SizeMeters = FVector(1.0f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FRotator Rotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	EDSGrayboxPart Part = EDSGrayboxPart::Building;
};

/**
 * A road or slope from Start to End. Z is the driving surface, in meters.
 * The mesh is a rotated cube of Width and Thickness. Guard rails sit on both edges when enabled.
 */
USTRUCT(BlueprintType)
struct FDSGrayboxRoad
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FString Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FVector StartMeters = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FVector EndMeters = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout", meta=(ClampMin="1.0"))
	float WidthMeters = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout", meta=(ClampMin="0.05"))
	float ThicknessMeters = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	bool bGuardRails = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout", meta=(ClampMin="0.0"))
	float RailHeightMeters = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout", meta=(ClampMin="0.05"))
	float RailThicknessMeters = 0.3f;
};

/**
 * A flat rectangle to drift on. CenterMeters.Z is the driving surface.
 * With edge rails on, every edge gets a rail except where a road's start or end sits on that edge
 * at the pad height. The gap there is that road's width.
 */
USTRUCT(BlueprintType)
struct FDSGrayboxPad
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FString Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FVector CenterMeters = FVector::ZeroVector;

	/** Full X and Y size, meters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FVector2D SizeMeters = FVector2D(80.0f, 80.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout", meta=(ClampMin="0.01"))
	float ThicknessMeters = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	EDSGrayboxPart Part = EDSGrayboxPart::Road;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	bool bEdgeRails = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout", meta=(ClampMin="0.0"))
	float RailHeightMeters = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout", meta=(ClampMin="0.05"))
	float RailThicknessMeters = 0.3f;
};

/** Fills an area with container stacks. Boxes are instanced; this is the row recipe, not one entry per box. */
USTRUCT(BlueprintType)
struct FDSGrayboxYard
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FString Label;

	/** Center of the yard on the ground, meters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FVector OriginMeters = FVector::ZeroVector;

	/** Usable yard size. X is the long side of each container. Z is unused. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FVector SizeMeters = FVector(100.0f, 60.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	FVector BoxMeters = FVector(12.0f, 2.5f, 2.6f);

	/** Clear gap between rows, meters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout", meta=(ClampMin="0.0"))
	float AlleyMeters = 6.0f;

	/** Clear gap between containers in a row, meters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout", meta=(ClampMin="0.0"))
	float GapAlongRowMeters = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout", meta=(ClampMin="1"))
	int32 MinStack = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout", meta=(ClampMin="1"))
	int32 MaxStack = 3;

	/** Bottom of the first container, meters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	float BottomZMeters = 0.0f;
};

/** A radio spot. BeginPlay spawns a signal zone here. Radius is meters. */
USTRUCT(BlueprintType)
struct FDSGrayboxSignal
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Signal")
	FString Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Signal")
	FVector LocationMeters = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Signal", meta=(ClampMin="1.0"))
	float RadiusMeters = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Signal")
	EDSDriftBand RequiredBand = EDSDriftBand::Mid;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Signal", meta=(ClampMin="0.0"))
	float LockSeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Signal")
	bool bIsLastTransmission = false;

	/** Shown on the ending screen. Only the last transmission uses it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Signal", meta=(MultiLine=true))
	FText TransmissionText;

	/** Plays once when this signal locks (UDSSignalData::LockFragment). Empty: no fragment. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Signal")
	TSoftObjectPtr<USoundBase> LockFragment;
};

/** A neon text sign. The text faces the sign's +X (Yaw turns it). Meters, builder-local. */
USTRUCT(BlueprintType)
struct FDSGrayboxSign
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sign")
	FString Text;

	/** Center of the text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sign")
	FVector LocationMeters = FVector::ZeroVector;

	/** Direction the text faces, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sign")
	float Yaw = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sign", meta=(ClampMin="0.1"))
	float LetterHeightMeters = 2.0f;

	/** Mostly electric blue. Pink/violet sometimes. Salmon/peach rarely and never near a signal. Never signal orange. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sign")
	FLinearColor Color = FLinearColor(0.20f, 0.62f, 1.0f);

	/** Thin blue neon frame around the text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sign")
	bool bFrame = true;
};

/** One box the builder placed, in builder-local meters. The dresser reads these. */
struct FDSPartBox
{
	FVector CenterMeters = FVector::ZeroVector;
	FVector SizeMeters = FVector::OneVector;
	FRotator Rotation = FRotator::ZeroRotator;
};

/** One street lamp: foot of the pole and the point under the head, builder-local meters. */
struct FDSLampPlacement
{
	FVector BaseMeters = FVector::ZeroVector;
	FVector HeadMeters = FVector::ZeroVector;
	float Yaw = 0.0f;
};

/**
 * Builds the M3 district from boxes and roads. OnConstruction fills the editor view.
 * BeginPlay fills it again so a cooked or freshly loaded level matches the arrays.
 */
UCLASS()
class ADSGrayboxBuilder : public AActor
{
	GENERATED_BODY()

public:

	ADSGrayboxBuilder();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
	TArray<FDSGrayboxBox> Boxes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
	TArray<FDSGrayboxRoad> Roads;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
	TArray<FDSGrayboxYard> Yards;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
	TArray<FDSGrayboxPad> Pads;

	/** How far a road end may sit from a pad edge or height and still cut a gap in its rail. Meters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout", meta=(ClampMin="0.0"))
	float PadEdgeToleranceMeters = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	TArray<FDSGrayboxSignal> Signals;

	/** Antenna, scan reveal, and colors for every spawned zone. Empty: UDSSignalScanSettings class defaults. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	TSoftObjectPtr<UDSSignalScanSettings> ScanSettings;

	// Neon signs

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signs")
	TArray<FDSGrayboxSign> Signs;

	/** Unlit masked text material with a font parameter; the sign color comes in as vertex color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signs")
	TSoftObjectPtr<UMaterialInterface> SignMaterial;

	/** Gap between the text and its frame. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signs", meta=(ClampMin="0.0"))
	float SignFramePaddingMeters = 0.6f;

	/** Text width per letter as a fraction of letter height, used only to size frames. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signs", meta=(ClampMin="0.1"))
	float SignLetterWidthFactor = 0.62f;

	// Curbs

	/** Raised curbs along both edges of every ground-level road, broken at pads, junctions, buildings, and yards. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Curbs")
	bool bRoadCurbs = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Curbs", meta=(ClampMin="0.02"))
	float CurbHeightMeters = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Curbs", meta=(ClampMin="0.05"))
	float CurbWidthMeters = 0.35f;

	/** Sample step along the road when finding where a curb may run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Curbs", meta=(ClampMin="0.5"))
	float CurbSampleMeters = 2.0f;

	// Skyline

	/** Flat building cards with lit windows on the horizon. No collision. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skyline")
	bool bSkyline = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skyline", meta=(ClampMin="0"))
	int32 SkylineCards = 70;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skyline", meta=(ClampMin="100.0"))
	float SkylineMinRadiusMeters = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skyline", meta=(ClampMin="100.0"))
	float SkylineMaxRadiusMeters = 1700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skyline")
	FVector2D SkylineWidthMeters = FVector2D(30.0f, 90.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skyline")
	FVector2D SkylineHeightMeters = FVector2D(25.0f, 110.0f);

	/** Directions whose Y (north) component is below this are left open, so the sea side has no skyline. -1 keeps all. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skyline", meta=(ClampMin="-1.0", ClampMax="1.0"))
	float SkylineMinDirectionY = -0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skyline")
	FLinearColor SkylineColor = FLinearColor(0.012f, 0.013f, 0.02f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skyline", meta=(ClampMin="0.0", ClampMax="1.0"))
	float SkylineWindowLitFraction = 0.12f;

	/** Window size and grid pitch (width, height). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skyline")
	FVector2D SkylineWindowMeters = FVector2D(2.5f, 1.6f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skyline")
	FVector2D SkylineWindowPitchMeters = FVector2D(5.0f, 4.0f);

	/** BeginPlay warns for any signal whose ring is not inside one pad with this much room to each edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal", meta=(ClampMin="0.0"))
	float SignalPadMarginMeters = 10.0f;

	// Night palette: dark purple ground, cool gray concrete, electric blue light. Orange is for signals only.

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor GroundColor = FLinearColor(0.030f, 0.022f, 0.045f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor WaterColor = FLinearColor(0.010f, 0.012f, 0.035f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor RoadColor = FLinearColor(0.045f, 0.040f, 0.060f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor CurbColor = FLinearColor(0.12f, 0.11f, 0.14f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor BuildingColor = FLinearColor(0.075f, 0.068f, 0.100f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor ContainerColor = FLinearColor(0.055f, 0.075f, 0.120f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor RailColor = FLinearColor(0.14f, 0.14f, 0.17f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor MarkerColor = FLinearColor(0.10f, 0.35f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor SummitColor = FLinearColor(0.085f, 0.070f, 0.100f);

	/** Sets the "Roughness" scalar on M_DS_WetAsphalt for the big ground plane. Higher is drier, less mirror. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look", meta=(ClampMin="0.0", ClampMax="1.0"))
	float GroundRoughness = 0.6f;

	/** Sets the "Roughness" scalar on M_DS_WetAsphalt for roads and pads. Low reads wet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look", meta=(ClampMin="0.0", ClampMax="1.0"))
	float RoadRoughness = 0.18f;

	/** Sets the "Roughness" scalar on the sea (M_DS_Water, or the wet asphalt fallback). Low reflects the city. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look", meta=(ClampMin="0.0", ClampMax="1.0"))
	float WaterRoughness = 0.06f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor LampPoleColor = FLinearColor(0.09f, 0.09f, 0.11f);

	/** Electric blue. Multiplied by NeonBrightness when M_DS_Neon exists (emissive). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor NeonColor = FLinearColor(0.05f, 0.38f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look", meta=(ClampMin="0.0"))
	float NeonBrightness = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor LampHeadColor = FLinearColor(0.62f, 0.80f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look", meta=(ClampMin="0.0"))
	float LampHeadBrightness = 1.5f;

	/** Street lamps along every road, alternating sides. Lamps that would land on a pad, a road, a building, or a yard are skipped. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps")
	bool bStreetLamps = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps", meta=(ClampMin="5.0"))
	float LampSpacingMeters = 34.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps", meta=(ClampMin="2.0"))
	float LampHeightMeters = 7.5f;

	/** Gap between the road edge and the pole on roads without rails. Railed roads put the pole on the rail. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps", meta=(ClampMin="0.0"))
	float LampClearanceMeters = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps", meta=(ClampMin="0.0"))
	float LampReachMeters = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps", meta=(ClampMin="0.05"))
	float LampPoleWidthMeters = 0.25f;

	/** True: road lamps switch sides every step. False: every lamp on a road stands on the same side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps")
	bool bAlternateLampSides = true;

	/** Lamps along every pad edge, facing in, this far apart. 0 turns pad lamps off. Raised pads put them on the rail. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps", meta=(ClampMin="0.0"))
	float PadLampSpacingMeters = 0.0f;

	/** Thin blue strips just under each warehouse roof. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Neon")
	bool bBuildingNeon = true;

	/** A blue strip on the ground around each container yard. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Neon")
	bool bYardNeon = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Neon", meta=(ClampMin="0.0"))
	float NeonBelowRoofMeters = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Neon", meta=(ClampMin="0.02"))
	float NeonThicknessMeters = 0.18f;

	/** Pilasters, window bands, and loading doors on every Building box, so walls show their size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade")
	bool bFacadeDetail = true;

	/** Target gap between pilasters. Each wall is split into equal bays close to this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade", meta=(ClampMin="4.0"))
	float PilasterSpacingMeters = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade", meta=(ClampMin="0.1"))
	float PilasterWidthMeters = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade", meta=(ClampMin="0.05"))
	float PilasterDepthMeters = 0.35f;

	/** Window band centers, meters above the bottom of the building. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade")
	TArray<float> WindowRowHeightsMeters = { 6.5f, 9.5f };

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade", meta=(ClampMin="0.2"))
	float WindowWidthMeters = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade", meta=(ClampMin="0.2"))
	float WindowHeightMeters = 1.1f;

	/** Center to center along a bay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade", meta=(ClampMin="0.5"))
	float WindowPitchMeters = 4.5f;

	/** Share of windows that are lit. The pattern is fixed, not random per play. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade", meta=(ClampMin="0.0", ClampMax="1.0"))
	float WindowLitFraction = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade")
	FLinearColor WindowColor = FLinearColor(0.32f, 0.48f, 0.85f);

	/** Kept below NeonBrightness so roof strips stay the strongest line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade", meta=(ClampMin="0.0"))
	float WindowBrightness = 0.22f;

	/** A neon strip around the foot of every building, so walls and corners read in the dark. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Neon")
	bool bBuildingBaseNeon = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Neon", meta=(ClampMin="0.0"))
	float BaseNeonHeightMeters = 0.35f;

	/** Walls at least this long get a loading door in every other bay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade", meta=(ClampMin="0.0"))
	float DoorMinWallMeters = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade", meta=(ClampMin="1.0"))
	float DoorWidthMeters = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Facade", meta=(ClampMin="1.0"))
	float DoorHeightMeters = 4.5f;

	/** Concrete pillars under raised roads and raised pads. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Supports")
	bool bSupportPillars = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Supports", meta=(ClampMin="4.0"))
	float PillarSpacingMeters = 24.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Supports", meta=(ClampMin="0.2"))
	float PillarWidthMeters = 1.6f;

	/** A raised surface lower than this gets no pillar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Supports", meta=(ClampMin="0.0"))
	float PillarMinHeightMeters = 2.0f;

	/** How far pad pillars sit in from each pad corner. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Supports", meta=(ClampMin="0.0"))
	float PadPillarInsetMeters = 6.0f;

	/** World positions just under each lamp head, for ADSNightLook's light pool. Computed from the arrays, so it works before BeginPlay. */
	void AppendLampLightWorldPoints(TArray<FVector>& OutWorldPoints) const;

	/** Imported models and surfaces over the boxes. Empty uses UDSDistrictDressing class defaults. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dressing")
	TObjectPtr<UDSDistrictDressing> Dressing;

	/** Off shows the plain graybox. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dressing")
	bool bUseDressing = true;

	/** Boxes placed for one part during the last rebuild. */
	const TArray<FDSPartBox>& GetPartBoxes(EDSGrayboxPart Part) const;

	UInstancedStaticMeshComponent* GetPartMesh(EDSGrayboxPart Part) const;

	void GetLampPlacements(TArray<FDSLampPlacement>& OutLamps) const;

	/** Nearest point on any road's center line to FromWorld, in world space, and that road's direction. False when there are no roads. */
	bool FindNearestRoadPoint(const FVector& FromWorld, FVector& OutPoint, FVector& OutDirection) const;

protected:

	static constexpr int32 PartCount = 16;

	UPROPERTY(VisibleAnywhere, Category="Dressing")
	TObjectPtr<UDSDistrictDresser> Dresser;

	TArray<TArray<FDSPartBox>> PartBoxes;

	const UDSDistrictDressing& ResolveDressing() const;

	UPROPERTY(VisibleAnywhere, Category="Layout")
	TObjectPtr<USceneComponent> Root;

	// Rebuilt from the components by name. A map saved before a new part existed kept a shorter list,
	// which silently dropped that part, so this list is not saved and not trusted.
	UPROPERTY(VisibleAnywhere, Transient, Category="Layout")
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> PartMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> PartMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> SignalLabels;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> SignTexts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ADSSignalZone>> SpawnedZones;

	bool bSignalsSpawned = false;

	void ApplyDefaultLayout();
	void RebuildGeometry();
	void RefreshLabels();
	void RefreshSigns();
	void AddSignFrames();
	void AddCurbs();
	void AddSkyline();
	void SpawnSignals();
	void ExpandSavedSignalDefaults();
	bool EnsureMeshAndMaterials();
	void AddPart(EDSGrayboxPart Part, const FVector& CenterMeters, const FVector& SizeMeters, const FRotator& Rotation);
	void AddRoad(const FDSGrayboxRoad& Road);
	void AddYard(const FDSGrayboxYard& Yard);
	void AddPad(const FDSGrayboxPad& Pad);
	void WarnSignalsOffPads() const;
	void RefreshPartMeshList();
	void ComputeLamps(TArray<FDSLampPlacement>& OutLamps) const;
	bool IsLampBlocked(const FVector& PointMeters, int32 OwnRoadIndex, int32 OwnPadIndex = INDEX_NONE) const;
	void AddLamps();
	void AddNeon();
	void AddFacades();
	void AddSupports();
	static bool IsEmissivePart(EDSGrayboxPart Part);
	FLinearColor ColorFor(EDSGrayboxPart Part) const;
	static int32 PartIndex(EDSGrayboxPart Part);
};

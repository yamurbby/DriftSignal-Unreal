// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DSDriftComponent.h"
#include "GameFramework/Actor.h"
#include "DSGrayboxBuilder.generated.h"

class ADSSignalZone;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UTextRenderComponent;

/** Which instanced mesh a box uses. Water has no collision. Everything else blocks. */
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
	Summit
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

	/** BeginPlay warns for any signal whose ring is not inside one pad with this much room to each edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal", meta=(ClampMin="0.0"))
	float SignalPadMarginMeters = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor GroundColor = FLinearColor(0.08f, 0.08f, 0.09f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor WaterColor = FLinearColor(0.04f, 0.16f, 0.32f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor RoadColor = FLinearColor(0.14f, 0.14f, 0.15f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor CurbColor = FLinearColor(0.45f, 0.44f, 0.40f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor BuildingColor = FLinearColor(0.20f, 0.22f, 0.26f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor ContainerColor = FLinearColor(0.10f, 0.28f, 0.30f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor RailColor = FLinearColor(0.40f, 0.24f, 0.08f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor MarkerColor = FLinearColor(0.85f, 0.42f, 0.08f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look")
	FLinearColor SummitColor = FLinearColor(0.28f, 0.24f, 0.20f);

protected:

	static constexpr int32 PartCount = 9;

	UPROPERTY(VisibleAnywhere, Category="Layout")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category="Layout")
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> PartMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> PartMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> SignalLabels;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ADSSignalZone>> SpawnedZones;

	bool bSignalsSpawned = false;

	void ApplyDefaultLayout();
	void RebuildGeometry();
	void RefreshLabels();
	void SpawnSignals();
	void ExpandSavedSignalDefaults();
	bool EnsureMeshAndMaterials();
	void AddPart(EDSGrayboxPart Part, const FVector& CenterMeters, const FVector& SizeMeters, const FRotator& Rotation);
	void AddRoad(const FDSGrayboxRoad& Road);
	void AddYard(const FDSGrayboxYard& Yard);
	void AddPad(const FDSGrayboxPad& Pad);
	void WarnSignalsOffPads() const;
	FLinearColor ColorFor(EDSGrayboxPart Part) const;
	static int32 PartIndex(EDSGrayboxPart Part);
};

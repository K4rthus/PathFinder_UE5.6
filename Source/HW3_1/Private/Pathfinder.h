#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Pathfinder.generated.h"

USTRUCT(BlueprintType)
struct FCell
{
	GENERATED_BODY()
	
	int32 X;
	int32 Y;
	
	FVector WorldLocation;
	
	bool IsWalkable;
	
	float Cost;
	
	int32 PrevIndex;
	
	FCell()
		: X(0), Y(0), WorldLocation(FVector::ZeroVector), IsWalkable(true), Cost(FLT_MAX), PrevIndex(-1)
	{}
};

UCLASS()
class HW3_1_API APathfinder : public AActor
{
	GENERATED_BODY()
	
public:	
	APathfinder();

protected:
	virtual void BeginPlay() override;

public:	
	virtual void Tick(float DeltaTime) override;
	
	UPROPERTY(EditAnywhere, Category="Pathfinder")
	float CellSize = 100.0f;
	
	UPROPERTY(EditAnywhere, Category="Pathfinder")
	FVector GridMin = FVector(-400.0f, -800.0f, 0.0f);
	
	UPROPERTY(EditAnywhere, Category="Pathfinder")
	FVector GridMax = FVector(800.0f, 500.0f, 100.0f);
	
	UPROPERTY(EditAnywhere, Category="Pathfinder")
	AActor* StartPoint;
	
	UPROPERTY(EditAnywhere, Category="Pathfinder")
	AActor* EndPoint;
	
	UPROPERTY(EditAnywhere, Category="Pathfinder")
	float DebugDrawDuration = 10000.0f;
	
private:
	int32 NumCellsX;
	int32 NumCellsY;
	
	TArray<FCell> Cells;
	
	void BuildGrid();
	
	bool WorldToGrid(const FVector& WorldLocation, int32& GridX, int32& GridY) const;
	
	int32 GetIndex(int32 X, int32 Y) const;
	
	const FCell& GetCell(int32 X, int32 Y) const;
	FCell& GetCell(int32 X, int32 Y);
	
	bool IsValidCell(int32 X, int32 Y) const;
	
	void GetNeighbors(int32 X, int32 Y, TArray<int32>& OutNeighbors) const;
	
	TArray<int32> FindPathDijkstra(int32 StartInx, int32 EndInx);
	
	void VisualizePath(const TArray<int32>& PathIndices);
	
	void VisualizeProcess(const TArray<int32>& InOpenSet, const TArray<bool>& InVisited);
};

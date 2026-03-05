#include "Pathfinder.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "CollisionQueryParams.h"

APathfinder::APathfinder()
{
	PrimaryActorTick.bCanEverTick = false;
}

void APathfinder::BeginPlay()
{
	Super::BeginPlay();
	
	BuildGrid();
	
	if (!StartPoint || !EndPoint)
	{
		UE_LOG(LogTemp, Warning, TEXT("Pathfinder: StartPoint or EndPoint is null"));
		return;
	}
	
	int32 StartX, StartY, EndX, EndY;
	if (!WorldToGrid(StartPoint->GetActorLocation(), StartX, StartY) ||
		!WorldToGrid(EndPoint->GetActorLocation(), EndX, EndY))
	{
		UE_LOG(LogTemp, Warning, TEXT("Pathfinder: StartPoint or EndPoint is outside grid"));
		return;
	}
	
	int32 StartInx = GetIndex(StartX, StartY);
	int32 EndInx = GetIndex(EndX, EndY);
	if (!GetCell(StartX, StartY).IsWalkable || !GetCell(EndX, EndY).IsWalkable)
	{
		UE_LOG(LogTemp, Warning, TEXT("Pathfinder: StartPoint or EndPoint is inside a wall"));
		return;
	}
	
	TArray<int32> PathIndices = FindPathDijkstra(StartInx, EndInx);
	if (PathIndices.Num() > 0)
	{
		VisualizePath(PathIndices);
	} else
	{
		UE_LOG(LogTemp, Warning, TEXT("Pathfinder: No path found"));
	} 
}

void APathfinder::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void APathfinder::BuildGrid()
{
	NumCellsX = FMath::FloorToInt((GridMax.X - GridMin.X) / CellSize);
	NumCellsY = FMath::FloorToInt((GridMax.Y - GridMin.Y) / CellSize);
	
	Cells.Reserve(NumCellsX * NumCellsY);
	
	for (int32 Y = 0; Y < NumCellsY; Y++)
	{
		for (int32 X = 0; X < NumCellsX; X++)
		{
			FCell Cell;
			Cell.X = X;
			Cell.Y = Y;
			Cell.WorldLocation = FVector(
				GridMin.X + (X + 0.5f) * CellSize,
				GridMin.Y + (Y + 0.5f) * CellSize,
				GridMin.Z + CellSize * 0.5f
				);
			
			FVector BoxHalfSize(CellSize * 0.45f, CellSize * 0.45f, CellSize * 0.45f);
			FCollisionShape OverlapBox = FCollisionShape::MakeBox(BoxHalfSize);
			TArray<FOverlapResult> Overlaps;
			FCollisionQueryParams QueryParams;
			QueryParams.bTraceComplex = false;
			QueryParams.AddIgnoredActor(this);
			GetWorld()->OverlapMultiByChannel(Overlaps, Cell.WorldLocation, FQuat::Identity, ECC_WorldStatic, OverlapBox, QueryParams);
			
			bool bWallFound = false;
			for (const FOverlapResult& Overlap : Overlaps)
			{
				AActor* Actor = Overlap.GetActor();
				if (Actor && Actor->ActorHasTag(TEXT("Wall")))
				{
					bWallFound = true;
					break;
				}
			}
			
			Cell.IsWalkable = !bWallFound;
			
			Cells.Add(Cell);
		}
	}
	
	UE_LOG(LogTemp, Log, TEXT("Pathfinder: Grid built with %d x %d cells"), NumCellsX, NumCellsY);
}

bool APathfinder::WorldToGrid(const FVector& WorldLoc, int32& OutX, int32& OutY) const
{
	if (WorldLoc.X < GridMin.X || WorldLoc.X >= GridMax.X || WorldLoc.Y < GridMin.Y || WorldLoc.Y >= GridMax.Y)
		return false;
	
	OutX = FMath::FloorToInt((WorldLoc.X - GridMin.X) / CellSize);
	OutY = FMath::FloorToInt((WorldLoc.Y - GridMin.Y) / CellSize);
	return true;
}

int32 APathfinder::GetIndex(int32 X, int32 Y) const
{
	return Y * NumCellsX + X;
}

const FCell& APathfinder::GetCell(int32 X, int32 Y) const
{
	check(IsValidCell(X, Y));
	return Cells[GetIndex(X, Y)];
}

FCell& APathfinder::GetCell(int32 X, int32 Y)
{
	check(IsValidCell(X, Y));
	return Cells[GetIndex(X, Y)];
}

bool APathfinder::IsValidCell(int32 X, int32 Y) const
{
	return X >= 0 && X < NumCellsX && Y >= 0 && Y < NumCellsY;
}

void APathfinder::GetNeighbors(int32 X, int32 Y, TArray<int32>& OutNeighbors) const
{
	OutNeighbors.Empty();
	const int32 Dirs[4][2] = { {1,0}, {-1,0}, {0,1}, {0,-1} };
	for (int32 i = 0; i < 4; i++)
	{
		int32 NX = X + Dirs[i][0];
		int32 NY = Y + Dirs[i][1];
		if (IsValidCell(NX, NY) && GetCell(NX, NY).IsWalkable)
		{
			OutNeighbors.Add(GetIndex(NX, NY));
		}
	}
}

TArray<int32> APathfinder::FindPathDijkstra(int32 StartInx, int32 EndInx)
{
	TArray<int32> Path;
	
	for (FCell& Cell : Cells)
	{
		Cell.Cost = FLT_MAX;
		Cell.PrevIndex = -1;
	}
	
	TArray<int32> OpenSet;
	TArray<bool> IsVisited;
	IsVisited.Init(false, Cells.Num());
	
	Cells[StartInx].Cost = 0;
	OpenSet.Add(StartInx);
	
	while (OpenSet.Num() > 0)
	{
		int32 MinInx = 0;
		for (int32 i = 1; i < OpenSet.Num(); i++)
		{
			if (Cells[OpenSet[i]].Cost < Cells[OpenSet[MinInx]].Cost)
				MinInx = i;
		}
		int32 CurrentInx = OpenSet[MinInx];
		OpenSet.RemoveAt(MinInx);
		
		IsVisited[CurrentInx] = true;
		
		if (CurrentInx == EndInx)
			break;
		
		int32 CurrentX = Cells[CurrentInx].X;
		int32 CurrentY = Cells[CurrentInx].Y;
		
		TArray<int32> Neighbors;
		GetNeighbors(CurrentX, CurrentY, Neighbors);
		
		for (int32 NeighborInd : Neighbors)
		{
			if (IsVisited[NeighborInd])
				continue;
			
			float NewCost = Cells[CurrentInx].Cost + 1.0f;
			
			if (NewCost < Cells[NeighborInd].Cost)
			{
				Cells[NeighborInd].Cost = NewCost;
				Cells[NeighborInd].PrevIndex = CurrentInx;
				OpenSet.AddUnique(NeighborInd);
			}
		}
	}
	
	if (IsVisited[EndInx])
	{
		int32 Cur = EndInx;
		while (Cur != -1)
		{
			Path.Insert(Cur, 0);
			Cur = Cells[Cur].PrevIndex;
		}
	}
	
	VisualizeProcess(OpenSet, IsVisited);
	
	return Path;
}

void APathfinder::VisualizePath(const TArray<int32>& PathIndices)
{
	UWorld* World = GetWorld();
	if (!World) return;
	
	for (int32 Idx : PathIndices)
	{
		const FCell& Cell = Cells[Idx];
		DrawDebugSphere(World, Cell.WorldLocation, CellSize * 0.2f, 8, FColor::Green, false, DebugDrawDuration, 0, 2.0f);
	}
	
	for (int32 i = 0; i < PathIndices.Num() - 1; i++)
	{
		const FCell& CellA = Cells[PathIndices[i]];
		const FCell& CellB = Cells[PathIndices[i + 1]];
		DrawDebugLine(World, CellA.WorldLocation, CellB.WorldLocation, FColor::Green, false, DebugDrawDuration, 0, 5.0f);
	}
}

void APathfinder::VisualizeProcess(const TArray<int32>& OpenSet, const TArray<bool>& IsVisited)
{
	UWorld* World = GetWorld();
	if (!World) return;
	
	for (int32 Idx = 0; Idx < IsVisited.Num(); Idx++)
	{
		if (IsVisited[Idx])
		{
			const FCell& Cell = Cells[Idx];
			FBox Box(
				FVector(Cell.WorldLocation.X - CellSize/2, Cell.WorldLocation.Y - CellSize/2, Cell.WorldLocation.Z - 10),
				FVector(Cell.WorldLocation.X + CellSize/2, Cell.WorldLocation.Y + CellSize/2, Cell.WorldLocation.Z + 10)
				);
			DrawDebugBox(World, Box.GetCenter(), Box.GetExtent(), FColor::Blue, false, DebugDrawDuration, 0, 10.0f);
		}
	}
	
	for (int32 Idx : OpenSet)
	{
		const FCell& Cell = Cells[Idx];
		FBox Box(
			FVector(Cell.WorldLocation.X - CellSize/2, Cell.WorldLocation.Y - CellSize/2, Cell.WorldLocation.Z - 10),
			FVector(Cell.WorldLocation.X + CellSize/2, Cell.WorldLocation.Y + CellSize/2, Cell.WorldLocation.Z + 10)
			);
		DrawDebugBox(World, Box.GetCenter(), Box.GetExtent(), FColor::Yellow, false, DebugDrawDuration, 0, 10.0f);
	}
}
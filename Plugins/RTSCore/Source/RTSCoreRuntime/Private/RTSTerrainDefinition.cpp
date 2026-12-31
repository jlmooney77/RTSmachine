#include "RTSTerrainDefinition.h"
#include "RTSMatch.h"
#include "RTSEntityCatalog.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

rts::GroundSurface URTSTerrainDefinition::MakeSurface() const
{
    rts::GroundSurface Result{Columns,Rows,CellCm,WalkGradePercent,BuildGradePercent,SightRangeCm,Origin.X,Origin.Y,{}};
    for (int32 Sample:HeightsCm) Result.heights.push_back(Sample);
    return Result;
}

FString URTSTerrainDefinition::ValidateTerrain() const
{
    if (!rts::missionName(TCHAR_TO_UTF8(*TerrainId)) || HeightsCm.Num()>1089 ||
        !MakeSurface().valid({{Origin.X,Origin.Y,-100000},{Origin.X+double(Columns)*CellCm,Origin.Y+double(Rows)*CellCm,100000}}))
        return TEXT("Invalid terrain ID, dimensions, samples, grade limits or sight range");
    if (MakeSurface().exclusions().size()>32) return TEXT("Terrain exceeds navigation barrier budget");
    return {};
}

ARTSTerrainSurface::ARTSTerrainSurface()
{
    bReplicates=true;
    bAlwaysRelevant=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("TerrainRoot")));
}

void ARTSTerrainSurface::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ARTSTerrainSurface,Profile);
}

void ARTSTerrainSurface::Initialize(URTSTerrainDefinition* Data)
{
    Profile=Data;
    OnRep_Profile();
}

const ARTSTerrainSurface* ARTSTerrainSurface::Find(UWorld* World)
{
    for (TActorIterator<ARTSTerrainSurface> It(World);It;++It)
        if (It->Field.enabled()) return *It;
    return nullptr;
}

void ARTSTerrainSurface::OnRep_Profile()
{
    if (!Profile || Field.enabled() || !Profile->ValidateTerrain().IsEmpty()) return;
    Field=Profile->MakeSurface();
    UE_LOG(LogTemp,Display,TEXT("RTS terrain=%s grid=%dx%d barriers=%d"),*Id(),Field.columns,Field.rows,int32(Field.exclusions().size()));
    if (GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender()) return;
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineDebugMaterials/LevelColorationUnlitMaterial.LevelColorationUnlitMaterial"));
    if (!Base) return;
    auto* Mesh=NewObject<UProceduralMeshComponent>(this);
    Mesh->SetupAttachment(GetRootComponent());
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->RegisterComponent();
    TArray<FVector> Points;
    TArray<int32> Faces[6];
    for (int Y=0;Y<=Field.rows;++Y)
        for (int X=0;X<=Field.columns;++X)
        {
            const auto V=Field.vertex(X,Y);
            Points.Emplace(V.x,V.y,V.z);
        }
    for (int Y=0;Y<Field.rows;++Y)
        for (int X=0;X<Field.columns;++X)
        {
            const int A=Y*(Field.columns+1)+X,B=A+1,C=A+Field.columns+1,D=C+1;
            const int Band=!Field.permits(X,Y,Field.walkGrade) ? 4 : !Field.permits(X,Y,Field.buildGrade) ? 2 : 0;
            const int Shade=Band ? int(Points[C].Z>Points[B].Z) : ((X/2+Y/2)%2);
            Faces[Band+Shade].Append({A,C,D});
            Faces[Band+(Band ? 1-Shade : Shade)].Append({A,D,B});
        }
    const FLinearColor Colors[]={{.035f,.096f,.116f},{.039f,.108f,.13f},{.05f,.25f,.23f},
        {.08f,.35f,.30f},{.37f,.115f,.052f},{.57f,.225f,.085f}};
    for (int Section=0;Section<6;++Section)
    {
        if (Faces[Section].IsEmpty()) continue;
        Mesh->CreateMeshSection(Section,Points,Faces[Section],{},{},{},{},false);
        auto* Material=UMaterialInstanceDynamic::Create(Base,Mesh);
        Material->SetVectorParameterValue(TEXT("Color"),Colors[Section]);
        Mesh->SetMaterial(Section,Material);
    }
}

void ARTSCommander::RTSTerrain(double X,double Y)
{
    const auto* Surface=ARTSTerrainSurface::Find(GetWorld());
    if (!Surface || !Surface->Grid().contains({X,Y,0}))
    {
        ClientMessage(TEXT("No terrain at this point"));
        return;
    }
    const auto& Grid=Surface->Grid();
    const int I=FMath::Min(Grid.columns-1,int((X-Grid.x0)/Grid.cell));
    const int J=FMath::Min(Grid.rows-1,int((Y-Grid.y0)/Grid.cell));
    const FString Message=FString::Printf(TEXT("Terrain %s height=%.1f walk=%d build=%d"),*Surface->Id(),
        Grid.project({X,Y,0}).z,int(Grid.permits(I,J,Grid.walkGrade)),int(Grid.permits(I,J,Grid.buildGrade)));
    UE_LOG(LogTemp,Display,TEXT("%s"),*Message);
    ClientMessage(Message);
}

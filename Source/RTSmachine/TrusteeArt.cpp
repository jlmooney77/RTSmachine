#include "CoreMinimal.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSEntityCatalog.h"
#include "RTSAnimation.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"

namespace TrusteeArt
{
constexpr auto ModelPath = TEXT("/Game/Models/ThoseInfernalFey/SM_Trustee");
constexpr auto PaintPath = TEXT("/Game/Models/ThoseInfernalFey/M_Facet");
constexpr auto MotionPath = TEXT("/Game/Animations/ThoseInfernalFey/TrusteeMotion");

template<class T>
T* Edit(const TCHAR* Path)
{
    if (FPackageName::DoesPackageExist(Path))
        return LoadObject<T>(nullptr, *FString::Printf(TEXT("%s.%s"), Path, *FPackageName::GetShortName(Path)));
    T* Asset = NewObject<T>(CreatePackage(Path), *FPackageName::GetShortName(Path), RF_Public | RF_Standalone);
    FAssetRegistryModule::AssetCreated(Asset);
    return Asset;
}

bool Save(UObject* Asset)
{
    UPackage* Package = Asset->GetOutermost();
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    const FString File = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Package, Asset, *File, Args);
}

// The source generator writes one flat-shaded face per line. No runtime filesystem dependency.
bool Geometry(FMeshDescription& GeometryData)
{
    TArray<FString> Lines;
    if (!FFileHelper::LoadFileToStringArray(Lines, *(FPaths::ProjectSavedDir() / TEXT("Trustee.tri"))) ||
        Lines.Num() < 500 || Lines.Num() > 12000) return false;
    FStaticMeshAttributes Attributes(GeometryData);
    Attributes.Register();
    Attributes.GetVertexInstanceUVs().SetNumChannels(1);
    auto Team = GeometryData.CreatePolygonGroup();
    auto Body = GeometryData.CreatePolygonGroup();
    Attributes.GetPolygonGroupMaterialSlotNames()[Team] = TEXT("TeamColor");
    Attributes.GetPolygonGroupMaterialSlotNames()[Body] = TEXT("Facets");
    int32 TeamFaces = 0;
    for (const FString& Line : Lines)
    {
        TArray<FString> Fields;
        if (Line.ParseIntoArrayWS(Fields) != 10 || Fields[0].Len() != 6) return false;
        const bool IsTeam = Fields[0] == TEXT("TEAM00");
        if (IsTeam) ++TeamFaces;
        const FLinearColor Color = IsTeam ? FLinearColor::White : FLinearColor::FromSRGBColor(FColor::FromHex(Fields[0]));
        FVertexInstanceID Corners[3];
        for (int32 I = 0; I < 3; ++I)
        {
            FVector3f P;
            for (int32 Axis = 0; Axis < 3; ++Axis)
                if (!LexTryParseString(P[Axis], *Fields[1+I*3+Axis]) || !FMath::IsFinite(P[Axis]) ||
                    FMath::Abs(P[Axis]) > 250.f) return false;
            auto Vertex = GeometryData.CreateVertex();
            Attributes.GetVertexPositions()[Vertex] = P;
            Corners[I] = GeometryData.CreateVertexInstance(Vertex);
            Attributes.GetVertexInstanceColors()[Corners[I]] = FVector4f(Color.R,Color.G,Color.B,1);
            Attributes.GetVertexInstanceUVs().Set(Corners[I],0,FVector2f(I==1 ? 1.f : 0.f,I==2 ? 1.f : 0.f));
        }
        GeometryData.CreateTriangle(IsTeam ? Team : Body, Corners);
    }
    return TeamFaces >= 32 && TeamFaces < Lines.Num()/3;
}

bool Import(URTSCatalogEntity& Unit)
{
    FMeshDescription Data;
    if (!Geometry(Data)) return false;
    auto* Paint = Edit<UMaterial>(PaintPath);
    auto* Mesh = Edit<UStaticMesh>(ModelPath);
    auto* Motion = Edit<URTSAnimationProfile>(MotionPath);
    if (!Paint || !Mesh || !Motion) return false;
    if (Paint->GetExpressionCollection().Expressions.IsEmpty())
    {
        auto* Color = NewObject<UMaterialExpressionVertexColor>(Paint);
        Paint->GetExpressionCollection().AddExpression(Color);
        Paint->SetShadingModel(MSM_Unlit);
        Paint->bUsedWithInstancedStaticMeshes = true;
        Paint->GetEditorOnlyData()->EmissiveColor.Connect(0, Color);
        Paint->PostEditChange();
        if (!Save(Paint)) return false;
    }
    Mesh->SetNumSourceModels(1);
    auto& Build = Mesh->GetSourceModel(0).BuildSettings;
    Build.bGenerateLightmapUVs = false;
    Build.bRecomputeNormals = Build.bRecomputeTangents = true;
    Mesh->GetStaticMaterials().Reset();
    for (FName Slot : {FName(TEXT("TeamColor")), FName(TEXT("Facets"))})
        Mesh->GetStaticMaterials().Emplace(Paint, Slot, Slot);
    Mesh->CreateMeshDescription(0, MoveTemp(Data));
    Mesh->CommitMeshDescription(0);
    Mesh->Build(false);
    Mesh->CalculateExtendedBounds();
    if (!Save(Mesh)) return false;

    Motion->AnimationId = TEXT("TrusteeMotion");
    Motion->Clips.Reset();
    auto Clip = [Motion](ERTSMotion State, int32 Ticks, double Rise, double Pitch, double Roll)
    {
        auto& Row = Motion->Clips.AddDefaulted_GetRef();
        Row.State = State;
        Row.DurationTicks = Ticks;
        Row.TravelCm = FVector(0,0,Rise);
        Row.Rotation = FRotator(Pitch,0,Roll);
    };
    Clip(ERTSMotion::Idle, 44, 1.4, 1, 0);
    Clip(ERTSMotion::Move, 9, 5, -4, 3);
    Clip(ERTSMotion::Harvest, 16, 1, -12, 4);
    Clip(ERTSMotion::Build, 12, 2, -8, -3);
    if (!Save(Motion)) return false;
    Unit.VisualMesh = Mesh;
    Unit.Animation = Motion;
    Unit.bTeamTint = Unit.bAlignToGround = true;
    Unit.VisualScale = 1;
    return Save(&Unit);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrusteeArtTest, "RTS.Game.ThoseInfernalFey.Art",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTrusteeArtTest::RunTest(const FString&)
{
    auto* Unit = LoadObject<URTSCatalogEntity>(nullptr,
        TEXT("/Game/Entities/ThoseInfernalFey/TIFTrustee.TIFTrustee"));
    if (!TestNotNull(TEXT("Opening worker"), Unit)) return false;
    if (FParse::Param(FCommandLine::Get(), TEXT("TIFImportTrustee")) && !TrusteeArt::Import(*Unit))
    {
        AddError(TEXT("Trustee import failed. Check Saved/Trustee.tri and writable asset paths."));
        return false;
    }
    auto* Mesh = Unit->VisualMesh.LoadSynchronous();
    if (!TestNotNull(TEXT("Model"), Mesh) || !TestNotNull(TEXT("Motion"), Unit->Animation.Get())) return false;
    TestEqual(TEXT("Mesh package"), Mesh->GetOutermost()->GetName(), FString(TrusteeArt::ModelPath));
    TestTrue(TEXT("Player color and preserved paint"), Unit->bTeamTint && Mesh->GetMaterialIndex(TEXT("TeamColor")) == 0 &&
        Mesh->GetMaterialIndex(TEXT("Facets")) == 1 && Mesh->GetMaterial(1) &&
        Mesh->GetMaterial(1)->GetOutermost()->GetName() == TrusteeArt::PaintPath);
    const FBox Box = Mesh->GetBoundingBox();
    TestTrue(TEXT("Grounded, broad miner"), Unit->bAlignToGround && Unit->VisualScale == 1 &&
        FMath::Abs(Box.Min.Z) < .1 && Box.Max.Z >= 155 && Box.Max.Z <= 195 &&
        Box.GetSize().Y >= 120 && Box.GetSize().Y <= 210);
    TestTrue(TEXT("Valid motion"), Unit->Animation->AnimationId == TEXT("TrusteeMotion") &&
        Unit->Animation->ValidateAnimation().IsEmpty());
    for (auto State : {ERTSMotion::Idle, ERTSMotion::Move, ERTSMotion::Build, ERTSMotion::Harvest})
    {
        auto* Clip = Unit->Animation->Find(State);
        TestTrue(TEXT("Loops from rest through pose"), Clip && Clip->Sample(0).Equals(FTransform::Identity) &&
            !Clip->Sample(Clip->DurationTicks/2).Equals(FTransform::Identity) &&
            Clip->Sample(Clip->DurationTicks).Equals(FTransform::Identity));
    }
    return true;
}
#endif

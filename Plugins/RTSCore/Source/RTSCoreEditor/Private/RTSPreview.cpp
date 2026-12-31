#include "RTSPreview.h"
#include "RTSPreviewDefinition.h"
#include "RTSWorkspace.h"
#include "RTSGameDefinition.h"
#include "RTSGameManifest.h"
#include "RTSSettingsDefinition.h"
#include "RTSFrontEndDefinition.h"
#include "RTSMultiplayerDefinition.h"
#include "RTSTacticalMap.h"
#include "RTSTerrainDefinition.h"
#include "RTSWorldDefinition.h"
#include "RTSAnimation.h"
#include "RTSEntityCatalog.h"
#include "RTSAudioDefinition.h"
#include "RTSEffectDefinition.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Misc/AutomationTest.h"

namespace RTSAuthor
{
FString EntryError(const URTSGameDefinition* Game,const FString& Id)
{
    if (!Game) return TEXT("Select a game");
    const FString Error=Game->ValidateGame();
    if (!Error.IsEmpty()) return Error;
    const auto* Entry=Game->Entries.FindByPredicate([&](const auto& Row){return Row.EntryId.Equals(Id,ESearchCase::IgnoreCase);});
    if (!Entry) return TEXT("Unknown game entry ")+Id;
    if (Entry->Access==ERTSGameAccess::Host) return TEXT("Select a standalone entry for local testing");
    return {};
}
}

FString URTSPreviewDefinition::ValidatePreview() const
{
    if (!rts::missionName(TCHAR_TO_UTF8(*PreviewId))) return TEXT("Invalid preview ID");
    if (Width<640 || Width>3840 || Height<480 || Height>2160)
        return TEXT("Use width 640-3840 and height 480-2160");
    if (!Settings) return TEXT("Select a settings preset");
    if (Game && !Game->GetOutermost()->GetName().StartsWith(TEXT("/Game/Games/")))
        return TEXT("Select a game under /Game/Games");
    const FString Error=Settings->ValidateSettings();
    if (!Error.IsEmpty()) return Error;
    if (Settings->GetOutermost()->GetName()!=TEXT("/Game/Settings/")+Settings->SettingsId)
        return TEXT("Settings must load directly from /Game/Settings by ID");
    return RTSAuthor::EntryError(Game,EntryId);
}

FString RTSWorkspace::PreviewArguments(UObject* Object,const FString& Folder,FString& Args)
{
    Args.Reset();
    const auto* Setup=Cast<URTSPreviewDefinition>(Object);
    const auto* Game=Setup?Setup->Game.Get():Cast<URTSGameDefinition>(Object);
    const auto* Manifest=Cast<URTSGameManifest>(Object);
    if (!Game && !Manifest) return TEXT("Choose a preview, manifest or game");
    FString Error=CheckSelection(Object,true);
    if (!Error.IsEmpty()) return Error;
    FString Options;
    if (Manifest) Options=TEXT("RTSManifest=")+Manifest->ManifestId;
    else
    {
        const FString Entry=Setup?Setup->EntryId:Game->DefaultEntry;
        Error=RTSAuthor::EntryError(Game,Entry);
        if (!Error.IsEmpty()) return Error;
        Options=TEXT("RTSGame=")+Game->GameId+TEXT("?RTSEntry=")+Entry;
    }
    FString Effective;
    Error=URTSGameDefinition::ResolveLaunch(Options,TEXT(""),false,Effective);
    if (!Error.IsEmpty()) return Error;
    Args=FString::Printf(TEXT("\"%s\" \"/Engine/Maps/Entry?%s\" -game -windowed -ForceRes -ResX=%d -ResY=%d \"-UserDir=%s\" -NoAutoConnect"),
        *FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath()),*Options,
        Setup?Setup->Width:1280,Setup?Setup->Height:720,*Folder);
    if (Setup) Args+=FString::Printf(TEXT(" \"-ExecCmds=RTSSettingsPreset %s\""),*Setup->Settings->SettingsId);
    return {};
}

namespace RTSAuthor
{
using Rect=rts::hud::Rect;
const FLinearColor Navy(.007f,.015f,.032f),Tile(.038f,.078f,.13f),Mint(.13f,.88f,.71f),Gold(1,.64f,.18f),White(.94f,.97f,1);
struct FMark
{
    Rect Box;
    FLinearColor Color;
    FString Text;
    int Size;
};

struct FBoard
{
    int W=1120,H=630;
    FString Heading,Hint;
    TArray<FMark> Marks;
    TOptional<rts::hud::Layout> Layout;
    TOptional<rts::hud::TacticalMap> Map;
    void Fill(Rect R,FLinearColor Color) { Marks.Add({R,Color,{},0}); }
    void Label(double X,double Y,const FString& Value,int Size=18,FLinearColor Tint=White)
    {
        Marks.Add({{X,Y,0,0},Tint,Value,Size});
    }
    FString Probe(double X,double Y) const
    {
        rts::Vector3 Point;
        if (Map && Map->point(X,Y,Point))
            return FString::Printf(TEXT("Map   X %.1f   Y %.1f cm"),Point.x,Point.y);
        if (Layout)
        {
            const int Slot=Layout->hit(X,Y);
            if (Slot>=0 && Slot<Layout->count) return FString::Printf(TEXT("Command slot %d"),Slot+1);
        }
        return FString::Printf(TEXT("Viewport   %.0f, %.0f px"),X,Y);
    }

    void Interface(const URTSHUDDefinition* Hud,const URTSTacticalMapDefinition* Radar,
        const URTSSettingsDefinition* Settings,const URTSMapDefinition* Level)
    {
        const bool Contrast=Settings && Settings->bHighContrast;
        const bool Small=Settings?Settings->Values().compact(Hud && Hud->bCompact):Hud && Hud->bCompact;
        Layout.Emplace(W,H,Small);
        const auto& UI=*Layout;
        const double S=UI.scale,L=UI.left,T=UI.top,B=UI.bottom;
        const auto Accent=Contrast?FLinearColor(0,1,1):Hud?Hud->Accent:Mint;
        const auto Panel=Contrast?FLinearColor::Black:Navy;
        const int Font=FMath::Max(7,FMath::RoundToInt(14*S));
        Hint=FString::Printf(TEXT("%d x %d   /   %s   /   %s   /   Click the map or command strip to inspect coordinates"),
            W,H,Small?TEXT("Compact"):TEXT("Full"),Contrast?TEXT("High contrast"):TEXT("Standard contrast"));
        Fill({0,0,double(W),double(H)},FLinearColor(.016f,.037f,.055f));
        if (!Settings || Settings->bGrid)
        {
            for (double X=L;X<L+1088*S;X+=68*S) Fill({X,T,1,B-T},Tile);
            for (double Y=T;Y<B;Y+=68*S) Fill({L,Y,1088*S,1},Tile);
        }
        Fill({L,T,1088*S,52*S},Panel);
        Fill({L,T,4*S,52*S},Accent);
        Label(L+18*S,T+14*S,Hud?Hud->HudId:TEXT("Sample HUD"),Font,Accent);
        Label(L+790*S,T+14*S,TEXT("LAYOUT    /    SAMPLE DATA"),Font);
        if (!Settings || Settings->bSubtitles)
            Label(L+340*S,B-70*S,TEXT("Scout    /    Route clear"),FMath::RoundToInt(Font*(Settings?Settings->SubtitleSize:100)*.01));
        Fill({L,B,1088*S,131*S},Panel);
        Fill({L,B,1088*S,2*S},Accent);
        Label(L+14*S,B+16*S,TEXT("SELECTION"),Font,Accent);
        Label(L+282*S,B+16*S,TEXT("TARGET"),Font,Accent);
        Label(L+600*S,B+6*S,TEXT("ORDERS"),Font,Accent);
        for (int I=0;I<UI.count;++I)
        {
            const auto R=UI.button(I);
            const double X=L+R.x*S,Y=B+R.y*S;
            Fill({X,Y,R.w*S,R.h*S},Tile);
            Label(X+10*S,Y+7*S,FString::Printf(TEXT("%02d"),I+1),Font);
        }
        if (!Radar) return;
        rts::Bounds Area;
        if (Level && Level->Environment)
        {
            const auto A=Level->Environment->Lower,Z=Level->Environment->Upper;
            Area={{A.X,A.Y,A.Z},{Z.X,Z.Y,Z.Z}};
        }
        Map.Emplace(UI,Radar->Size,Area,rts::Vector3{Radar->Lower.X,Radar->Lower.Y,0},
            rts::Vector3{Radar->Upper.X,Radar->Upper.Y,0},Radar->bUseWorldBounds);
        if (!Map->scale) { Hint=TEXT("Map extent misses the world bounds"); return; }
        const auto P=Map->plot;
        Fill(Map->frame,Panel);
        Fill(P,Tile);
        Label(Map->frame.x+8*S,Map->frame.y+3*S,TEXT("TACTICAL   /   +Y"),Font,Accent);
        for (int I=1;I<4;++I)
        {
            Fill({P.x+P.w*I/4,P.y,1,P.h},FLinearColor(.15f,.32f,.4f));
            Fill({P.x,P.y+P.h*I/4,P.w,1},FLinearColor(.15f,.32f,.4f));
        }
        if (Level)
            for (const auto& Start:Level->Starts)
                if (Map->shows(Start.Position.X,Start.Position.Y))
                    Fill({Map->x(Start.Position.X)-4*S,Map->y(Start.Position.Y)-4*S,8*S,8*S},Gold);
    }

    void Terrain(const URTSTerrainDefinition& Asset,const URTSMapDefinition* Level)
    {
        const auto Grid=Asset.MakeSurface();
        const double Cell=FMath::Min(960./Grid.columns,510./Grid.rows);
        const double X=(W-Cell*Grid.columns)/2,Y=(H-Cell*Grid.rows)/2;
        Label(28,14,TEXT("GRADE   /   BUILDABLE     |     WALK ONLY     |     BLOCKED"));
        int Build=0,Walk=0;
        for (int I=0;I<Grid.columns;++I) for (int J=0;J<Grid.rows;++J)
        {
            const bool A=Grid.permits(I,J,Grid.buildGrade),B=Grid.permits(I,J,Grid.walkGrade);
            Build+=A; Walk+=B;
            Fill({X+I*Cell,Y+(Grid.rows-J-1)*Cell,Cell-1,Cell-1},A?FLinearColor(.028f,.44f,.32f):B?Gold:FLinearColor(.78f,.12f,.07f));
        }
        if (Level) for (const auto& Start:Level->Starts)
            Label(X+(Start.Position.X-Grid.x0)*Cell/Grid.cell-6,Y+(Grid.rows-(Start.Position.Y-Grid.y0)/Grid.cell)*Cell-12,TEXT("+"),20);
        Hint=FString::Printf(TEXT("Teal buildable %d   /   Amber walk only %d   /   Red blocked %d   /   +Y up"),Build,Walk-Build,Grid.columns*Grid.rows-Walk);
    }
};

FBoard Build(UObject* Object)
{
    FBoard Out;
    Out.Heading=Object->GetName();
    const auto* Setup=Cast<URTSPreviewDefinition>(Object);
    const auto* Game=Setup?Setup->Game.Get():Cast<URTSGameDefinition>(Object);
    const auto* Settings=Setup?Setup->Settings.Get():Cast<URTSSettingsDefinition>(Object);
    const auto* Hud=Game?Game->Presentation.CommandHUD.Get():Cast<URTSHUDDefinition>(Object);
    const auto* Radar=Game?Game->Presentation.TacticalMap.Get():Cast<URTSTacticalMapDefinition>(Object);
    const auto* Level=Cast<URTSMapDefinition>(Object);
    const URTSThemeDefinition* Theme=Cast<URTSThemeDefinition>(Object);
    if (Game)
    {
        const auto& Id=Setup?Setup->EntryId:Game->DefaultEntry;
        Out.Heading=Game->DisplayName.ToString()+TEXT("   /   ")+Id;
        for (const auto& Row:Game->Entries)
            if (Row.EntryId.Equals(Id,ESearchCase::IgnoreCase) && !Row.MapId.IsEmpty())
                URTSMapDefinition::Resolve(Row.MapId,Level);
        const URTSAssetLibrary* Library=nullptr;
        if (!Game->ThemeId.IsEmpty()) URTSThemeDefinition::Resolve(Game->ThemeId,Theme,Library);
    }
    if (Setup) { Out.W=Setup->Width; Out.H=Setup->Height; }
    const auto* Terrain=Level?Level->Terrain.Get():Cast<URTSTerrainDefinition>(Object);
    const auto* Entity=Cast<URTSCatalogEntity>(Object);
    const auto* Animation=Entity?Entity->Animation.Get():Cast<URTSAnimationProfile>(Object);
    if (Hud || Radar || (Settings && !Game))
    {
        Out.Interface(Hud,Radar,Settings,Level);
        return Out;
    }
    if (Terrain)
    {
        Out.Terrain(*Terrain,Level);
        return Out;
    }
    Out.Label(44,34,Out.Heading.Left(42),25,Mint);
    int Count=0;
    auto Row=[&](const FString& Text,FLinearColor Tint=Mint)
    {
        if (Count++>=8) { Out.Hint=TEXT("First eight items shown. Inspect all values in Details."); return; }
        const double Y=44+Count*60;
        Out.Fill({44,Y,1032,54},Tile);
        Out.Fill({44,Y,10,54},Tint);
        Out.Label(74,Y+10,Text.Left(68),18);
    };
    if (Theme)
    {
        const FLinearColor Colors[]={Theme->Hull,Theme->Trim,Theme->LocalTeam,Theme->OtherTeam,Theme->Lamp};
        const TCHAR* Names[]={TEXT("Hull"),TEXT("Trim"),TEXT("Local"),TEXT("Other"),TEXT("Lamp")};
        for (int I=0;I<5;++I)
        {
            const double X=44+I*208;
            Out.Fill({X,120,198,306},Colors[I]);
            Out.Label(X,448,Names[I]);
        }
        Out.Hint=FString::Printf(TEXT("Library %s   /   %d model bindings"),*Theme->LibraryId,Theme->Models.Num());
    }
    else if (Animation)
    {
        for (const auto& Clip:Animation->Clips)
        {
            Row(StaticEnum<ERTSMotion>()->GetNameStringByValue(int64(Clip.State))+FString::Printf(TEXT("   /   %d ticks"),Clip.DurationTicks));
            if (Count>8) break;
            for (int I=0;I<=64;++I)
            {
                const auto Sample=Clip.Sample(I*Clip.DurationTicks/64);
                const double Size=FMath::Min(40.,Sample.GetLocation().Size()+Sample.Rotator().Euler().Size());
                Out.Fill({456.+I*9,90.+Count*60-Size,6,1+Size},Gold);
            }
        }
        if (Count<=8) Out.Hint=TEXT("One cycle per clip   /   Sampled translation (cm) + rotation (degrees), capped at 40");
    }
    else if (const auto* Menu=Cast<URTSFrontEndDefinition>(Object))
    {
        TArray<FRTSMenuGame> Games;
        Menu->Collect(Games);
        for (const auto& Item:Games) Row(Item.Title+TEXT("   /   ")+Item.Entries[Item.Default].EntryId,Menu->Accent);
    }
    else if (const auto* Room=Cast<URTSMultiplayerDefinition>(Object))
    {
        Row(Room->Title.ToString(),Gold);
        Row(Room->bDivide?TEXT("Divide"):TEXT("Open field"));
        Row(Room->bFog?TEXT("Fog on"):TEXT("Fog off"));
        Row(Room->bObservers?TEXT("Observers open"):TEXT("Observers closed"));
    }
    else if (const auto* Effect=Cast<URTSEffectDefinition>(Object))
    {
        Row(FString::Printf(TEXT("%d rays   /   %.0f cm radius   /   %d ticks"),Effect->Rays,Effect->RadiusCm,Effect->DurationTicks),Effect->Color);
        for (int I=0;I<Effect->Rays;++I)
        {
            const double A=2.*UE_DOUBLE_PI*I/Effect->Rays;
            for (int R=70;R<180;R+=8)
                Out.Fill({556+R*FMath::Cos(A),376+R*FMath::Sin(A),7,7},Effect->Color);
        }
        Out.Hint=TEXT("Normalized burst   /   Color and ray count");
    }
    else if (const auto* Audio=Cast<URTSAudioDefinition>(Object))
    {
        Row(FString::Printf(TEXT("Gain %.2f   /   %.0f to %.0f cm"),Audio->Gain,Audio->InnerCm,Audio->OuterCm));
        Out.Fill({44,240,1024,60},Tile);
        Out.Fill({44,240,1024.*Audio->InnerCm/Audio->OuterCm,60},Mint);
        Out.Hint=TEXT("Full volume range relative to outer radius   /   Silent preview");
    }
    else if (const auto* Catalog=Cast<URTSEntityCatalog>(Object))
    {
        for (const auto& Type:Catalog->Types) Row(Type->GetName());
    }
    else if (const auto* Library=Cast<URTSAssetLibrary>(Object))
    {
        for (const auto& Item:Library->Assets) Row(Item.AssetId+TEXT("   /   ")+Item.Asset.ToSoftObjectPath().GetAssetName());
    }
    else if (Game)
    {
        for (const auto& Entry:Game->Entries) Row(Entry.EntryId+TEXT("   /   ")+Entry.TargetId);
    }
    else if (Level)
    {
        for (const auto& Start:Level->Starts) Row(Start.StartId+TEXT("   /   ")+Start.Position.ToString());
    }
    else if (const auto* World=Cast<URTSWorldDefinition>(Object))
    {
        Row(World->Level.ToSoftObjectPath().GetAssetName());
        Row(World->Lower.ToString());
        Row(World->Upper.ToString());
    }
    else if (Entity) { Row(Entity->DisplayName.ToString()); Row(Entity->Description.ToString()); }
    else { Row(Object->GetClass()->GetName()); Row(Object->GetPathName()); }
    return Out;
}

class SBoard final : public SLeafWidget
{
    FBoard Snapshot;
    TWeakPtr<STextBlock> Readout;
public:
    SLATE_BEGIN_ARGS(SBoard) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,FBoard In,TSharedRef<STextBlock> Status)
    {
        Snapshot=MoveTemp(In);
        Readout=Status;
        SetClipping(EWidgetClipping::ClipToBounds);
    }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(Snapshot.W,Snapshot.H); }
    FReply OnMouseButtonDown(const FGeometry& Geometry,const FPointerEvent& Event) override
    {
        const auto Pixel=Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
        if (auto Text=Readout.Pin()) Text->SetText(FText::FromString(Snapshot.Probe(Pixel.X,Pixel.Y)));
        return FReply::Handled();
    }
    int32 OnPaint(const FPaintArgs&,const FGeometry& Geometry,const FSlateRect&,FSlateWindowElementList& List,
        int32 Layer,const FWidgetStyle&,bool) const override
    {
        const auto* Brush=FCoreStyle::Get().GetBrush("WhiteBrush");
        FSlateDrawElement::MakeBox(List,Layer,Geometry.ToPaintGeometry(),Brush,ESlateDrawEffect::None,Navy);
        for (const auto& Mark:Snapshot.Marks)
        {
            const auto R=Mark.Box;
            const auto Position=FSlateLayoutTransform(FVector2f(R.x,R.y));
            if (!Mark.Size)
                FSlateDrawElement::MakeBox(List,Layer+1,Geometry.ToPaintGeometry(FVector2f(R.w,R.h),Position),
                    Brush,ESlateDrawEffect::None,Mark.Color);
            else FSlateDrawElement::MakeText(List,Layer+2,Geometry.ToPaintGeometry(Position),Mark.Text,
                FCoreStyle::GetDefaultFontStyle("Bold",Mark.Size),ESlateDrawEffect::None,Mark.Color);
        }
        return Layer+2;
    }
};
}

TSharedRef<SWidget> RTSWorkspace::PreviewWidget(UObject* Object)
{
    auto Board=RTSAuthor::Build(Object);
    auto Status=SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(Board.Hint));
    auto Header=SNew(STextBlock).Text(FText::FromString(Board.Heading));
    auto Drawing=SNew(RTSAuthor::SBoard,MoveTemp(Board),Status);
    return SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[Header]
        +SVerticalBox::Slot().FillHeight(1)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[Drawing]]
        +SVerticalBox::Slot().AutoHeight()[Status];
}

#if WITH_DEV_AUTOMATION_TESTS
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Slate/WidgetRenderer.h"
#include "UObject/SavePackage.h"

namespace RTSAuthor
{
bool CreateExample(const FString& Id,bool Wide)
{
    const FString Path=TEXT("/Game/Editor/Previews/")+Id;
    if (FPackageName::DoesPackageExist(Path)) return true;
    auto* Package=CreatePackage(*Path);
    auto* Setup=NewObject<URTSPreviewDefinition>(Package,*Id,RF_Public|RF_Standalone);
    Setup->PreviewId=Id;
    Setup->Game=LoadObject<URTSGameDefinition>(nullptr,Wide?TEXT("/Game/Games/TacticalLab.TacticalLab"):TEXT("/Game/Games/SurveyLab.SurveyLab"));
    Setup->Settings=LoadObject<URTSSettingsDefinition>(nullptr,Wide?TEXT("/Game/Settings/Standard.Standard"):TEXT("/Game/Settings/Comfort.Comfort"));
    Setup->EntryId=Wide?TEXT("Patrol"):TEXT("Ridge");
    Setup->Width=Wide?1600:1024;
    Setup->Height=Wide?900:768;
    if (!Setup->ValidatePreview().IsEmpty()) return false;
    FAssetRegistryModule::AssetCreated(Setup);
    FSavePackageArgs Save;
    Save.TopLevelFlags=RF_Public|RF_Standalone;
    const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Package,Setup,*File,Save);
}

bool Capture(UObject* Object,const FString& Folder)
{
    auto* Renderer=new FWidgetRenderer(false);
    auto* Texture=Renderer->DrawWidget(RTSWorkspace::PreviewWidget(Object),FVector2D(1000,620));
    FImage Image;
    const bool Drawn=Texture && FImageUtils::GetRenderTargetImage(Texture,Image) && Image.SizeX==1000 && Image.SizeY==620;
    BeginCleanup(Renderer);
    return Drawn && FImageUtils::SaveImageByExtension(*(Folder/(Object->GetName()+TEXT(".png"))),Image);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSWorkspaceAuthoringTest,"RTS.Foundation.Authoring",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSWorkspaceAuthoringTest::RunTest(const FString&)
{
    using namespace RTSWorkspace;
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Authoring"));
    IFileManager::Get().MakeDirectory(*Folder,true);
    const bool Render=FParse::Param(FCommandLine::Get(),TEXT("RTSRenderPreviews"));
    for (const bool Wide:{true,false})
    {
        const FString Id=Wide?TEXT("PatrolWide"):TEXT("RidgeContrast");
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreatePreviewExamples")) && !RTSAuthor::CreateExample(Id,Wide))
        {
            AddError(TEXT("Could not create ")+Id);
            return false;
        }
        auto* Asset=LoadObject<URTSPreviewDefinition>(nullptr,*(TEXT("/Game/Editor/Previews/")+Id+TEXT(".")+Id));
        if (!TestNotNull(TEXT("Installed preview"),Asset)) return false;
        if (!TestEqual(TEXT("Valid graph"),CheckSelection(Asset,false),FString())) return false;
        const auto State=RTSAuthor::Build(Asset);
        TestTrue(TEXT("Editor-only layout"),Asset->IsEditorOnly() && State.W==(Wide?1600:1024) && State.H==(Wide?900:768));
        if (!TestTrue(TEXT("Projected tactical grid"),State.Map.IsSet() && State.Map->scale>0)) return false;
        TestTrue(TEXT("Comfort overrides compact"),State.Hint.Contains(TEXT("Full")) && State.Hint.Contains(TEXT("High contrast"))!=Wide);
        TestTrue(TEXT("Projection roundtrip"),State.Probe(State.Map->x(120),State.Map->y(360)).Contains(TEXT("120.0   Y 360.0")));
        const auto& UI=*State.Layout;
        const auto R=UI.button(2);
        TestEqual(TEXT("Probe control"),State.Probe(UI.left+(R.x+1)*UI.scale,UI.bottom+(R.y+1)*UI.scale),FString(TEXT("Command slot 3")));
        if (Render) TestTrue(TEXT("Render layout"),RTSAuthor::Capture(Asset,Folder));
        auto* Copy=DuplicateObject<URTSPreviewDefinition>(Asset,GetTransientPackage());
        Copy->Width=639;
        TestFalse(TEXT("Small viewport"),Copy->ValidatePreview().IsEmpty());
        Copy->Width=1280;
        Copy->EntryId=TEXT("Unknown");
        TestFalse(TEXT("Missing entry"),Copy->ValidatePreview().IsEmpty());
        Copy->EntryId=Asset->EntryId;
        Copy->Settings=nullptr;
        TestFalse(TEXT("Missing settings"),Copy->ValidatePreview().IsEmpty());
        FString Args;
        TestFalse(TEXT("Unindexed test rejected"),PreviewArguments(Copy,Folder,Args).IsEmpty());
        if (FApp::IsUnattended() && !Asset->Settings->GetOutermost()->IsDirty())
        {
            auto* Package=Asset->Settings->GetOutermost();
            Package->SetDirtyFlag(true);
            TestTrue(TEXT("Draft preview still available"),CheckSelection(Asset,false).IsEmpty());
            TestTrue(TEXT("Dirty dependency blocks launch"),PreviewArguments(Asset,Folder,Args).Contains(TEXT("Save before testing")));
            TestTrue(TEXT("No stale launch arguments"),Args.IsEmpty());
            Package->SetDirtyFlag(false);
        }
        if (!TestEqual(TEXT("Saved launch"),PreviewArguments(Asset,Folder,Args),FString())) return false;
        TestTrue(TEXT("Isolated preset"),Args.Contains(TEXT("-UserDir=")) && Args.Contains(TEXT("RTSSettingsPreset ")+Asset->Settings->SettingsId) &&
            Args.Contains(TEXT("?RTSEntry=")+Asset->EntryId));
        if (FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("RTSAuthorLaunchSmoke")))
        {
            const FString Log=Folder/(Id+TEXT(".log"));
            auto Handle=LaunchPreview(Args+FString::Printf(TEXT(" -NullRHI -NoSound -NoSplash -NoP4 -Unattended -seconds=6 \"-abslog=%s\""),*Log));
            if (!TestTrue(TEXT("Start preview"),Handle.IsValid())) return false;
            const bool Exited=FPlatformProcess::WaitForProcWithTimeout(Handle,90.,.1);
            int32 Code=-1;
            if (Exited) FPlatformProcess::GetProcReturnCode(Handle,&Code);
            FPlatformProcess::CloseProc(Handle);
            FString Output;
            TestTrue(TEXT("Saved game and preset loaded"),Exited && Code==0 && FFileHelper::LoadFileToString(Output,*Log) &&
                Output.Contains(TEXT("RTS presentation game=")+Asset->Game->GameId) &&
                Output.Contains(TEXT("Applied settings ")+Asset->Settings->SettingsId));
        }
    }
    for (const TCHAR* Path:{TEXT("/Game/Terrains/HighRidge.HighRidge"),TEXT("/Game/Themes/Glacier.Glacier"),
        TEXT("/Game/Animations/ScoutMotion.ScoutMotion"),TEXT("/Game/Effects/Sparks.Sparks"),
        TEXT("/Game/AudioDefinitions/LatchAudio.LatchAudio"),TEXT("/Game/Multiplayer/Arena.Arena"),
        TEXT("/Game/FrontEnds/Showcase.Showcase"),TEXT("/Game/MapDefinitions/Pass.Pass")})
    {
        UObject* Asset=LoadObject<UDataAsset>(nullptr,Path);
        if (!TestNotNull(Path,Asset) || !TestEqual(Path,ValidateDefinition(Asset),FString())) return false;
        const bool Dirty=Asset->GetOutermost()->IsDirty();
        TestTrue(TEXT("Draws content"),RTSAuthor::Build(Asset).Marks.Num()>2);
        if (Render) TestTrue(Path,RTSAuthor::Capture(Asset,Folder));
        TestEqual(TEXT("Read-only"),Asset->GetOutermost()->IsDirty(),Dirty);
    }
    return !HasAnyErrors();
}
#endif

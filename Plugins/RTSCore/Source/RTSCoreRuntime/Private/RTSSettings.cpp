#include "RTSSettingsDefinition.h"
#include "RTSPackageProfile.h"
#include "RTSMatch.h"
#include "Engine/Canvas.h"
#include "EnhancedPlayerInput.h"
#include "InputAction.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/AutomationTest.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSExampleAsset.h"
#endif

namespace RTSOptions
{
constexpr const TCHAR* Section=TEXT("RTSmachine.Accessibility");
constexpr const TCHAR* Labels[]={TEXT("Camera speed"),TEXT("Reverse mouse wheel"),TEXT("Edge scrolling"),
    TEXT("World grid"),TEXT("Command HUD size"),TEXT("High contrast"),TEXT("Subtitles"),TEXT("Subtitle size")};
FString Label(int I,int V)
{
    if (I==rts::prefs::Speed || I==rts::prefs::TextSize) return FString::Printf(TEXT("%d%%"),V);
    if (I==rts::prefs::Layout) return V==0?TEXT("Game default"):V==1?TEXT("Compact"):TEXT("Full");
    return V?TEXT("On"):TEXT("Off");
}
}

rts::prefs::Values URTSSettingsDefinition::Values() const
{
    return {{CameraSpeed,bInvertWheel,bEdgeScroll,bGrid,int(HudSize),bHighContrast,bSubtitles,SubtitleSize}};
}

FString URTSSettingsDefinition::ValidateSettings() const
{
    if (!rts::missionName(TCHAR_TO_UTF8(*SettingsId)) || SettingsId!=GetName())
        return TEXT("Settings ID must be a valid identifier matching the asset name");
    return Values().valid()?FString():TEXT("Use camera speed 50-150 and subtitle size 100-150 in steps of 25 with a valid HUD size");
}

void ARTSCommander::LoadPreferences()
{
    FString Saved;
    if (GConfig->GetString(*RTSPackage::Section(RTSOptions::Section),TEXT("Preferences"),Saved,GGameUserSettingsIni) &&
        !Preferences.decode(TCHAR_TO_UTF8(*Saved)))
        UE_LOG(LogTemp,Display,TEXT("RTS settings invalid, using defaults"));
    UE_LOG(LogTemp,Display,TEXT("RTS settings loaded %s"),UTF8_TO_TCHAR(Preferences.encode().c_str()));
}

void ARTSCommander::SavePreferences()
{
    if (!IsLocalController() || !Preferences.valid()) return;
    const FString Encoded=UTF8_TO_TCHAR(Preferences.encode().c_str());
    GConfig->SetString(*RTSPackage::Section(RTSOptions::Section),TEXT("Preferences"),*Encoded,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
    UE_LOG(LogTemp,Display,TEXT("RTS settings saved %s"),*Encoded);
}

bool ARTSCommander::ReadPreset(const FString& Id,rts::prefs::Values& Result)
{
    if (!rts::missionName(TCHAR_TO_UTF8(*Id))) return false;
    const FString Path=TEXT("/Game/Settings/")+Id+TEXT(".")+Id;
    const auto* Asset=LoadObject<URTSSettingsDefinition>(nullptr,*Path,nullptr,LOAD_NoWarn);
    if (!Asset || Asset->SettingsId!=Id || !Asset->ValidateSettings().IsEmpty()) return false;
    Result=Asset->Values();
    return true;
}

void ARTSCommander::RTSSettingsPreset(const FString& Id)
{
    if (!IsLocalController()) return;
    if (!ReadPreset(Id,Preferences)) return SpatialMessage(TEXT("Invalid settings preset"));
    bSettingsOpen=false;
    SavePreferences();
    SpatialMessage(TEXT("Applied settings ")+Id);
}

void ARTSCommander::RTSSettings()
{
    if (!IsLocalController() || Cinematic.active() || bLibraryConfirm || bStrategyOpen ||
        bReportOpen || bAwaitingStart || LobbyView.Revision || ViewerSession) return;
    bSettingsOpen=!bSettingsOpen;
    if (!bSettingsOpen) return;
    ResetPad();
    bPicking=bDraggingView=false;
    PanelTool=rts::hud::Action::None;
    PreviewWidth=PreviewRequest=0;
    SettingsRow=0;
    SettingsDraft=Preferences;
}

void ARTSCommander::SettingsAction(int32 Row,int32 Direction)
{
    using Menu=rts::prefs::Panel;
    if (!bSettingsOpen || Row<0 || Row>Menu::save) return;
    SettingsRow=Row;
    if (Row==Menu::save)
    {
        Preferences=SettingsDraft;
        SavePreferences();
        bSettingsOpen=false;
    }
    else if (Row==Menu::cancel) bSettingsOpen=false;
    else if (Row==Menu::standard || Row==Menu::comfort)
    {
        if (!ReadPreset(Row==Menu::comfort?TEXT("Comfort"):TEXT("Standard"),SettingsDraft))
            SpatialMessage(TEXT("Settings preset unavailable"));
    }
    else SettingsDraft.change(Row,Direction);
}

bool ARTSCommander::SettingsInput()
{
    using Menu=rts::prefs::Panel;
    auto Key=[this](FKey K){return WasInputKeyJustPressed(K);};
    if (bSettingsOpen && (Cinematic.active() || bReportOpen || bAwaitingStart || LobbyView.Revision ||
        bLibraryConfirm || bStrategyOpen || ViewerSession)) bSettingsOpen=false;
    if (Key(EKeys::F7)) { RTSSettings(); return true; }
    if (!bSettingsOpen) return false;
    namespace gp=rts::pad;
    unsigned Mask=0;
    if (auto* Input=Cast<UEnhancedPlayerInput>(PlayerInput); Input && PadActions.Num()==gp::Count)
        for (int I=0;I<gp::PanX;++I)
            if (Input->GetActionValue(PadActions[Pad.prefs.keys[I]]).Get<float>()>.5f) Mask|=1u<<I;
    Pad.edges.sample(Mask);
    if (Key(EKeys::Escape) || Pad.edges.hit(gp::Back)) bSettingsOpen=false;
    else if (Key(EKeys::Up) || Pad.edges.hit(gp::Commands)) SettingsRow=(SettingsRow+Menu::save)%(Menu::save+1);
    else if (Key(EKeys::Down) || Pad.edges.hit(gp::Next)) SettingsRow=(SettingsRow+1)%(Menu::save+1);
    else if (Key(EKeys::Enter) || Pad.edges.hit(gp::Select)) SettingsAction(SettingsRow,1);
    else if (Key(EKeys::LeftMouseButton) || Key(EKeys::RightMouseButton))
    {
        int W,H;
        GetViewportSize(W,H);
        float X,Y;
        if (GetMousePosition(X,Y))
        {
            const Menu Box(W,H);
            const int Row=Box.hit(X,Y);
            if (Key(EKeys::LeftMouseButton) || Row<rts::prefs::Count)
                SettingsAction(Row,Key(EKeys::RightMouseButton) || (X>=Box.left+Box.scale*350 && X<Box.left+Box.scale*405)?-1:1);
        }
    }
    else if (SettingsRow<rts::prefs::Count)
    {
        if (Key(EKeys::Left) || Pad.edges.hit(gp::Previous)) SettingsAction(SettingsRow,-1);
        if (Key(EKeys::Right) || Pad.edges.hit(gp::Alert)) SettingsAction(SettingsRow,1);
    }
    if (!bSettingsOpen) Pad.edges.reset();
    return true;
}

void ARTSDebugHUD::DrawSettings(ARTSCommander& PC)
{
    using Menu=rts::prefs::Panel;
    const Menu Box(Canvas->ClipX,Canvas->ClipY);
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSSettingsSmoke")))
    {
        if (PC.SettingsRow==0)
        {
            const auto Original=PC.Preferences.data;
            PC.SettingsAction(rts::prefs::Invert,1);
            PC.SettingsAction(Box.hit(Box.left+140*Box.scale,Box.top+520*Box.scale),1);
            if (PC.bSettingsOpen || PC.Preferences.data!=Original) return;
            PC.RTSSettings();
            if (PC.SettingsDraft.data!=Original) return;
            UE_LOG(LogTemp,Display,TEXT("RTS settings draft discarded"));
            PC.SettingsAction(Box.hit(Box.left+420*Box.scale,Box.top+460*Box.scale),1);
        }
        if (GetWorld()->GetTimeSeconds()>4.)
        {
            PC.SettingsAction(Box.hit(Box.left+420*Box.scale,Box.top+520*Box.scale),1);
            return;
        }
    }
#endif
    const float S=Box.scale,X=Box.left,Y=Box.top;
    const FLinearColor Ink(.006f,.012f,.022f),White=FLinearColor::White,
        Accent(0,1,.87f),Tile(.033f,.064f,.098f);
    auto Text=[&](const FString& What,float L,float T,float Scale,FLinearColor Color)
    {
        DrawText(What,Color,X+L*S,Y+T*S,GEngine->GetMediumFont(),S*Scale);
    };
    DrawRect(FLinearColor(0,0,0,.64f),0,0,Canvas->ClipX,Canvas->ClipY);
    DrawRect(Ink,X,Y,600*S,574*S);
    DrawRect(Accent,X,Y,600*S,3*S);
    Text(TEXT("Settings & accessibility"),24,13,1.7f,White);
    Text(TEXT("Local preferences    /    Match continues while open"),24,48,1.1f,Accent);
    for (int I=0;I<=Menu::save;++I)
    {
        const bool Field=I<rts::prefs::Count,Selected=PC.SettingsRow==I;
        const float L=Field || I%2==0?24:306,T=Field?80+I*44:I<Menu::cancel?444:500;
        DrawRect(Selected?Accent:Tile,X+L*S,Y+T*S,(Field?552:270)*S,40*S);
        const FLinearColor Color=Selected?Ink:White;
        if (Field)
        {
            Text(RTSOptions::Labels[I],L+14,T+9,1.24f,Color);
            Text(TEXT("<   ")+RTSOptions::Label(I,PC.SettingsDraft.data[I])+TEXT("   >"),370,T+9,1.18f,Selected?Ink:Accent);
        }
        else
        {
            const TCHAR* Titles[]={TEXT("Standard"),TEXT("Comfort"),TEXT("Cancel"),TEXT("Apply & save")};
            Text(Titles[I-rts::prefs::Count],L+16,T+9,1.25f,Color);
        }
    }
    Text(TEXT("Arrows  Adjust     Enter  Select     F7  Discard and close"),24,547,1.f,White);
}

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSSettingsTest,"RTS.Foundation.Settings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSSettingsTest::RunTest(const FString&)
{
    for (bool Comfort:{false,true})
    {
        const FString Id=Comfort?TEXT("Comfort"):TEXT("Standard");
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateSettingsExamples")) &&
            !RTSExamples::Save<URTSSettingsDefinition>(TEXT("Settings"),Id,[&](auto& Asset)
            {
                Asset.SettingsId=Id;
                if (Comfort)
                {
                    Asset.CameraSpeed=75;
                    Asset.bGrid=false;
                    Asset.bHighContrast=true;
                    Asset.HudSize=ERTSHudSize::Full;
                    Asset.SubtitleSize=150;
                }
            })) return false;
        auto* Asset=LoadObject<URTSSettingsDefinition>(nullptr,*(TEXT("/Game/Settings/")+Id+TEXT(".")+Id));
        if (!TestNotNull(TEXT("Installed settings"),Asset)) return false;
        TestEqual(TEXT("Valid settings"),Asset->ValidateSettings(),FString());
        TestTrue(TEXT("Preset values"),Asset->Values().encode()==(Comfort?"1,75,0,0,0,2,1,1,150":"1,100,0,0,1,0,0,1,100"));
        auto* Copy=DuplicateObject<URTSSettingsDefinition>(Asset,GetTransientPackage());
        Copy->SettingsId=Copy->GetName();
        Copy->CameraSpeed=65;
        TestFalse(TEXT("Invalid step"),Copy->ValidateSettings().IsEmpty());
        Copy->CameraSpeed=100;
        Copy->SubtitleSize=175;
        TestFalse(TEXT("Invalid caption size"),Copy->ValidateSettings().IsEmpty());
    }
    return true;
}
#endif

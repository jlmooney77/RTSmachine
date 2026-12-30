#include "RTSMatch.h"
#include "Engine/Canvas.h"
#include "Misc/AutomationTest.h"

void ARTSCommander::UpdateDialogue(double Seconds)
{
    DialogueTime=Seconds;
    const int32 Next=rts::dialogueAt(OpeningDialogue,Seconds);
    if (Next==DialogueIndex) return;
    DialogueIndex=Next;
    if (Next!=INDEX_NONE)
    {
        const auto& Cue=OpeningDialogue[Next];
        UE_LOG(LogTemp,Display,TEXT("Dialogue cue=%d speaker=%s line=%s"),Next+1,
            UTF8_TO_TCHAR(Cue.speaker.c_str()),UTF8_TO_TCHAR(Cue.line.c_str()));
    }
    else UE_LOG(LogTemp,Display,TEXT("Dialogue gap"));
}

void ARTSCommander::ClearDialogue()
{
    if (bDialoguePlaying) UE_LOG(LogTemp,Display,TEXT("Dialogue cleared"));
    bDialoguePlaying=false;
    DialogueTime=0;
    DialogueIndex=INDEX_NONE;
}

void ARTSCommander::RTSSubtitles()
{
    Preferences.data[rts::prefs::Captions]=!Preferences.data[rts::prefs::Captions];
    SavePreferences();
    SpatialMessage(Preferences.data[rts::prefs::Captions]?TEXT("Subtitles on"):TEXT("Subtitles off"));
}

void ARTSCommander::RTSDialogueStatus()
{
    if (DialogueIndex==INDEX_NONE) return SpatialMessage(TEXT("No active dialogue"));
    const auto& Cue=OpeningDialogue[DialogueIndex];
    SpatialMessage(FString::Printf(TEXT("Dialogue %d/%d | %s | %s"),DialogueIndex+1,
        int32(OpeningDialogue.size()),UTF8_TO_TCHAR(Cue.speaker.c_str()),UTF8_TO_TCHAR(Cue.line.c_str())));
}

void ARTSDebugHUD::DrawSubtitle(const ARTSCommander& PC)
{
    if (!PC.Preferences.data[rts::prefs::Captions] || PC.DialogueIndex==INDEX_NONE || Canvas->ClipX<160 || Canvas->ClipY<160) return;
    const auto& Cue=PC.OpeningDialogue[PC.DialogueIndex];
    const FString Speaker=UTF8_TO_TCHAR(Cue.speaker.c_str());
    const FString Line=UTF8_TO_TCHAR(Cue.line.c_str());
    const float Width=Canvas->ClipX,Height=Canvas->ClipY;
    const float Limit=FMath::Min(Width*.84f,Height*1.32f);
    float Scale=FMath::Clamp(Height/520.f,1.f,3.f)*PC.Preferences.data[rts::prefs::TextSize]*.01f;
    auto Measure=[this](const FString& S)
    {
        float W=0,H=0;
        GetTextSize(S,W,H);
        return W;
    };
    TArray<FString> Words,Rows;
    Line.ParseIntoArrayWS(Words);
    FString Row;
    for (const auto& Word:Words)
    {
        const FString Candidate=Row.IsEmpty()?Word:Row+TEXT(" ")+Word;
        if (!Row.IsEmpty() && Measure(Candidate)*Scale>Limit)
        {
            Rows.Add(Row);
            Row=Word;
        }
        else Row=Candidate;
    }
    if (!Row.IsEmpty()) Rows.Add(Row);
    float Widest=FMath::Max(1.f,Measure(Speaker));
    for (const auto& Text:Rows) Widest=FMath::Max(Widest,Measure(Text));
    Scale=FMath::Min(Scale,Limit/Widest);
    float SampleWidth=0,SampleHeight=0;
    GetTextSize(TEXT("Ag"),SampleWidth,SampleHeight);
    const float RowHeight=FMath::Max(14.f,SampleHeight+4.f);
    Scale=FMath::Min(Scale,Height*.45f/(RowHeight*(Rows.Num()+1)));
    const float Step=Scale*RowHeight;
    const float Pad=FMath::Min(Width*.035f,Step*.65f);
    const float BoxWidth=Widest*Scale+2*Pad;
    const float BoxHeight=Step*(Rows.Num()+1)+Pad;
    const float X=(Width-BoxWidth)*.5f,Y=Height-FMath::Max(60.f,Height*.105f)-BoxHeight;
    DrawRect(FLinearColor(.006f,.012f,.024f,.91f),X,Y,BoxWidth,BoxHeight);
    const FLinearColor Accent=PC.HighContrast()?FLinearColor::Yellow:FLinearColor(.32f,.88f,.96f);
    DrawRect(Accent,X,Y,3,BoxHeight);
    DrawText(Speaker,Accent,X+Pad,Y+Pad*.5f,nullptr,Scale*.92f);
    for (int32 I=0;I<Rows.Num();++I)
        DrawText(Rows[I],FLinearColor::White,X+Pad,Y+Pad*.5f+(I+1)*Step,nullptr,Scale);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSDialogueTest,"RTS.Foundation.Dialogue",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSDialogueTest::RunTest(const FString&)
{
    FRTSDialogueCue Cue{0,2,TEXT("Scout"),TEXT("Caf\u00e9 ahead")};
    const rts::DialogueTrack Track{Cue.ToCue(),{2,4,"Command","Proceed"}};
    TestTrue(TEXT("Fits native opening"),rts::validDialogue(Track,4));
    TestFalse(TEXT("Short native opening needs fallback"),rts::validDialogue(Track,3));
    TestEqual(TEXT("Unicode survives conversion"),FString(UTF8_TO_TCHAR(Track[0].line.c_str())),Cue.Line);
    TestEqual(TEXT("Cut switches speaker"),rts::dialogueAt(Track,2),1);
    TestEqual(TEXT("Release at end"),rts::dialogueAt(Track,4),-1);
    return !HasAnyErrors();
}
#endif

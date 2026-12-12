#include "RushGame.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

void FRushQuality::SetPreset(int Index)
{
    constexpr int Levels[][3]={{70,50,40},{85,80,75},{100,100,100}};
    Values[Preset]=Index;
    Values[Render]=Levels[Index][0];
    Values[Fans]=Levels[Index][1];
    Values[Spray]=Levels[Index][2];
}
void FRushQuality::MatchPreset()
{
    Values[Preset]=3;
    for(int i=0;i<3;i++)
    {
        FRushQuality Q;
        Q.SetPreset(i);
        if(Q.Values[Render]==Values[Render] && Q.Values[Fans]==Values[Fans] && Q.Values[Spray]==Values[Spray]) Values[Preset]=i;
    }
}
void ARushController::ApplyQuality()
{
    UpdateCrowd();
    if(GetWorld()->WorldType!=EWorldType::PIE)
    {
        if(auto* Screen=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
            Screen->Set(float(Quality.Values[FRushQuality::Render]),ECVF_SetByGameOverride);
        GEngine->SetMaxFPS(Quality.Rate());
    }
}
void ARushController::OpenQuality()
{
    BeforeQuality=Panel;
    Draft=Quality;
    DragRow=DragFinger=-1;
    Presses.Reset();
    if(Game.local) GetWorld()->GetGameViewport()->SetForceDisableSplitscreen(true);
    Change(EPanel::Quality);
}
void ARushController::QualityControls()
{
    using Q=FRushQuality;
    TArray<FPadPress> Taps=MoveTemp(Presses);
    auto Tap=[&](FKey Key){
        return WasInputKeyJustPressed(Key) || Taps.ContainsByPredicate([Key](const FPadPress& P){return P.Key==Key;});
    };
    auto CloseSettings=[&](bool Save){
        if(Save) {Quality=Draft;ApplyQuality();SavePreferences();}
        if(Game.local) GetWorld()->GetGameViewport()->SetForceDisableSplitscreen(false);
        Change(BeforeQuality);
    };
    if(Tap(EKeys::Escape)||Tap(EKeys::Gamepad_FaceButton_Right)) {CloseSettings(false);return;}
    if(Tap(EKeys::Gamepad_Special_Right)) {CloseSettings(true);return;}
    const bool CanResize=!Game.local && !PLATFORM_IOS && !PLATFORM_ANDROID;
    const int Move=int(Tap(EKeys::Down)||Tap(EKeys::Gamepad_DPad_Down))-int(Tap(EKeys::Up)||Tap(EKeys::Gamepad_DPad_Up));
    if(Move)
    {
        do {Choice=(Choice+Move+Q::Apply+1)%(Q::Apply+1);} while(!CanResize && Choice==Q::Resolution);
        Sound(15,.55f);
    }
    int Step=int(Tap(EKeys::Right)||Tap(EKeys::Gamepad_DPad_Right))-int(Tap(EKeys::Left)||Tap(EKeys::Gamepad_DPad_Left));
    bool Accept=Tap(EKeys::Enter)||Tap(EKeys::SpaceBar)||Tap(EKeys::Gamepad_FaceButton_Bottom);
    float MX=0,MY=0;
    bool Mouse=GetMousePosition(MX,MY);
    bool Held=Mouse && IsInputKeyDown(EKeys::LeftMouseButton);
    int Contact=-1;
    for(int i=0;i<10;i++)
    {
        bool Press=false;
        float TX,TY;
        GetInputTouchState(ETouchIndex::Type(i),TX,TY,Press);
        if(!Press){TouchIds[i]=-1;continue;}
        if(DragFinger>=0 && i!=DragFinger) continue;
        MX=TX;MY=TY;Contact=i;Held=true;break;
    }
    bool Begin=Contact>=0 ? TouchIds[Contact]==-1 : Mouse && Tap(EKeys::LeftMouseButton);
    if(Contact>=0) TouchIds[Contact]=-2;
    if(!Held) DragRow=DragFinger=-1;
    const float X=MX/Scale-Width/2;
    if(Begin)
    {
        for(const auto& B:Buttons) if(B.Has({MX/Scale,MY/Scale}))
        {
            Choice=B.Index;
            if((Choice>=Q::Render && Choice<=Q::Motion)||(Choice>=Q::Music && Choice<=Q::Effects))
            {
                DragRow=Choice;DragFinger=Contact;
            }
            else if(Choice<Q::Resolution) Step=X<120?-1:1;
            else Accept=true;
            break;
        }
    }
    if(DragRow>=0 && (Held||Begin))
    {
        const int Low=DragRow==Q::Render?50:0;
        const float Ratio=FMath::Clamp((X+90)/380.f,0.f,1.f);
        Draft.Values[DragRow]=Low+5*FMath::RoundToInt(Ratio*(100-Low)/5);
        Draft.MatchPreset();
        return;
    }
    if(Accept && Choice==Q::Resolution && CanResize)
    {
        Change(EPanel::Display);Choice=Selected;return;
    }
    if(Accept && Choice==Q::Apply) {CloseSettings(true);return;}
    if(Accept && Choice==Q::Cancel) {CloseSettings(false);return;}
    if(Accept && Choice==Q::Reset) {Draft=FRushQuality{};return;}
    if(Choice>=Q::Resolution)
    {
        if(Step) Choice=FMath::Clamp(Choice+Step,int(CanResize?Q::Resolution:Q::Reset),int(Q::Apply));
        return;
    }
    if(Accept) Step=1;
    if(!Step) return;
    int& V=Draft.Values[Choice];
    if(Choice==Q::Preset) Draft.SetPreset(V==3?(Step>0?0:2):(V+Step+3)%3);
    else if(Choice==Q::Cap) V=(V+Step+4)%4;
    else if(Choice==Q::Stats) V=1-V;
    else {V=FMath::Clamp(V+5*Step,Choice==Q::Render?50:0,100);Draft.MatchPreset();}
}

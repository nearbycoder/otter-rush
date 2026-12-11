#include "RushGame.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
const FIntPoint Sizes[]={{0,0},{1600,900},{1920,1080},{2560,1440},{3840,2160}};
constexpr auto Section=TEXT("OtterRush");
}
void ARushController::LoadPreferences()
{
    GConfig->GetBool(Section,TEXT("Muted"),Muted,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("Wide"),Wide,GGameUserSettingsIni);
    GConfig->GetInt(Section,TEXT("Level"),Level,GGameUserSettingsIni);
    GConfig->GetInt(Section,TEXT("Song"),Song,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("Repeat"),Repeat,GGameUserSettingsIni);
    Song=FMath::Clamp(Song,0,7);
    Level=FMath::Clamp(Level,0,2);
    if(auto* U=GEngine->GetGameUserSettings())
    {
        auto Resolution=U->GetScreenResolution();
        Selected=0;
        if(U->GetFullscreenMode()!=EWindowMode::WindowedFullscreen)
        {
            for(int I=1;I<5;I++) if(Resolution==Sizes[I]) Selected=I;
        }
    }
}
void ARushController::SavePreferences()
{
    if(Filming || Verify || RideTest || InputTest || Demo) return;
    GConfig->SetBool(Section,TEXT("Muted"),Muted,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Wide"),Wide,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("Level"),Level,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("Song"),Song,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Repeat"),Repeat,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}
void ARushController::ChooseDisplay(int Index)
{
    auto* U=GEngine->GetGameUserSettings();
    if(!U) {Change(PreviousMenu);return;}
    if(ConfirmTime>0)
    {
        if(Index==0)
        {
            U->ConfirmVideoMode();
            U->SaveSettings();
        }
        else
        {
            U->SetScreenResolution(OriginalSize);
            U->SetFullscreenMode(OriginalMode);
            U->ApplyResolutionSettings(false);
            Selected=PreviousSize;
        }
        ConfirmTime=0;
        Change(PreviousMenu);
        return;
    }
    if(Index<0 || Index>=5) {Change(PreviousMenu);return;}
    if(GetWorld()->WorldType==EWorldType::PIE) return;
    OriginalMode=U->GetFullscreenMode();
    OriginalSize=U->GetScreenResolution();
    PreviousSize=Selected;
    Selected=Index;
    FIntPoint Desktop=U->GetDesktopResolution();
    FIntPoint Target=Index?Sizes[Index]:Desktop;
    if(Target.X<=0 || Target.Y<=0) return;
    // Borderless always uses the display's actual pixel dimensions.
    auto Mode=Index==0?EWindowMode::WindowedFullscreen:EWindowMode::Fullscreen;
    if(Index && Target.X<Desktop.X && Target.Y<Desktop.Y) Mode=EWindowMode::Windowed;
    U->SetFullscreenMode(Mode);
    U->SetScreenResolution(Target);
    U->ApplyResolutionSettings(false);
    ConfirmTime=12;
    Choice=0;
}

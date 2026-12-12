#include "RushGame.h"
#include "Kismet/GameplayStatics.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"

void ARushController::RunCheck(float Dt)
{
    TestTime+=Dt;
    auto Shot=[&](const FString& Name)
    {
        FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Checks")/(Name+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(File,false,false);
        ++CaptureIndex;
    };
    if(CaptureIndex==0 && TestTime>2.6) {CleanShot=true;Shot(TEXT("Poster"));}
    if(CaptureIndex==1 && TestTime>3) {CleanShot=false;Shot(TEXT("Title"));CaptureIndex=16;}
    if(CaptureIndex==16 && TestTime>3.7) {Act(2);CaptureIndex=2;}
    if(CaptureIndex==2 && TestTime>4.3) Shot(TEXT("Guide"));
    if(CaptureIndex==3 && TestTime>4.5) {Act(0);Act(13);++CaptureIndex;}
    if(CaptureIndex==4 && Panel==EPanel::Display && TestTime>4.73) Shot(TEXT("Display"));
    if(CaptureIndex==5 && Panel==EPanel::Display && TestTime>5) {ChooseDisplay(-1);CaptureIndex=3;Demo=true;StartRound();++CaptureIndex;}
    if(CaptureIndex==4 && TestTime>5.19) {Shot(TEXT("Dome"));CaptureIndex=40;}
    if(CaptureIndex==40 && TestTime>6.8) {Shot(TEXT("Start"));CaptureIndex=5;}
    if(CaptureIndex==5 && TestTime>8.65) Shot(TEXT("Live"));
    if(CaptureIndex==6 && TestTime>10.1) {Touch=TouchPreview=true;++CaptureIndex;}
    if(CaptureIndex==7 && TestTime>10.9) Shot(TEXT("Touch"));
    if(CaptureIndex==8 && TestTime>12) {Wide=true;Touch=TouchPreview=false;++CaptureIndex;}
    if(CaptureIndex==9 && TestTime>13) Shot(TEXT("Wide"));
    if(CaptureIndex==10 && TestTime>14) {Change(EPanel::Paused);++CaptureIndex;}
    if(CaptureIndex==11 && TestTime>14.4) Shot(TEXT("Pause"));
    if(CaptureIndex==12 && TestTime>15)
    {
        Act(0);Game.phase=Rush::Phase::Live;Game.ball={{3198,0},{910,0},117};
        Game.score[0]=4;Wide=false;++CaptureIndex;
    }
    if(CaptureIndex==13 && TestTime>15.7) Shot(TEXT("Scored"));
    if(CaptureIndex==14 && TestTime>18) Shot(TEXT("Final"));
    if(TestTime>18.8)
    {
        UE_LOG(LogTemp,Display,TEXT("ReefCheck completed. Results=%d, score=%d-%d"),int(Panel==EPanel::Results),Game.score[0],Game.score[1]);
        FPlatformMisc::RequestExit(false);
    }
}

// Inject events at the player-controller boundary, including two independent touch contacts.
void ARushController::RunInputTest()
{
    const FInputDeviceId Device=FInputDeviceId::CreateFromInternalId(0);
    auto Key=[&](FKey K,EInputEvent E=IE_Pressed,float V=1.f)
    {
        InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,Device,K,E,E==IE_Released?0:V,false,FPlatformTime::Cycles64()));
    };
    auto Contact=[&](int I,ETouchType::Type Kind,float X,float Y)
    {
        InputTouch(FTouchId(Device,ETouchIndex::Type(I)),Kind,FVector2D(X*Scale,Y*Scale),1,FPlatformTime::Cycles64());
    };
    auto Test=[&](bool Pass,const TCHAR* What)
    {
        if(!Pass) ++Failures;
        UE_LOG(LogTemp,Display,TEXT("ReefControls %s | %s"),Pass?TEXT("PASS"):TEXT("FAIL"),What);
    };
    switch(++TestFrame)
    {
        case 21: Test(SoundReady,TEXT("all eight loops and 32 calls loaded"));Key(EKeys::N);break;
        case 23: Test(Song==6,TEXT("skip music"));Key(EKeys::N,IE_Released);Key(EKeys::L);break;
        case 25: Test(Repeat,TEXT("repeat music"));Key(EKeys::L,IE_Released);break;
        case 32: Key(EKeys::Down); break;
        case 34: Test(Choice==1,TEXT("menu down")); Key(EKeys::Down,IE_Released);Key(EKeys::Up); break;
        case 36: Key(EKeys::Up,IE_Released);Key(EKeys::Enter); break;
        case 38:
            Test(Panel==EPanel::Play,TEXT("keyboard start"));
            Key(EKeys::Enter,IE_Released);
            if(Panel!=EPanel::Play) StartRound();
            Game.phase=Rush::Phase::Live;
            Key(EKeys::W); break;
        case 55:
            Test(Game.players[0].v.x>350,TEXT("swim"));
            Key(EKeys::W,IE_Released);Key(EKeys::LeftMouseButton);break;
        case 59:
            Test(Game.players[0].dash>0,TEXT("mouse dash"));Key(EKeys::LeftMouseButton,IE_Released);break;
        case 66: Key(EKeys::Gamepad_RightShoulder);break;
        case 70: Test(Game.players[0].guard>0,TEXT("controller block"));Key(EKeys::Gamepad_RightShoulder,IE_Released);break;
        case 80: Key(EKeys::Gamepad_FaceButton_Bottom); break;
        case 89:
            Test(Game.players[0].height>45,TEXT("controller jump"));Key(EKeys::Gamepad_FaceButton_Bottom,IE_Released);
            Key(EKeys::Gamepad_FaceButton_Top);break;
        case 91: Test(Wide,TEXT("controller camera"));Key(EKeys::Gamepad_FaceButton_Top,IE_Released);break;
        case 135: Key(EKeys::Gamepad_FaceButton_Right);break;
        case 151:
            Test(Game.players[0].down,TEXT("controller dive"));Key(EKeys::Gamepad_FaceButton_Right,IE_Released);break;
        case 160: Test(Game.players[0].breach>0,TEXT("dive release"));Key(EKeys::P);break;
        case 163: Test(Panel==EPanel::Paused,TEXT("pause"));Key(EKeys::P,IE_Released);Key(EKeys::Gamepad_Special_Right);break;
        case 166: Test(Panel==EPanel::Play,TEXT("controller resume"));Key(EKeys::Gamepad_Special_Right,IE_Released);break;
        case 215: Contact(0,ETouchType::Began,185,Height-175);break;
        case 218: Contact(0,ETouchType::Moved,260,Height-175);break;
        case 225:
            Test(Stick.X>.6 && Latched.move.y>.6,TEXT("touch swim"));
            Contact(1,ETouchType::Began,Width-138,Height-142);break;
        case 227:
            Test(Game.players[0].dash>0 && Finger==0,TEXT("two-finger dash"));
            Contact(1,ETouchType::Ended,Width-138,Height-142);Contact(0,ETouchType::Ended,260,Height-175);break;
        case 230: Contact(0,ETouchType::Began,Width-119,70);break;
        case 233:
            Test(Panel==EPanel::Paused,TEXT("touch pause"));
            Contact(0,ETouchType::Ended,Width-119,70);
            Act(4); break;
        case 236:
            Test(Panel==EPanel::Quality,TEXT("pause to settings"));
            Choice=FRushQuality::Resolution;Key(EKeys::Enter);break;
        case 239:
            Key(EKeys::Enter,IE_Released);
            Test(Panel==EPanel::Display,TEXT("open display from settings"));
            ChooseDisplay(1);break;
        case 242:
            Test(ConfirmTime>0 && Selected==1,TEXT("resolution confirmation"));
            ConfirmTime=.01f;break;
        case 248:
            Test(ConfirmTime==0 && Panel==EPanel::Quality && Selected==0,TEXT("timed display rollback"));
            Key(EKeys::Gamepad_DPad_Left);break;
        case 251:
            Key(EKeys::Gamepad_DPad_Left,IE_Released);
            Test(Draft.Values[1]==85 && Draft.Values[2]==80 && Quality.Values[1]==100,TEXT("preset preview is isolated"));
            Contact(0,ETouchType::Began,Width/2,Height/2-220);break;
        case 254:
            Contact(0,ETouchType::Moved,Width/2+100,Height/2-220);break;
        case 257:
            Test(Draft.Values[1]==75 && Draft.Values[0]==3,TEXT("touch drag for custom scale"));
            Contact(0,ETouchType::Ended,Width/2+100,Height/2-220);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Checks/NativeQuality.png")),false,false);break;
        case 261: Key(EKeys::Gamepad_Special_Right);break;
        case 265:
            Key(EKeys::Gamepad_Special_Right,IE_Released);
            Test(Panel==EPanel::Paused && Quality.Values[1]==75 && Spectators>2000 && Spectators<2600,TEXT("commit settings and update crowd"));
            Test(IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))->GetInt()==75,TEXT("native screen percentage"));
            Key(EKeys::G);break;
        case 268:
            Key(EKeys::G,IE_Released);Key(EKeys::Right);break;
        case 271:
            Key(EKeys::Right,IE_Released);Key(EKeys::Escape);break;
        case 274:
            Key(EKeys::Escape,IE_Released);
            Test(Panel==EPanel::Paused && Quality.Values[1]==75,TEXT("cancel settings retains applied scale"));
            OpenQuality();Choice=FRushQuality::Reset;Key(EKeys::Enter);break;
        case 278: Key(EKeys::Enter,IE_Released);Key(EKeys::Gamepad_Special_Right);break;
        case 282:
        {
            Test(Panel==EPanel::Paused && Quality.Values[1]==100 && Spectators==3008,TEXT("restore full quality and all spectators"));
            const FString File=FConfigCacheIni::NormalizeConfigIniPath(FPaths::ConvertRelativePathToFull(
                FPaths::CreateTempFilename(*FPaths::ProjectSavedDir(),TEXT("TestQuality"),TEXT(".ini"))));
            // A file discovered via Find is read-only. Register the writable
            // test file explicitly, then reload it from disk after flushing.
            FConfigFile Blank;
            GConfig->LoadFile(File,&Blank);
            FRushQuality Saved;
            Saved.SetPreset(1);
            Saved.Values[FRushQuality::Music]=35;
            Saved.Values[FRushQuality::Stats]=1;
            Saved.Values[FRushQuality::Cap]=2;
            Saved.Save(File);
            GConfig->Flush(true,File);
            GConfig->LoadFile(File);
            FRushQuality Loaded;
            Loaded.Load(File);
            Test(Loaded.Values[1]==85 && Loaded.Values[FRushQuality::Music]==35 && Loaded.Values[FRushQuality::Stats]==1 &&
                Loaded.Rate()==60,TEXT("quality, audio and frame cap round trip through separate ini"));
            GConfig->SetInt(TEXT("OtterRush"),TEXT("FrameLimitIndex"),-1,File);
            GConfig->SetInt(TEXT("OtterRush"),TEXT("RenderScale"),0,File);
            Loaded.Load(File);
            Test(Loaded.Values[1]==100 && Loaded.Rate()==0,TEXT("invalid settings recover safely"));
            GConfig->Flush(true,File);
            IFileManager::Get().Delete(*File);
            UE_LOG(LogTemp,Display,TEXT("ReefControls done | %d failures"),Failures);
            FPlatformMisc::RequestExit(false);break;
        }
    }
}
void ARushController::RunRideTest(float Dt)
{
    TestTime+=Dt;
    auto& A=Game.players[0];
    if(++TestFrame==75)
    {
        StartRound(); Intro=0; Game.phase=Rush::Phase::Live;
        A.p={0,2350}; A.face={0,1}; Wide=false;
        InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),EKeys::S,IE_Pressed,FPlatformTime::Cycles64()));
    }
    if(TestFrame>75 && TestFrame<=530) Game.ball={{0,-1200},{},116,0};
    if(TestFrame>530) Game.ball={{1130,160},{},255,0};
    if(TestFrame==128 || TestFrame==159 || TestFrame==215 || TestFrame==316 || TestFrame==397 || TestFrame==501 || TestFrame==575)
    {
        FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Checks")/FString::Printf(TEXT("Ride%d.png"),TestFrame));
        FScreenshotRequest::RequestScreenshot(File,false,false);
        UE_LOG(LogTemp,Display,TEXT("Ride %d active=%d : y=%.0f z=%.0f progress=%.0f"),TestFrame,A.riding,A.p.y,A.height,A.travel);
    }
    if(TestFrame==530)
    {
        if(A.riding || A.travel<Rush::Crossing-1 || A.p.length()>Rush::Shore-250)
            UE_LOG(LogTemp,Error,TEXT("Dome exit failed to return to the pool"));
        UE_LOG(LogTemp,Display,TEXT("Ride complete | travel %.1f | active %d"),A.travel,A.riding);
        StartRound(); Game.phase=Rush::Phase::Live; Intro=0; Wide=false;
        A.p={-1150,75}; A.face={1,0}; Game.ball={{1130,160},{},255,0};
        auto Device=FInputDeviceId::CreateFromInternalId(0);
        InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,Device,EKeys::S,IE_Released,0.f,false,FPlatformTime::Cycles64()));
        InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,Device,EKeys::E,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
    }
    if(TestFrame==585)
    {
        if(!A.down || View.z>=-3) UE_LOG(LogTemp,Error,TEXT("Dive view did not submerge"));
        FPlatformMisc::RequestExit(false);
    }
}

// Offline capture from the same game viewport, using the fixed-step match and the live mixer.
// First show a seeded bot match. A second kickoff demonstrates a held right input on the rim.
bool ARushController::FilmFrame()
{
    ++TestFrame;
    if(TestFrame==1) { StartRound(); Intro=0; }
    if(TestFrame<60) return true;
    if(TestFrame==60)
    {
        Frames.Reset(IFileManager::Get().CreateFileWriter(*(FPaths::ProjectSavedDir()/TEXT("Rush.bgra"))));
        Track.Reset(IFileManager::Get().CreateFileWriter(*(FPaths::ProjectSavedDir()/TEXT("Rush.pcm"))));
        if(!Frames || !Track) {FPlatformMisc::RequestExit(false);return false;}
        Grab=UGameViewportClient::OnScreenshotCaptured().AddLambda([this](int32 W,int32 H,const TArray<FColor>& Pixels)
        {
            if(W!=2560 || H!=1440 || Pixels.Num()!=W*H || !Frames) return;
            Frames->Serialize(const_cast<FColor*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor));
            if(++CaptureIndex%240==0) UE_LOG(LogTemp,Display,TEXT("Filmed %d frames"),CaptureIndex);
        });
    }
    if(TestFrame==180)
    {
        StartRound(); Game.start(); Intro=0; Demo=false; Wide=false;
        Game.phase=Rush::Phase::Live; Game.elapsed=11; Game.clock=109;
        Game.players[0].p={-2400,68}; Game.players[0].face={1,0};
        Game.ball={{552,0},{-108,0},114,0};
        Game.players[1].p={-2050,-1440};
        Game.players[2].p={2680,260}; Game.players[3].p={2470,1450};
    }
    if(TestFrame==2220)
    {
        Game.start(); Demo=false; Wide=false; Change(EPanel::Title);
        Call(14,true);
        Age=2.52f; Flash=0;
    }
    if(TestFrame==420)
    {
        StartRound(); Game.start(1,617); Demo=true; Intro=0;Game.timer=.49f;
    }
    if(TestFrame==1020)
    {
        UE_LOG(LogTemp,Display,TEXT("Film match | %d-%d | %d touches"),Game.score[0],Game.score[1],Game.touches);
        // Isolate a shot aimed just outside passive reach at the blue goal.
        StartRound(); Game.start(); Intro=0; Demo=false; Game.phase=Rush::Phase::Live;
        Game.elapsed=48; Game.clock=72;
        Game.players[0].p={-2830,-95}; Game.players[0].face={1,0};
        Game.ball={{-475,228},{-2020,-54},148,320};
        Game.players[1].p={-800,-1240};Game.players[2].p={-55,318};Game.players[3].p={1200,-280};
    }
    if(TestFrame==1200)
    {
        UE_LOG(LogTemp,Display,TEXT("Trailer block | %d saves | %d conceded"),Game.blocks,Game.score[1]);
        StartRound(); Game.start(); Intro=0; Game.phase=Rush::Phase::Live;
        Game.elapsed=56; Game.clock=64;
        Game.players[0].p={720,-98}; Game.players[0].face={1,0};
        Game.ball={{2070,0},{-144,0},362,783};
        Game.players[2].p={-730,920};Game.players[3].p={-950,-1010};
    }
    if(TestFrame==1380)
    {
        UE_LOG(LogTemp,Display,TEXT("Trailer aerial | %d shots | %d goals"),Game.shots,Game.score[0]);
        StartRound(); Game.start(1,1); Intro=0; Demo=false;
        Game.phase=Rush::Phase::Live;
        Game.elapsed=7; Game.clock=113;
        Game.ball.p={670,-700}; Game.ball.v={-580,120};
        Game.players[0].p={0,2350}; Game.players[0].face={0,1};
    }
    if(TestFrame==1860)
    {
        UE_LOG(LogTemp,Display,TEXT("Film ride | progress %.0f | touches %d | live %d"),
            Game.players[0].travel,Game.touches,Game.phase==Rush::Phase::Live);
        StartRound(); Game.start(1,514); Intro=0; Demo=true; Wide=true;
        Game.phase=Rush::Phase::Live;
    }
    if(TestFrame==1944) Wide=false;
    if(TestFrame>=2400)
    {
        CloseFilm();
        UE_LOG(LogTemp,Display,TEXT("Film complete | %d frames"),CaptureIndex);
        FPlatformMisc::RequestExit(false);
        return false;
    }
    FScreenshotRequest::RequestScreenshot(TEXT("Gameplay"),false,false);
    return true;
}
void ARushController::CloseFilm()
{
    if(Grab.IsValid()) UGameViewportClient::OnScreenshotCaptured().Remove(Grab);
    Grab.Reset(); Frames.Reset(); Track.Reset();
}

// Drive the real viewport delegates with four non-contiguous input IDs.
void ARushController::RunLocalTest()
{
    auto* Client=GetWorld()->GetGameViewport();
    auto Tap=[&](int Id,FKey Key)
    {
        for(auto Type:{IE_Pressed,IE_Released})
            Client->InputKey(FInputKeyEventArgs(Client->Viewport,FInputDeviceId::CreateFromInternalId(Id),Key,Type,FPlatformTime::Cycles64()));
    };
    auto Shot=[&](const TCHAR* Name)
    {
        FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Checks")/(FString(Name)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(File,false,false);
    };
    auto Test=[&](bool Pass,const TCHAR* What)
    {
        if(!Pass) ++Failures;
        UE_LOG(LogTemp,Display,TEXT("ReefLocal %s | %s"),Pass?TEXT("PASS"):TEXT("FAIL"),What);
    };
    const auto Join=EKeys::Gamepad_FaceButton_Bottom;
    const auto Menu=EKeys::Gamepad_Special_Right;
    const auto Back=EKeys::Gamepad_FaceButton_Right;
    switch(++TestFrame)
    {
        case 30: Shot(TEXT("LocalTitle"));Tap(5,EKeys::Gamepad_FaceButton_Left);break;
        case 33: Tap(5,Join);Tap(5,Join);Tap(3,Join);Tap(1,Join);break;
        case 37:
            Test(Panel==EPanel::Lobby && OpenSeat()==3 && Devices[1]==3,TEXT("unique seats and join order"));
            Shot(TEXT("LocalLobby"));Tap(6,Join);break;
        case 41: Tap(1,Menu);break;
        case 49:
            Test(Game.local && Views.Num()==4 && Panel==EPanel::Play,TEXT("one match, four local players"));
            if(Views.Num()!=4) {TestFrame=380;break;}
            Game.phase=Rush::Phase::Live;Game.ball.height=105;
            break;
        case 74: Shot(TEXT("LocalMatch"));break;
        case 78:
            Tap(3,EKeys::Gamepad_FaceButton_Top);
            Tap(5,EKeys::Gamepad_RightShoulder);
            Tap(6,Join);
            Client->InputKey(FInputKeyEventArgs(Client->Viewport,FInputDeviceId::CreateFromInternalId(1),Back,IE_Pressed,FPlatformTime::Cycles64()));
            Client->InputAxis(FInputKeyEventArgs(Client->Viewport,FInputDeviceId::CreateFromInternalId(6),EKeys::Gamepad_LeftY,1.f,1.f/60,1,FPlatformTime::Cycles64()));
            break;
        case 90:
            Test(Game.players[0].guard>0 && Game.players[3].height>50 && Game.players[3].v.x< -200,TEXT("simultaneous block, jump and independent steering"));
            Client->InputAxis(FInputKeyEventArgs(Client->Viewport,FInputDeviceId::CreateFromInternalId(6),EKeys::Gamepad_LeftY,0.f,1.f/60,1,FPlatformTime::Cycles64()));
            Test(!Wide && Views[1]->Wide && !Views[2]->Wide && !Views[3]->Wide,TEXT("individual overhead camera"));break;
        case 107:
            Test(Game.players[2].down && Views[2]->View.z<0 && View.z>0,TEXT("underwater and surface cameras"));
            Test(HiddenPrimitiveComponents.Contains(Bed) && !Views[2]->HiddenPrimitiveComponents.Contains(Bed),
                TEXT("only submerged cameras draw the pool bed"));
            Test(Views[1]->HiddenPrimitiveComponents.Contains(Roof) && !HiddenPrimitiveComponents.Contains(Roof),
                TEXT("only overhead cameras hide the roof"));
            Shot(TEXT("LocalDive"));break;
        case 109:
            Receive({Rush::Effect::Block,Game.ball.p,Game.ball.height,2});
            Test(Highlight[2]>0 && Highlight[0]==0 && HighlightKind[2]==Rush::Effect::Block,
                TEXT("player three block feedback stays in their view"));break;
        case 113:
            TestTime=Game.clock;Unplug(1);Tap(5,Join);Tap(6,Menu);break;
        case 120:
            Test(Panel==EPanel::Paused && OpenSeat()==2 && Game.clock==TestTime,TEXT("unplug pauses, occupied pads cannot steal a seat"));
            Shot(TEXT("LocalLost"));Tap(7,Join);break;
        case 125: Tap(7,Menu);break;
        case 131:
            Test(Panel==EPanel::Play && Devices[2]==7 && Game.clock<TestTime,TEXT("replacement keeps team and resumes"));
            Game.score[1]=4; Game.ball={{-3198,0},{-910,0},117}; break;
        case 135:
            Test(Game.score[1]==5 && Game.phase==Rush::Phase::Goal,TEXT("Coral goal"));
            Game.timer=.01f;break;
        case 140: Test(Panel==EPanel::Results,TEXT("results"));Tap(3,Menu);break;
        case 145:
            Test(Game.local && Game.score[1]==0 && Game.phase==Rush::Phase::Ready && Devices[2]==7,TEXT("rematch"));
            Tap(7,Menu);break;
        case 148: Tap(5,Back);break;
        case 153:
            Test(Panel==EPanel::Title && !Game.local && Views.IsEmpty() && UGameplayStatics::GetNumLocalPlayerControllers(this)==1,TEXT("tear down extra cameras and players"));
            StartRound();break;
        case 168:
            Test(Panel==EPanel::Play && !Game.local,TEXT("solo after split screen"));
            Shot(TEXT("LocalSolo"));break;
        case 171: Change(EPanel::Title);Tap(6,EKeys::Gamepad_FaceButton_Left);break;
        case 174: Tap(6,Join);break;
        case 177: Tap(6,Menu);break;
        case 181:
            Test(Game.humanMask==1 && Views.Num()==1,TEXT("one human gets the entire screen"));
            Game.phase=Rush::Phase::Live;break;
        case 196:
            Test(!Game.players[0].v.length() && Game.players[1].v.length()>100 && Game.players[2].v.length()>100 && Game.players[3].v.length()>100,TEXT("three bots and one idle human"));
            Tap(6,Menu);break;
        case 199: Tap(6,Back);break;
        case 202: Tap(3,EKeys::Gamepad_FaceButton_Left);break;
        case 205: Tap(3,Join);Tap(5,Join);break;
        case 208: Tap(5,Menu);break;
        case 213:
            Test(Views.Num()==2 && Game.humanMask==3,TEXT("two local teammates"));
            Game.phase=Rush::Phase::Live;Game.elapsed=1;break;
        case 232:
            Test(Game.players[2].v.length()>100 && Game.players[3].v.length()>100,TEXT("two Coral bots"));
            Shot(TEXT("BotsCoop"));Tap(3,Menu);break;
        case 234: TestTime=Game.clock;Tap(5,EKeys::Gamepad_RightShoulder);break;
        case 235:
            Test(Panel==EPanel::Quality && Client->IsSplitscreenForceDisabled(),TEXT("shared settings from player two"));
            Tap(5,EKeys::Gamepad_DPad_Left);break;
        case 236: Tap(5,Menu);break;
        case 237:
            Test(Panel==EPanel::Paused && Game.clock==TestTime && !Client->IsSplitscreenForceDisabled() && Quality.Values[1]==85,TEXT("apply restores both views while paused"));
            Tap(3,Back);break;
        case 238: Tap(3,EKeys::Gamepad_FaceButton_Left);break;
        case 241: Tap(3,Join);Tap(5,Join);break;
        case 244: Tap(5,EKeys::Gamepad_FaceButton_Top);break;
        case 247: Shot(TEXT("BotsLobby"));Tap(3,Menu);break;
        case 251:
            Test(Views.Num()==2 && Game.humanMask==5 && Views[1]->LocalSeat==2,TEXT("two opponents with independent cameras"));
            Game.phase=Rush::Phase::Live;Game.elapsed=1;Tap(5,Join);break;
        case 267:
            Test(Game.players[2].height>80 && Game.players[1].v.length()>100 && Game.players[3].v.length()>100,TEXT("P2 controls Coral with a bot on each team"));
            Shot(TEXT("BotsDuel"));break;
        case 269: Tap(5,EKeys::Gamepad_FaceButton_Top);break;
        case 273: TestTime=Game.clock;Unplug(3);break;
        case 278: Test(OpenSeat()==0 && Game.clock==TestTime,TEXT("only missing humans block resume"));Tap(5,EKeys::Gamepad_FaceButton_Left);break;
        case 284:
            Test(Views.Num()==1 && Game.humanMask==4 && LocalSeat==2 && Game.clock<TestTime,TEXT("bot takes over disconnected P1 without restarting"));
            Test(Wide,TEXT("survivor keeps overhead camera after bot takeover"));
            Tap(5,Menu);break;
        case 288: Tap(5,Back);break;
        case 292: Tap(5,EKeys::Gamepad_FaceButton_Left);break;
        case 296: Tap(5,Join);Tap(6,Join);Tap(7,Join);break;
        case 301: Tap(7,Menu);break;
        case 310:
            Test(Views.Num()==3 && Game.humanMask==7,TEXT("three local views"));
            Game.phase=Rush::Phase::Live;Game.elapsed=1;break;
        case 337:
            Test(Game.players[3].v.length()>100 && !Game.players[2].v.length(),TEXT("only the last seat is a bot"));
            Shot(TEXT("BotsThree"));break;
        case 340: Unplug(7);Tap(1,Join);break;
        case 345: Tap(1,Menu);break;
        case 353:
            Test(Devices[2]==1 && Devices[3]<0 && Game.humanMask==7 && Panel==EPanel::Play,TEXT("replacement takes the missing seat, leaving the bot alone"));
            Tap(1,Menu);break;
        case 357: Tap(1,Back);break;
        case 363:
            Test(Panel==EPanel::Title && LocalSeat==0 && Views.IsEmpty(),TEXT("return to title from three views"));break;
    }
    if(TestFrame>376)
    {
        UE_LOG(LogTemp,Display,TEXT("ReefLocal done | %d failures"),Failures);
        FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
    }
}

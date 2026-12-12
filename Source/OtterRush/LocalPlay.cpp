#include "RushGame.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CoreDelegates.h"

// Read devices at the viewport before Unreal routes them to a local user.
// The four seats are assigned in join order, even for sparse hardware IDs.
void ARushController::BindPads()
{
    auto* Client=GetWorld()->GetGameViewport();
    Client->OnOverrideInputKey().BindUObject(this,&ARushController::OnPadKey);
    Client->OnOverrideInputAxis().BindUObject(this,&ARushController::OnPadAxis);
    IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddWeakLambda(this,
        [this](EInputDeviceConnectionState State,FPlatformUserId,FInputDeviceId Device)
        {
            if(State==EInputDeviceConnectionState::Disconnected) Unplug(Device.GetId());
        });
    FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this,&ARushController::LostFocus);
}
void ARushController::UnbindPads()
{
    if(auto* Client=GetWorld()->GetGameViewport())
    {
        if(Client->OnOverrideInputKey().IsBoundToObject(this)) Client->OnOverrideInputKey().Unbind();
        if(Client->OnOverrideInputAxis().IsBoundToObject(this)) Client->OnOverrideInputAxis().Unbind();
    }
    IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().RemoveAll(this);
    FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
}
void ARushController::LostFocus()
{
    Pads.Reset();
    Presses.Reset();
    if(Game.local && Panel==EPanel::Play) Change(EPanel::Paused);
}
void ARushController::Unplug(int Device)
{
    Pads.Remove(Device);
    Presses.RemoveAll([Device](const FPadPress& P){return P.Device==Device;});
    for(int& Id:Devices)
    {
        if(Id!=Device) continue;
        Id=-1;
        if(Game.local && Panel==EPanel::Play)
        {
            Presses.Reset();
            Change(EPanel::Paused);
        }
    }
}
unsigned ARushController::JoinedMask() const
{
    unsigned Mask=0;
    for(int i=0;i<4;i++) if(Devices[i]>=0) Mask|=1u<<i;
    return Mask;
}
int ARushController::PlayerNumber(int Slot) const
{
    unsigned Mask=Game.local?Game.humanMask:JoinedMask();
    return FMath::CountBits(Mask&((1u<<Slot)-1))+1;
}
int ARushController::OpenSeat() const
{
    // Bots are only available to join before kickoff. During a match, a
    // replacement controller goes directly to a disconnected human's seat.
    for(int i=0;i<4;i++) if(Devices[i]<0 && (!Game.local || Game.human(i))) return i;
    return -1;
}
bool ARushController::OnPadAxis(FInputKeyEventArgs& Event,float& Value,float&,int32&)
{
    if(!Event.IsGamepad() || !Event.InputDevice.IsValid()) return false;
    auto& PadState=Pads.FindOrAdd(Event.InputDevice.GetId());
    if(Event.Key==EKeys::Gamepad_LeftY) PadState.Stick.x=Value;
    if(Event.Key==EKeys::Gamepad_LeftX) PadState.Stick.y=Value;
    return Panel==EPanel::Lobby || Game.local;
}
bool ARushController::OnPadKey(FInputKeyEventArgs& Event)
{
    if(!Event.IsGamepad() || !Event.InputDevice.IsValid()) return false;
    const int Id=Event.InputDevice.GetId();
    const FKey Key=Event.Key;
    if(Event.Event==IE_Axis) return OnPadAxis(Event,Event.AmountDepressed,Event.DeltaTime,Event.NumSamples);
    auto& Device=Pads.FindOrAdd(Id);
    if(Key==EKeys::Gamepad_FaceButton_Right) Device.Dive=Event.Event!=IE_Released;
    if(Key==EKeys::Gamepad_LeftTrigger) Device.Trigger=Event.Event!=IE_Released;
    if(Panel!=EPanel::Lobby && !Game.local && !(Panel==EPanel::Title && Key==EKeys::Gamepad_FaceButton_Left)) return false;
    if(Event.Event==IE_Pressed) Presses.Add({Id,Key});
    return true;
}

void ARushController::CreateViews()
{
    const int Count=FMath::CountBits(JoinedMask());
    if(!Count || Panel!=EPanel::Lobby) return;
    SoloWide=Wide;
    Views.Add(this);
    for(int i=1;i<Count;i++)
    {
        auto* Player=Cast<ARushController>(UGameplayStatics::CreatePlayer(this,i,true));
        if(!Player || !Player->RigCamera)
        {
            if(Player) UGameplayStatics::RemovePlayer(Player,true);
            CloseViews();
            SplitError=true;
            return;
        }
        Views.Add(Player);
    }
    AssignViews();
    Pool->SetMaterial(0,Water);
    Water->SetScalarParameterValue(TEXT("SplitPlay"),1);
    ClearPool->SetVisibility(true);
    StartRound();
}
void ARushController::AssignViews()
{
    // A bot taking over P1 can move another swimmer to the main viewport.
    // Preserve camera state by swimmer, independent of viewport order.
    std::array<Rush::ChaseView,4> Lenses{};
    std::array<bool,4> Overhead{};
    if(Game.local) for(auto& Player:Views)
    {
        Lenses[Player->LocalSeat]=Player->View;
        Overhead[Player->LocalSeat]=Player->Wide;
    }
    int Index=0;
    for(int i=0;i<4;i++)
    {
        if(Devices[i]<0) continue;
        auto& Player=Views[Index++];
        Player->LocalSeat=i;
        Player->Wide=Overhead[i];
        Player->View=Lenses[i];
        Player->Snap=!Game.local;
    }
    while(Views.Num()>Index)
    {
        auto* Player=Views.Last().Get();
        Views.Pop();
        UGameplayStatics::RemovePlayer(Player,true);
    }
}
void ARushController::FillVacancies()
{
    if(!Game.local || OpenSeat()<0 || !JoinedMask()) return;
    Game.setLineup(JoinedMask());
    AssignViews();
    if(Panel==EPanel::Results) StartRound();
    else {Change(EPanel::Play);Snap=true;}
}
void ARushController::CloseViews()
{
    if(!Views.IsEmpty())
    {
        for(int i=Views.Num()-1;i>0;i--) UGameplayStatics::RemovePlayer(Views[i],true);
        Views.Reset();
        LocalSeat=0;
        HiddenPrimitiveComponents.Reset();
        Water->SetScalarParameterValue(TEXT("SplitPlay"),0);
        ClearPool->SetVisibility(false);
        Wide=SoloWide;
        Game.start(Level);
        View={};
    }
    SplitError=false;
    for(int& Id:Devices) Id=-1;
    FlushPressedKeys();
}
void ARushController::LocalControls()
{
    TArray<FPadPress> ButtonsDown=MoveTemp(Presses);
    if(Panel==EPanel::Title) {Act(5);return;}
    if(Panel==EPanel::Paused && ButtonsDown.ContainsByPredicate([](const FPadPress& P){
        return P.Key==EKeys::Gamepad_RightShoulder;
    })) {OpenQuality();return;}
    const bool Lobby=Panel==EPanel::Lobby;
    const bool Playing=Panel==EPanel::Play;
    const bool Missing=Game.local && OpenSeat()>=0;
    if(Lobby && JoinedMask()!=5)
    {
        // Compact gaps left by a controller leaving before kickoff.
        int Next=0;
        for(int Id:Devices) if(Id>=0) Devices[Next++]=Id;
        while(Next<4) Devices[Next++]=-1;
    }
    bool Confirm=WasInputKeyJustPressed(EKeys::Enter);
    bool Menu=WasInputKeyJustPressed(EKeys::P);
    bool Back=WasInputKeyJustPressed(EKeys::Escape);
    bool Switch=false,Fill=false;
    if(Lobby && WasInputKeyJustPressed(EKeys::LeftMouseButton))
    {
        float X,Y;
        if(GetMousePosition(X,Y)) for(auto& Button:Buttons)
            if(Button.Has({X/Scale,Y/Scale}))
            {
                Confirm|=Button.Index==0;
                Back|=Button.Index==1;
                Switch|=Button.Index==2;
            }
    }
    for(const auto& Press:ButtonsDown)
    {
        const auto Key=Press.Key;
        int i=0;
        while(i<4 && Devices[i]!=Press.Device) ++i;
        if(!Playing && Key==EKeys::Gamepad_FaceButton_Right) Back=true;
        if(i==4)
        {
            if(Lobby && JoinedMask()==5 && Key==EKeys::Gamepad_FaceButton_Bottom) Swap(Devices[1],Devices[2]);
            const int Free=OpenSeat();
            if(!Playing && Free>=0 && Key==EKeys::Gamepad_FaceButton_Bottom)
            {
                Devices[Free]=Press.Device;
                Sound(15);
            }
            continue;
        }
        if(Key==EKeys::Gamepad_Special_Right) Menu=true;
        if(!Playing)
        {
            Confirm|=!Lobby && Key==EKeys::Gamepad_FaceButton_Bottom;
            Switch|=Lobby && Key==EKeys::Gamepad_FaceButton_Top;
            Fill|=Missing && Key==EKeys::Gamepad_FaceButton_Left;
            if(Lobby && Key==EKeys::Gamepad_DPad_Left) Level=(Level+2)%3;
            if(Lobby && Key==EKeys::Gamepad_DPad_Right) Level=(Level+1)%3;
            continue;
        }
        auto& Move=Commands[i];
        Move.burst|=Key==EKeys::Gamepad_FaceButton_Left || Key==EKeys::Gamepad_RightTrigger;
        Move.jump|=Key==EKeys::Gamepad_FaceButton_Bottom;
        Move.block|=Key==EKeys::Gamepad_RightShoulder;
        if(Key==EKeys::Gamepad_FaceButton_Top)
        {
            auto& Player=Views[PlayerNumber(i)-1];
            Player->Wide=!Player->Wide;
            Player->Snap=true;
        }
    }
    if(!Playing)
    {
        if(Switch && FMath::CountBits(JoinedMask())==2) Swap(Devices[1],Devices[2]);
        if(Back) Change(EPanel::Title);
        else if(Fill) FillVacancies();
        else if(!Missing && (Menu || Confirm))
        {
            if(Lobby) CreateViews();
            else if(Panel==EPanel::Results) StartRound();
            else Change(EPanel::Play);
        }
        return;
    }
    if(Missing || Menu || Back) {Change(EPanel::Paused);return;}
    for(auto& Player:Views)
    {
        int i=Player->LocalSeat;
        auto& Device=Pads.FindOrAdd(Devices[i]);
        Rush::Vec Move=Device.Stick;
        float Length=Move.length();
        Move=Length>.16f?Move.unit()*FMath::Min(1.f,(Length-.16f)/.82f):Rush::Vec{};
        Commands[i].move=Player->View.steer(Move,Player->Wide,Game.phase==Rush::Phase::Live);
        Commands[i].dive=Device.Dive || Device.Trigger;
    }
}
void ARushController::LocalLenses(float Dt)
{
    Underwater->SetScalarParameterValue(TEXT("Seconds"),Age);
    for(auto& Player:Views)
    {
        auto& Lens=Player->View;
        Lens.update(Game,Player->Wide,Dt,Player->Snap,Player->LocalSeat);
        Player->Snap=false;
        const FVector Eye(Lens.pos.x,Lens.pos.y,Lens.z+FMath::Sin(Age*84)*Shake*Quality.Fraction(FRushQuality::Motion));
        Player->RigCamera->SetActorLocationAndRotation(Eye,FRotator(Lens.pitch,Lens.yaw,Lens.roll));
        const float Aspect=(Width/Height)*(Views.Num()==2?.5f:Views.Num()==3 && Player==Views.Last()?2.f:1.f);
        const float Extra=FMath::Max(1.f,Aspect/(16.f/9.f));
        const float Fov=FMath::RadiansToDegrees(2*FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Lens.fov*.5f))*Extra));
        Player->RigCamera->GetCameraComponent()->SetFieldOfView(Fov);
        // Hide just one of the two surfaces per view. A submerged camera
        // sees through the water while the other three retain their wakes.
        auto& Hidden=Player->HiddenPrimitiveComponents;
        Hidden.Reset();
        Hidden.Add(Eye.Z< -3?Pool:ClearPool);
        if(Eye.Z>=20) Hidden.Add(Bed);
        if(Player->Wide && Game.phase!=Rush::Phase::Goal)
        {
            Hidden.Add(Roof);
            Hidden.Add(Glass);
        }
    }
}

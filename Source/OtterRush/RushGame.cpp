#include "RushGame.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
FVector XYZ(Rush::Vec V,float H=0) { return {V.x,V.y,H}; }
float Heading(Rush::Vec V) { return FMath::RadiansToDegrees(FMath::Atan2(V.y,V.x)); }
float Approach(float Rate,float Dt) { return 1-FMath::Exp(-Rate*Dt); }
}
ARushGameMode::ARushGameMode()
{
    DefaultPawnClass=nullptr;
    PlayerControllerClass=ARushController::StaticClass();
    HUDClass=ARushHUD::StaticClass();
}
ARushController::ARushController()
{
    bAutoManageActiveCameraTarget=false;
    bEnableTouchEvents=true;
}
UStaticMesh* ARushController::Shape(const FString& Name)
{
    if(UStaticMesh** Found=Shapes.Find(Name)) return *Found;
    UStaticMesh* Out=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Reef/SM_%s.SM_%s"),*Name,*Name));
    ensureAlwaysMsgf(Out,TEXT("Missing Blender mesh %s"),*Name);
    Shapes.Add(Name,Out);
    return Out;
}
UStaticMeshComponent* ARushController::Part(const FString& Name,USceneComponent* Parent)
{
    auto* C=NewObject<UStaticMeshComponent>(Stage);
    C->SetupAttachment(Parent?Parent:Stage->GetRootComponent());
    C->SetMobility(EComponentMobility::Movable);
    C->SetStaticMesh(Shape(Name));
    if(Finish) C->SetMaterial(0,Finish);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCanEverAffectNavigation(false);
    C->SetCastShadow(false);
    C->RegisterComponent();
    return C;
}
void ARushController::BuildStage()
{
    Stage=GetWorld()->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(Stage);
    Stage->SetRootComponent(Root);
    Root->RegisterComponent();
    Finish=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Reef/M_Surface.M_Surface")),this);
    Crowd=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Reef/M_Crowd.M_Crowd")),this);
    auto* Pool=Part(TEXT("Lagoon"));
    Water=Pool->CreateDynamicMaterialInstance(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Reef/M_Water.M_Water")));
    auto* Floor=Part(TEXT("Lagoon"));
    Floor->SetMaterial(0,Water);
    Floor->SetWorldLocation(FVector(0,0,-660));
    Floor->SetWorldScale3D(FVector(2,2,1));
    Part(TEXT("Horizon"))->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Reef/M_Sky.M_Sky")));
    Part(TEXT("Atoll"))->SetWorldScale3D(FVector(1.65,1.65,1.5));
    Part(TEXT("Coast"))->SetWorldScale3D(FVector(2.12,2.12,1));
    Roof=Part(TEXT("Canopy"));
    Roof->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Reef/M_Ribs.M_Ribs")));
    FixedStadium.Add({Roof,Roof->GetComponentTransform()});
    Part(TEXT("Glass"))->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Reef/M_Glass.M_Glass")));
    for(int i=0;i<16;i++)
    {
        FRotator Angle(0,i*22.5,0);
        FString Team=Angle.Vector().X>0?TEXT("1"):TEXT("0");
        auto* Seats=Part(TEXT("Tribune")+Team);
        auto* Rail=i%8?Part(TEXT("Rail")+Team):nullptr;
        Seats->SetWorldRotation(Angle);
        Seats->SetWorldScale3D(FVector(2.18,2.18,2.4));
        if(Rail) Rail->SetWorldScale3D(FVector(2.09,2.09,1.6));
        if(Rail) Rail->SetWorldRotation(Angle);
        FillStand(Seats,Team==TEXT("1")?1:0,i);
        FixedStadium.Add({Seats,Seats->GetComponentTransform()});
        if(Rail) FixedStadium.Add({Rail,Rail->GetComponentTransform()});
    }
    for(int i=0;i<2;i++)
    {
        Goals[i]=Part(FString::Printf(TEXT("Goal%d"),i));
        Goals[i]->SetWorldScale3D(FVector(1.36,1.724,1.858));
        Goals[i]->SetWorldLocationAndRotation(FVector((i?1:-1)*Rush::Line,0,0),FRotator(0,i?0:180,0));
        Goals[i]->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Reef/M_Net.M_Net")));
        FixedStadium.Add({Goals[i],Goals[i]->GetComponentTransform()});
    }
    Ball=Part(TEXT("Starball"));
    for(int i=0;i<4;i++)
    {
        auto& R=Otters[i];
        R.Body=Part(FString::Printf(TEXT("Otter%d"),i));
        R.Left=Part(FString::Printf(TEXT("Paw%d"),i),R.Body);
        R.Right=Part(FString::Printf(TEXT("Paw%d"),i),R.Body);
        R.Tail=Part(FString::Printf(TEXT("Tail%d"),i),R.Body);
        R.Head=Part(FString::Printf(TEXT("Head%d"),i),R.Body);
        R.FootL=Part(FString::Printf(TEXT("Foot%d"),i),R.Body);
        R.FootR=Part(FString::Printf(TEXT("Foot%d"),i),R.Body);
        R.FootL->SetRelativeLocation(FVector(-76,-27,0));
        R.FootR->SetRelativeLocation(FVector(-76,27,0));
        R.Left->SetRelativeLocation(FVector(12,-45,23));
        R.Left->SetRelativeScale3D(FVector(1,-1,1));
        R.Right->SetRelativeLocation(FVector(12,45,23));
        R.Tail->SetRelativeLocation(FVector(-91,0,-3));
    }
    const TCHAR* Names[]={TEXT("Drop"),TEXT("Foam"),TEXT("Ripple"),TEXT("Confetti"),TEXT("Petal"),TEXT("Wake")};
    for(int i=0;i<6;i++)
    {
        auto* C=NewObject<UInstancedStaticMeshComponent>(Stage);
        C->SetupAttachment(Root); C->SetStaticMesh(Shape(Names[i])); C->SetMaterial(0,Finish);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->SetCastShadow(false); C->RegisterComponent();
        Fx[i]=C;
    }
}
void ARushController::BeginPlay()
{
    Super::BeginPlay();
    if(!IsLocalController()) return;
    RideTest=FParse::Param(FCommandLine::Get(),TEXT("ReefRide"));
    InputTest=FParse::Param(FCommandLine::Get(),TEXT("ReefControls"));
    Demo=FParse::Param(FCommandLine::Get(),TEXT("Spectate"));
    Filming=FParse::Param(FCommandLine::Get(),TEXT("ReefFilm"));
    CleanFilm=Filming && FParse::Param(FCommandLine::Get(),TEXT("CleanFilm"));
    CleanShot=CleanFilm;
    Verify=FParse::Param(FCommandLine::Get(),TEXT("ReefCheck"));
    TouchPreview=FParse::Param(FCommandLine::Get(),TEXT("TouchLayout"));
    Touch=TouchPreview || PLATFORM_IOS || PLATFORM_ANDROID;
    for(int& Id:TouchIds) Id=-1;
    RigCamera=GetWorld()->SpawnActor<ACameraActor>();
    auto* Lens=RigCamera->GetCameraComponent();
    Lens->bConstrainAspectRatio=false;
    Lens->bOverrideAspectRatioAxisConstraint=true;
    Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    auto& P=Lens->PostProcessSettings;
    P.bOverride_AutoExposureMethod=true; P.AutoExposureMethod=AEM_Manual;
    P.bOverride_AutoExposureApplyPhysicalCameraExposure=true; P.AutoExposureApplyPhysicalCameraExposure=false;
    P.bOverride_AutoExposureBias=true; P.AutoExposureBias=0;
    P.bOverride_BloomIntensity=true; P.BloomIntensity=.58f;
    P.bOverride_VignetteIntensity=true; P.VignetteIntensity=.26f;
    P.bOverride_ColorSaturation=true; P.ColorSaturation=FVector4(1,1,1,1.07);
    SetViewTarget(RigCamera);
    BuildStage();
    Wordmark=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Reef/T_Wordmark.T_Wordmark"));
    if(!Verify && !RideTest && !InputTest && !Filming) LoadPreferences();
    LoadSoundbank();
    Game.start();
    Change(EPanel::Title);
    if(!Filming) Call(0,true);
    if(Demo || FParse::Param(FCommandLine::Get(),TEXT("Kickoff"))) StartRound();
    Pose(0); UpdateLens(0);
    UE_LOG(LogTemp,Display,TEXT("Glasswater ready | %d Blender meshes | %d fans | 120 Hz simulation"),Shapes.Num(),Spectators);
}
void ARushController::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Filming) CloseFilm();
    if(Audio) Audio->Stop();
    Super::EndPlay(Reason);
}
void ARushController::Pose(float Dt)
{
    const bool Poster=Panel==EPanel::Title || (Panel==EPanel::Guide && BeforeGuide==EPanel::Title);
    Crowd->SetScalarParameterValue(TEXT("Seconds"),Age);
    Crowd->SetScalarParameterValue(TEXT("Cheer"),Game.phase==Rush::Phase::Goal?FMath::Min(1.f,Game.timer*1.4f):0);
    Finish->SetScalarParameterValue(TEXT("Seconds"),Age);
    Water->SetScalarParameterValue(TEXT("Seconds"),Age);
    for(int i=0;i<4;i++)
    {
        auto& R=Otters[i];
        auto& A=Game.players[i];
        R.Body->SetVisibility(!Poster || i==0 || i==2,true);
        float Speed=FMath::Clamp((A.riding?FMath::Abs(A.pace):A.v.length())/1070,0.f,1.f);
        R.Stroke+=Dt*(2.1+Speed*10.8);
        float Wobble=FMath::Sin(R.Stroke+i),Kick=FMath::Cos(R.Stroke*1.34+i);
        float Target=Heading(A.dash>0?A.locked:A.face);
        float Turn=FMath::Clamp(FMath::FindDeltaAngleDegrees(R.Heading,Target)*.58f,-27.f,27.f);
        R.Lean=FMath::FInterpTo(R.Lean,Turn,Dt,8);
        R.Heading=Snap?Target:FMath::FixedTurn(R.Heading,Target,Dt*596);
        float Pitch=FMath::Clamp(A.rise*.024f,-39.f,42.f)-Speed*14+6*Wobble;
        if(A.down) Pitch=-35+FMath::Min(A.submerged*102,30.f);
        if(A.sinking) Pitch=-61;
        FVector Pos=XYZ(A.p,A.height+4*Wobble+4);
        FQuat Facing=FRotator(Pitch,R.Heading,Speed*Wobble*10-R.Lean).Quaternion();
        if(A.riding)
        {
            Rush::Profile Rail=Rush::surface(A.travel);
            FVector Up=XYZ(A.meridian*(-Rail.up),Rail.along);
            FVector Tangent=XYZ(A.meridian*Rail.along,Rail.up);
            FVector Along=XYZ(A.v,A.rise).GetSafeNormal();
            if(Along.SizeSquared()<.1) Along=Tangent;
            Pos=XYZ(A.p,A.height)+Up*39;
            Facing=FRotationMatrix::MakeFromXZ(Along,Up).ToQuat()*FRotator(-8,0,Wobble*9).Quaternion();
        }
        float Arm=Speed*Wobble*51;
        float HeadTurn=FMath::Clamp(FMath::FindDeltaAngleDegrees(R.Heading,Heading(Game.ball.p-A.p)),-31.f,31.f);
        if(Poster)
        {
            Pos=i==0?FVector(-90,74,42+5*Wobble):FVector(337,396,209+41*Wobble);
            Facing=FRotator(i==0?21:3,i==0?216:227,i==0?7:-16).Quaternion();
            Arm=13*Wobble;
            HeadTurn=i==0?-16:-7;
        }
        R.Rotation=Snap?Facing:FQuat::Slerp(R.Rotation,Facing,Approach(A.riding?23:18,Dt)).GetNormalized();
        // Aerial dash tucks into a forward somersault around the swimmer's centre.
        FQuat PoseRotation=R.Rotation;
        float Curl=A.flip>0?FMath::SmoothStep(0.f,1.f,1-2*A.flip):0;
        if(A.flip>0 && !Poster)
        {
            PoseRotation=R.Rotation*FQuat(FVector::RightVector,Curl*UE_DOUBLE_TWO_PI);
            FVector Pivot(0,0,44);
            Pos+=R.Rotation.RotateVector(Pivot)-PoseRotation.RotateVector(Pivot);
        }
        R.Body->SetWorldLocationAndRotation(Pos,PoseRotation);
        float Land=A.plunge*FMath::Sin(A.plunge*PI)*.17f;
        R.Body->SetWorldScale3D(FVector(1+Land*.46f,1+Land*.53f,1-Land));
        float Reach=A.dash>0?1.f:0.f;
        R.Head->SetRelativeLocation(FVector(50+Speed*12+Reach*6,0,82+Wobble*3-Speed*7));
        R.Head->SetRelativeRotation(FRotator(Poster?-15:5+Speed*9-Wobble*4,A.riding?0:HeadTurn,-Wobble*4));
        R.Left->SetRelativeRotation(FRotator(-Kick*Speed*28,18+Arm-24*Reach,Poster?-14:11-Arm*.53f));
        R.Right->SetRelativeRotation(FRotator(Kick*Speed*28,-18+Arm+24*Reach,Poster?21:11+Arm*.53f));
        if(A.guard>0)
        {
            float ReachOut=FMath::Min(1.f,(.41f-A.guard)*17);
            R.Left->SetRelativeRotation(FRotator(-14,44*ReachOut,21));
            R.Right->SetRelativeRotation(FRotator(-14,-44*ReachOut,-21));
            R.Left->SetRelativeLocation(FVector(12+25*ReachOut,-45-18*ReachOut,23+33*ReachOut));
            R.Right->SetRelativeLocation(FVector(12+25*ReachOut,45+18*ReachOut,23+33*ReachOut));
        }
        else
        {
            R.Left->SetRelativeLocation(FVector(12,-45,23));R.Right->SetRelativeLocation(FVector(12,45,23));
        }
        R.Tail->SetRelativeRotation(FRotator(-7+10*Wobble+FMath::Sin(Curl*PI)*63,22*Wobble+R.Lean,0));
        R.FootL->SetRelativeRotation(FRotator(24*Kick,12+Speed*4,8));
        R.FootR->SetRelativeRotation(FRotator(-24*Kick,-12-Speed*4,-8));
        Water->SetVectorParameterValue(FName(*FString::Printf(TEXT("Track%d"),i)),FLinearColor(Pos.X,Pos.Y,Pos.Z));
        Water->SetVectorParameterValue(FName(*FString::Printf(TEXT("Flow%d"),i)),FLinearColor(A.v.x,A.v.y,A.plunge));
    }
    auto& B=Game.ball;
    FVector Pos=XYZ(B.p,B.height);
    if(Game.phase==Rush::Phase::Ready) Pos.Z+=12*FMath::Sin(Age*3.2);
    if(Poster)
    {
        Pos=FVector(-100,194,76+7*FMath::Sin(Age*2.5));
        Spin=FRotator(32,15+Age*12,49).Quaternion();
    }
    else
    {
        FVector Axis=FVector::CrossProduct(FVector::UpVector,XYZ(B.v));
        if(!Axis.IsNearlyZero()) Spin=(FQuat(Axis.GetSafeNormal(),Dt*Axis.Size()/Rush::Pearl)*Spin).GetNormalized();
    }
    if(!Poster && Game.phase==Rush::Phase::Goal)
    {
        double T=2.25-Game.timer;
        Pos.X+=(Game.scorer==0?1:-1)*83*(1-FMath::Exp(-T*12));
        Pos.Z=102+(Pos.Z-102)*FMath::Exp(-T*5)+FMath::Abs(FMath::Sin(T*7))*85*FMath::Exp(-T*2);
    }
    Ball->SetWorldScale3D(FVector(Poster?.84:Rush::Pearl/94.f));
    Ball->SetWorldLocationAndRotation(Pos,Spin);
    Water->SetVectorParameterValue(TEXT("Blast"),FLinearColor(WaterBlast.X,WaterBlast.Y,WaterBlast.Z));
    Water->SetVectorParameterValue(TEXT("Track4"),FLinearColor(Pos.X,Pos.Y,Pos.Z-103));
}
void ARushController::UpdateLens(float Dt)
{
    const bool Poster=Panel==EPanel::Title || (Panel==EPanel::Guide && BeforeGuide==EPanel::Title);
    const FVector P=XYZ(Game.players[0].p);
    const FVector B=XYZ(Game.ball.p);
    float Aspect=Width/Height;
    float Fov=Poster?62.f:88.f;
    float Extra=FMath::Max(1.f,Aspect/(16.f/9.f));
    if(Extra>1) Fov=FMath::RadiansToDegrees(2*FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Fov*.5f))*Extra));
    FVector Loc;
    FRotator Rot;
    if(Poster)
    {
        Loc=FVector(-677,-63+FMath::Sin(Age*.41)*7,124+FMath::Sin(Age*.63)*6);
        Rot=FRotator(1,3.2,0);
    }
    else
    {
        const auto& You=Game.players[0];
        const bool Scoring=Game.phase==Rush::Phase::Goal;
        const bool Map=Wide && !You.riding && !Scoring;
        const float Gap=(Game.ball.p-You.p).length();
        const float Elevation=FMath::SmoothStep(320.f,2100.f,You.height);
        const float HighBall=FMath::Max(0.f,Game.ball.height-You.height-215);
        // A close chase camera pivots around the swimmer. Hold the previous heading at
        // contact, where a few centimetres of movement would otherwise spin the view.
        float DesiredYaw=CameraYaw;
        if(You.riding)
        {
            if(!OnGlass) WallYaw=Wide?0:CameraYaw;
            DesiredYaw=Heading(You.entry)+68;
        }
        else if(Gap>284 || Snap)
            DesiredYaw=Heading(Game.ball.p-You.p+Game.ball.v*.045f);
        if(Map) DesiredYaw=0;
        if(Scoring) DesiredYaw=Game.scorer?180:0;
        // Holding back while the ball is behind you can turn the camera through
        // 180 degrees during a crossing. Keep that input going down the far ramp
        // until the swimmer steers, otherwise it can send them straight back up.
        if(OnGlass && !You.riding && You.travel>=Rush::Crossing && !Scoring)
            ExitStick=ViewStick.unit();
        OnGlass=You.riding;
        float Diff=FMath::FindDeltaAngleDegrees(CameraYaw,DesiredYaw);
        float Rate=You.riding?142:Scoring?380:244;
        CameraYaw=Snap?DesiredYaw:FRotator::NormalizeAxis(CameraYaw+
            FMath::Clamp(Diff*Approach(You.riding?4:10,Dt),-Rate*Dt,Rate*Dt));
        float Speed=FMath::Clamp(You.v.length()/1500,0.f,1.f);
        float Lift=You.riding?1:Elevation;
        DiveMix=FMath::Lerp(DiveMix,You.down && !Map?1.f:0.f,Approach(11,Dt));
        RushFov=FMath::Lerp(RushFov,You.dash>0?9.f:Speed*2.8f,Approach(You.dash>0?16:6,Dt));
        float D=788+Speed*88+FMath::Min(HighBall*.36f,700.f)+Lift*262;
        float AngleToBall=FMath::RadiansToDegrees(FMath::Atan2(HighBall,Gap+D));
        float Pitch=13+Lift*24-FMath::Min(33.f,AngleToBall*.79f);
        float Offset=11.4f+FMath::Min(3.2f,AngleToBall*.15f);
        FVector Center=XYZ(You.center(),You.centerZ())+XYZ(You.v,You.rise)*.036;
        if(You.riding)
        {
            Pitch=24+Elevation*33; D=924+Elevation*311;
            Offset=5;
        }
        if(Map)
        {
            Center=FVector(-400,0,45); D=7440;Pitch=69; Offset=0;
        }
        if(Scoring)
        {
            Center=B; Center.Z=202; D=1590; Pitch=16; Offset=0;
        }
        // Keep the camera on the playable side of the stands, including behind either net.
        FVector Back=-FRotator(0,CameraYaw,0).Vector();
        float Boom=Pitch+Offset;
        FVector End=Center+Back*D*FMath::Cos(FMath::DegreesToRadians(Boom));
        float Guard=FMath::SmoothStep(3210.f,4020.f,float(End.Size2D()))*
                    (1-FMath::SmoothStep(290.f,1280.f,float(Center.Z)));
        if(!Map && !Scoring)
        {
            Boom=FMath::Lerp(Boom,58.f,Guard);
            D=FMath::Lerp(D,822.f,Guard);
        }
        Focus=FMath::Lerp(Focus,Center,Snap?1.f:Approach(Scoring?7:26,Dt));
        CameraPitch=FMath::Lerp(CameraPitch,Boom,Snap?1.f:Approach(10,Dt));
        CameraDistance=FMath::Lerp(CameraDistance,D,Snap?1.f:Approach(9,Dt));
        float Tilt=FMath::DegreesToRadians(CameraPitch);
        Loc=Focus+Back*CameraDistance*FMath::Cos(Tilt);
        Loc.Z+=CameraDistance*FMath::Sin(Tilt)+FMath::Sin(Age*84)*Shake;
        if(!Map && !Scoring)
        {
            Loc.Z=FMath::Max(Loc.Z,121.);
            if(Loc.Size2D()>3550 && Loc.Z<1040)
            {
                FVector Radial=Loc.GetSafeNormal2D();
                double Over=Loc.Size2D()-3550;
                Loc-=Radial*Over; Loc.Z+=Over*.46;
            }
            FVector Sub=FVector(P.X,P.Y,-154)+Back*604;
            Sub=Sub.GetClampedToMaxSize2D(3310);
            Loc=FMath::Lerp(Loc,Sub,DiveMix);
        }
        Rot=(Focus-Loc).Rotation();
        Rot.Pitch+=Offset*(1-.7f*DiveMix);
        Rot.Roll=FMath::Clamp(Diff*.045f,-3.4f,3.4f)*(Map||Scoring?0:1);
        if(!Map && !Scoring) Fov+=RushFov+FMath::Min(9.f,AngleToBall*.36f);
        if(Intro>0)
        {
            float Mix=FMath::SmoothStep(0.f,1.f,Intro/1.53f);
            Rot.Pitch=FMath::Lerp(Rot.Pitch,17.,Mix);
            Rot.Yaw=FMath::Lerp(Rot.Yaw,31.,Mix);
            Loc=FMath::Lerp(Loc,FVector(-2210,-1150,221),Mix);
        }
    }
    auto* Lens=RigCamera->GetCameraComponent();
    if(CleanFilm && TestFrame>=2220)
    {
        float U=(TestFrame-2220)/180.f;
        Loc=FVector(-492-U*145,18-U*94,108+U*43);
        Rot=FRotator(5-U*5,11-U*5,-5+U*5);
        Fov=57+5*U;
    }
    if(Filming && TestFrame<180)
    {
        float U=FMath::Clamp(MovieFrame()/120.f,0.f,1.f);
        float Sweep=-.87f+U*.93f;
        double Radius=4270-1820*U;
        Loc=FVector(-FMath::Cos(Sweep)*Radius,FMath::Sin(Sweep)*Radius,5690-4030*U);
        Rot=(FVector(470+U*555,0,100)-Loc).Rotation();
        Rot.Roll=4-U*5;
        Fov=84-15*U;
    }
    if(Filming && TestFrame>=319 && TestFrame<420)
    {
        float U=(TestFrame-319)/101.f;
        Loc=FVector(2160-940*U,-1360,310+295*U);
        Rot=(FVector(P.X*.32+B.X*.68,0,320+Game.ball.height*.34)-Loc).Rotation();
        Fov=91;
    }
    if(Filming && TestFrame>=1020 && TestFrame<1380)
    {
        // Side cameras show both the goal line and the direction of the rebound.
        bool Save=TestFrame<1200;
        double Phase=(TestFrame-(Save?1020:1200))/180.;
        if(Save)
        {
            Loc=FVector(-1920-395*Phase,-1645+515*Phase,740-345*Phase);
            FVector Look(-2460+FMath::Clamp(Game.ball.p.x+2650.f,-80.f,1450.f)*.31,0,166);
            Rot=(Look-Loc).Rotation(); Fov=77-13*Phase;
        }
        else if(Game.phase!=Rush::Phase::Goal)
        {
            Loc=FVector(P.X-620,-1050+160*Phase,518-185*Phase);
            Rot=(FVector(P.X+460,0,363)-Loc).Rotation(); Fov=69;
        }
        else
        {
            Loc=FVector(1880,-675,322); Rot=(FVector(3080,0,210)-Loc).Rotation();Fov=70;
        }
    }
    if(CleanFilm && TestFrame>=780 && TestFrame<870)
    {
        // Waterline tracking shot for the trailer opener.
        double T=(TestFrame-780)/90.;
        FVector Aim=XYZ(Game.players[0].p,Game.players[0].height+61);
        Loc=Aim+FVector(570-252*T,350-560*T,95+28*T);
        Rot=(Aim-Loc).Rotation(); Rot.Roll=-8+13*T; Fov=61;
    }
    if(Filming && TestFrame>=1530 && TestFrame<1670)
    {
        // Sweep past the rider from inside the canopy, looking down at the teams.
        float T=(TestFrame-1530)/140.f;
        FVector Rider=XYZ(Game.players[0].center(),Game.players[0].centerZ());
        Loc=Rider+FVector(622+240*T,460-1000*T,472);
        Rot=(Rider+FVector(0,-114,-109)-Loc).Rotation();
        Rot.Roll=-8+12*T;Fov=81;
    }
    Lens->SetFieldOfView(Fov);
    auto& PP=Lens->PostProcessSettings;
    PP.bOverride_DepthOfFieldFocalDistance=true;PP.DepthOfFieldFocalDistance=CleanFilm && Poster?FVector::Distance(Loc,Otters[0].Head->GetComponentLocation()):Poster?542:0;
    PP.bOverride_DepthOfFieldFstop=true;PP.DepthOfFieldFstop=CleanFilm?4.f:1.2f;
    PP.bOverride_DepthOfFieldSensorWidth=true;PP.DepthOfFieldSensorWidth=114;
    RigCamera->SetActorLocationAndRotation(Loc,Rot);
    if(RideTest || Filming)
    {
        for(const auto& PartInfo:FixedStadium)
            if(!PartInfo.Mesh->GetComponentTransform().Equals(PartInfo.Placement,.001f))
                UE_LOG(LogTemp,Error,TEXT("Stadium moved: %s"),*PartInfo.Mesh->GetName());
    }
    Snap=false;
}
void ARushController::Splash(FVector Pos,float Power,int Count)
{
    if(Particles.Num()>820) return;
    if(Pos.Z<35 && Count>=18)
    {
        WaterBlast=FVector(Pos.X,Pos.Y,Age);
        for(int k=0;k<Count*2;k++)
        {
            float Angle=k*2.39996f;
            FVector Axis(FMath::Cos(Angle),FMath::Sin(Angle),0);
            double R=Rand.FRandRange(.19f,.58f);
            FVector Jet=Axis*R+FVector::UpVector*Rand.FRandRange(.52f,1.26f);
            Particles.Add({Pos+Axis*Rand.FRandRange(30,79),Jet*Power,0,Rand.FRandRange(.28,.78),Rand.FRandRange(1.3,5.8),0});
        }
    }
    for(int k=0;k<Count;k++)
    {
        FVector V=Rand.VRand(); V.Z=FMath::Abs(V.Z)+.13;
        Particles.Add({Pos+V*45,V*Power,0,Rand.FRandRange(.3,.74),Rand.FRandRange(3,10),k%3==0?1:0});
    }
    if(RippleDelay<=0 && Pos.Z<60)
    {
        Pos.Z=3; RippleDelay=.126f;
        Particles.Add({Pos,FVector::ZeroVector,0,.49f,1,2});
    }
}
void ARushController::ParticlesTick(float Dt)
{
    TrailTime-=Dt; RippleDelay-=Dt;
    if(TrailTime<=0 && Panel==EPanel::Play && Game.phase==Rush::Phase::Live)
    {
        TrailTime=.044f;
        for(auto& A:Game.players)
        {
            if(A.riding || A.dash>0)
            {
                FVector Direction=XYZ(A.v,A.rise).GetSafeNormal();
                FVector Up=FVector::UpVector;
                if(A.riding)
                {
                    auto Profile=Rush::surface(A.travel);
                    Up=XYZ(A.meridian*(-Profile.up),Profile.along);
                }
                FVector Across=FVector::CrossProduct(Direction,Up);
                for(int i:{-1,1})
                    Particles.Add({XYZ(A.p,A.height)+Across*i*46+Up*19,Direction,0,.32f,1.4f,5});
            }
            if(A.down)
            {
                for(int k=0;k<4;k++)
                {
                    FVector Bubble=XYZ(A.p,A.height+55)+Rand.VRand()*68;
                    Particles.Add({Bubble,FVector(0,0,Rand.FRandRange(55,166)),0,.81f,Rand.FRandRange(1.5,6.5),6});
                }
                continue;
            }
            if(A.v.length()<180 || A.height>48 || A.riding) continue;
            for(int i:{-1,1})
            {
                FVector V=XYZ(A.v.unit()),Side=FVector(-V.Y,V.X,0)*i;
                FVector P=XYZ(A.p,6)-V*52+Side*58;
                Particles.Add({P,Side*112-V*51+FVector(0,0,Rand.FRandRange(70,185)),0,.46f,Rand.FRandRange(6,15),1});
                if(A.dash>0) Splash(P,375,3);
            }
        }
    }
    TArray<FTransform> Instances[6];
    for(int i=Particles.Num()-1;i>=0;i--)
    {
        auto& F=Particles[i];
        F.Age+=Dt;
        float T=F.Age/F.Life;
        if(T>=1 || (F.Type!=6 && F.Position.Z<-8))
        {
            Particles.RemoveAtSwap(i,1,EAllowShrinking::No); continue;
        }
        FRotator Angle=FRotator::ZeroRotator;
        float R=F.Radius*FMath::Sqrt(1-T);
        FVector Size(R);
        if(F.Type==6)
        {
            F.Position+=F.Velocity*Dt;
            F.Position.X+=FMath::Sin(T*19)*Dt*24;
        }
        else if(F.Type==5)
        {
            if(F.Velocity.SizeSquared()>100) F.Position+=F.Velocity*Dt;
            Angle=F.Velocity.Rotation(); Size=FVector(1.27,R,R);
        }
        else if(F.Type==2) Size=FVector(.38+1.57*T,.38+1.57*T,1-T);
        else
        {
            F.Velocity.Z-=Dt*(F.Type<2?980:595);
            F.Position+=F.Velocity*Dt;
            if(F.Type==0)
            {
                Angle=F.Velocity.Rotation();
                Size=FVector(R*(1+F.Velocity.Size()*.004),R,R*.73);
            }
            if(F.Type>2) Angle=FRotator(T*742,F.Position.Y*4,T*380);
        }
        float FromLens=FVector::Distance(RigCamera->GetActorLocation(),F.Position);
        if(FromLens<52) continue;
        Size*=FMath::SmoothStep(52.f,232.f,FromLens);
        Instances[F.Type==6?1:F.Type].Emplace(Angle,F.Position,Size);
    }
    for(int i=0;i<6;i++)
    {
        if(Fx[i]->GetInstanceCount()) Fx[i]->ClearInstances();
        if(Instances[i].Num()) Fx[i]->AddInstances(Instances[i],false,true,false);
    }
}
void ARushController::Receive(const Rush::Event& E)
{
    using enum Rush::Effect;
    FVector P=XYZ(E.p,FMath::Max(E.z,0.f));
    if(E.kind==Goal)
    {
        if(!Filming || TestFrame<1200 || TestFrame>=1380)
            Call(Filming && MovieFrame()>1800?13:2+Game.scorer,true);
    }
    else if(!Filming)
    {
        if(E.kind==Whistle) Call(Game.overtime?8:(Game.elapsed>0?11:1),true);
        if(E.actor==0)
        {
            if(E.kind==Power) Call(5);
            if(E.kind==Smash) Call(26);
            if(E.kind==Block) Call(Game.blocks%2?20:27);
            if(E.kind==Breach && Game.players[0].surge>0) Call(28);
            if(E.kind==Leap && Game.players[0].freeFall>0) Call(29);
        }
        if(E.kind==Post) Call(6);
    }
    switch(E.kind)
    {
        case Goal:
            Flash=.52f; Shake=10;
            for(int i=0;i<164;i++)
            {
                FVector V=Rand.VRand()*Rand.FRandRange(320,835);
                V.Z=FMath::Abs(V.Z)+240;
                Particles.Add({P,V,0,Rand.FRandRange(1,2.3),Rand.FRandRange(.85,1.75),3+i%2});
            }
            break;
        case Block: case Smash:
            if(E.actor==0){Highlight=1.06f;IsSave=E.kind==Block;}
            if(Filming) UE_LOG(LogTemp,Display,TEXT("Film move | frame %d | %s by %d"),MovieFrame(),E.kind==Block?TEXT("Block"):TEXT("Smash"),E.actor);
            Splash(P,695,42);Flash=.22f;Shake=8;
            for(int J=0;J<24;J++)
            {
                double T=J*UE_DOUBLE_PI/12;
                FVector V(0,FMath::Cos(T),FMath::Sin(T));
                Particles.Add({P+V*137,V*767,0,.26f,2.4f,5});
            }
            break;
        case Hit: case Power: case Post: case Bump:
            Shake=E.kind==Power?6:2;
            Splash(P,E.kind==Power?600:330,17); break;
        case Spray: case Dive: case Breach: case Leap:
            Splash(P,E.kind==Breach?798:E.kind==Spray?671:573,E.kind==Spray?56:38); break;
        case Count: case Whistle: break;
        default: Splash(P,E.kind==Dash?510:388,22); break;
    }
    FVector To=P-RigCamera->GetActorLocation();
    float Right=FVector::DotProduct(To.GetSafeNormal(),RigCamera->GetActorRightVector());
    bool Local=E.actor==0 || E.kind==Goal || E.kind==Whistle || E.kind==Count;
    float Attenuation=Local?1:FMath::Clamp(1450.f/float(To.Size()+300),.18f,.78f);
    Sound(int(E.kind),Attenuation,Local?0:Right*.85f);
}
void ARushController::Change(EPanel Next)
{
    if(Next==EPanel::Guide) BeforeGuide=Panel;
    if(Next==EPanel::Display) PreviousMenu=Panel;
    Snap=Panel==EPanel::Title || Next==EPanel::Title;
    if(Snap) Particles.Reset();
    Panel=Next; Choice=0; PanelAge=0; LastMouse=FVector2D(-100,-100);
    Buttons.Reset(); Latched={}; Finger=-1; Stick=FVector2D::ZeroVector;
    for(int& Id:TouchIds) Id=-1;
    bShowMouseCursor=Panel!=EPanel::Play && !Touch && !Pad;
    if(Panel==EPanel::Play) SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    else
    {
        FInputModeGameAndUI Mode;
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false);
        SetInputMode(Mode);
    }
}
void ARushController::StartRound()
{
    Game.start(Level,static_cast<unsigned>(Rand.RandRange(1,65000)));
    Thirty=Ten=RideCalled=false;Speech=-1;NextSpeech=0;
    Intro=InputTest?0:1.53f; DiveMix=0; OnGlass=false; ExitStick={};
    WaterBlast=FVector(10000,0,-1);
    Particles.Reset(); Highlight=0; Shake=0; Flash=0; Bank=0;
    Change(EPanel::Play); Snap=true;
    Sound(int(Rush::Effect::Count));
}
void ARushController::Act(int Index)
{
    Sound(15);
    if(Index==14 && Panel==EPanel::Title) {Level=(Level+2)%3;Choice=1;SavePreferences();return;}
    if(Index==10) {Muted=!Muted;Speech=-1;SavePreferences();return;}
    if(Index==15) {NextSong();SavePreferences();return;}
    if(Index==16) {Repeat=!Repeat;Loops=0;SavePreferences();return;}
    if(Index==13) {Change(EPanel::Display);Choice=Selected;return;}
    if(Panel==EPanel::Display) {ChooseDisplay(Index);return;}
    if(Index==11) {Wide=!Wide;SavePreferences();return;}
    if(Index==12) {Change(EPanel::Paused);return;}
    if(Panel==EPanel::Title)
    {
        if(Index==0) StartRound();
        if(Index==1) {Level=(Level+1)%3;SavePreferences();}
        if(Index==2) Change(EPanel::Guide);
        if(Index==3) Act(13);
        if(Index==4) UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
    }
    else if(Panel==EPanel::Guide) Change(BeforeGuide);
    else if(Panel==EPanel::Paused)
    {
        if(Index==0) Change(EPanel::Play);
        else if(Index==1) Change(EPanel::Guide);
        else if(Index==2) StartRound();
        else if(Index==4) Act(13);
        else Change(EPanel::Title);
    }
    else if(Panel==EPanel::Results)
    {
        if(Index==0) StartRound();
        else Change(EPanel::Title);
    }
}
bool ARushController::Pressed(int Id) const
{
    for(int I:TouchIds) if(I==Id) return true;
    return false;
}
void ARushController::ReadControls()
{
    int SX=0,SY=0;
    GetViewportSize(SX,SY);
    if(SX<=0 || SY<=0) return;
    Scale=FMath::Min(SX/BaseW,SY/BaseH); Width=SX/Scale; Height=SY/Scale;
    auto Tap=[&](FKey Key){ return WasInputKeyJustPressed(Key); };
    auto Down=[&](FKey Key){ return IsInputKeyDown(Key); };
    auto Axis=[&](FKey Key){return GetInputAnalogKeyState(Key);};
    auto At=[&](FVector2D P)
    {
        for(const auto& B:Buttons) if(B.Has(P)) return B.Index;
        return -1;
    };
    if(Tap(EKeys::Gamepad_FaceButton_Bottom)||Tap(EKeys::Gamepad_Special_Right)||Tap(EKeys::Gamepad_DPad_Down)
        ||Tap(EKeys::Gamepad_DPad_Up)||Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Gamepad_FaceButton_Left)||Tap(EKeys::Gamepad_FaceButton_Top)
        || FMath::Abs(Axis(EKeys::Gamepad_LeftX))>.2 || FMath::Abs(Axis(EKeys::Gamepad_LeftY))>.2)
    {
        Pad=true; Touch=TouchPreview; bShowMouseCursor=false;
    }
    if(Tap(EKeys::M)) Act(10);
    if(Tap(EKeys::N)||(Tap(EKeys::Gamepad_DPad_Right) && Panel==EPanel::Play)) Act(15);
    if(Tap(EKeys::L)||Tap(EKeys::Gamepad_LeftShoulder)) Act(16);
    if(Panel==EPanel::Play && (Tap(EKeys::C)||Tap(EKeys::Gamepad_FaceButton_Top))) Act(11);
    if(Tap(EKeys::Escape)||Tap(EKeys::P)||Tap(EKeys::Gamepad_Special_Right)
       ||(Panel!=EPanel::Play && Tap(EKeys::Gamepad_FaceButton_Right)))
    {
        if(Panel==EPanel::Play) Change(EPanel::Paused);
        else if(Panel==EPanel::Title) {if(Tap(EKeys::Gamepad_Special_Right)) StartRound(); else Choice=4;}
        else if(Panel==EPanel::Display) ChooseDisplay(-1);
        else if(Panel==EPanel::Results) Change(EPanel::Title);
        else Act(0);
        return;
    }
    for(int i=0;i<10;i++)
    {
        float X=0,Y=0; bool Held=false;
        GetInputTouchState(static_cast<ETouchIndex::Type>(i),X,Y,Held);
        if(!Held)
        {
            if(Finger==i) {Finger=-1; Stick=FVector2D::ZeroVector;}
            TouchIds[i]=-1; continue;
        }
        Touch=true;Pad=false; bShowMouseCursor=false;
        FVector2D P(X/Scale,Y/Scale);
        if(TouchIds[i]==-1)
        {
            int Id=At(P);
            TouchIds[i]=Id<0?-2:Id;
            if(Id>=0 && Id<20) {Act(Id); TouchIds[i]=-2;return;}
            if(Panel==EPanel::Play && Id<0 && P.X<Width*.55 && Finger==-1)
            {
                Finger=i; StickCenter=P;
            }
            if(Id==20) Latched.burst=true;
            if(Id==21) Latched.jump=true;
            if(Id==23) Latched.block=true;
        }
        if(Finger==i) Stick=((P-StickCenter)/84).GetSafeNormal()*FMath::Min((P-StickCenter).Size()/84.,1.);
    }
    if(Panel!=EPanel::Play)
    {
        float X,Y;
        if(GetMousePosition(X,Y))
        {
            FVector2D P(X/Scale,Y/Scale);
            int Id=At(P);
            if(LastMouse.X<0 || Verify || Filming || InputTest) LastMouse=P;
            if((P-LastMouse).Size()>2 || Tap(EKeys::LeftMouseButton))
            {
                LastMouse=P;
                if(!TouchPreview && !PLATFORM_IOS && !PLATFORM_ANDROID) {Pad=false; Touch=false; bShowMouseCursor=true;}
                if(Id>=0 && Id<10) Choice=Id;
                if(Id==14) Choice=1;
            }
            if(Id>=0 && Tap(EKeys::LeftMouseButton)) {Act(Id);return;}
        }
        int Count=Panel==EPanel::Guide?1:(Panel==EPanel::Results?2:5);
        if(Panel==EPanel::Display) Count=ConfirmTime>0?2:6;
        if((PLATFORM_IOS || PLATFORM_ANDROID) && Count==5) Count=Panel==EPanel::Title?3:4;
        bool Next=Tap(EKeys::Down)||Tap(EKeys::S)||Tap(EKeys::Gamepad_DPad_Down)||Tap(EKeys::Gamepad_LeftStick_Down);
        bool Prev=Tap(EKeys::Up)||Tap(EKeys::W)||Tap(EKeys::Gamepad_DPad_Up)||Tap(EKeys::Gamepad_LeftStick_Up);
        if(Next||Prev) {Choice=(Choice+Count+(Next?1:-1))%Count;Sound(15,.55f);}
        if(Panel==EPanel::Title && Choice==1)
        {
            if(Tap(EKeys::Left)||Tap(EKeys::Gamepad_DPad_Left)) {Level=(Level+2)%3; SavePreferences();}
            if(Tap(EKeys::Right)||Tap(EKeys::Gamepad_DPad_Right)) {Level=(Level+1)%3;SavePreferences();}
        }
        if(Tap(EKeys::Enter)||Tap(EKeys::SpaceBar)||Tap(EKeys::Gamepad_FaceButton_Bottom)) Act(Choice);
        return;
    }
    if(Tap(EKeys::W)||Tap(EKeys::A)||Tap(EKeys::S)||Tap(EKeys::D)||Tap(EKeys::SpaceBar)||Tap(EKeys::LeftMouseButton))
    {Pad=false;Touch=TouchPreview;}
    Rush::Vec Move={float(Down(EKeys::W)||Down(EKeys::Up))-float(Down(EKeys::S)||Down(EKeys::Down)),
                    float(Down(EKeys::D)||Down(EKeys::Right))-float(Down(EKeys::A)||Down(EKeys::Left))};
    Rush::Vec Analog={Axis(EKeys::Gamepad_LeftY),Axis(EKeys::Gamepad_LeftX)};
    if(Analog.length()>.16f) Move=Analog.unit()*FMath::Min(1.f,(Analog.length()-.16f)/.82f);
    if(Finger>=0) Move={float(-Stick.Y),float(Stick.X)};
    // Inputs follow the view on water. Freeze the basis on glass so a held stick
    // carries the player through the far side of the arc without reversing.
    ViewStick=Move.limit(1);
    if(ViewStick.dot(ExitStick)<.78f || Game.phase!=Rush::Phase::Live) ExitStick={};
    float Yaw=(OnGlass || ExitStick.length()>.5f)?WallYaw:Wide?0:CameraYaw;
    float Rad=FMath::DegreesToRadians(Yaw);
    Rush::Vec Ahead{FMath::Cos(Rad),FMath::Sin(Rad)};
    Latched.move=(Ahead*Move.x+Ahead.right()*Move.y).limit(1);
    Latched.burst|=Tap(EKeys::LeftShift)||Tap(EKeys::LeftMouseButton)||Tap(EKeys::Gamepad_FaceButton_Left)||Tap(EKeys::Gamepad_RightTrigger);
    Latched.block|=Tap(EKeys::Q)||Tap(EKeys::MiddleMouseButton)||Tap(EKeys::Gamepad_RightShoulder);
    Latched.jump|=Tap(EKeys::SpaceBar)||Tap(EKeys::Gamepad_FaceButton_Bottom);
    Latched.dive=Down(EKeys::E)||Down(EKeys::RightMouseButton)||Down(EKeys::Gamepad_FaceButton_Right)||Down(EKeys::Gamepad_LeftTrigger)||Pressed(22);
}
void ARushController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if(!RigCamera) return;
    float Dt=(InputTest||RideTest||Filming)?1.f/60:FMath::Min(DeltaSeconds,.10f);
    if(Filming && !FilmFrame()) return;
    ReadControls();
    if(Filming)
    {
        if(TestFrame>=180 && TestFrame<420)
        {
            Latched.move={1,0};
            Latched.dive=TestFrame>=190 && TestFrame<265;
            if(TestFrame==300) Latched.burst=true;
        }
        if(TestFrame==1080) Latched.block=true;
        if(TestFrame>=1084 && TestFrame<1145) Dt*=.28f;
        if(TestFrame>=1200 && TestFrame<1380)
        {
            Latched.move={1,0};
            if(TestFrame==1223) Latched.jump=true;
            if(TestFrame==1249) Latched.burst=true;
            if(TestFrame>=1250 && TestFrame<1320) Dt*=.32f;
        }
        if(TestFrame>=1380 && TestFrame<1860)
        {
            Latched.move={0,1};
            if(TestFrame>1718) Latched.move=(Game.ball.p-Game.players[0].p).unit();
        }
    }
    if(Panel==EPanel::Display && ConfirmTime>0)
    {
        if(ConfirmTime<=Dt) ChooseDisplay(-1);
        else ConfirmTime-=Dt;
    }
    PanelAge+=Dt;
    if(Panel==EPanel::Play || Panel==EPanel::Title || Panel==EPanel::Results)
    {
        Age+=Dt;
        Shake=FMath::Max(0.f,Shake-42*Dt);
        Highlight=FMath::Max(0.f,Highlight-Dt);
        Flash=FMath::Max(0.f,Flash-1.4f*Dt);
        if(Panel==EPanel::Play && !(Filming && TestFrame<180))
        {
            Intro=FMath::Max(0.f,Intro-Dt);
            Bank+=Dt;
            while(Bank>=Rush::Step)
            {
                Bank-=Rush::Step;
                auto Last=Game.phase;
                Game.tick(Latched,Demo);
                if(Last==Rush::Phase::Live) { Latched.jump=false;Latched.burst=false;Latched.block=false; }
                for(int i=0;i<Game.count;i++) Receive(Game.events[i]);
                if(Game.phase==Rush::Phase::Finished) {Change(EPanel::Results);Call(Game.score[0]>Game.score[1]?9:10,true);break;}
            }
        }
        if(Panel==EPanel::Title && TrailTime<=0)
        {
            Splash(FVector(-20,77,5),276,7);
            TrailTime=.33f;
        }
        Pose(Dt); UpdateLens(Dt); ParticlesTick(Dt);
    }
    SoundTick();
    if(Filming) return;
    if(RideTest) RunRideTest(Dt);
    else if(InputTest) RunInputTest();
    else if(Verify) RunCheck(Dt);
}

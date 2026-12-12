#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "ChaseView.h"
#include "RushGame.generated.h"

class ACameraActor;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UAudioComponent;
class USoundWaveProcedural;

enum class EPanel { Title, Guide, Play, Paused, Results, Display, Lobby, Quality };
struct FRushQuality
{
    // Row order is shared by the canvas, input and saved preferences.
    enum ERow { Preset, Render, Fans, Spray, Motion, Cap, Stats, Music, Voice, Effects, Resolution, Reset, Cancel, Apply };
    int Values[Resolution]={2,100,100,100,100,0,0,100,100,100};
    static constexpr int Rates[]={0,30,60,120};
    int Rate() const { return Rates[Values[Cap]]; }
    float Fraction(int Row) const { return Values[Row]*.01f; }
    void SetPreset(int Index);
    void MatchPreset();
    void Save(const FString& File) const;
    void Load(const FString& File);
};
struct FRushStand
{
    UInstancedStaticMeshComponent* Mesh;
    TArray<FTransform> Fans;
};
struct FRushParticle
{
    FVector Position, Velocity;
    float Age, Life, Radius;
    int Type;
};
struct FRushRig
{
    UStaticMeshComponent *Body=nullptr,*Left=nullptr,*Right=nullptr,*Tail=nullptr;
    UStaticMeshComponent *Head=nullptr,*FootL=nullptr,*FootR=nullptr;
    float Heading=0,Stroke=0,Lean=0;
    FQuat Rotation=FQuat::Identity;
};
struct FStadiumPart
{
    UStaticMeshComponent* Mesh;
    FTransform Placement;
};
struct FHotspot
{
    FVector2D Center, Half;
    int Index;
    bool Has(FVector2D P) const { return FMath::Abs(P.X-Center.X)<Half.X && FMath::Abs(P.Y-Center.Y)<Half.Y; }
};

UCLASS()
class ARushGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARushGameMode();
};

UCLASS()
class ARushController : public APlayerController
{
    GENERATED_BODY()
public:
    ARushController();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY() TObjectPtr<UTexture2D> Wordmark;
    Rush::Match Game;
    EPanel Panel=EPanel::Title;
    int Choice=0, Level=1, Selected=0;
    FRushQuality Quality, Draft;
    float FrameRate=0;
    int Song=5;
    bool Repeat=false, CleanShot=false;
    float ConfirmTime=0;
    std::array<float,4> Highlight{};
    std::array<Rush::Effect,4> HighlightKind{};
    int MovieFrame() const { return Filming ? TestFrame-60 : -1; }
    bool Riding() const { return Game.players[0].riding; }
    bool Touch=false, Pad=false, Wide=false, Muted=false;
    float Age=0, PanelAge=0, Flash=0;
    FVector2D StickCenter=FVector2D::ZeroVector,Stick=FVector2D::ZeroVector;
    int Finger=-1;
    TArray<FHotspot> Buttons;
    static constexpr float BaseW=1600, BaseH=900;
    float Width=BaseW, Height=BaseH, Scale=1;
    bool Pressed(int Index) const;
    int LocalSeat=0;
    int Devices[4]={-1,-1,-1,-1};
    int OpenSeat() const;
    unsigned JoinedMask() const;
    int PlayerNumber(int Slot) const;
    bool SplitError=false;
private:
    // One host owns the simulation, stadium and mixer. Additional controllers
    // supply local player views only, independently of physical device order.
    UPROPERTY() TArray<TObjectPtr<ARushController>> Views;
    struct FPadState { Rush::Vec Stick; bool Dive=false, Trigger=false; };
    struct FPadPress { int Device; FKey Key; };
    TMap<int,FPadState> Pads;
    TArray<FPadPress> Presses;
    std::array<Rush::Input,4> Commands{};
    bool SoloWide=false,LocalTest=false;
    void BindPads();
    void UnbindPads();
    bool OnPadKey(FInputKeyEventArgs& Event);
    bool OnPadAxis(FInputKeyEventArgs& Event,float& Value,float& Time,int32& Samples);
    void Unplug(int Device);
    void LostFocus();
    void LocalControls();
    void CreateViews();
    void AssignViews();
    void FillVacancies();
    void CloseViews();
    void LocalLenses(float Dt);
    void RunLocalTest();
    UPROPERTY() TObjectPtr<ACameraActor> RigCamera;
    UPROPERTY() TObjectPtr<AActor> Stage;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Water;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Finish;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Crowd;
    int Spectators=0,PreviousSize=0;
    EPanel PreviousMenu=EPanel::Title;
    EWindowMode::Type OriginalMode=EWindowMode::Windowed;
    FIntPoint OriginalSize{};
    void FillStand(UStaticMeshComponent* Seats,int Team,int Sector);
    void ChooseDisplay(int Index);
    EPanel BeforeQuality=EPanel::Title;
    TArray<FRushStand> Stands;
    TArray<FTransform> ParticleTransforms[6];
    int DragRow=-1, DragFinger=-1, SampleFrames=0;
    float SampleTime=0;
    void OpenQuality();
    void QualityControls();
    void ApplyQuality();
    void UpdateCrowd();
    void LoadPreferences();
    void SavePreferences();
    UPROPERTY() TObjectPtr<UAudioComponent> Audio;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Stream;
    TMap<FString,UStaticMesh*> Shapes;
    UStaticMeshComponent *Ball=nullptr,*Roof=nullptr,*Goals[2]{};
    UInstancedStaticMeshComponent* Fx[6]{};
    FRushRig Otters[4]{};
    TArray<FStadiumPart> FixedStadium;
    TArray<FRushParticle> Particles;
    FRandomStream Rand{413};
    FQuat Spin=FQuat::Identity;
    float Bank=0, Shake=0, TrailTime=0, Intro=0, RippleDelay=0;
    bool Snap=true, Demo=false, Verify=false, TouchPreview=false, InputTest=false, RideTest=false;
    int CaptureIndex=0, TouchIds[10]{};
    float TestTime=0;
    FVector2D LastMouse=FVector2D(-100,-100);
    Rush::ChaseView View;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Underwater;
    UStaticMeshComponent *Pool=nullptr,*Bed=nullptr,*ClearPool=nullptr,*Glass=nullptr;
    FVector WaterBlast=FVector(10000,0,-1);
    Rush::Input Latched{};
    EPanel BeforeGuide=EPanel::Title;
    UStaticMesh* Shape(const FString& Name);
    UStaticMeshComponent* Part(const FString& Name,USceneComponent* Parent=nullptr);
    void BuildStage();
    void Pose(float Dt);
    void UpdateLens(float Dt);
    void Change(EPanel Next);
    void Act(int Index);
    void StartRound();
    void ReadControls();
    void Receive(const Rush::Event& Event);
    void Splash(FVector Position,float Power,int Count);
    void ParticlesTick(float Dt);
    void LoadSoundbank();
    void NextSong();
    void Call(int Id,bool Priority=false);
    void Commentary();
    TArray<int16> Clips[40];
    TArray<int16> MixBuffer;
    int MusicIndex=0,Loops=0,Speech=-1,VoiceIndex=0,Transition=0,FadingSong=0,FadingIndex=0;
    bool SoundReady=false,Ten=false,Thirty=false,RideCalled=false;
    int64 NextSpeech=0;
    float Duck=1;
    void SoundTick();
    void Sound(int Cue,float Gain=1,float Pan=0);
    struct FTone { int Id,Sample; float Volume,Pan,Pitch; };
    TArray<FTone> Voices;
    int64 Beat=0;
    float Noise=0,Swash=0,Roar=0,Formant[4]{};
    float Cheers=0,ImpactDip=0,Depth=0,Lowpass[2]{},Arena[2][8192]{};
    int ReflectionIndex=0;
    uint32 RandomState=321;
    bool Filming=false, CleanFilm=false;
    TUniquePtr<FArchive> Frames,Track;
    FDelegateHandle Grab;
    bool FilmFrame();
    void CloseFilm();
    void RunCheck(float Dt);
    void RunInputTest();
    void RunRideTest(float Dt);
    int TestFrame=0, Failures=0;
};

UCLASS()
class ARushHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

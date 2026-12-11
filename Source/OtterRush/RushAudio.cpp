#include "RushGame.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

void ARushController::LoadSoundbank()
{
    FString Name=FPaths::ProjectContentDir()/TEXT("Sound/Glasswater.bank");
    TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(*Name));
    if(!File) { UE_LOG(LogTemp,Error,TEXT("Missing Glasswater sound bank")); return; }
    uint32 Header=0; *File<<Header;
    if(Header!=0x3152544f) return;
    for(auto& Clip:Clips)
    {
        int32 N=0; *File<<N;
        if(N<960 || N>48000*90 || File->Tell()+N*2>File->TotalSize() || (N%2 && &Clip<&Clips[8])) return;
        Clip.SetNumUninitialized(N);
        File->Serialize(Clip.GetData(),N*2);
    }
    SoundReady=File->AtEnd() && !File->IsError();
    UE_LOG(LogTemp,Display,TEXT("Glasswater audio | %d music loops | %d calls | loaded=%d"),8,15,SoundReady);
}
void ARushController::NextSong()
{
    FadingSong=Song; FadingIndex=MusicIndex; Transition=24000;
    Song=(Song+1)%8; MusicIndex=0; Loops=0;
}
void ARushController::Call(int Id,bool Priority)
{
    if(!SoundReady || Muted || Id<0 || Id>=15) return;
    if(!Priority && (Speech>=0 || Beat<NextSpeech)) return;
    Speech=Id; VoiceIndex=0;
    NextSpeech=Beat+Clips[8+Id].Num()+48000*(Priority?2:5);
}
void ARushController::Commentary()
{
    if(Panel!=EPanel::Play) return;
    if(Filming)
    {
        // Keep the trailer cuts and commentary in sync with the offline mixer.
        switch(MovieFrame())
        {
            case 9: Call(0,true);break;
            case 390: Call(1,true);break;
            case 1200: Call(5,true);break;
            case 1402: Call(4,true);break;
        }
        return;
    }
    if(Game.phase!=Rush::Phase::Live) return;
    if(!Thirty && !Game.overtime && Game.clock<=30) {Thirty=true;Call(7);}
    if(!Ten && !Game.overtime && Game.clock<=10) {Ten=true;Call(12);}
    if(Riding() && Game.players[0].height>900 && !RideCalled)
    {RideCalled=true;Call(4);}
    if(!Riding()) RideCalled=false;
}

void ARushController::Sound(int Cue,float Gain)
{
    if(!Muted && Voices.Num()<24) Voices.Add({Cue,0,Gain});
}
// A small procedural sound mixer keeps water, percussion and pitch slides sample-aligned.
void ARushController::SoundTick()
{
    constexpr int Rate=48000;
    Commentary();
    if(!Filming && !Stream)
    {
        Stream=NewObject<USoundWaveProcedural>(this);
        Stream->SetSampleRate(Rate);
        Stream->NumChannels=2;
        Stream->Duration=INDEFINITELY_LOOPING_DURATION;
        Stream->SoundGroup=SOUNDGROUP_Default;
        Audio=UGameplayStatics::SpawnSound2D(this,Stream,.72f,1,0,nullptr,false,false);
    }
    if(!Filming && !Audio) return;
    int Samples=Filming?Rate/60:FMath::Clamp(Rate/12-Stream->GetAvailableAudioByteCount()/4,0,Rate/10);
    if(!Samples) return;
    TArray<int16> Buffer; Buffer.Reserve(Samples*2);
    constexpr float Chord[]={329.63f,493.88f,587.33f,739.99f,659.25f,493.88f,440.f,392.f,
                             293.66f,440.f,587.33f,659.25f,739.99f,659.25f,493.88f,440.f};

    auto S=[](float Cycles){ return FMath::Sin(2*PI*Cycles); };
    float Energy=0;
    if(Panel==EPanel::Play)
    {
        Energy=Game.phase==Rush::Phase::Goal?1.f:
            .25f*FMath::SmoothStep(1370.f,3150.f,FMath::Abs(Game.ball.p.x))+.12f*FMath::Min(1.f,Game.ball.v.length()/1800);
    }
    auto& You=Game.players[0];
    float Speed=Panel==EPanel::Play?FMath::Min(1.f,You.v.length()/1900):0;
    for(int i=0;i<Samples;i++,Beat++)
    {
        RandomState=RandomState*1664525u+1013904223u;
        float Raw=int32(RandomState)/2147483648.f;
        Noise=Noise*.875f+Raw*.125f;
        // A low wash under two broad vocal resonances. The stands follow shots and goals.
        Roar+=(Energy-Roar)*(Energy>Roar?.00038f:.000085f);
        Swash=Swash*.956f+.044f*Noise;
        float Low=1.981f*Formant[0]-.985f*Formant[1]+Raw*.0057f;
        float High=1.957f*Formant[2]-.972f*Formant[3]+Raw*.0116f;
        Formant[1]=Formant[0];Formant[0]=Low;
        Formant[3]=Formant[2];Formant[2]=High;
        float Out=Noise*(.048f+.016f*S(Beat/(Rate*4.f)));
        Out+=(Low+.54f*High+Noise*.64f)*(.012f+.115f*Roar);
        Out+=Speed*(You.riding?Swash*.48f:(Noise-Swash)*.13f);
        for(int j=Voices.Num()-1;j>=0;j--)
        {
            auto& V=Voices[j];
            float T=V.Sample++/float(Rate);
            if(T>(V.Id==8?1.6f:.5f)) {Voices.RemoveAtSwap(j,1,EAllowShrinking::No);continue;}
            float Cue=0;
            switch(V.Id)
            {
            case 8:
                Cue=.47f*Noise*FMath::Exp(-1.55f*T);
                for(int k=0;k<4;k++)
                {
                    float U=T-k*.102f;
                    if(U>=0) Cue+=.17f*S(Chord[k]*U)*FMath::Exp(-6*U);
                }
                break;
            case 5: case 6: case 7: case 11: case 13: case 14:
                Cue=(S(T*(225-310*T))*.47f+Noise*.55f)*FMath::Exp(-21*T);
                if(V.Id==6 || V.Id>=13) Cue+=S(T*(93-60*T))*.36f*FMath::Exp(-10*T);
                break;
            case 9: case 10: case 12:
                Cue=S(T*(V.Id==9?989.f:V.Id==10?493.f:680.f))*.17f*FMath::Exp((V.Id==9?-7:-26)*T);
                break;
            default:
                Cue=(Noise*.88f+.11f*S(T*(V.Id==2?460-690*T:161+920*T)))*FMath::Exp(-9*T);
                break;
            }
            Out+=V.Volume*Cue*FMath::Min(1.f,T*620);
        }
        const bool Speaking=Speech>=0;
        Duck+=((Speaking?.25f:1.f)-Duck)*(Speaking?.0014f:.00012f);
        if(Speaking)
        {
            auto& Line=Clips[8+Speech];
            Out+=Line[VoiceIndex++]*.84f/32768;
            if(VoiceIndex>=Line.Num()) Speech=-1;
        }
        for(int Channel=0;Channel<2;Channel++)
        {
            float SongSample=0;
            if(SoundReady && !Filming)
            {
                SongSample=Clips[Song][MusicIndex+Channel];
                if(Transition>0)
                    SongSample=FMath::Lerp(SongSample,float(Clips[FadingSong][FadingIndex+Channel]),Transition/24000.f);
            }
            float Volume=Panel==EPanel::Play?.44f:.58f;
            float Mix=Out+SongSample*(Duck*Volume/32768);
            Buffer.Add(Muted?0:int16(FMath::Clamp(Mix,-1.f,1.f)*29800));
        }
        if(SoundReady && !Filming)
        {
            if(Transition>0)
            {
                --Transition;
                FadingIndex=(FadingIndex+2)%Clips[FadingSong].Num();
            }
            MusicIndex+=2;
            if(MusicIndex==Clips[Song].Num())
            {
                MusicIndex=0;
                if(++Loops>=2 && !Repeat) NextSong();
            }
        }
    }
    if(Filming) {if(Track) Track->Serialize(Buffer.GetData(),Buffer.Num()*2);return;}
    Stream->QueueAudio(reinterpret_cast<const uint8*>(Buffer.GetData()),Buffer.Num()*2);
}

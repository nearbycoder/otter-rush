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
    if(Header!=0x3252544f) return;
    for(auto& Clip:Clips)
    {
        int32 N=0; *File<<N;
        if(N<960 || N>48000*90 || File->Tell()+N*2>File->TotalSize() || (N%2 && &Clip<&Clips[8])) return;
        Clip.SetNumUninitialized(N);
        File->Serialize(Clip.GetData(),N*2);
    }
    SoundReady=File->AtEnd() && !File->IsError();
    UE_LOG(LogTemp,Display,TEXT("Glasswater audio | %d music loops | %d calls | loaded=%d"),8,32,SoundReady);
}
void ARushController::NextSong()
{
    FadingSong=Song; FadingIndex=MusicIndex; Transition=24000;
    Song=(Song+1)%8; MusicIndex=0; Loops=0;
}
void ARushController::Call(int Id,bool Priority)
{
    if(CleanFilm || !SoundReady || Muted || !Quality.Values[FRushQuality::Voice] || Id<0 || Id>=32) return;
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
    bool High=false;
    for(int i=0;i<4;i++) if(Game.human(i)) High|=Game.players[i].riding && Game.players[i].height>900;
    if(High && !RideCalled) Call(4);
    RideCalled=High;
}

void ARushController::Sound(int Cue,float Gain,float Pan)
{
    if(Muted || !Quality.Values[FRushQuality::Effects]) return;
    using enum Rush::Effect;
    auto Kind=Rush::Effect(Cue);
    if(Kind==Block || Kind==Power || Kind==Smash || Kind==Goal || Kind==Post)
    {
        Cheers=Kind==Goal?1.f:FMath::Max(Cheers,Kind==Post?.3f:.65f);
        ImpactDip=.32f;
    }
    float Variation=Kind==Whistle || Kind==Count || Kind==Goal?1.f:Rand.FRandRange(.91f,1.09f);
    if(Voices.Num()<32) Voices.Add({Cue,0,Gain,Pan,Variation});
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
    auto& Buffer=MixBuffer;
    Buffer.Reset(Samples*2);
    const float EffectsGain=Quality.Fraction(FRushQuality::Effects);
    const float VoiceGain=Quality.Fraction(FRushQuality::Voice);
    const float MusicGain=Quality.Fraction(FRushQuality::Music)/32768.f;
    constexpr float Chord[]={329.63f,493.88f,587.33f,739.99f,659.25f,493.88f,440.f,392.f,
                             293.66f,440.f,587.33f,659.25f,739.99f,659.25f,493.88f,440.f};

    auto S=[](float Cycles){ return FMath::Sin(2*PI*Cycles); };
    float Energy=0;
    if(Panel==EPanel::Play)
    {
        Energy=Game.phase==Rush::Phase::Goal?1.f:
            .25f*FMath::SmoothStep(1370.f,3150.f,FMath::Abs(Game.ball.p.x))+.12f*FMath::Min(1.f,Game.ball.v.length()/1800);
    }
    float Speed=0;
    bool Deep=true,OnGlass=false;
    for(int i=0;i<4;i++)
    {
        if(!Game.human(i)) continue;
        const auto& Swimmer=Game.players[i];
        Deep&=Swimmer.down;
        OnGlass|=Swimmer.riding;
        if(Panel==EPanel::Play) Speed=FMath::Max(Speed,FMath::Min(1.f,Swimmer.v.length()/1900));
    }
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
        Cheers*=.999969f;
        ImpactDip*=.99982f;
        Depth+=((Deep && Panel==EPanel::Play?1.f:0.f)-Depth)*.00078f;
        float Out=Noise*(.048f+.016f*S(Beat/(Rate*4.f)));
        Out+=(Low+.54f*High+Noise*.64f)*(.023f+.165f*Roar+.15f*Cheers);
        Out+=Speed*(OnGlass?Swash*.57f:(Noise-Swash)*.22f)*(.81f+.19f*S(Beat*.00006f));
        float Side=0;
        for(int j=Voices.Num()-1;j>=0;j--)
        {
            auto& V=Voices[j];
            float T=V.Pitch*V.Sample++/float(Rate);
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
            case 0: case 12:
                Cue=(.6f*Swash+.22f*Noise+.07f*S(T*(66+580*T)))*FMath::Exp(-T*7);
                break;
            case 1: case 2: case 3: case 4:
            {
                // Layer plunging bass, broadband spray, and a train of rising bubbles.
                float Lift=V.Id==3?1.f:.65f;
                float G=FMath::Exp(-T*9);
                float U=FMath::Fmod(T,.061f);
                float Drop=FMath::Exp(-U*78)*FMath::Min(1.f,U*870);
                Cue=(Swash*1.4f+Noise*.51f+Raw*.091f)*G*(1+.38f*S(T*22)+.3f*S(T*37));
                Cue+=S(T*(139-167*T))*.21f*G*G;
                Cue+=Drop*.16f*S(U*(415+T*1340+U*6540))*FMath::Exp(-T*4);
                Cue*=Lift;
                break;
            }
            case 5: case 6: case 7: case 11: case 13: case 14:
                Cue=(S(T*(173-222*T))*.44f+Noise*.45f)*FMath::Exp(-25*T);
                Cue+=.19f*S(T*(453-590*T))*FMath::Exp(-43*T);
                if(V.Id==7) Cue+=.18f*S(895*T)*FMath::Exp(-15*T);
                if(V.Id==13) Cue+=.32f*S(T*(210+1057*T))*FMath::Exp(-9*T);
                if(V.Id==14) Cue+=.33f*S(T*(114-130*T))*FMath::Exp(-8*T);
                if(V.Id==6 || V.Id>=13) Cue+=S(T*(93-60*T))*.36f*FMath::Exp(-10*T);
                break;
            case 9: case 10: case 15:
                Cue=S(T*(V.Id==9?989.f:V.Id==10?493.f:680.f))*.17f*FMath::Exp((V.Id==9?-7:-26)*T);
                break;
            default:
                Cue=(Noise*.88f+.11f*S(T*(V.Id==2?460-690*T:161+920*T)))*FMath::Exp(-9*T);
                break;
            }
            float Sample=V.Volume*Cue*FMath::Min(1.f,T*620);
            Out+=Sample*(1-FMath::Abs(V.Pan)*.27f);
            Side+=Sample*V.Pan*.63f;
        }
        // A short cross-feed models two different paths off the curved glass.
        float EchoL=Arena[0][(ReflectionIndex+8192-3719)%8192];
        float EchoR=Arena[1][(ReflectionIndex+8192-6173)%8192];
        Arena[0][ReflectionIndex]=Out-Side+EchoR*.33f;
        Arena[1][ReflectionIndex]=Out+Side+EchoL*.31f;
        ReflectionIndex=(ReflectionIndex+1)%8192;
        float Broadcast=0;
        const bool Speaking=Speech>=0 && VoiceGain>0;
        if(!Speaking) Speech=-1;
        Duck+=((Speaking?.25f:1.f)-Duck)*(Speaking?.0014f:.00012f);
        if(Speaking)
        {
            auto& Line=Clips[8+Speech];
            Broadcast=Line[VoiceIndex++]*.84f/32768;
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
            float Volume=Panel==EPanel::Play?.65f+Roar*.09f:.62f;
            float Wet=Out+(Channel?Side:-Side)+.23f*(Channel?EchoR:EchoL);
            Lowpass[Channel]+=.099f*(Wet-Lowpass[Channel]);
            float Mix=FMath::Lerp(Wet,Lowpass[Channel],Depth*.96f)*EffectsGain+Broadcast*VoiceGain;
            Mix+=SongSample*(MusicGain*Duck*Volume*(1-ImpactDip)*(1-.41f*Depth));
            Buffer.Add(Muted?0:int16(FMath::Tanh(Mix*1.08f)*30500));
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

#include "RushGame.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "Styling/CoreStyle.h"

namespace
{
using Color=FLinearColor;
Color Paint(uint32 Hex,float Alpha=1)
{
    Color C=Color::FromSRGBColor(FColor(Hex>>16,Hex>>8,Hex,255));
    C.A=Alpha;return C;
}
const Color Ink=Paint(0x092353),Deep=Paint(0x061736),White=Paint(0xffffff),
            Lemon=Paint(0xffdf36),Sea=Paint(0x03b1ff),Mint=Paint(0x64fada),Fire=Paint(0xff5735);
struct FOverlay
{
    UCanvas* Canvas;
    ARushController& PC;
    float S,W,H,X,Y;
    FOverlay(UCanvas* In,ARushController& C):Canvas(In),PC(C)
    {
        S=FMath::Min(In->SizeX/1600.f,In->SizeY/900.f);
        W=In->SizeX/S;H=In->SizeY/S;X=W*.5f;Y=H*.5f;
    }
    void Poly(const TArray<FVector2D>& P,Color C)
    {
        TArray<FCanvasUVTri> Tris;
        for(int i=2;i<P.Num();i++)
        {
            FCanvasUVTri T{};
            T.V0_Pos=P[0]*S;T.V1_Pos=P[i-1]*S;T.V2_Pos=P[i]*S;
            T.V0_Color=C;T.V1_Color=C;T.V2_Color=C;Tris.Add(T);
        }
        FCanvasTriangleItem Item(Tris,GWhiteTexture);
        Item.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(Item);
    }
    void Tab(double A,double B,double L,double D,Color C,double Skew=0,double Cut=0)
    {
        double Left=A-L/2,Right=A+L/2,Top=B-D/2,Bottom=B+D/2;
        Poly({{Left+Skew+Cut,Top},{Right+Skew-Cut,Top},{Right+Skew,Top+Cut},
              {Right-Skew,Bottom-Cut},{Right-Skew-Cut,Bottom},{Left-Skew+Cut,Bottom},
              {Left-Skew,Bottom-Cut},{Left+Skew,Top+Cut}},C);
    }
    void Dot(double A,double B,double R,Color C)
    {
        TArray<FVector2D> P;
        for(int i=0;i<40;i++) P.Add({A+R*FMath::Cos(i*UE_DOUBLE_PI/20),B+R*FMath::Sin(i*UE_DOUBLE_PI/20)});
        Poly(P,C);
    }
    void Text(const FString& Title,float A,float B,float Size,Color C,bool Lean=false,float Border=0,Color Edge=Ink)
    {

        FSlateFontInfo Font=FCoreStyle::GetDefaultFontStyle(Lean?TEXT("BlackItalic"):TEXT("Black"),FMath::Max(7.f,FMath::RoundToFloat(Size*S*.75f)));
        FCanvasTextItem Item(FVector2D(A*S,B*S),FText::FromString(Title),Font,C);
        Item.Font=UEngine::GetLargeFont();
        Item.bCentreX=true; Item.bCentreY=true;
        if(Border>0)
        {
            Item.SetColor(Edge);
            for(int i=0;i<24;i++)
            {
                float D=i*PI/12;
                Canvas->DrawItem(Item,(A+Border*FMath::Cos(D))*S,(B+Border*FMath::Sin(D))*S);
            }
            Item.SetColor(C);
            Item.Position=FVector2D(A*S,B*S);
        }
        Canvas->DrawItem(Item);
    }
    void Hot(int Id,float A,float B,float L,float D)
    {
        PC.Buttons.Add({{A,B},{L*.5,D*.5},Id});
    }
    #include "RushGraphics.inl"

    void Button(int Id,const FString& Label,float A,float B,float L,float D,bool Big=false,int Glyph=-1)
    {
        bool Active=Id==PC.Choice;
        Hot(Id,A,B,L,D+10);
        if(Active) {B-=3;L+=12;}
        Bezel(A,B,L,D,Active,Big);
        Color Front=Active?Deep:White;
        if(Glyph>=0) Icon(Glyph,A-L*.5+D*.76,B-1,D*.252,Active?Ink:Mint);
        Text(Label,A+(Glyph<0?0:9),B-3,Big?39:26,Front,true);
        if(Glyph>=0) Chevron(A+L*.5-D*.63,B-1,10,1,Active?Deep:Paint(0x66dcff));
    }
    void Jukebox()
    {
        static const TCHAR* Names[]={TEXT("BREAKWATER"),TEXT("SLIPSTREAM"),TEXT("DEEP BLUE"),TEXT("OVERDRIVE"),
            TEXT("RIPTIDE"),TEXT("HIGH WATER"),TEXT("SUNFLARE"),TEXT("EXTRA TIME")};
        float A=W-236,B=H-61;
        Plate(A,B,393,68,32,Paint(0x072453,.91f),Paint(0x031133,.95f));
        for(int J=0;J<5;J++)
        {
            float Level=PC.Muted?4:14+17*FMath::Square(FMath::Sin(PC.PanelAge*5.2f+J*2.3f));
            Plate(A-163+J*7,B,4,Level,2,Mint,Sea);
        }
        Text(FString::Printf(TEXT("0%d   %s"),PC.Song+1,Names[PC.Song]),A-37,B-1,19,White,true);
        Plate(A+69,B,1,36,0,Paint(0x4879a1),Paint(0x4879a1));
        Icon(11,A+103,B,14,PC.Repeat?Lemon:Paint(0x84a5c7));
        if(PC.Repeat) Dot(A+102,B+21,3,Lemon);
        Icon(7,A+154,B,15,Mint);
        Hot(16,A+102,B,50,63); Hot(15,A+155,B,54,63);
    }
    void Title()
    {
        float A=FMath::Max(392.f,X-403.f);
        float Bob=4*FMath::Sin(PC.Age*2.35f);
        float B=Y-217+Bob;
        // Water beads rise behind the lettering.
        for(int I=0;I<19;I++)
        {
            double T=FMath::Frac(PC.Age*.163+I*.627);
            double U=A+(I%2?-1:1)*(233+82*FMath::Sin(36.4*I+T*3));
            double V=B+187-350*T;
            double R=(6+I%4*4)*FMath::Sin(T*PI);
            if(R<2)continue;
            Dot(U,V,R,Paint(0x11abff,.35));Ring(U,V,R,1.5,Paint(0xc3ffff,.85));
            Dot(U-R*.34,V-R*.41,R*.21,White);
        }
        float Tag=Y-385;
        Plate(A,Tag+3,318,49,24,Deep,Deep,.17);
        Plate(A,Tag,314,45,22,Paint(0x1254aa),Paint(0x0a2254),.17);
        Icon(6,A-124,Tag,15,Lemon);
        Text(TEXT("GLASSWATER CUP"),A+10,Tag-2,22,White,true);
        for(int I:{-1,1}) for(int J=0;J<3;J++)
            Tab(A+I*(169+J*12),Tag,8,26-6*J,J==0?White:Mint,3,2);
        if(auto* Logo=PC.Wordmark.Get())
        {
            float L=670+4*FMath::Sin(PC.Age*2);
            FCanvasTileItem Tile({(A-L*.5f)*S,(B-L*.25f)*S},Logo->GetResource(),{L*S,L*S*.5f},White);
            Tile.BlendMode=SE_BLEND_Translucent;
            Canvas->DrawItem(Tile);
        }
        else Text(TEXT("OTTER RUSH"),A,B,81,White,true,8);
        for(int I:{-1,1})
        {
            double R=15+13*FMath::Sin(PC.Age*3+I*1.6);
            Spark(A+I*234,B+(I<0?-79:64),R,White);
        }
        if(PC.MovieFrame()>=0)
        {
            double U=FMath::Clamp(PC.PanelAge*4.f,0.f,1.f);
            double Bar=Y+68+44*(1-U)*(1-U);
            Plate(A,Bar+3,454,71,34,Deep,Deep,.16);
            Plate(A,Bar,450,63,31,Paint(0xfff479),Paint(0xffb919),.16);
            Text(PC.MovieFrame()<240?TEXT("2v2  AQUATIC SOCCER"):TEXT("OWN THE DOME"),A,Bar-3,32,Deep,true);
            return;
        }
        float T=Y+2;
        bool Play=PC.Choice==0;
        double L=Play?486:467;
        Bezel(A,T,L,94,Play,true);
        Dot(A-175,T,31,Play?Paint(0xfff592):Paint(0x0b2876));
        Dot(A-175,T-2,29,Play?Deep:Mint);
        Icon(0,A-173,T-2,17,Play?Lemon:Deep);
        Text(TEXT("SOLO"),A-50,T-5,55,Play?Deep:White,true);
        Plate(A+97,T-3,106,46,14,Deep,Ink,.16);
        Text(TEXT("2v2"),A+97,T-6,32,White,true);
        Icon(7,A+190,T-2,18,Play?Paint(0xb3650d):Mint);
        Hot(0,A,T,L,105);
        static const TCHAR* Levels[]={TEXT("CALM"),TEXT("SPORT"),TEXT("PRO")};
        T+=96;
        bool Bots=PC.Choice==1;
        Bezel(A,T,Bots?458:446,72,Bots);
        Icon(1,A-170,T-2,18,Bots?Deep:Mint);
        Text(TEXT("BOTS"),A-93,T-3,26,Bots?Deep:White,true);
        Plate(A+85,T-2,218,47,23,Paint(0x020f39),Paint(0x092455),.14);
        for(int I:{-1,1}) Chevron(A+85+I*82,T-2,10,I,Mint);
        Text(Levels[PC.Level],A+85,T-4,24,White,true);
        Hot(14,A+6,T,60,69); Hot(1,A,T,448,78);
        Button(5,TEXT("X    LOCAL PLAY   1 - 4"),A,T+84,446,72);
        Button(2,TEXT("HOW TO PLAY"),A,T+168,446,72,false,2);
        Button(3,TEXT("SETTINGS"),A,T+252,446,72,false,3);
        if(!PLATFORM_IOS && !PLATFORM_ANDROID)
        {
            Plate(W-106,69,132,56,27,PC.Choice==4?Lemon:Ink,PC.Choice==4?Paint(0xffae14):Deep);
            Icon(4,W-143,68,13,PC.Choice==4?Deep:White);
            Text(TEXT("QUIT"),W-86,67,20,PC.Choice==4?Deep:White,true);
            Hot(4,W-106,69,140,66);
        }
        float SoundX=W-(PLATFORM_IOS || PLATFORM_ANDROID?72:220);
        Dot(SoundX,70,31,Deep); Ring(SoundX,69,30,2,PC.Muted?White:Mint);
        Icon(5,SoundX,69,16,PC.Muted?White:Mint);
        Hot(10,SoundX,70,65,65);
        Jukebox();
    }
    void Lobby()
    {
        Panel(906,744);
        Text(TEXT("LOCAL 2v2"),X,Y-294,68,Lemon,true);
        const int Count=FMath::CountBits(PC.JoinedMask());
        Text(PC.SplitError?TEXT("Unable to open local views. Return to the menu and try again."):
            Count==4?TEXT("All four ready! Press Menu to kick off."):
            TEXT("A to join. Press Menu to start with bots in open spots."),X,Y-219,27,White);
        if(Count<4)
        {
            static const TCHAR* Levels[]={TEXT("CALM"),TEXT("SPORT"),TEXT("PRO")};
            Text(FString::Printf(TEXT("D-PAD     <   %s BOTS   >"),Levels[PC.Level]),X,Y-166,22,Mint,true);
        }
        for(int i=0;i<4;i++)
        {
            float A=X+(i%2?194:-194),B=Y+(i<2?-71:62);
            bool Joined=PC.Devices[i]>=0;
            Color Team=i<2?Sea:Fire;
            Plate(A,B,366,120,33,Team,Team);
            Plate(A,B,359,113,30,Joined?Team:Ink,Deep);
            const TCHAR* Name=i<2?TEXT("TIDE"):TEXT("CORAL");
            Text(Joined?FString::Printf(TEXT("P%d   %s"),PC.PlayerNumber(i),Name):FString(Name),A,B-23,34,White,true);
            Text(Joined?TEXT("READY"):TEXT("BOT"),A,B+22,25,Joined?Lemon:White,true);
        }
        if(Count==2) Button(2,PC.Devices[2]>=0?TEXT("Y    PLAY TOGETHER"):TEXT("Y    PLAY AGAINST EACH OTHER"),X,Y+162,531,55);
        if(Count>0) Button(0,TEXT("START MATCH"),X,Y+238,430,73,true);
        Button(1,TEXT("B    MAIN MENU"),X,Y+315,362,54);
    }
    void SplitStatus(int Seat)
    {
        for(int I:{-1,1})
        {
            Tab(X,Y+I*(Y-2),W,4,Deep);
            Tab(X+I*(X-2),Y,4,H,Deep);
        }
        const auto& P=PC.Game.players[Seat];
        Color Team=Seat<2?Sea:Fire;
        Plate(176,69,274,74,32,Team,Deep,.14);
        Text(FString::Printf(TEXT("P%d   %s"),PC.PlayerNumber(Seat),Seat<2?TEXT("TIDE"):TEXT("CORAL")),176,64,36,White,true,2,Ink);
        const bool Bonus=P.surge>0 && !P.dash;
        Plate(245,H-70,420,93,35,Ink,Deep);
        for(int i=0;i<2;i++)
        {
            float A=149+i*192;
            float Ready=FMath::Clamp(i?1-P.guardDelay/1.45f:P.down?P.submerged/.38f:Bonus?1.f:1-P.cooldown/Rush::Recharge,0.f,1.f);
            Text(i?TEXT("BLOCK"):P.down?(P.submerged>=.38f?TEXT("RELEASE"):TEXT("HOLD DIVE")):Bonus?TEXT("SURGE"):TEXT("DASH"),A,H-83,28,White,true);
            Plate(A,H-49,149,10,5,Ink,Ink);
            if(Ready>.01) Plate(A-74*(1-Ready),H-49,148*Ready,10,5,i?Mint:Lemon,i?Mint:Lemon);
        }
        if(PC.Panel==EPanel::Play) return;
        Tab(X,Y,W,H,Paint(0x020c2b,.68f));
        bool Done=PC.Panel==EPanel::Results;
        MatchClock(X,Y-170,Done);
        FString Title=Done?(PC.Game.score[0]>PC.Game.score[1]?TEXT("TIDE WINS!"):TEXT("CORAL WINS!")):TEXT("PAUSED");
        int Free=PC.OpenSeat();
        if(Free>=0) Title=FString::Printf(TEXT("P%d DISCONNECTED"),PC.PlayerNumber(Free));
        Text(Title,X,Y-18,70,Lemon,true,5);
        Text(Free>=0?TEXT("PRESS A ON A FREE CONTROLLER TO REJOIN"):Done?TEXT("MENU   REMATCH"):TEXT("MENU   RESUME"),X,Y+95,38,White,true);
        if(Free>=0 && PC.JoinedMask()) Text(TEXT("X   CONTINUE WITH BOTS"),X,Y+168,33,Lemon,true);
        Text(Done?TEXT("B   MAIN MENU"):TEXT("RB   SETTINGS       B   MAIN MENU"),X,Y+(Free>=0?239:168),32,Mint,true);
    }
    void Guide()
    {
        Panel(1020,749);
        Text(TEXT("HOW TO PLAY"),X,Y-303,57,Lemon,true);
        Text(TEXT("Swim into the ball and score in the opposite net."),X,Y-233,29,White);
        Text(TEXT("First to 5 or ahead after 2 minutes wins. Ties go to sudden death."),X,Y-187,21,Mint);
        const TCHAR* Rows[][4]={
            {TEXT("SWIM"),TEXT("WASD / arrows"),TEXT("Left stick"),TEXT("Drag left side")},
            {TEXT("DASH"),TEXT("Shift / left click"),TEXT("X / RT"),TEXT("Dash")},
            {TEXT("JUMP"),TEXT("Space"),TEXT("A"),TEXT("Jump")},
            {TEXT("DIVE"),TEXT("E / right click"),TEXT("B / LT"),TEXT("Hold Dive")},
            {TEXT("BLOCK"),TEXT("Q / middle click"),TEXT("RB"),TEXT("Block")},
            {TEXT("VIEW"),TEXT("C"),TEXT("Y"),TEXT("View")},
            {TEXT("PAUSE"),TEXT("Esc / P"),TEXT("Menu"),TEXT("Pause")}};
        float Col[]={X-358,X-115,X+140,X+355};
        const TCHAR* Labels[]={TEXT("ACTION"),TEXT("KEYBOARD"),TEXT("GAMEPAD"),TEXT("TOUCH")};
        for(int i=0;i<4;i++) Text(Labels[i],Col[i],Y-121,20,Sea,true);
        for(int r=0;r<7;r++)
        {
            float R=Y-87+r*38;
            if(r%2==0) Tab(X,R,904,36,Paint(0x153568),4,4);
            for(int i=0;i<4;i++) Text(Rows[r][i],Col[i],R,22,i?White:Mint,i==0);
        }
        Text(TEXT("Swim into the glass to ride the dome. Jump off to launch."),X,Y+183,22,Lemon,true);
        Text(TEXT("Block or release a deep dive, then dash while SURGE is lit."),X,Y+225,20,White);
        Button(0,TEXT("BACK"),X,Y+298,296,62);
    }
    void Settings()
    {
        using Q=FRushQuality;
        Panel(1000,826);
        Text(TEXT("SETTINGS"),X,Y-346,55,White,true,3);
        const TCHAR* Labels[]={TEXT("QUALITY"),TEXT("RENDER SCALE"),TEXT("CROWD DENSITY"),TEXT("WATER SPRAY"),
            TEXT("SHAKE & FLASH"),TEXT("FRAME LIMIT"),TEXT("SHOW FPS"),TEXT("MUSIC"),TEXT("ANNOUNCER"),TEXT("EFFECTS")};
        const TCHAR* Modes[]={TEXT("PERFORMANCE"),TEXT("BALANCED"),TEXT("HIGH"),TEXT("CUSTOM")};
        for(int i=0;i<Q::Resolution;i++)
        {
            const float B=Y-275+55*i;
            const bool Active=PC.Choice==i;
            const int Value=PC.Draft.Values[i];
            Hot(i,X,B,886,54);
            Tab(X,B,890,49,Active?Paint(0x0857a8):Paint(0x041b43,.78),3,8);
            if(Active) Tab(X-437,B,6,44,Lemon,3);
            Text(Labels[i],X-275,B,25,Active?Lemon:White,true);
            if(i==Q::Preset || i==Q::Stats || i==Q::Cap)
            {
                FString Label;
                if(i==Q::Preset) Label=Modes[Value];
                if(i==Q::Stats) Label=Value?TEXT("ON"):TEXT("OFF");
                if(i==Q::Cap) Label=Value?FString::Printf(TEXT("%d FPS"),PC.Draft.Rate()):FString(TEXT("DISPLAY SYNC"));
                Text(Label,X+133,B,25,Mint,true);
                for(int Dir:{-1,1}) Chevron(X+133+Dir*205,B,10,Dir,Active?Lemon:Mint);
            }
            else
            {
                const float Ratio=i==Q::Render?(Value-50)/50.f:Value/100.f;
                Tab(X+100,B,380,9,Paint(0x315a92));
                if(Ratio>0) Tab(X-90+190*Ratio,B,380*Ratio,9,Mint);
                Dot(X-90+380*Ratio,B,12,Active?Lemon:Mint);
                Text(FString::Printf(TEXT("%d%%"),Value),X+363,B,25,White);
            }
        }
        if(!PC.Game.local && !PLATFORM_IOS && !PLATFORM_ANDROID) Button(Q::Resolution,TEXT("DISPLAY"),X-333,Y+304,211,64);
        Button(Q::Reset,TEXT("DEFAULTS"),X-105,Y+304,213,64);
        Button(Q::Cancel,TEXT("CANCEL"),X+114,Y+304,194,64);
        Button(Q::Apply,TEXT("APPLY"),X+336,Y+304,210,64);
        Text(TEXT("LEFT / RIGHT   ADJUST          MENU   APPLY          B   CANCEL"),X,Y+372,19,Mint,true);
    }
    void Display()
    {
        Panel(820,770);
        Text(TEXT("DISPLAY"),X,Y-307,56,White,true);
        Text(FString::Printf(TEXT("CURRENT    %d  x  %d"),Canvas->SizeX,Canvas->SizeY),X,Y-234,23,Mint,true);
        if(PC.ConfirmTime>0)
        {
            Text(TEXT("Keep these settings?"),X,Y-93,34,White);
            Text(FString::Printf(TEXT("Restoring previous display in %d s"),FMath::CeilToInt(PC.ConfirmTime)),X,Y-27,23,Mint);
            Button(0,TEXT("KEEP"),X,Y+96,475,76);
            Button(1,TEXT("REVERT"),X,Y+196,475,76);
        }
        else
        {
            const TCHAR* Choices[]={TEXT("NATIVE FULLSCREEN"),TEXT("1600  x  900"),TEXT("1920  x  1080"),TEXT("2560  x  1440     QHD"),TEXT("3840  x  2160     4K")};
            for(int i=0;i<5;i++) Button(i,Choices[i],X,Y-154+i*80,496,61);
            Text(PC.GetWorld()->WorldType==EWorldType::PIE?TEXT("Open the game in its own window to change resolution."):TEXT("Available resolutions depend on your display."),X,Y+238,19,Mint);
            Button(5,TEXT("BACK"),X,Y+307,255,54);
        }
    }
    void MatchClock(double A,double B,bool Final=false)
    {
        auto& M=PC.Game;
        int Time=FMath::CeilToInt(M.clock);
        for(int I=0;I<2;I++)
        {
            int Sign=I?1:-1;
            double U=A+Sign*162,Lean=-Sign*.19;
            Color Top=I?Paint(0xffaa40):Paint(0x17ebff);
            Color Base=I?Paint(0xff5526):Paint(0x008dfe);
            Color Bottom=I?Paint(0xc1124a):Paint(0x1734cb);
            bool Scored=M.phase==Rush::Phase::Goal && M.scorer==I;
            float Pop=Scored?FMath::Exp(-6*(2.25f-M.timer)):0;
            Plate(U,B+5,217,78,26,Deep,Deep,Lean);
            Plate(U,B,211,72,24,White,Top,Lean);
            Plate(U,B+1,206,67,22,Top,Bottom,Lean);
            Plate(U+Sign*1,B+2,202,61,20,Base,Bottom,Lean);
            Plate(U+Sign*4,B-16,195,25,17,Paint(0xffffff,.28),Paint(0xffffff,.02),Lean);
            double Side=A+Sign*200;
            Text(I?TEXT("CORAL"):TEXT("TIDE"),Side,B-10,23,White,true,1.4,I?Paint(0x8a1437):Ink);
            for(int J=0;J<5;J++)
            {
                double U0=Side+Sign*(J-2)*16;
                Tab(U0,B+14,12,6,Paint(0x070d32,.6),1,2);
                if(M.score[I]>J) Tab(U0,B+13,12,6,Lemon,1,2);
            }
            Text(FString::FromInt(M.score[I]),A+Sign*121,B-4,52+Pop*22,White,true,2.4,I?Paint(0x962338):Ink);
        }
        Plate(A,B+4,181,91,38,Deep,Deep);
        Plate(A,B,174,85,34,Paint(0xb4ecff),Paint(0x4884cd));
        Plate(A,B,169,80,32,Paint(0x153567),Paint(0x040f34));
        Plate(A,B-2,161,70,28,Paint(0x081838),Paint(0x102957));
        if(Final) Text(TEXT("FINAL"),A,B-2,33,Lemon,true);
        else
        {
            Text(M.overtime?TEXT("OT"):FString::Printf(TEXT("%d:%02d"),Time/60,Time%60),A,B-6,44,Time<=10?Lemon:White);
            Plate(A,B+22,103,4,2,Ink,Ink);
            double L=103*FMath::Clamp(M.clock/120.f,0.f,1.f);
            Plate(A-51.5+L*.5,B+22,L,4,2,Time<=10?Lemon:Mint,Time<=10?Lemon:Mint);
        }
    }
    void Score(int Seat,bool Wide)
    {
        auto& M=PC.Game;
        bool InCorner=Wide && !M.local && M.phase!=Rush::Phase::Goal;
        MatchClock(InCorner?309:X,InCorner&&PC.Touch?175:70);
        if(PC.Highlight[Seat]>0 && M.phase==Rush::Phase::Live)
        {
            const auto Kind=PC.HighlightKind[Seat];
            const bool Save=Kind==Rush::Effect::Block,Power=Kind==Rush::Effect::Power;
            const float T=FMath::Max(0.f,PC.Highlight[Seat]-.74f);
            const float V=153+T*T*695*PC.Quality.Fraction(FRushQuality::Motion);
            Plate(X,V+3,345,68,34,Deep,Deep,.18);
            Plate(X,V,341,63,31,Save?Mint:Lemon,Save?Sea:Power?Paint(0xffb21a):Fire,.18);
            Text(Save?TEXT("BLOCK!"):Power?TEXT("POWER SHOT!"):TEXT("AIR SMASH!"),X,V-3,34,Power?Deep:White,true,Power?0:2.5,Deep);
            for(int I:{-1,1}) Spark(X+I*146,V-6,13,White);
        }
        if(M.phase==Rush::Phase::Ready)
        {
            float T=FMath::Frac(M.timer);
            float Pop=FMath::Exp(-8*(1-T)),V=Y-21;
            Dot(X,V,68+11*Pop,Paint(0x08123d,.8));
            Ring(X,V,68+11*Pop,6,White);
            Ring(X,V,67+11*Pop,6,Lemon,T);
            Text(FString::FromInt(FMath::CeilToInt(M.timer)),X,V-6,100+14*Pop,Lemon,true,4);
            Plate(X,V+93,394,46,22,Ink,Deep,.16);
            Text(M.overtime?TEXT("SUDDEN DEATH"):Seat<2?TEXT("ATTACK THE ORANGE NET"):TEXT("ATTACK THE BLUE NET"),X,V+91,22,White,true);
        }
        if(M.phase==Rush::Phase::Goal)
        {
            double B=Y-183+79*FMath::Exp(-12*(2.25-M.timer));
            Color Team=M.scorer?Fire:Sea;
            for(int I:{-1,1}) for(int J=0;J<3;J++)
                Tab(X+I*(226-J*10),B-17+J*19,134-J*21,12,J==1?White:Team,4,4);
            Plate(X,B+6,480,113,48,Deep,Deep,.16);
            Plate(X,B,475,105,45,M.scorer?Lemon:Mint,Team,.16);
            Plate(X,B,466,97,44,Team,M.scorer?Paint(0xcd1145):Paint(0x1744c8),.16);
            Text(M.scorer?TEXT("CORAL SCORES!"):TEXT("TIDE SCORES!"),X,B-5,56,White,true,3);
            for(int I:{-1,1}) Spark(X+I*192,B-47,21+10*FMath::Sin(PC.Age*7+I),White);
        }
        if(M.phase==Rush::Phase::Live && M.elapsed<.68f) Text(TEXT("GO!"),X,Y-122,94,Lemon,true,8);
    }
    void Controls()
    {
        auto& A=PC.Game.players[0];
        bool Bonus=A.surge>0 && A.dash<=0;
        bool Charged=A.cooldown<=0 || Bonus;
        float Ready=A.down?FMath::Min(1.f,A.submerged/.38f):Bonus?1.f:FMath::Clamp(1-A.cooldown/Rush::Recharge,0.f,1.f);
        if(PC.Touch && A.down)
        {
            Plate(X,H-112,374,59,28,Ink,Deep,.12);
            Text(Ready>=1?TEXT("RELEASE FOR SURGE"):TEXT("HOLD DIVE FOR SURGE"),X,H-120,22,Ready>=1?Mint:White,true);
            Tab(X-144+144*Ready,H-94,288*Ready,5,Mint);
        }
        if(A.riding && PC.Highlight[0]<=0)
        {
            Plate(X,H-141,427,62,29,Ink,Deep,.12);
            Text(FString::Printf(TEXT("DOME RIDE     %.1f m     /     JUMP OFF"),A.height*.01f),X,H-150,21,Mint,true);
            Plate(X,H-124,349,5,2,Paint(0x283661),Ink);
            float T=FMath::Clamp(A.travel/Rush::Crossing,0.f,1.f);
            Plate(X-174+T*174,H-124,T*348,5,2,Mint,Sea);
            Dot(X-174+T*348,H-124,6,Lemon);
        }
        if(PC.Touch)
        {
            FVector2D P=PC.Finger<0?FVector2D(185,H-176):PC.StickCenter;
            Dot(P.X,P.Y,107,Paint(0x041837,.48));
            Ring(P.X,P.Y,106,3,Paint(0x99faff,.74));
            for(int I=0;I<4;I++) Ring(P.X,P.Y,94,6,Mint,.05,I*.25-.025);
            P+=PC.Stick*73;
            Plate(P.X,P.Y,84,84,42,White,Paint(0x6cdbfe));
            Ring(P.X,P.Y,40,3,White);
            auto Action=[&](int Id,float TX,float TY,float R,const TCHAR* T,Color C)
            {
                Hot(Id,TX,TY,R*2,R*2);
                if(PC.Pressed(Id)) {R*=.92f;C=White;}
                Dot(TX,TY+3,R+5,Paint(0x04102d,.56));
                Ring(TX,TY,R,5,C);
                Plate(TX,TY,2*R-13,2*R-13,R-7,Paint(0x217bba,.55),Paint(0x04153c,.73));
                Icon(Id==23?13:Id-13,TX,TY-R*.16,R*.37,C);
                Text(T,TX,TY+R*.43,22,White,true);
                if(Id==20 && !Charged) Ring(TX,TY,R,6,Lemon,Ready);
            };
            Action(20,W-138,H-142,88,Bonus?TEXT("SURGE"):TEXT("DASH"),Charged?Lemon:Paint(0x89a5bf));
            Action(21,W-121,H-327,68,TEXT("JUMP"),White);
            Action(23,W-311,H-279,66,TEXT("BLOCK"),A.guardDelay>0?Paint(0x869cbd):Paint(0xa5e2ff));
            Action(22,W-321,H-112,68,TEXT("DIVE"),Mint);
            Plate(W-119,70,148,58,27,Ink,Deep);
            Icon(10,W-162,70,13,Mint);
            Text(TEXT("PAUSE"),W-101,68,21,White,true);Hot(12,W-119,70,164,76);
            Plate(119,70,148,58,27,Ink,Deep);Icon(3,80,70,14,Mint);
            Text(TEXT("VIEW"),135,68,21,White,true); Hot(11,119,70,164,76);
        }
        else
        {
            double V=H-74;
            Plate(208,V+5,319,71,31,Deep,Deep,.14);
            Plate(208,V,318,70,30,Paint(0x3fefff),Paint(0x1379de),.14);
            Plate(208,V,313,65,30,Ink,Deep,.14);
            Dot(85,V,42,Deep);Ring(85,V,40,3,Charged?Lemon:Sea);
            Plate(85,V,70,70,35,Charged?Paint(0xfffb6a):Paint(0x2064b5),Charged?Paint(0xff9e0b):Ink);
            Icon(7,85,V,23,Charged?Deep:Mint);
            Text(A.down?(Ready>=1?TEXT("RELEASE FOR SURGE"):TEXT("HOLD DIVE")):Bonus?TEXT("SURGE"):TEXT("DASH"),A.down?234:197,V-14,A.down?17:20,White,true);
            if(!A.down) Text(Charged?TEXT("READY"):FString::Printf(TEXT("%.1fs"),A.cooldown),298,V-14,16,Charged?Lemon:Mint,true);
            for(int I=0;I<10;I++)
            {
                bool Filled=Ready>=(I+1)*.1f;
                Plate(146+I*20,V+12,17,16,3,Filled?(Charged?Paint(0xfffb82):Mint):Paint(0x395989),
                    Filled?(Charged?Paint(0xffaf00):Sea):Paint(0x1f416d),.2);
            }
            if(Charged) Spark(326,V+5,7+4*FMath::Sin(PC.Age*6),White);
            if(A.guardDelay>0 || A.guard>0)
            {
                Plate(179,V-67,251,42,19,Ink,Deep);
                Text(A.guard>0?TEXT("BLOCKING"):FString::Printf(TEXT("BLOCK    %.1f s"),A.guardDelay),179,V-69,19,A.guard>0?Mint:White,true);
            }
            if(PC.Game.elapsed>9 || PC.MovieFrame()>=0) return;
            float U=W-42;
            const TCHAR* Keys[]={TEXT("Esc"),TEXT("C"),TEXT("E"),TEXT("Space"),TEXT("Shift"),TEXT("Q")};
            const TCHAR* Pad[]={TEXT("Menu"),TEXT("Y"),TEXT("B"),TEXT("A"),TEXT("X"),TEXT("RB")};
            const TCHAR* Acts[]={TEXT("Pause"),TEXT("View"),TEXT("Dive"),TEXT("Jump"),TEXT("Dash"),TEXT("Block")};
            const float Sizes[]={46,32,32,67,58,32};
            for(int I=0;I<6;I++)
            {
                float K=PC.Pad?(I==0?62:32):Sizes[I],L=K+85;
                Plate(U-L/2,V,L,46,19,Paint(0x0b2552,.92),Paint(0x031233,.89));
                Plate(U-L+K*.5+7,V,K,32,12,White,Paint(0xb7edff));
                Text(PC.Pad?Pad[I]:Keys[I],U-L+K*.5+7,V-1,17,Ink);
                Text(Acts[I],U-39,V-1,18,White);
                U-=L+6;
            }
        }
    }
    void Other()
    {
        if(PC.Panel==EPanel::Paused)
        {
            Panel(642,752);
            Jukebox();
            Text(TEXT("TIME OUT"),X,Y-286,70,Lemon,true,3,Deep);
            auto& M=PC.Game;
            int Seconds=FMath::CeilToInt(M.clock);
            Text(FString::Printf(TEXT("TIDE   %d      /      %d:%02d      /      %d   CORAL"),
                 M.score[0],Seconds/60,Seconds%60,M.score[1]),X,Y-210,24,White,true);
            Button(0,TEXT("RESUME"),X,Y-111,426,78,true,0);
            Button(1,TEXT("HOW TO PLAY"),X,Y-10,426,68,false,2);
            Button(2,TEXT("RESTART"),X,Y+82,426,68,false,11);
            Button(3,TEXT("MAIN MENU"),X,Y+174,426,68,false,12);
            Button(4,TEXT("SETTINGS"),X,Y+266,426,68,false,3);
        }
        else
        {
            auto& G=PC.Game;
            bool Win=G.score[0]>G.score[1];
            Panel(742,728);
            if(Win)
            {
                Icon(6,X,Y-293,33,Lemon);
                for(int I:{-1,1})
                {
                    Spark(X+I*67,Y-294,15,Mint);
                    Spark(X+I*95,Y-284,9,White);
                }
            }
            Text(Win?TEXT("VICTORY!"):TEXT("DEFEAT"),X,Y-211,89,Win?Lemon:White,true,6,Deep);
            MatchClock(X,Y-88,true);
            auto Stat=[&](float A,int Value,const TCHAR* Label)
            {
                Text(FString::FromInt(Value),A,Y+20,43,White,true);
                Text(Label,A,Y+61,18,Mint,true);
            };
            Stat(X-194,G.touches,TEXT("BALL TOUCHES"));
            Stat(X,G.blocks,TEXT("BLOCKS"));
            Stat(X+194,G.shots,TEXT("POWER HITS"));
            for(int I:{-1,1}) Tab(X+I*97,Y+37,2,64,Paint(0x4171a3));
            Button(0,TEXT("REMATCH"),X,Y+163,448,78,true,11);
            Button(1,TEXT("MAIN MENU"),X,Y+263,438,68,false,12);
        }
    }
};
}
void ARushHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Viewer=Cast<ARushController>(GetOwningPlayerController());
    auto* PC=Cast<ARushController>(GetWorld()->GetFirstPlayerController());
    if(!Viewer || !Canvas || !PC || !Canvas->SizeX || !Canvas->SizeY) return;
    PC->Buttons.Reset();
    if(PC->CleanShot) return;
    FOverlay U(Canvas,*PC);
    if(PC->MovieFrame()>=0 && PC->MovieFrame()<120) return;
    const int Seat=Viewer->LocalSeat;
    if(PC->Panel==EPanel::Quality) {U.Settings();return;}
    if(PC->Panel==EPanel::Play && PC->FrameRate>0 && Viewer==PC)
    {
        U.Tab(U.X,U.H-27,147,40,Deep,3,8);
        U.Text(FString::Printf(TEXT("%.0f FPS"),PC->FrameRate),U.X,U.H-27,23,Mint,true);
    }
    if(PC->Panel==EPanel::Lobby) { U.Lobby();return; }
    if(PC->Game.local)
    {
        U.SplitStatus(Seat);
        if(PC->Panel!=EPanel::Play) return;
    }
    if(PC->Panel==EPanel::Title) { U.Title();return; }
    if(PC->Panel==EPanel::Display) { U.Display();return; }
    if(PC->Panel==EPanel::Guide) { U.Guide();return; }
    if(PC->Panel!=EPanel::Play) { U.Other();return; }
    if(PC->Flash>0) U.Tab(U.X,U.Y,U.W,U.H,Paint(0xfff5c6,PC->Flash*PC->Quality.Fraction(FRushQuality::Motion)));
    if(PC->Game.phase!=Rush::Phase::Goal)
    {
        auto& P=PC->Game.players[Seat];
        FVector Px=Project(FVector(P.p.x,P.p.y,FMath::Max(P.height+228,82.f)),false);
        double A=Px.X/U.S,B=Px.Y/U.S;
        const auto& Ball=PC->Game.ball;
        FVector Orb=Project(FVector(Ball.p.x,Ball.p.y,Ball.height),false);
        double BX=Orb.X/U.S,BY=Orb.Y/U.S;
        if(BX<53 || BX>U.W-53 || BY<58 || BY>U.H-58 || Orb.Z<=0)
        {
            FVector2D V=FVector2D(BX-U.X,BY-U.Y).GetSafeNormal();
            if(Orb.Z<=0) V*=-1;
            double T=FMath::Min((U.X-67)/FMath::Max(.001,FMath::Abs(V.X)),(U.Y-88)/FMath::Max(.001,FMath::Abs(V.Y)));
            FVector2D C=FVector2D(U.X,U.Y)+V*T,Side(-V.Y,V.X);
            if(C.Y<140 && FMath::Abs(C.X-U.X)<246) C.Y=160;
            U.Dot(C.X,C.Y,24,Ink); U.Dot(C.X,C.Y,16,Lemon);
            U.Poly({C+V*42,C+V*24+Side*11,C+V*24-Side*11},Lemon);
        }
        else if(P.down && !Viewer->Wide)
        {
            // Bracket the true projection, even if a defender crosses in front.
            FVector Eye; FRotator Direction;
            Viewer->GetPlayerViewPoint(Eye,Direction);
            double Range=FVector::Distance(Eye,FVector(Ball.p.x,Ball.p.y,Ball.height));
            double R=FMath::Clamp(U.W*.51*Rush::Pearl/FMath::Max(Range,1.)+10.,22.,188.);
            for(int I=0;I<4;I++) {
                U.Ring(BX,BY,R+2,7,Ink,.13,I*.25+.06);
                U.Ring(BX,BY,R,3,Lemon,.13,I*.25+.06);
            }
        }
        if(Viewer->Wide && Px.Z>0)
        {
            // A moving locator stays visible when the swimmer is small in the overhead view.
            U.Ring(A,B+10,26,3,White,.72,PC->Age*.42);
            U.Ring(A,B+10,31,2,Mint,.57,-PC->Age*.32);
        }
        if((Viewer->Wide || P.riding) && Px.Z>0 && B>123 && (FMath::Abs(A-BX)>119 || FMath::Abs(B-22-BY)>114))
        {
            U.Plate(A,B-22,75,31,15,Mint,Sea); U.Text(TEXT("YOU"),A,B-23,18,Deep,true);
            U.Poly({{A-9,B-7},{A+9,B-7},{A,B+5}},Mint);
        }
    }
    U.Score(Seat,Viewer->Wide);
    if(!PC->Game.local && PC->Game.phase!=Rush::Phase::Goal) U.Controls();
}

// Curved HUD plates are made from the same virtual pixels as the input hit regions.
// Smooth color stops are interpolated by the GPU, at the game's actual resolution.
void Gradient(const TArray<FVector2D>& Points,double Top,double Height,Color C0,Color C1)
{
    TArray<FCanvasUVTri> Tris;
    Tris.Reserve(Points.Num()-2);
    auto Shade=[&](int I){return FMath::Lerp(C0,C1,float(FMath::Clamp((Points[I].Y-Top)/Height,0.,1.)));};
    for(int I=2;I<Points.Num();I++)
    {
        FCanvasUVTri T{};
        T.V0_Pos=Points[0]*S;T.V1_Pos=Points[I-1]*S;T.V2_Pos=Points[I]*S;
        T.V0_Color=Shade(0);T.V1_Color=Shade(I-1);T.V2_Color=Shade(I);
        Tris.Add(T);
    }
    FCanvasTriangleItem Item(Tris,GWhiteTexture);
    Item.BlendMode=SE_BLEND_Translucent;
    Canvas->DrawItem(Item);
}
void Plate(double A,double B,double L,double D,double R,Color C,Color End,double Lean=0)
{
    if(D<=0 || L<=0) return;
    R=FMath::Min3(R,D*.5,L*.5);
    TArray<FVector2D> P;
    P.Reserve(36);
    for(int I=0;I<4;I++)
    {
        double U=(I==0||I==3?1:-1)*(L*.5-R),V=(I<2?1:-1)*(D*.5-R);
        for(int J=0;J<=8;J++)
        {
            double T=(I*8+J)*UE_DOUBLE_PI/16;
            double Y0=V+R*FMath::Sin(T);
            P.Emplace(A+U+R*FMath::Cos(T)-Lean*Y0,B+Y0);
        }
    }
    Gradient(P,B-D*.5,D,C,End);
}
void Ring(double A,double B,double R,double Thickness,Color C,double Part=1,double Offset=-.25)
{
    if(Part<=0)return;
    TArray<FCanvasUVTri> T;
    int N=FMath::Max(3,FMath::CeilToInt(Part*72));
    auto Pt=[&](int I,double Radius)
    {
        double Angle=2*UE_DOUBLE_PI*(Offset+I*Part/N);
        return FVector2D((A+Radius*FMath::Cos(Angle))*S,(B+Radius*FMath::Sin(Angle))*S);
    };
    for(int I=0;I<N;I++)
    {
        FCanvasUVTri F{};
        F.V0_Color=F.V1_Color=F.V2_Color=C;
        F.V0_Pos=Pt(I,R);F.V1_Pos=Pt(I+1,R);F.V2_Pos=Pt(I,R-Thickness);T.Add(F);
        F.V0_Pos=Pt(I+1,R-Thickness);T.Add(F);
    }
    FCanvasTriangleItem Item(T,GWhiteTexture); Item.BlendMode=SE_BLEND_Translucent; Canvas->DrawItem(Item);
}
void Line(double A,double B,double U,double V,double Thick,Color C)
{
    FVector2D P(A,B),Q(U,V),N=FVector2D(B-V,U-A).GetSafeNormal()*(Thick*.5);
    Poly({P+N,Q+N,Q-N,P-N},C);
}
void Spark(double A,double B,double R,Color C)
{
    for(int I:{-1,1}) for(int J:{-1,1})
        Poly({{A,B},{A+I*R*.82,B},{A+I*R*.18,B+J*R*.18},{A,B+J*R}},C);
}
void Chevron(double A,double B,double R,int D,Color C)
{
    for(int Sign:{-1,1})
        Poly({{A-D*R*.83,B+R*Sign},{A-D*R*.06,B+R*Sign},{A+D*R*.76,B},{A,B}},C);
}
void Icon(int Id,double A,double B,double R,Color C)
{
    auto Segment=[&](double X1,double Y1,double X2,double Y2,double Weight=.23)
    {Line(A+X1*R,B+Y1*R,A+X2*R,B+Y2*R,Weight*R,C);};
    switch(Id)
    {
    case 0:
        Poly({{A-.55*R,B-.83*R},{A+.87*R,B},{A-.55*R,B+.83*R}},C);break;
    case 1:
        for(int I=-1;I<=1;I++)
        {
            double D=(1.14+.48*I)*R;
            Plate(A+I*.62*R,B+.81*R-D*.5,.44*R,D,R*.11,C,C,.1);
        }
        break;
    case 2:
        Ring(A,B,R,.21*R,C);Text(TEXT("?"),A,B-1,R*1.65,C);break;
    case 3:
        for(int I:{-1,1}) {Segment(-.94,I*.61-.16,.94,I*.61-.16);Segment(I*.84,-.76,I*.84,.45);}
        Segment(0,.46,0,.85); Segment(-.56,.85,.56,.85);break;
    case 4:
        Ring(A,B+.03*R,.9*R,.24*R,C,.8,-.15); Segment(0,-1,0,0,.28);break;
    case 5:
        Tab(A-.68*R,B,.43*R,.75*R,C);
        Poly({{A-.58*R,B-.36*R},{A+.1*R,B-.86*R},{A+.1*R,B+.86*R},{A-.58*R,B+.36*R}},C);
        if(PC.Muted)
        {
            Segment(.37,-.32,.98,.32,.17);Segment(.37,.32,.98,-.32,.17);
        }
        else for(double Radius:{.6,1.02}) Ring(A,B,R*Radius,.16*R,C,.235,-.1175);
        break;
    case 6:
        for(int I:{-1,1}) {Ring(A+I*R*.55,B-R*.33,R*.42,.18*R,C);Segment(-.78,-.8,.78,-.8);}
        Dot(A,B-R*.29,.61*R,C); Tab(A,B-.55*R,R*1.23,R*.52,C);
        Segment(0,0,0,.83,.28);Segment(-.55,.8,.55,.8,.24);break;
    case 7:
        Chevron(A-R*.39,B,R*.84,1,C); Chevron(A+R*.52,B,R*.84,1,C);break;
    case 8: case 9:
        for(int I:{-1,1})
        {
            int D=Id==8?1:-1;
            Segment(.85*I,.09*D,0,-.76*D,.32);
            Segment(.85*I,.84*D,0,-.01*D,.32);
        }
        break;
    case 10:
        for(int I:{-1,1}) Segment(.42*I,-.84,.42*I,.84,.47);
        break;
    case 11:
        Ring(A,B,R,.22*R,C,.79,-.38);
        Poly({{A+R*.21,B-R*1.18},{A+R*1.1,B-R*.49},{A+R*.08,B-R*.29}},C);break;
    case 13:
        for(int I:{-1,1})
        {
            Segment(0,-.85,I*.78,-.57); Segment(I*.74,-.64,I*.7,.34);
            Segment(I*.7,.28,0,1);
        }
        break;
    case 12:
        for(int I:{-1,1}) Segment(I*.99,-.02,0,-.91,.28);
        Segment(-.64,-.2,-.64,.8);Segment(.64,-.2,.64,.8); Segment(-.74,.72,.74,.72);
        break;
    }
}
void Bezel(double A,double B,double L,double D,bool Active,bool Large=false)
{
    double R=D*.45,Lean=.15;
    Plate(A-1,B+7,L+10,D+9,R+5,Paint(0x000932,.65),Paint(0x030e31,.85),Lean);
    Plate(A,B+3,L+7,D+7,R+4,Deep,Deep,Lean);
    Plate(A,B+3,L,D+5,R,Active?Lemon:Paint(0x2ab6ff),Active?Paint(0xee5a0b):Paint(0x061b64),Lean);
    Plate(A,B-2,L,D-2,R,Active?White:Paint(0x8cecff),Active?Paint(0xffbb20):Paint(0x047def),Lean);
    Plate(A,B-1,L-5,D-7,R-2,Active?Paint(0xfff73a):Paint(0x1259b1),Active?Paint(0xffac0b):Paint(0x0a225d),Lean);
    Plate(A+D*.033,B-D*.225,L-16,D*.36,R*.56,Paint(0xffffff,Active?.44f:.14f),Paint(0xffffff,.01f),Lean);
    if(Active)
    {
        float Pulse=.5f+.5f*FMath::Sin(6*PC.PanelAge);
        if(Large) Spark(A+L*.35,B-D*.5+1,10+13*Pulse,White);
        Chevron(A-L*.5-24-Pulse*7,B,16,1,Deep);
        Chevron(A-L*.5-26-Pulse*7,B-2,14,1,Lemon);
    }
}
void Panel(double L,double D)
{
    Tab(X,Y,W,H,Paint(0x061238,.57));
    Plate(X,Y+10,L+10,D+10,53,Paint(0x020c2b,.83),Deep);
    Plate(X,Y,L+5,D+5,50,Paint(0x75eaff),Paint(0x1165e1));
    Plate(X,Y,L,D,48,Paint(0x154886),Paint(0x070e3b));
    Plate(X,Y+4,L-10,D-10,44,Paint(0x0e2e67),Paint(0x030f34));
    for(int I:{-1,1})
    {
        Tab(X+I*(L*.5-99),Y-D*.5,92,4,White,2,2);
        Spark(X+I*(L*.5-110),Y-D*.5,12,White);
    }
}

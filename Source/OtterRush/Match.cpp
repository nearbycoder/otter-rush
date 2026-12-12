#include "Match.h"

namespace Rush
{
static float mix(float a,float b,float t) {return a+(b-a)*t;}
static float sat(float t) {return std::clamp(t,0.f,1.f);}
static float side(int i) {return i<2?1.f:-1.f;}
static void decay(float& t) {t=std::max(0.f,t-Step);}

Profile surface(float distance)
{
    bool far=distance>Crossing*.5f;
    float s=far?Crossing-distance:distance;
    float sign=far?-1.f:1.f;
    if(s<BankArc)
    {
        float t=s/BankHeight;
        return {sign*(Shore+BankHeight*std::sin(t)),BankHeight*(1-std::cos(t)),std::cos(t),sign*std::sin(t)};
    }
    float a=(s-BankArc)/Radius;
    return {sign*Radius*std::cos(a),BankHeight+Radius*std::sin(a),-std::sin(a),sign*std::cos(a)};
}
Vec Swimmer::center() const
{
    return riding?p-meridian*(surface(travel).up*Body):p;
}
float Swimmer::centerZ() const
{
    return height+(riding?surface(travel).along*Body:73);
}
void Match::emit(Effect kind,Vec p,float z,int actor)
{
    if(count<int(events.size())) events[count++]={kind,p,z,actor};
}
void Match::setLineup(unsigned seats)
{
    local=(seats&15u)!=0;
    humanMask=local ? seats&15u : 1u;
}
void Match::start(int level,unsigned randomSeed,unsigned localSeats)
{
    *this=Match{};
    difficulty=std::clamp(level,0,2);
    setLineup(localSeats);
    seed=randomSeed;
    kickoff();
}
void Match::kickoff()
{
    phase=Phase::Ready;
    timer=2.55f;
    seed=seed*1664525u+1013904223u;
    float flip=(seed&1)?-1.f:1.f;
    for(int i=0;i<4;++i)
    {
        auto& a=players[i];
        a={};
        float s=side(i);
        a.p={s*(i%2?-1850.f:-1470.f),s*(i%2?735.f:-395.f)*flip};
        a.face=(a.p*-1.f).unit();
    }
    lastHit=-1;
    ball={};
    ball.p.y=static_cast<int>((seed>>16)%121)-60.f;
    ball.height=1060;
    ball.v.y=static_cast<int>((seed>>8)%171)-85.f;
    emit(Effect::Count);
}
Input Match::bot(int i) const
{
    const auto& a=players[i];
    const auto& mate=players[i^1];
    float s=side(i), dist=(a.p-ball.p).length(), other=(mate.p-ball.p).length();
    float skill=humanMask==1 && i<2?.65f:float(difficulty)*.5f;
    // Lead the moving ball, but commit to the near post if a shot is incoming.
    // Move under the descending arc instead of chasing the shadow of a high ball.
    float flight=(ball.rise+std::sqrt(std::max(0.f,ball.rise*ball.rise+2*1450*(ball.height-320))))/1450;
    float lead=std::clamp((dist-206)/1990,.02f,.66f)*(.62f+.45f*skill);
    if(ball.height>530) lead=std::max(lead,std::clamp(flight,.02f,.94f)*(.64f+.29f*skill));
    Vec intercept=(ball.p+ball.v*lead).limit(Radius-93);
    float lane=std::sin(elapsed*1.37f+float(i)*4.9f+float(seed%43));
    Vec net={s*Line, lane*340};
    Vec shot=(net-intercept).unit();
    Vec towards=(intercept-a.p).unit();
    bool threat=ball.p.x*s<-1660 || (ball.v.x*s<-790 && ball.p.x*s<605);
    float bias=(i%2?95.f:-95.f);
    bool chase=dist+bias<other || dist<495 || (human(i^1) && mate.v.length()<45 && elapsed>1.5f);
    Vec target;
    if(!chase)
    {
        float track=std::clamp(intercept.x*s*.60f-1050,-2650.f,750.f);
        float cover=std::clamp(intercept.y*.33f,-475.f,475.f);
        if(threat) {track=-2660; cover=std::clamp((ball.p.y+ball.v.y*.33f)*.8f,-488.f,488.f);}
        else if(track>-875) cover=mate.p.y>0?-885:885;
        target={s*track,cover};
    }
    else
    {
        // Approach slightly behind the ball to set up the shot, arc around it when wrong-sided.
        float angle=towards.dot(shot);
        target=intercept-shot*(angle>.48f?42.f:240.f);
        if(angle<-.08f && dist<865 && !threat)
            target.y+=(a.p.y>intercept.y?1.f:-1.f)*304;
        if(threat && dist<640) target=intercept;
        if(dist<436 && angle>.15f) target=intercept+shot*55;
        target.y+=lane*(1-skill)*std::min(dist*.18f,138.f);
    }
    Vec delta=target.limit(Radius-Body)-a.p;
    Input out;
    out.move=(delta*(1.f/(chase?130:264))).limit(1);
    const float approach=out.move.dot(shot);
    out.burst=chase && dist<455+skill*211 && approach>.3f && dist>70
        && std::abs(ball.height-a.centerZ())<223 && (a.height<40 || a.rise<420 || a.breach>0);
    if(elapsed<2.4f && (humanMask!=1 || i>=2) && difficulty<2) out.burst=false;
    float arrival=std::clamp((dist-160)/1420,.08f,.65f);
    float vertical=ball.height+arrival*(ball.rise-725*arrival);
    out.jump=chase && dist<916 && vertical>327 && vertical<892 && !a.down && a.height<6 && a.jumpDelay<=0;
    out.dive=chase && skill>.35f && dist>674 && dist<1500 && approach>.6f && ball.height<139
        && (a.down || (std::sin(elapsed*2+i*7.f)>.66f && a.cooldown<.3f));
    if(threat && dist<474 && ball.v.x*s<-1090 && !a.riding
        && (skill>.85f || (skill>.4f && std::sin(elapsed*1.23f+i)>.71f)))
    {
        out.block=ball.v.dot(a.p-ball.p)>0;out.burst=out.dive=false;
    }
    if(a.riding)
    {
        float ahead=(ball.p-a.p).dot(a.meridian);
        out.move=a.entry*((ball.height>210 && ball.p.length()>Shore-360) || a.travel>Crossing*.5f?1.f:-1.f);
        out.dive=false;
        out.burst=dist<560 && std::abs(ball.height-a.height)<316;
        out.jump=(ahead<-310 && ball.height<a.height-115) || a.height>1640 || (dist>800 && a.height>142);
    }
    return out;
}
void Match::ride(int i,Input cmd)
{
    auto& a=players[i];
    Vec stick=cmd.move.limit(1);
    float throttle=stick.dot(a.entry);
    float lateral=stick.dot(a.entry.right());
    if(cmd.burst && a.cooldown<=0)
    {
        a.cooldown=Recharge; a.dash=.255f;
        emit(Effect::Dash,a.p,a.height,i);
    }
    a.coast=std::abs(throttle)<.09f?a.coast+Step:0;
    float maxPace=a.dash>0?3490.f:(human(i)?2490.f:2040.f);
    float wanted=throttle*maxPace;
    if(a.dash>0) wanted=a.pace<0?-maxPace:maxPace;
    a.pace=mix(a.pace,wanted,Step*(a.coast>0?2.1f:6.8f));
    // Retain the entry vector for controls, and turn the path around the vertical axis.
    float da=lateral*Step*.74f;
    a.meridian=(a.meridian*std::cos(da)+a.meridian.right()*std::sin(da)).unit();
    a.travel=std::clamp(a.travel+a.pace*Step,0.f,Crossing);
    Profile at=surface(a.travel);
    a.p=a.meridian*at.radial; a.height=at.z;
    a.v=a.meridian*(a.pace*at.along)+a.meridian.right()*(at.radial*lateral*.74f);
    a.rise=a.pace*at.up;
    if(a.travel<=0 || a.travel>=Crossing)
    {
        a.riding=false; a.rise=0; a.height=0; a.face=a.v.unit();
        a.dash=0; a.freeFall=.21f;
        emit(Effect::Spray,a.p,0,i);
    }
    else if(cmd.jump || cmd.dive || a.coast>.48f)
    {
        a.riding=false; a.freeFall=.6f; a.jumpDelay=.5f; a.dash=0;
        a.v=a.v*.73f-a.meridian*(at.up*1140);
        a.rise=cmd.dive?-1410:a.rise*.58f+at.along*965;
        a.p=a.p-a.meridian*(at.up*58);
        a.height=std::max(0.f,a.height+at.along*57);
        a.face=a.v.length()>.5f?a.v.unit():a.entry;
        a.breach=.72f; a.surge=.86f;
        emit(Effect::Leap,a.p,a.height,i);
    }
}
void Match::swim(int i,Input cmd)
{
    auto& a=players[i];
    decay(a.cooldown); decay(a.dash); decay(a.breach); decay(a.jumpDelay); decay(a.hitDelay);
    decay(a.freeFall); decay(a.guard); decay(a.guardDelay); decay(a.flip);
    decay(a.surge); decay(a.plunge); decay(a.queueJump); decay(a.queueDash);
    decay(a.queueBlock);
    if(a.riding) {a.queueBlock=0;ride(i,cmd);return;}
    // Buffer a tap just before touchdown or recharge, once per input edge.
    if(cmd.jump) a.queueJump=.115f;
    if(cmd.burst) a.queueDash=.115f;
    cmd.jump=a.queueJump>0;
    cmd.burst=a.queueDash>0;
    Vec stick=cmd.move.limit(1);
    if(stick.length()>.12f) a.face=stick.unit();
    // Accept slightly early human blocks at the recharge boundary. Never
    // queue a surprise block through a dive, flip, ride or seat change.
    if(a.down || a.flip>0 || !human(i)) a.queueBlock=0;
    else if(cmd.block && a.guardDelay<=.09f) a.queueBlock=.10f;
    if((cmd.block || a.queueBlock>0) && a.guardDelay<=0 && !a.down && a.flip<=0)
    {
        a.queueBlock=0; a.guard=.41f;a.guardDelay=1.45f;a.dash=0;
        a.face=(ball.p-a.p).unit();
    }
    if(a.guard>0)
    {
        cmd.burst=cmd.dive=false; a.queueDash=0;
        if((ball.p-a.p).length()>1) a.face=(ball.p-a.p).unit();
    }
    if(!cmd.dive) a.diveLatch=false;
    // Dive can also cut a jump short. Holding through re-entry preserves momentum.
    if(cmd.dive && !a.down && a.height>58 && !a.diveLatch && a.dash<=0)
    {
        a.sinking=true; a.rise=std::min(-1500.f,a.rise);
    }
    if(cmd.dive && !a.down && !a.diveLatch && a.height<16 && (a.jumpDelay<=0 || a.sinking) && a.dash<=0)
    {
        a.down=true; a.sinking=false; a.submerged=0; a.rise=-580;
        emit(Effect::Dive,a.p,0,i);
    }
    if(a.down)
    {
        a.submerged+=Step;
        if((!cmd.dive && a.submerged>.12f)||a.submerged>1.45f||cmd.jump||cmd.burst)
        {
            a.down=false; a.diveLatch=true;
            a.rise=1610+sat(a.submerged)*435; a.breach=.89f; a.jumpDelay=.86f;
            if(a.submerged>=.38f) a.surge=1.14f;
            a.queueJump=0;
            a.v=a.v+a.face*148;
            emit(Effect::Breach,a.p,0,i);
        }
    }
    else if(cmd.jump && a.jumpDelay<=0 && a.height<10)
    {
        a.rise=1310; a.jumpDelay=.84f; a.queueJump=0;
        emit(Effect::Leap,a.p,0,i);
    }
    if(cmd.burst && (a.cooldown<=0 || (a.surge>0 && a.dash<=0)))
    {
        a.locked=a.face;
        a.queueDash=a.surge=0;
        Vec to=ball.p-a.p;
        if(to.length()<799 && to.unit().dot(a.face)>.52f)
            a.locked=(a.face*.33f+to.unit()*.67f).unit();
        a.dash=.235f; a.cooldown=Recharge;
        if(a.height>86) a.flip=.50f;
        emit(Effect::Dash,a.p,a.height,i);
    }
    float speed=(human(i)?1330.f:(humanMask==1 && i==1?1005.f:839.f+difficulty*140))*(a.down?1.43f:1.f);
    float traction=a.height>18?(stick.length()>.05f?3.1f:1.18f):(stick.length()>.05f?10.6f:3.3f);
    // A light sideways correction in flight, with less loss of forward momentum.
    // Keep the committed dash and all computer-controlled trajectories intact.
    if(human(i) && a.height>18 && !a.down && !a.sinking && a.dash<=0 && stick.length()>.05f)
    {
        float cap=std::max(speed,a.v.length());
        Vec forward=a.v.unit();
        Vec lateral=stick-forward*stick.dot(forward);
        a.v=a.v+(stick*speed-a.v)*(Step*2.8f)+lateral*(Step*speed*2.35f);
        a.v=a.v.limit(cap);
    }
    else if(a.dash>0) a.v=a.locked*(2150.f+3260*a.dash);
    else a.v=a.v+(stick*speed-a.v)*(Step*traction);
    a.p=a.p+a.v*Step;
    if(a.down)
    {
        a.height=mix(a.height,-287,Step*9); a.rise=0;
    }
    else
    {
        a.rise-=1770*Step;
        a.height+=a.rise*Step;
        if(a.height<0 && a.rise<=0)
        {
            if(a.rise<-300)
            {
                a.plunge=std::clamp(-a.rise/1840,.35f,1.f);
                emit(Effect::Spray,a.p,0,i);
            }
            a.sinking=false;
            a.height=0; a.rise=0;
        }
    }
    if(a.p.length()>Shore)
    {
        Vec n=a.p.unit();
        float outward=a.v.dot(n);
        bool nearGoal=std::abs(a.p.y)<Mouth+40;
        bool wantsWall=stick.dot(n)>.28f || a.dash>0;
        if(!human(i)) wantsWall=ball.p.length()>Shore-125 && ball.height>177 && outward>186;
        if(!nearGoal && wantsWall && outward>90 && !a.down && a.height<63 && !a.freeFall)
        {
            a.entry=a.meridian=n;
            a.travel=std::clamp(a.p.length()-Shore,1.f,144.f);
            a.pace=std::max(820.f,outward); a.coast=0; a.riding=true;
            a.rise=0; a.jumpDelay=0;
            emit(Effect::Ride,a.p,0,i);
            ride(i,cmd);
            return;
        }
        float cap=nearGoal?Line-Body:Shore;
        if(!nearGoal && a.height>0)
        {
            float z=std::max(0.f,a.height-BankHeight);
            cap=std::sqrt(std::max(0.f,Radius*Radius-z*z))-Body;
        }
        if(a.p.length()>cap)
        {
            a.p=n*cap;
            a.v=a.v-n*(1.24f*std::max(0.f,outward));
            if(a.locked.dot(n)>.15f) a.dash=0;
        }
    }
}
void Match::resolvePairs()
{
    for(int i=0;i<4;i++) for(int j=i+1;j<4;j++)
    {
        auto& a=players[i]; auto& b=players[j];
        if(a.riding || b.riding || std::abs(a.height-b.height)>118) continue;
        Vec d=a.p-b.p;
        float len=d.length();
        if(len>=2*Body) continue;
        Vec n=len>.01f?d.unit():Vec{0,1};
        float speed=(b.v-a.v).dot(n);
        Vec gap=n*((2*Body-len)*.5f);
        a.p=(a.p+gap).limit(Radius-Body); b.p=(b.p-gap).limit(Radius-Body);
        if(speed<=0) continue;
        float impulse=speed*.78f;
        a.v=a.v+n*impulse; b.v=b.v-n*impulse;
        if(speed>820)
        {
            emit(Effect::Bump,(a.p+b.p)*.5f,a.height+72,i);
            if(speed>1320)
            {
                if(a.dash<=0) a.rise=std::max(a.rise,515.f);
                if(b.dash<=0) b.rise=std::max(b.rise,515.f);
            }
            a.dash=b.dash=0;
        }
    }
}
static float liftVelocity(const Swimmer& a,bool lifting,bool power,float dz)
{
    if(a.breach>0 && a.rise>0) return 1770+std::min(480.f,a.rise*.3f);
    if(lifting) return 1320+std::min(a.rise*.32f,375.f);
    if(a.height>118) return -512;
    if(power) return 512+std::clamp((dz-32)*2.2f,-110.f,604.f);
    return 348+std::clamp((dz-32)*2.8f,0.f,510.f);
}
void Match::strike(int i)
{
    auto& a=players[i];
    Vec center=a.center();
    Vec delta=ball.p-center;
    float dz=(ball.height-a.centerZ())*.93f;
    float r=Body+Pearl+(a.dash>0?19:0);
    // A short, active reach catches shots just beyond the body. Both the approach
    // and the facing test matter, so the block cannot pick up a departing ball.
    if(a.guard>0 && !a.riding && a.hitDelay<=0 && !a.down &&
        delta.dot(delta)+dz*dz<343*343 && delta.dot(a.face)>0 && ball.v.dot(delta.unit())<-225)
    {
        float speed=ball.v.length();
        Vec rebound=ball.v.unit()*-.70f+Vec{side(i),0}*.53f+delta.unit()*.34f;
        rebound.x=side(i)*std::max(.38f,rebound.x*side(i));
        ball.v=rebound.unit()*std::clamp(1040+speed*.82f,1630.f,3140.f);
        ball.rise=790; ball.spin=std::clamp(rebound.y,-.7f,.7f);
        a.v=a.v*.4f-ball.v.unit()*274;
        a.guard=0;a.hitDelay=.25f;a.surge=.95f;lastHit=i;
        if(human(i)) {++touches;++blocks;}
        emit(Effect::Block,ball.p,ball.height,i);
        return;
    }
    if(a.down || a.height<-65 || delta.dot(delta)+dz*dz>=r*r) return;
    if(a.riding)
    {
        if(a.hitDelay>0) return;
        Vec toward=(Vec{side(i)*Line,0}-center).unit();
        bool lift=a.travel<BankArc+560 && a.pace>0 && !a.dash;
        if(lift)
        {
            ball.v=a.meridian*772+a.meridian.right()*a.v.dot(a.meridian.right())*.55f;
            ball.rise=std::max(2240.f,a.rise+730);
        }
        else
        {
            Vec away=surface(a.travel).up>0?a.meridian*-1:a.meridian;
            ball.v=(toward+away*.64f).unit()*(a.dash>0?3260:2400);
            ball.rise=a.height>850?-1320:485;
        }
        a.hitDelay=.28f; lastHit=i;
        if(human(i)) {++touches;++shots;}
        emit(Effect::Power,ball.p,ball.height,i);
        return;
    }
    Vec n=delta.length()>1?delta.unit():a.face;
    ball.p=center+n*std::sqrt(std::max(4.f,r*r-dz*dz));
    float relative=(a.v-ball.v).dot(n);
    if(a.hitDelay>0 || relative<-50) return;
    bool power=a.dash>0||a.breach>0;
    bool lifting=a.rise>305 && a.height>10 && dz>-54 && !a.dash;
    Vec dir=(n*.62f+a.face*(power?.72f:.30f)).unit();
    Vec goalDir=(Vec{side(i)*Line,0}-ball.p).unit();
    float assist=sat((dir.dot(goalDir)-.46f)*1.86f);
    dir=(dir+goalDir*(assist*(power?1.26f:.51f))).unit();
    float force=std::clamp(412+relative*.42f+a.v.length()*.56f,669.f,1910.f);
    if(power) force=a.dash>0?3160.f:2390.f;
    if(lifting) force*=.76f;
    Vec tangential=ball.v-n*ball.v.dot(n);
    ball.v=(dir*force+tangential*(power?.14f:.42f)).limit(3390);
    bool smash=a.flip>0 && a.dash>0 && a.height>63;
    if(smash) ball.v=(dir*3540+tangential*.11f).limit(3650);
    // Meet the lower half on the way up for a lob. An aerial flip punches it down.
    ball.rise=smash?-1080:liftVelocity(a,lifting,power,dz);
    ball.spin=std::clamp(n.x*a.face.y-n.y*a.face.x,-1.f,1.f)*1.6f;
    lastHit=i; a.hitDelay=.155f;
    if(human(i)) { ++touches; if(power) ++shots; }
    emit(smash?Effect::Smash:power?Effect::Power:Effect::Hit,ball.p,ball.height,i);
}
void Match::goal(int team)
{
    scorer=team; ++score[team]; phase=Phase::Goal; timer=2.25f;
    emit(Effect::Goal,ball.p,ball.height,team);
}
void Match::walls()
{
    float x=std::abs(ball.p.x),y=std::abs(ball.p.y);
    float sx=ball.p.x>0?1.f:-1.f;
    for(float sy:{-1.f,1.f})
    {
        Vec post={sx*Line,sy*Mouth};
        Vec d=ball.p-post;
        if(ball.height<Bar+18 && d.length()<Pearl+18)
        {
            Vec n=d.unit(); ball.p=post+n*(Pearl+18);
            if(ball.v.dot(n)<0)
            {
                ball.v=ball.v-n*(1.85f*ball.v.dot(n));
                emit(Effect::Post,ball.p,ball.height);
            }
        }
    }
    if(y<Mouth && x<Line && ball.height>Bar-Pearl+12)
    {
        float dx=x-Line, dz=ball.height-Bar;
        float dist=std::sqrt(dx*dx+dz*dz);
        if(dist<Pearl+19 && dist>.01f)
        {
            float nx=dx*sx/dist,nz=dz/dist;
            float impact=nx*ball.v.x+nz*ball.rise;
            ball.p.x+=nx*(Pearl+19-dist);
            ball.height+=nz*(Pearl+19-dist);
            if(impact<0)
            {
                ball.v.x-=nx*impact*1.77f; ball.rise-=nz*impact*1.77f;
                emit(Effect::Post,ball.p,ball.height);
            }
            return;
        }
    }
    if(y<Mouth-40 && ball.height<Bar-47 && x>Shore-240)
    {
        if(std::abs(ball.p.x)>Line) goal(sx>0?0:1);
        return;
    }
    // Follow the bank instead of rebounding from a vertical cylinder.
    const float rho=ball.p.length();
    if(rho<=Shore && ball.height<=BankHeight) return;
    const bool lower=ball.height<BankHeight;
    float radial=lower?rho-Shore:rho;
    float vertical=ball.height-BankHeight;
    float limit=lower?BankHeight-Pearl*.72f:Radius-Pearl*.72f;
    float len=std::sqrt(radial*radial+vertical*vertical);
    if(len>limit)
    {
        Vec n=ball.p.unit()*(radial/len);
        float nz=vertical/len;
        ball.p=ball.p-n*(len-limit);
        ball.height-=nz*(len-limit);
        float impact=ball.v.dot(n)+ball.rise*nz;
        if(impact>0)
        {
            float bounce=impact>580?.68f:.025f;
            if(impact>550) emit(Effect::Post,ball.p,ball.height);
            ball.v=ball.v-n*(impact*(1+bounce));
            ball.rise-=nz*impact*(1+bounce);
            ball.spin*=.97f;
        }
    }
}
void Match::tick(Input in,bool autopilot)
{
    advance({in},autopilot);
}
void Match::tickLocal(const std::array<Input,4>& controls)
{
    advance(controls,false);
}
void Match::advance(std::array<Input,4> moves,bool autopilot)
{
    count=0;
    if(phase==Phase::Finished) return;
    if(phase==Phase::Ready)
    {
        float old=timer; decay(timer);
        if(timer==0) {phase=Phase::Live; emit(Effect::Whistle);}
        else if(int(old)!=int(timer)) emit(Effect::Count);
        return;
    }
    if(phase==Phase::Goal)
    {
        decay(timer);
        if(!timer)
        {
            if(overtime || score[scorer]>=5 || (clock<=0 && score[0]!=score[1])) phase=Phase::Finished;
            else {overtime=clock<=0; kickoff();}
        }
        return;
    }
    elapsed+=Step;
    decay(clock);
    for(int i=0;i<4;i++) if(autopilot || !human(i)) moves[i]=bot(i);
    for(int i=0;i<4;i++) swim(i,moves[i]);
    resolvePairs();
    auto& b=ball;
    b.v=b.v+Vec{-b.v.y,b.v.x}*(Step*b.spin);
    b.spin*=1-2.6f*Step;
    b.v=b.v*(1-Step*(b.height>117?.092f:.46f));
    b.p=b.p+b.v*Step;
    b.rise-=1450*Step;
    b.height+=b.rise*Step;
    if(b.height<Pearl*.72f)
    {
        if(b.rise<-365) emit(Effect::Spray,b.p);
        b.height=Pearl*.72f;
        b.rise=b.rise<-192?-b.rise*.65f:0;
    }
    for(int i=0;i<4;i++) strike(i);
    walls();
    if(phase==Phase::Live && !clock && !overtime)
    {
        if(score[0]==score[1]) {overtime=true; kickoff();}
        else phase=Phase::Finished;
    }
}
}

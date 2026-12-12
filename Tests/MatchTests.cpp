#include "ChaseView.h"
#include <cassert>
#include <cstdio>

using namespace Rush;
int main()
{
    Match m;
    // Every subset of controllers, including a replacement bot on P1's side.
    for(unsigned mask=1;mask<16;mask++)
    {
        m.start(1,17,mask);
        const auto spawn=m.players;
        while(m.phase==Phase::Ready) m.tickLocal({});
        std::array<Input,4> inputs{};
        for(int i=0;i<4;i++) if(!m.human(i)) inputs[i].dive=true; // ignore stale pads
        for(int frame=0;frame<35;frame++) m.tickLocal(inputs);
        for(int i=0;i<4;i++)
        {
            assert(m.human(i)==bool(mask&(1u<<i)));
            assert(!m.players[i].down);
            const float travel=(spawn[i].p-m.players[i].p).length();
            assert(m.human(i)?travel==0:travel>30);
        }
        m.kickoff();
        assert(m.humanMask==mask);
        m.phase=Phase::Live;
        m.score[0]=2;
        m.setLineup(1);
        for(int frame=0;frame<24;frame++) m.tickLocal({});
        assert(m.score[0]==2 && m.players[3].v.length()>100 && m.players[0].v.length()==0);
    }
    // Four empty pads leave all swimmers at their spawn. Each gets the same
    // human swim speed, air steering and unassisted access to the glass.
    for(int slot=0;slot<4;slot++)
    {
        m.start(0,42,15);
        auto start=m.players;
        std::array<Input,4> pads{};
        for(int j=0;j<440;j++) m.tickLocal(pads);
        for(int j=0;j<4;j++) assert((start[j].p-m.players[j].p).length()==0);
        auto& p=m.players[slot];
        ChaseView lens;
        lens.update(m,false,0,true,slot);
        auto move=lens.steer({1,0},false,true);
        assert(move.dot((m.ball.p-p.p).unit())>.99f);
        p.p={0,800}; pads[slot].move={0,1};
        for(int j=0;j<80;j++) m.tickLocal(pads);
        assert(p.v.y>1250);
        for(int j=0;j<180;j++) m.tickLocal(pads);
        assert(p.riding && p.pace>2050);
        for(int j=0;j<4;j++) if(j!=slot) assert((start[j].p-m.players[j].p).length()==0);
        p={};p.p={0,800};p.v={1060,0};p.height=350;p.rise=150;
        pads[slot].move={0,.45f};
        for(int j=0;j<18;j++) m.tickLocal(pads);
        assert(p.v.y>295 && p.v.x>625);
    }
    m.start(1,42,15);
    m.phase=Phase::Live;
    m.ball.p={Line-1,0};m.ball.height=110;m.ball.v={800,0};
    m.tickLocal({});
    assert(m.score[0]==1 && m.phase==Phase::Goal);
    while(m.phase!=Phase::Live) m.tickLocal({});
    assert(m.local && m.score[0]==1);
    m.score[1]=4;m.ball.p={1-Line,0};m.ball.height=110;m.ball.v={-800,0};
    m.tickLocal({});
    while(m.phase==Phase::Goal) m.tickLocal({});
    assert(m.phase==Phase::Finished && m.score[1]==5);
    auto live=[&](){
        m.start();
        while(m.phase==Phase::Ready) m.tick({});
        assert(m.phase==Phase::Live);
    };
    live();
    auto& me=m.players[0];
    // A partial stick correction is stronger across the flight path, but keeps forward carry.
    me.v={1060,0}; me.height=350;me.rise=150;
    for(int f=0;f<18;f++) m.tick({{0,.45f}});
    assert(me.v.y>295 && me.v.x>625 && me.v.length()<1331);
    live();
    ChaseView camera;
    me.p={0,Shore}; me.entry=me.meridian={0,1}; me.riding=true;
    camera.yaw=-90;
    for(int f=0;f<300;f++) {
        me.travel=Crossing*f/299; auto at=surface(me.travel);
        me.p=me.meridian*at.radial; me.height=at.z;
        float old=camera.yaw;
        auto move=camera.steer({-1,0},false,true);
        camera.update(m,false,1.f/60);
        assert(std::abs(ChaseView::delta(camera.yaw-old))<1.51f && move.y>.99f);
    }
    me.riding=false;
    camera.update(m,false,1.f/60);
    assert(camera.steer({-1,0},false,true).y>.99f);
    assert(camera.steer({-.36f,0},false,true).y>.35f);
    camera.steer({0,.35f},false,true);
    assert(camera.exitStick.length()==0);
    camera.steer({},false,true);
    assert(camera.exitStick.length()==0);
    live();
    const auto spawn=me.p;
    for(int frame=0;frame<25;frame++) m.tick({{1,0},true});
    assert(me.p.x>spawn.x+400 && me.cooldown>.9f);
    live();
    m.tick({{},false,true});
    for(int frame=0;frame<30;frame++) m.tick({});
    assert(me.height>119);
    live();
    for(int frame=0;frame<55;frame++) m.tick({{0,1},false,false,true});
    assert(me.height<-130);
    for(int frame=0;frame<45;frame++) m.tick({});
    assert(me.height>25 && me.breach>0);
    live();
    // Deep dives recharge a dash once, even before its regular cooldown expires.
    me.cooldown=1.1f;
    for(int f=0;f<53;f++) m.tick({{},false,false,true});
    assert(me.down && me.height<-245);
    m.tick({});
    assert(me.surge>1 && me.rise>1600 && me.cooldown>.4f);
    m.tick({{1,0},true});
    assert(me.dash>0 && me.surge==0);
    // Diving in the air should cut off ascent and carry on underwater.
    live();
    m.tick({{},false,true});
    for(int f=0;f<40;f++) m.tick({});
    assert(me.height>302);
    for(int f=0;f<44;f++) m.tick({{},false,false,true});
    assert(me.down && me.height<-130);
    // Accept a jump requested just before landing.
    live();
    me.height=50;me.rise=-910;
    m.tick({{},false,true});
    for(int f=0;f<10;f++) m.tick({});
    assert(me.rise>1000);
    live();
    m.ball={{3199,0},{810,0},82};
    m.tick({}); assert(m.score[0]==1 && m.phase==Phase::Goal);
    live();
    m.ball={{3290,0},{1140,0},645};
    m.tick({}); assert(m.score[0]==0 && m.ball.v.x<0);
    live();
    m.clock=.001f;
    m.tick({}); assert(m.overtime && m.phase==Phase::Ready);
    while(m.phase==Phase::Ready) m.tick({});
    m.ball={{-3198,0},{-960,0},95};
    m.tick({}); while(m.phase==Phase::Goal) m.tick({});
    assert(m.phase==Phase::Finished && m.score[1]==1);
    // Traverse the side wall, crown and opposite ramp without a camera trick or a teleport.
    live();
    me.p={0,Shore-120}; me.face={0,1};
    float peak=0; bool leftWater=false;
    for(int j=0;j<120*8;j++)
    {
        m.ball={{0,1200},{},106}; Vec last=me.p; float z=me.height;
        m.tick({{0,1}});
        assert((me.p-last).length()<30 && std::abs(me.height-z)<30);
        peak=std::max(peak,me.height);
        if(me.riding) leftWater=true;
        else if(leftWater) break;
    }
    assert(peak>Radius+BankHeight-1 && !me.riding && me.p.y<-Shore+20);
    live();
    me.p={0,Shore-45}; me.face={0,1};
    for(int j=0;j<138;j++) m.tick({{0,1}});
    assert(me.riding && me.height>600);
    m.tick({{0,1},false,true});
    assert(!me.riding && me.v.y<0 && me.surge>0);
    for(int j=0;j<300;j++) m.tick({});
    assert(me.height==0 && !me.riding);
    live();
    m.ball={{0,Shore-120},{0,2720},Pearl*.72f};
    peak=0;
    for(int j=0;j<146;j++)
    {
        m.tick({}); peak=std::max(peak,m.ball.height);
    }
    assert(peak>645);
    // Buffer a block at the last 90 ms of cooldown only.
    for(float remaining:{.075f,.19f})
    {
        m.start(1,15,15);m.phase=Phase::Live;
        std::array<Input,4> pads{};
        for(int i=0;i<4;i++){m.players[i].guardDelay=remaining;pads[i].block=true;}
        m.tickLocal(pads);
        for(int j=0;j<27;j++) m.tickLocal({});
        for(auto& player:m.players)
        {
            assert((player.guard>0)==(remaining<.09f));
            assert(player.queueBlock==0);
        }
    }
    // This shot passes just outside passive body contact. The block must be timed.
    for(int mode=0;mode<3;mode++)
    {
        m.start();m.phase=Phase::Live;
        me.p={-2830,-95};me.face={1,0};
        m.ball={{-475,228},{-2020,-54},148,320};
        m.players[1].p={-800,-1240};m.players[2].p={-55,318};m.players[3].p={1200,-280};
        for(int i=0;i<206;i++)
        {
            Input cmd;cmd.block=(mode==1 && i==120)||(mode==2 && i==25);
            m.tick(cmd);
            if(mode==1 && i==150) assert(m.ball.v.x>1600 && me.guardDelay>0 && me.surge>0);
        }
        assert(m.blocks==(mode==1) && m.score[1]==(mode!=1));
    }
    m.start();m.phase=Phase::Live;me.p={720,-98};me.face={1,0};
    m.ball={{2070,0},{-144,0},362,783};m.players[2].p={-730,920};m.players[3].p={-950,-1010};
    bool smashed=false;
    for(int i=0;i<169;i++)
    {
        m.tick({{1,0},i==98,i==46});
        for(int j=0;j<m.count;j++) if(m.events[j].kind==Effect::Smash)
        {smashed=true;assert(m.ball.rise<0 && me.flip>0);}
    }
    assert(smashed && m.shots==1 && m.score[0]==1);
    for(int difficulty=0;difficulty<3;difficulty++)
    {
        int matches=0,goals=0,us=0,them=0,totalTime=0;
        for(unsigned seed=1;seed<=50;seed++)
        {
            m.start(difficulty,seed);
            for(int frame=0;frame<120*300 && m.phase!=Phase::Finished;frame++)
            {
                m.tick({},true);
                for(auto& a:m.players) assert(a.p.length()<=Radius+1 && std::abs(a.height)<4100);
                assert(m.ball.p.length()<3600 && m.ball.height<3950);
            }
            matches+=m.phase==Phase::Finished;
            us+=m.score[0]; them+=m.score[1]; goals+=m.score[0]+m.score[1];
            totalTime+=int(m.elapsed);
        }
        std::printf("Level %d: %d finished, %d-%d, %.1f seconds per goal\n",difficulty,matches,us,them,double(totalTime)/std::max(goals,1));
        assert(matches==50);
    }
}

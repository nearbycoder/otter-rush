#pragma once
#include "Match.h"

namespace Rush
{
// One camera and stick basis for the Unreal and browser renderers. Angles in degrees.
struct ChaseView
{
    Vec pos{},focus{},stick{},exitStick{};
    float z=0,yaw=0,pitch=0,roll=0,fov=88;
    float focusZ=0,distance=0,boom=0,wallYaw=0,wallSide=1,dive=0,zoom=0,glass=0,offset=0;
    bool onGlass=false;
    static float delta(float degrees) {return std::remainder(degrees,360.f);}
    static float angle(Vec v) {return std::atan2(v.y,v.x)*180/Pi;}
    static float lerp(float a,float b,float t) {return a+(b-a)*t;}
    static float smooth(float a,float b,float x) {
        float u=std::clamp((x-a)/(b-a),0.f,1.f);return u*u*(3-2*u);
    }
    static Vec axis(float degrees) {
        float r=degrees*Pi/180;return {std::cos(r),std::sin(r)};
    }
    Vec steer(Vec input,bool wide,bool live) {
        stick=input.limit(1);
        // On landing, preserve direction at partial stick deflection too.
        // Releasing or deliberately turning the stick hands control back.
        if(!live || stick.dot(stick)<.015f || (exitStick.dot(exitStick)>.5f &&
            stick.dot(exitStick)<.78f*stick.length())) exitStick={};
        Vec forward=axis(onGlass || exitStick.length()>.5f ? wallYaw : (wide?0:yaw));
        return forward*stick.x+forward.right()*stick.y;
    }
    void update(const Match& game,bool wide,float dt,bool snap=false,int player=0) {
        const auto& p=game.players[player];
        const auto& ball=game.ball;
        bool goal=game.phase==Phase::Goal, map=wide && !goal;
        auto ease=[=](float rate){return snap?1.f:1-std::exp(-dt*rate);};
        float gap=(ball.p-p.p).length(), elevation=smooth(320,2100,p.height);
        float high=std::max(0.f,ball.height-p.height-215);
        float desired=yaw;
        if(p.riding) {
            // Choose the nearer side only once. Steering around the crown never flips the camera.
            if(!onGlass) {
                wallYaw=wide?0:yaw;
                wallSide=delta(yaw-angle(p.meridian))>=0?1.f:-1.f;
            }
            desired=angle(p.meridian)+wallSide*90;
        }
        else if(gap>284 || snap) desired=angle(ball.p-p.p+ball.v*.045f);
        if(onGlass && !p.riding && p.travel>=Crossing && !goal) exitStick=stick.unit();
        onGlass=p.riding;
        glass=lerp(glass,p.riding?1.f:0.f,ease(p.riding?4.1f:2.7f));
        if(map) desired=0;
        if(goal) desired=game.scorer?180:0;
        float diff=delta(desired-yaw);
        float rate=goal?340:(p.riding?88:lerp(209,68,glass));
        yaw=snap?desired:delta(yaw+std::clamp(diff*ease(p.riding?3.6f:lerp(8,2.8f,glass)),-rate*dt,rate*dt));
        float speed=std::clamp(p.v.length()/1500,0.f,1.f);
        dive=lerp(dive,p.down && !map && !goal?1.f:0.f,ease(11));
        zoom=lerp(zoom,p.dash>0?7.f:speed*2.5f,ease(p.dash>0?14:6));
        float d=810+speed*88+std::min(high*.36f,700.f)+elevation*262;
        float angleUp=std::atan2(high,gap+d)*180/Pi;
        float tilt=13+elevation*24-std::min(33.f,angleUp*.79f);
        float lift=11.4f+std::min(3.2f,angleUp*.15f);
        Vec center=p.center()+p.v*.036f;
        float h=p.centerZ()+p.rise*.036f;
        tilt=lerp(tilt,25+elevation*29,glass);
        d=lerp(d,1080+elevation*320,glass);
        lift=lerp(lift,5,glass);
        if(map) {center={-400,0};h=45;d=7440;tilt=69;lift=0;}
        if(goal) {center=ball.p;h=202;d=1590;tilt=16;lift=0;}
        Vec back=axis(yaw)*-1;
        float arm=tilt+lift;
        if(!map && !goal) {
            float end=(center+back*(d*std::cos(arm*Pi/180))).length();
            float guard=smooth(3210,4020,end)*(1-smooth(290,1280,h));
            arm=lerp(arm,55,guard);
            d=lerp(d,822,guard);
        }
        float follow=ease(goal?7:lerp(26,16,glass));
        focus=focus+(center-focus)*follow;
        focusZ=lerp(focusZ,h,follow);
        boom=lerp(boom,arm,ease(lerp(9,5,glass)));
        distance=lerp(distance,d,ease(8));
        offset=lerp(offset,lift,ease(8));
        pos=focus+back*(distance*std::cos(boom*Pi/180));
        z=focusZ+distance*std::sin(boom*Pi/180);
        if(!map && !goal) {
            z=std::max(z,121.f);
            if(pos.length()>3550 && z<1040) {
                z+=(pos.length()-3550)*.46f;pos=pos.limit(3550);
            }
            Vec under=(p.p+back*685).limit(3320);
            pos=pos+(under-pos)*dive;
            z=lerp(z,-94,dive);
        }
        float base=std::atan2(focusZ-z,(focus-pos).length())*180/Pi;
        pitch=base+offset+1.5f*dive;
        const float bank=std::clamp(diff*.02f,-1.4f,1.4f)*(1-glass);
        roll=(map || goal || p.riding)?0:lerp(roll,bank,ease(9));
        fov=88+(map || goal?0:zoom+std::min(9.f,angleUp*.36f)+glass*6+dive*4);
    }
};
}

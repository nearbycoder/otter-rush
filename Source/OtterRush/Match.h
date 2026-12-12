#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// Centimetres, seconds. A fixed tick keeps contact timing independent of render rate.
namespace Rush
{
constexpr float Step=1.f/120, Radius=3400, BankHeight=440, Shore=Radius-BankHeight;
constexpr float Line=3200, Mouth=755, Bar=643;
constexpr float Pi=3.14159265f, BankArc=BankHeight*Pi*.5f, Crossing=2*BankArc+Pi*Radius;
constexpr float Body=79, Pearl=143, Recharge=1.16f;
struct Vec
{
    float x=0, y=0;
    Vec operator+(Vec b) const { return {x+b.x,y+b.y}; }
    Vec operator-(Vec b) const { return {x-b.x,y-b.y}; }
    Vec operator*(float s) const { return {x*s,y*s}; }
    float dot(Vec b) const { return x*b.x+y*b.y; }
    float length() const { return std::sqrt(dot(*this)); }
    Vec right() const {return {-y,x};}
    Vec unit() const { return *this*(1.f/std::max(0.001f,length())); }
    Vec limit(float maxLen) const { return *this*(maxLen/std::max(maxLen,length())); }
};
struct Input
{
    Vec move{};
    bool burst=false, jump=false, dive=false, block=false;
};
// Surface distance follows a quarter-circle fillet, a great semicircle and the opposite fillet.
// The signed radial coordinate avoids a singularity when crossing the crown.
struct Profile
{
    float radial, z, along, up;
};
Profile surface(float distance);
struct Swimmer
{
    Vec p, v, face, locked;
    float height=0, rise=0, cooldown=0, dash=0, submerged=0, breach=0, hitDelay=0, jumpDelay=0;
    float guard=0,guardDelay=0,flip=0;
    float surge=0, plunge=0, queueJump=0, queueDash=0, queueBlock=0;
    bool sinking=false;
    bool down=false, diveLatch=false;
    Vec entry, meridian;
    float travel=0, pace=0, coast=0, freeFall=0;
    bool riding=false;
    Vec center() const;
    float centerZ() const;
};
struct Ball
{
    Vec p,v;
    float height=Pearl*.72f, rise=0, spin=0;
};
enum class Phase { Ready, Live, Goal, Finished };
enum class Effect { Dash, Leap, Dive, Breach, Spray, Hit, Power, Post, Goal, Whistle, Count, Bump, Ride, Block, Smash };
struct Event { Effect kind; Vec p; float z; int actor; };
struct Match
{
    std::array<Swimmer,4> players{};
    Ball ball;
    Phase phase=Phase::Ready;
    int score[2]{}, difficulty=1, lastHit=-1, scorer=-1, touches=0, shots=0, blocks=0;
    float clock=120, timer=0, elapsed=0;
    bool overtime=false, local=false;
    // Bits 0/1 are Tide, 2/3 Coral. A local match can have any occupied subset.
    unsigned humanMask=1;
    bool human(int i) const { return (humanMask & (1u<<i))!=0; }
    void setLineup(unsigned seats);
    std::array<Event,24> events{};
    int count=0;
    unsigned seed=1;
    void start(int level=1, unsigned randomSeed=1, unsigned localSeats=0);
    void kickoff();
    void tick(Input in, bool autopilot=false);
    void tickLocal(const std::array<Input,4>& controls);
    Input bot(int i) const;
private:
    void advance(std::array<Input,4> moves, bool autopilot);
    void emit(Effect e,Vec p={},float z=0,int i=-1);
    void swim(int i,Input cmd);
    void strike(int i);
    void ride(int i, Input cmd);
    void walls();
    void goal(int team);
    void resolvePairs();
};
}

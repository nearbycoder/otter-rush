// Keep the portable C++ simulation authoritative. No browser or Unreal types cross the boundary.
#include "ChaseView.h"
using namespace Rush;
namespace {
Match game;
std::array<ChaseView,4> lenses;
float pads[4][4]; // forward, right, actions, wide
float pose[7];
constexpr int Stride=32, Header=20;
float state[Header+4*Stride], events[24*5];
}

#define EXPOSE(name) extern "C" __attribute__((export_name(#name)))
EXPOSE(start) void start(int level,unsigned seed,unsigned seats) { game.start(level,seed,seats); lenses={}; }
EXPOSE(lineup) void lineup(unsigned seats) { game.setLineup(seats); }
EXPOSE(view) float* view(float dt,int wide,int snap,unsigned player) {
    if(player>=4) return nullptr;
    auto& lens=lenses[player];
    lens.update(game,wide,dt,snap,player);
    pose[0]=lens.pos.x; pose[1]=lens.pos.y; pose[2]=lens.z;
    pose[3]=lens.yaw; pose[4]=lens.pitch; pose[5]=lens.roll; pose[6]=lens.fov;
    return pose;
}
EXPOSE(inputs) float* inputs() { return pads[0]; }
EXPOSE(step) int step() {
    std::array<Input,4> moves{};
    for(int i=0;i<4;i++) {
        if(!game.human(i)) continue;
        const auto* pad=pads[i];
        auto move=lenses[i].steer({pad[0],pad[1]},pad[3]!=0,game.phase==Phase::Live);
        int actions=int(pad[2]);
        moves[i]={move,bool(actions&1),bool(actions&2),bool(actions&4),bool(actions&8)};
    }
    if(game.local) game.tickLocal(moves);
    else game.tick(moves[0]);
    for(int j=0;j<game.count;j++) {
        auto& e=game.events[j];
        auto* p=&events[j*5];
        *p++=int(e.kind); *p++=e.p.x; *p++=e.p.y; *p++=e.z; *p=e.actor;
    }
    return game.count;
}
EXPOSE(effects) float* effects() { return events; }
EXPOSE(read) float* readFrame() {
    const auto& b=game.ball;
    float* at=state;
    *at++=int(game.phase); *at++=game.timer; *at++=game.clock; *at++=game.overtime;
    *at++=game.score[0]; *at++=game.score[1]; *at++=game.scorer; *at++=game.elapsed;
    *at++=game.touches; *at++=game.shots; *at++=game.blocks; *at++=game.lastHit;
    *at++=b.p.x; *at++=b.p.y; *at++=b.height; *at++=b.v.x; *at++=b.v.y; *at++=b.rise;
    *at++=Crossing; *at++=game.difficulty;
    for(const auto& s:game.players) {
        const auto f=s.dash>0 && !s.riding?s.locked:s.face;
        const auto a=surface(s.travel);
        *at++=s.p.x; *at++=s.p.y; *at++=s.height; *at++=s.v.x; *at++=s.v.y; *at++=s.rise;
        *at++=f.x; *at++=f.y; *at++=s.dash; *at++=s.cooldown; *at++=s.surge; *at++=s.guardDelay;
        *at++=s.guard; *at++=s.flip; *at++=s.plunge; *at++=s.down; *at++=s.submerged; *at++=s.sinking;
        *at++=s.riding; *at++=s.travel; *at++=s.pace; *at++=s.entry.x; *at++=s.entry.y;
        *at++=s.meridian.x; *at++=s.meridian.y; *at++=a.along; *at++=a.up;
        *at++=s.center().x; *at++=s.center().y; *at++=s.centerZ(); *at++=s.freeFall; *at++=s.breach;
    }
    return state;
}

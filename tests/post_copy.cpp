// SPDX-License-Identifier: GPL-3.0-only
// Synthetic source fixture; no private project assets or runtime logs.
#include "core/render/modules/world/post_render/post_scene_copy_reuse.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <random>
struct Images { std::array<uint32_t,256> ldr{},copy{}; bool operator==(const Images&) const=default; };
enum Op { COPY, FULLSCREEN_LDR, FULLSCREEN_OTHER, FULLSCREEN_COPY_MUTATION, RENDER_EMPTY, RENDER_DRAW };
void apply(Images &img,Op op, uint32_t value) {
    switch(op) {
    case COPY: img.copy=img.ldr;break;
    case FULLSCREEN_LDR:
    case RENDER_DRAW: for(size_t i=0;i<img.ldr.size();++i)img.ldr[i]^=value+uint32_t(i*17);break;
    case FULLSCREEN_COPY_MUTATION: for(size_t i=0;i<img.copy.size();++i)img.copy[i]+=value+uint32_t(i*9);break;
    default:break;
    }
}
int main() {
 std::mt19937 rng(0x72643); uint64_t all=0,skips=0,knownFrames=0, knownCopies=0,knownSkips=0;
 for(int trial=0;trial<20000;++trial) {
   Images old{},cur{};for(auto &p:old.ldr)p=rng();for(auto &p:old.copy)p=rng();cur=old;
   mcvr::PostSceneCopyReuse tracker; bool audited=(trial%4)!=0; tracker.enabled=audited&&trial%5!=0;
   auto run=[&](Op op){
    uint32_t value=rng(); apply(old,op,value);
    if(op==COPY || op==FULLSCREEN_LDR || op==FULLSCREEN_COPY_MUTATION || op==FULLSCREEN_OTHER) {
       bool repeatable=audited&&op==COPY;
       bool skip=tracker.fullScreen(repeatable);
       if(!skip){apply(cur,op,value);tracker.completedFullScreen(repeatable);} 
       else {assert(op==COPY && tracker.enabled);++skips;}
    } else {
       if(op==RENDER_DRAW)tracker.renderPassRecorded();
       apply(cur,op,value);
    }
    assert(cur==old);++all;
   };
   // Real R42 command ordering: first scene copy, optional bloom pipeline and second copy,
   // particle draw (or no recorded pass), final copy, weather and remaining overlay draws.
   run(COPY);
   bool bloom=(rng()&1)!=0;
   if(bloom) {
       for(int i=0;i<14;++i)run(FULLSCREEN_OTHER);
       run(FULLSCREEN_LDR);run(COPY);
   }
   bool particles=(rng()&1)!=0;run(particles?RENDER_DRAW:RENDER_EMPTY);
   run(COPY);
   if(tracker.enabled){++knownFrames;knownCopies+=tracker.copies;knownSkips+=tracker.skipped;assert(tracker.skipped==(!particles?1u:0u));}
   run((rng()&1)?RENDER_DRAW:RENDER_EMPTY);
   // Extra stress: unknown/intervening image mutation conservatively invalidates.
   for(int j=0;j<40;++j)run(static_cast<Op>(rng()%6));
   if(!tracker.enabled)assert(tracker.skipped==0);
 }
 std::cout<<"PostCopy actual header: frames=20000 operations="<<all<<" identical pixels after every operation, total skipped="<<skips<<" auditedEnabledFrames="<<knownFrames<<" standardProgramCopies="<<knownCopies<<" standardProgramSkips="<<knownSkips<<"\n";
 std::cout<<"2K RGBA8 read+write bytes per skipped deterministic copy="<<(2560ull*1440*8)<<" (not measured bus traffic or frame time)\n";
}

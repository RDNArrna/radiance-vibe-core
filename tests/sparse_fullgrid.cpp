// SPDX-License-Identifier: GPL-3.0-only
// Synthetic source fixture; no private project assets or runtime logs.
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <mutex>
#include <random>
#include <vector>
namespace glm {
struct ivec4 { int x,y,z,w; };
struct ivec3 {
    int x=0,y=0,z=0;
    ivec3()=default;
    ivec3(int a,int b,int c):x(a),y(b),z(c) {}
    explicit ivec3(ivec4 v):x(v.x),y(v.y),z(v.z) {}
    bool operator==(const ivec3&) const=default;
};
ivec3 operator*(ivec3 v,int f){return {v.x*f,v.y*f,v.z*f};}
}
struct Blas{uint64_t addr;uint64_t blasDeviceAddress() const{return addr;}};
struct Chunk1 {
    int x,y,z; int64_t generation=1, latestVersion=3, blasVersion=2;
    bool terrainEmpty=false; std::shared_ptr<int> terrain;std::shared_ptr<Blas> blas;uint32_t geometryCount=2;
};
struct ChunkRenderData {
    Chunk1* sourceChunk;
    int x,y,z;int64_t generation,blasVersion;std::shared_ptr<Blas> blas;uint32_t geometryCount;
};
struct ChunkRenderRecord {
    glm::ivec4 positionAndGeometryCount;
    struct { uint32_t x,y; } blasAddress;
    struct { uint32_t z; } offsetsMaskFlags;
};
#define DEFINE(Name) struct Name {std::mutex mutex_;bool proofMode_=false,sectionActive_=false,sectionFullGrid_=false;uint64_t coverageRenderVersion_=1;\
    glm::ivec3 sectionCenter_;std::vector<uint32_t> sectionProof_;\
    void updateSectionProof(const std::vector<std::shared_ptr<Chunk1>>&,const std::vector<uint32_t>&,\
       const std::vector<std::shared_ptr<Chunk1>>&,const std::vector<std::shared_ptr<ChunkRenderData>>&,\
       const std::vector<ChunkRenderRecord>&,glm::ivec4,glm::ivec4,bool,bool);\
};
DEFINE(Old)
DEFINE(New)
#include "extracted.inc"
static std::mt19937 rnd(61772);
static int rr(int n){return int(rnd()%n);}
struct Case {
    glm::ivec4 g,c;
    std::vector<std::shared_ptr<Chunk1>> storage, live;
    std::vector<uint32_t> slots;
    std::vector<std::shared_ptr<ChunkRenderData>> snaps;
    std::vector<ChunkRenderRecord> records;
    Case(glm::ivec4 g_,glm::ivec4 c_):g(g_),c(c_),
       storage(size_t(g.x)*g.y*g.z),slots(storage.size(),UINT32_MAX){}
    size_t index(int x,int y,int z) {
        auto wrap=[](int a,int b){return (a%b+b)%b;};
        return (size_t(wrap(z,g.z))*g.y+(y-g.w))*g.x+wrap(x,g.x);
    }
    void append(int x,int y,int z,int fault) {
        auto ch=std::make_shared<Chunk1>();
        ch->x=x*16;ch->y=y*16;ch->z=z*16;ch->blas=std::make_shared<Blas>(Blas{0x123456780000ULL+records.size()*128});ch->terrain=std::make_shared<int>(1);
        auto snap=std::make_shared<ChunkRenderData>(ChunkRenderData{ch.get(),ch->x,ch->y,ch->z,ch->generation,ch->blasVersion,ch->blas,ch->geometryCount});
        ChunkRenderRecord r{{ch->x,ch->y,ch->z,2},{uint32_t(ch->blas->addr),uint32_t(ch->blas->addr>>32)},{1}};
        size_t at=index(x,y,z);slots[at]=uint32_t(records.size());storage[at]=ch;
        live.push_back(ch);snaps.push_back(snap);records.push_back(r);
        auto& rr=records.back();
        switch(fault) {
        case 1: rr.positionAndGeometryCount.x+=1; break;
        case 2: rr.positionAndGeometryCount.x+=g.x*16; break;
        case 3: rr.positionAndGeometryCount.y+=g.y*16; break;
        case 4: rr.positionAndGeometryCount.w=0; break;
        case 5: rr.positionAndGeometryCount.w=-1; break;
        case 6: rr.positionAndGeometryCount.w=3; break;
        case 7: rr.offsetsMaskFlags.z=2;break;
        case 8: rr.blasAddress.x^=128;break;
        case 9: rr.blasAddress={0,0};break;
        case 10: ch->terrain.reset();break;
        case 11: ch->terrainEmpty=true;break;
        case 12: ch->blas.reset();break;
        case 13: ch->generation=0;break;
        case 14: snap->generation++;break;
        case 15: ch->latestVersion=0;break;
        case 16: ch->blasVersion=-1;break;
        case 17: ch->blasVersion=ch->latestVersion;break;
        case 18: snap->blasVersion++;break;
        case 19: snap->blas=std::make_shared<Blas>(Blas{ch->blas->addr});break;
        case 20: snap->geometryCount=3;break;
        case 21: snap->sourceChunk=nullptr;break;
        case 22: snap->x++;break;
        case 23: ch->x++;break;
        case 24: storage[at].reset();break;
        case 25: slots[at]=UINT32_MAX;break;
        case 26: live.back().reset();break;
        case 27: snaps.back().reset();break;
        case 28: slots[at]=0;break;
        case 29: live.back()=std::make_shared<Chunk1>(*ch);break;
        default: break;
        }
    }
};
template<class T> void run(T& t,const Case& c,bool enabled,bool full) {
    t.updateSectionProof(c.storage,c.slots,c.live,c.snaps,c.records,c.g,c.c,enabled,full);
}
void compare(Old& original,New& candidate,const Case& c,bool enabled,bool full,uint64_t& nproof) {
    run(original,c,enabled,full);run(candidate,c,enabled,full);
    assert(original.proofMode_==candidate.proofMode_ && original.coverageRenderVersion_==candidate.coverageRenderVersion_ &&
           original.sectionCenter_==candidate.sectionCenter_ && original.sectionFullGrid_==candidate.sectionFullGrid_ &&
           original.sectionActive_==candidate.sectionActive_ && original.sectionProof_==candidate.sectionProof_);
    nproof+=candidate.sectionProof_.size();
}
Case makeCase(int a,int b,int c,int count,bool faults=true) {
    Case k({a,b,c,-4},{rr(700)-350,rr(36)-18,rr(700)-350,0});
    for(int i=0;i<count;++i) k.append(k.c.x-k.g.x/2+rr(k.g.x),k.g.w+rr(k.g.y),k.c.z-k.g.z/2+rr(k.g.z),faults?(rr(2)==0?0:1+rr(29)):0);
    return k;
}
int main() {
    Old original;New candidate;uint64_t words=0;int sparse=0;
    for(int i=0;i<6400;++i){
        int x=1+rr(43),y=1+rr(25),z=1+rr(43);
        int count=rr(5)==0?x*y*z/2:rr((x*y*z)/32+1);
        auto c=makeCase(x,y,z,count);
        bool enabled=rr(11)!=0,full=rr(5)!=0;
        sparse+=enabled&&full&&count<=int(c.storage.size()/32);
        compare(original,candidate,c,enabled,full,words);
        if(i%7==0){
            c.c.x+=rr(6)-3;c.c.z+=rr(6)-3;
            if(rr(7)==0)c.slots.pop_back();
            compare(original,candidate,c,rr(4)!=0,full,words);
        }
    }
    for(int fault=0;fault<=29;++fault){
        Case c({5,4,5,-3},{-13,5,13,0});
        c.append(-13,-2,13,fault);
        compare(original,candidate,c,true,true,words);
        assert(candidate.sectionActive_==(fault==0 || fault==28));
    }
    std::cout<<"6400random states plus mutation and isolated fault cases, sparse="<<sparse<<" words matched="<<words<<"\n";
    for(int records:{400,800,1700,5000,8500}){
        auto c=makeCase(33,24,33,records,false);
        compare(original,candidate,c,true,true,words);
        constexpr int count=800;
        auto time=[&](auto& t){
            uint64_t sink=0;auto start=std::chrono::steady_clock::now();
            for(int i=0;i<count;++i){run(t,c,true,true);sink+=t.sectionProof_[3*(i%c.storage.size())];}
            return std::pair{std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/count,sink};
        };
        auto old=time(original),now=time(candidate);assert(old.second==now.second);
        std::cout<<"grid cells="<<c.storage.size()<<" records="<<records<<" iterations="<<(records<=int(c.storage.size()/32)?records:c.storage.size())
          <<" synthetic_us="<<old.first<<"->"<<now.first<<" sink="<<old.second<<"\n";
    }
}

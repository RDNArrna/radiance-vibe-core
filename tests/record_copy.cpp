// SPDX-License-Identifier: GPL-3.0-only
// Synthetic source fixture; no private project assets or runtime logs.
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <memory>
#include <random>
#include <vector>
struct Record {
    std::array<uint32_t,12> fields{};
    auto operator<=>(const Record&)const=default;
};
static_assert(sizeof(Record)==48);
struct Metadata {uint64_t renderVersion=0;std::vector<Record> renderRecords;};
struct Chunks {Metadata metadata;};
struct Context {
    std::vector<Record> rasterChunkRenderRecords;
    std::weak_ptr<Chunks> rasterChunkRecordOwner;
    uint64_t rasterChunkRenderVersion=0;
    void copy(const std::shared_ptr<Chunks>&chunks) {
        auto &chunkGeometryMetadataCache=chunks->metadata;
        #include "record_copy.inc"
        rasterChunkRenderVersion=chunkGeometryMetadataCache.renderVersion;
    }
};
int main(){
    std::mt19937 rng(4200042);
    auto active=std::make_shared<Chunks>();
    uint64_t records=0,baselineRecords=0,mutations=0,worldSwaps=0;
    std::array<Context,3> slots;
    for(size_t frame=0;frame<1800;++frame){
        if(frame%121==0){
            // New owner intentionally coincides with version/record-count of the next context slot.
            const auto &slot=slots[frame%3];
            auto next=std::make_shared<Chunks>();
            next->metadata.renderVersion=slot.rasterChunkRenderVersion;
            next->metadata.renderRecords.resize(slot.rasterChunkRenderRecords.size());
            for(auto&r:next->metadata.renderRecords)r.fields[0]=rng();
            active=next;++worldSwaps;
        } else if(frame%9==0){
            auto &m=active->metadata;
            if(frame%81==0){m.renderRecords.clear();++m.renderVersion;}
            else if(m.renderRecords.empty()||frame%27==0){
                m.renderRecords.resize(500+rng()%16000);++m.renderVersion;
            } else {m.renderRecords[rng()%m.renderRecords.size()].fields[rng()%12]=rng();++m.renderVersion;}
            ++mutations;
        }
        auto &slot=slots[frame%3];
        if(slot.rasterChunkRecordOwner.lock()!=active||slot.rasterChunkRenderVersion!=active->metadata.renderVersion||
            slot.rasterChunkRenderRecords.size()!=active->metadata.renderRecords.size())
            records+=active->metadata.renderRecords.size();
        baselineRecords+=active->metadata.renderRecords.size();
        auto expected=active->metadata.renderRecords;
        slot.copy(active);
        assert(expected==slot.rasterChunkRenderRecords);
    }
    // Compute fixed static example: 20,000*48 bytes/occupied slot copy.
    auto stable=std::make_shared<Chunks>();
    stable->metadata.renderRecords.resize(20000);
    for(auto&s:slots)s.copy(stable);
    for(size_t f=0;f<600;f++){slots[f%3].copy(stable);assert(slots[f%3].rasterChunkRenderRecords==stable->metadata.renderRecords);}
    std::cout<<"1800 frames, "<<mutations<<" mutation frames, "<<worldSwaps<<" coincident-version world swaps, exact output; records copied baseline "<<baselineRecords<<" vs candidate "<<records<<"; stable 20K records/48B each, 960000 bytes typical per recopy avoided after all frame contexts populated.\n";
}

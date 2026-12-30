// SPDX-License-Identifier: GPL-3.0-only
// Synthetic source fixture; no private project assets or runtime logs.
// SPDX-License-Identifier: GPL-3.0-only
#include "core/render/modules/world/main_render/submodules/chunk_address_reuse.hpp"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <random>
#include <string_view>
#include <vector>

using Word = std::uint64_t;
struct Buffer {
    std::vector<Word> data;
    explicit Buffer(std::size_t n) : data(n, Word(-1)) {}
};
struct Owner {};
using BufferPtr = std::shared_ptr<Buffer>;
using Stamp = mcvr::ChunkAddressReuseStamp<Owner, Buffer>;
struct Snapshot {
    std::weak_ptr<Owner> addressOwner;
    BufferPtr indexBufferAddressBuffer, pbrBufferAddressBuffer;
    std::uint64_t addressContentVersion = 0;
};
struct Commands {
    struct Copy { BufferPtr src,dst; std::size_t n,first,offset; };
    std::vector<Copy> copy;
    std::uint64_t copied = 0, kept = 0;
    void submit() const {
        for (const auto &c : copy)
            std::copy_n(c.src->data.begin() + c.first, c.n, c.dst->data.begin() + c.offset);
    }
};
static void copyBufferRange(Commands &cmd, const BufferPtr &src, const BufferPtr &dst,
                            std::size_t bytes, std::size_t srcOffset, std::size_t dstOffset) {
    if (!src || !dst || bytes == 0) return;
    assert(bytes%8==0 && srcOffset%8==0 && dstOffset%8==0);
    assert(srcOffset+bytes<=8*src->data.size() && dstOffset+bytes<=8*dst->data.size());
    cmd.copy.push_back({src,dst,bytes/8,srcOffset/8,dstOffset/8});
}
struct Context {
    unsigned frameIndex=0;
    std::uint64_t worldRecordingSerial = 0, submittedWorldRecordingSerial = 0;
};
struct Slot {
    BufferPtr dstIndex, dstPbr;
    BufferPtr baseIndex, basePbr;
    Stamp staticChunkAddressStamp;
    mcvr::ChunkAddressCopyStats staticChunkAddressStats;
    Commands candidate(Snapshot &,std::uint32_t,std::uint32_t,bool);
    Context order;
};
#define MCVR_PROFILE_SCOPE(x) do {} while (false)
#define MCVR_PROFILE_METRIC(label,value) do { if (std::string_view(label)=="world_prepare.copy_chunk_address_bytes") cmdBuffer.copied = (value); else cmdBuffer.kept = (value); } while (false)
Commands Slot::candidate(Snapshot &chunkMetadata, std::uint32_t entityGeometryCount,
                          std::uint32_t chunkGeometrySlotCount, bool readOnlyCurrentChunkAddresses) {
    auto &indexBufferAddr=dstIndex; auto &pbrBufferAddr=dstPbr;
    auto *context=&order;
    Commands cmdBuffer;
#include "prepared.inc"
    return cmdBuffer;
}
static Commands baseline(Slot &slot, Snapshot &chunkMetadata, std::uint32_t entityGeometryCount,
                         std::uint32_t chunkGeometrySlotCount) {
    auto &indexBufferAddr=slot.baseIndex; auto &pbrBufferAddr=slot.basePbr;
    Commands cmdBuffer;
#include "baseline.inc"
    return cmdBuffer;
}
int main(int argc, char**) {
    // Keep default-false diagnostic flag isolated from shell config.
    unsetenv("MCVR_R42_CHUNK_ADDRESS_DIAGNOSTICS");
    assert(!mcvr::ChunkAddressCopyStats::requested());
    mcvr::ChunkAddressCopyStats counters;
    for (unsigned i=0;i<127;i++) counters.observe(2,16,i>2);
    assert(counters.frames==127 && counters.hits==124 && counters.copiedBytes==48 && counters.savedBytes==1984);
    counters.observe(2,16,true);
    assert(counters.frames==0 && counters.hits==0 && counters.copiedBytes==0 && counters.savedBytes==0);
    const bool enabled=argc==1;
    if (enabled) setenv("MCVR_R42_CHUNK_ADDRESS_REUSE","1",1);
    else unsetenv("MCVR_R42_CHUNK_ADDRESS_REUSE");
    std::mt19937_64 rng(0x424242420badc0deULL);
    Slot slots[3];
    std::size_t hits=0, misses=0, abandons=0, sameRecording=0, rebuilt=0, noWorld=0, resets=0, n=256;
    std::uint64_t savedSettle=0, savedFuzz=0, stableN=0, officialBytes=0;
    auto world=std::make_shared<Owner>();
    Snapshot source{world, std::make_shared<Buffer>(4096), std::make_shared<Buffer>(4096), 1};
    auto randomize=[&](auto &b) { for (auto &x:b->data) x=rng(); };
    randomize(source.indexBufferAddressBuffer); randomize(source.pbrBufferAddressBuffer);
    for (std::size_t i=0;i<80000;++i) {
        unsigned s=i<240?i%3:rng()%3;
        auto &slot=slots[s];
        const bool stress=i>=240;
        const auto e=std::uint32_t(!stress?88:(i/9)%2 ? 88 : rng()%128);
        if (stress && rng()%97==0) {
            slot={}; ++rebuilt; // complete context replacement
        }
        if (stress && rng()%61==0) {
            slot.order.worldRecordingSerial = UINT64_MAX;
            ++resets; // wrap path rebases submitted serial
        }
        if (++slot.order.worldRecordingSerial==0) {
            slot.order.submittedWorldRecordingSerial=0;
            ++slot.order.worldRecordingSerial;
        }
        if (stress && rng()%107==0) {
            world=std::make_shared<Owner>(); source.addressOwner=world; source.addressContentVersion=1;
            source.indexBufferAddressBuffer=std::make_shared<Buffer>(4096);
            source.pbrBufferAddressBuffer=std::make_shared<Buffer>(4096);
            randomize(source.indexBufferAddressBuffer); randomize(source.pbrBufferAddressBuffer);
        }
        if (stress && rng()%13==0) {
            ++source.addressContentVersion;
            const auto i=rng()%n;
            source.indexBufferAddressBuffer->data[i]=rng();
            source.pbrBufferAddressBuffer->data[i]=rng();
        }
        if (stress && rng()%79==0) {
            // A new underlying GPU buffer can appear with the same content generation.
            const auto copy=std::make_shared<Buffer>(*source.pbrBufferAddressBuffer);
            source.pbrBufferAddressBuffer=copy;
        }
        if (stress && rng()%131==0) n=64+rng()%3000;
        if (stress && rng()%51==0) {
            ++noWorld;
            if (rng()%3!=0) slot.order.submittedWorldRecordingSerial=slot.order.worldRecordingSerial;
            continue;
        }
        const bool empty=stress && rng()%47==0;
        const auto c=std::uint32_t(empty?0:n);
        unsigned calls=stress && rng()%53==0?2:1;
        if (calls==2) ++sameRecording;
        for (unsigned recordingCall=0;recordingCall<calls;++recordingCall) {
            const std::uint32_t ent=recordingCall?e+50:e;
            // The two command sequences share only metadata; destinations separate.
            auto capacity=std::max<std::size_t>(16,ent+c);
            if (!slot.dstIndex || slot.dstIndex->data.size()<capacity || (stress&&rng()%111==0)) {
                slot.dstIndex=std::make_shared<Buffer>(capacity); slot.baseIndex=std::make_shared<Buffer>(capacity);
            }
            if (!slot.dstPbr || slot.dstPbr->data.size()<capacity || (stress&&rng()%111==0)) {
                slot.dstPbr=std::make_shared<Buffer>(capacity); slot.basePbr=std::make_shared<Buffer>(capacity);
            }
            const bool readonlyShaderPack=!stress || rng()%17!=0;
            auto a=slot.candidate(source,ent,c,readonlyShaderPack);
            auto b=baseline(slot,source,ent,c);
            assert(a.copied+a.kept==b.copied);
            assert(a.copy.size()==(!c || a.kept?0:2));
            assert(readonlyShaderPack || a.kept==0);
            if (a.kept) ++hits; else if(c) ++misses;
            if (!stress) { savedSettle+=a.kept; ++stableN; }
            else savedFuzz+=a.kept;
            officialBytes+=b.copied;
            if (stress && recordingCall==0 && calls==1 && rng()%39==0) {
                ++abandons; // do not execute either command contribution and do not commit
                continue;
            }
            for (std::size_t j=0;j<ent;++j) {
                slot.dstIndex->data[j]=slot.baseIndex->data[j]=rng();
                slot.dstPbr->data[j]=slot.basePbr->data[j]=rng();
            }
            a.submit(); b.submit();
            assert(std::equal(slot.dstIndex->data.begin(),slot.dstIndex->data.begin()+ent+c,slot.baseIndex->data.begin()));
            assert(std::equal(slot.dstPbr->data.begin(),slot.dstPbr->data.begin()+ent+c,slot.basePbr->data.begin()));
            if (recordingCall+1==calls) slot.order.submittedWorldRecordingSerial=slot.order.worldRecordingSerial;
        }
    }
    if (enabled) assert(savedSettle==std::uint64_t(240-3)*256*16 && savedFuzz>0);
    else assert(savedSettle==0&&savedFuzz==0&&hits==0);
    std::cout<<"exact suffix bytes/prefix match, enabled="<<enabled<<" stableFrames="<<stableN<<" savedStableBytes="<<savedSettle
             <<" totalFrames=80000 hits="<<hits<<" misses="<<misses<<" abandoned="<<abandons
             <<" rebuilt="<<rebuilt<<" wraps="<<resets<<" repeatedRecords="<<sameRecording<<" noWorld="<<noWorld
             <<" syntheticFuzzSavedCopyBytes="<<savedFuzz<<" baselineCopyBytes="<<officialBytes<<'\n';
}

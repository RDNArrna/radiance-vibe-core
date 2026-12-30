// SPDX-License-Identifier: GPL-3.0-only
// Synthetic source fixture; no private project assets or runtime logs.
#include "core/render/entity_capacity_low_water.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <random>
#include <vector>

namespace vk {
struct NearBuildMiss {};
struct NearBuildScope {
    inline static thread_local bool active = false;
    explicit NearBuildScope(bool yes) { assert(yes && !active); active = true; }
    ~NearBuildScope() { active = false; }
};
struct DeviceLocalBuffer {
    uint64_t bytes;
    uint64_t size() const { return bytes; }
};
} // namespace vk

struct FrameResourceRetainer {
    std::vector<std::shared_ptr<vk::DeviceLocalBuffer>> notYetFenced;
    void retain(const std::shared_ptr<vk::DeviceLocalBuffer> &b) { notYetFenced.push_back(b); }
    void signalJoinedFence() { notYetFenced.clear(); }
};
#include "extracted_entity_capacity.inc"

int main() {
    constexpr uint64_t M = 1ull << 20;
    uint64_t checks = 0;
    auto check = [&](bool ok) { ++checks; assert(ok); };
    // Same entity count throughout; the former count-only policy never shrinks.
    mcvr::EntityCapacityLowWater w;
    uint32_t units = 4*M;
    constexpr uint64_t stride = 64;
    std::shared_ptr<vk::DeviceLocalBuffer> b = std::make_shared<vk::DeviceLocalBuffer>(vk::DeviceLocalBuffer{units*stride});
    std::weak_ptr<vk::DeviceLocalBuffer> prev = b;
    FrameResourceRetainer fence;
    bool made = false;
    uint32_t attempts = 0;
    bool oom = true;
    auto factory = [&](uint32_t required) {
        check(vk::NearBuildScope::active);
        ++attempts;
        if (oom) { throw vk::NearBuildMiss{}; }
        return std::make_shared<vk::DeviceLocalBuffer>(vk::DeviceLocalBuffer{required * stride});
    };
    for (int i = 0; i < 120; ++i) {
        trimColdEntityBuffer(w, b, units, 16384, stride, fence, made, "pbr", 0, factory);
    }
    check(attempts == 1 && fence.notYetFenced.empty() && !prev.expired() && b->bytes == 256*M && !made);
    oom = false;
    for (int i = 0; i < 119; ++i) {
        trimColdEntityBuffer(w, b, units, i == 20 ? 32768 : 16384, stride, fence, made, "pbr", 0, factory);
    }
    check(attempts == 1 && !made);
    trimColdEntityBuffer(w, b, units, 16384, stride, fence, made, "pbr", 0, factory);
    check(made && attempts == 2 && units == 65536 && b->bytes == 4*M && fence.notYetFenced.size() == 1);
    check(!prev.expired());
    auto outstandingExternalOwner = prev.lock();
    fence.signalJoinedFence();
    check(!prev.expired());
    outstandingExternalOwner.reset();
    check(prev.expired());
    // One potentially allocating shrink per build; zero-consumer release is unaffected.
    uint64_t scratchCap = 192*M;
    auto scratch = std::make_shared<vk::DeviceLocalBuffer>(vk::DeviceLocalBuffer{scratchCap});
    auto scratchPrev = std::weak_ptr(scratch);
    mcvr::EntityCapacityLowWater zero;
    auto never = [&](uint64_t required) {
        check(false); // zero-demand path must not allocate.
        return std::make_shared<vk::DeviceLocalBuffer>(vk::DeviceLocalBuffer{required});
    };
    for (int i = 0; i < 119; ++i) {
        trimColdEntityBuffer(zero, scratch, scratchCap, 0, 1, fence, made, "scratch", 1, never);
        check(scratch != nullptr);
    }
    trimColdEntityBuffer(zero, scratch, scratchCap, 0, 1, fence, made, "scratch", 1, never);
    check(scratchCap == 0 && !scratch && !scratchPrev.expired());
    fence.signalJoinedFence();
    check(scratchPrev.expired());
    // Noise/spikes pin the current live allocation rather than thrashing.
    if (!coldEntityShrinkEnabled()) { return 1; }
    std::mt19937_64 random(9211);
    for (size_t caseId = 0; caseId < 2000; ++caseId) {
        mcvr::EntityCapacityLowWater h;
        const uint64_t cap = 1ull << (20 + random() % 40);
        uint64_t peak = 0;
        unsigned low = 0;
        for (unsigned i = 0; i < 250; ++i) {
            const uint64_t req = (random() % 257 == 0) ? cap : random() % (cap / 4 + 1);
            auto target = h.observe(cap, req);
            if (cap < h.minimumCapacity || req > cap/4) { low = 0; peak = 0; }
            else { ++low; if (req > peak) peak = req; }
            check((low == h.visitsBeforeTrim) == bool(target));
            if (target) { check(*target == 2*peak && *target >= req && *target <= cap / 2); low = 0; peak = 0; }
        }
    }
    std::printf("PASS: %llu assertions; exact helper, zero demand, fence + external owner, no-grow fail/install, high-water reset and fuzz\n",
                (unsigned long long)checks);
}

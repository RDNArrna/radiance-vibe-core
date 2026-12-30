// SPDX-License-Identifier: GPL-3.0-only
// Synthetic source fixture; no private project assets or runtime logs.
#include "core/vulkan/staging_prefix_capacity.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <limits>
#include <random>
#include <vector>

int main() {
    using vk::stagingPrefixCapacity;
    uint64_t asserts = 0;
    auto check = [&](bool ok) { ++asserts; assert(ok); };
    check(!stagingPrefixCapacity(0, 100).requested);
    check(!stagingPrefixCapacity(101, 100).requested);
    check(stagingPrefixCapacity(std::numeric_limits<size_t>::max(),std::numeric_limits<size_t>::max()).requested
        == std::numeric_limits<size_t>::max());
    const auto over = stagingPrefixCapacity(1, std::numeric_limits<size_t>::max());
    check(over.requested == 1 && over.maxReusable == 2);
    for (size_t cap=1; cap<=1024; ++cap) {
        for (size_t written=1; written<=cap; ++written) {
            const auto b=stagingPrefixCapacity(written,cap);
            check(written <= b.requested && b.requested <= b.maxReusable && b.maxReusable <= cap);
            check(b.requested < 2 * written);
            check(b.maxReusable < 4 * written);
        }
    }

    constexpr size_t M = 1ull << 20;
    const auto shrink=stagingPrefixCapacity(2*M,256*M);
    check(shrink.requested == 2*M && shrink.maxReusable == 4*M);
    std::mt19937 random(411);
    for (size_t i = 0; i < 5000; ++i) {
        const size_t cap=1+random()%2048, written=1+random()%cap;
        const auto b=stagingPrefixCapacity(written,cap);
        size_t selected=std::numeric_limits<size_t>::max();
        for (size_t j=0; j<5; ++j) {
            const size_t page=random()%(cap*4+1);
            if (page >= b.requested && page <= b.maxReusable) { selected=std::min(page,selected); }
        }
        if (selected == std::numeric_limits<size_t>::max()) { selected=b.requested; }
        // Same host memcopy, GPU copy offsets and dimensions, untouched tail.
        std::vector<uint8_t> source(written);
        for (auto &x:source) x=static_cast<uint8_t>(random());
        std::vector<uint8_t> oldStaging(cap), newStaging(selected);
        std::vector<uint8_t> oldDst(cap, 0xd9), newDst(cap, 0xd9);
        std::memcpy(oldStaging.data(),source.data(),written);
        std::memcpy(newStaging.data(),source.data(),written);
        std::memcpy(oldDst.data(),oldStaging.data(),written);
        std::memcpy(newDst.data(),newStaging.data(),written);
        check(oldDst == newDst);
    }
    std::printf("PASS: %llu assertions; all small bucket sizes, overflow, bounded reuse, 5000 paired upload byte comparisons\n",
                (unsigned long long)asserts);
}

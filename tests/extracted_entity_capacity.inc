// SPDX-License-Identifier: GPL-3.0-only
// Synthetic source fixture; no private project assets or runtime logs.
bool coldEntityShrinkEnabled() {
    static const bool enabled = [] {
        const char *value = std::getenv("MCVR_R42_ENTITY_SHRINK");
        return value != nullptr && value[0] == '1' && value[1] == '\0';
    }();
    return enabled;
}

template <typename Capacity, typename MakeBuffer>
void trimColdEntityBuffer(mcvr::EntityCapacityLowWater &lowWater,
                          std::shared_ptr<vk::DeviceLocalBuffer> &buffer,
                          Capacity &capacity, uint64_t requested, uint64_t stride,
                          FrameResourceRetainer &retainer, bool &madeReplacement,
                          const char *name, uint32_t slot, MakeBuffer makeBuffer) {
    if (!coldEntityShrinkEnabled()) { return; }
    const uint64_t before = buffer ? buffer->size() : 0;
    auto target = lowWater.observe(before, requested * stride);
    if (!target) { return; }
    std::shared_ptr<vk::DeviceLocalBuffer> replacement;
    Capacity newCapacity = 0;
    if (*target != 0) {
        if (madeReplacement || requested == 0) { return; }
        try {
            // Opportunistic shrink may never increase allocated VkDeviceMemory or
            // fail a frame: keep the original unless allocation fits an existing block.
            vk::NearBuildScope noGrow(true);
            const auto required = static_cast<Capacity>(*target / stride);
            replacement = makeBuffer(required);
            newCapacity = static_cast<Capacity>(replacement->size() / stride);
        } catch (const vk::NearBuildMiss &) { return; }
        if (newCapacity < requested || replacement->size() >= before) { return; }
        madeReplacement = true;
    }
    // The same retainer used by normal buffer growth. Cached BLAS, other
    // slots, and other consumers keep their own owners; do not mutate them.
    retainer.retain(buffer);
    buffer = std::move(replacement);
    capacity = newCapacity;
    std::fprintf(stderr, "[R42EntityCapacity] slot=%u name=%s beforeBufferBytes=%llu afterBufferBytes=%llu\n",
                 slot, name, (unsigned long long)before,
                 (unsigned long long)(buffer ? buffer->size() : 0));
}


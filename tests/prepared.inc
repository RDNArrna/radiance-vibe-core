// SPDX-License-Identifier: GPL-3.0-only
// Synthetic source fixture; no private project assets or runtime logs.
    if (chunkGeometrySlotCount > 0) {
        MCVR_PROFILE_SCOPE("native.WorldPrepareContext.copyChunkRenderState");
        const size_t chunkAddressBytes = static_cast<size_t>(chunkGeometrySlotCount) * sizeof(uint64_t);
        const size_t entityAddressBytes = static_cast<size_t>(entityGeometryCount) * sizeof(uint64_t);
        // The matched R42 pack treats these two tables as read-only. Do not
        // assume that contract for arbitrary external shader packs.
        static const bool allowReuse = [] {
            const auto *flag = std::getenv("MCVR_R42_CHUNK_ADDRESS_REUSE");
            return flag && flag[0] == '1' && flag[1] == '\0';
        }();
        const bool canTrack = allowReuse && readOnlyCurrentChunkAddresses &&
                              chunkMetadata.indexBufferAddressBuffer &&
                              chunkMetadata.pbrBufferAddressBuffer;
        bool reuse = false;
        if (canTrack) {
            const decltype(staticChunkAddressStamp) next{
                .owner = chunkMetadata.addressOwner,
                .sourceIndex = chunkMetadata.indexBufferAddressBuffer,
                .sourcePbr = chunkMetadata.pbrBufferAddressBuffer,
                .destinationIndex = indexBufferAddr,
                .destinationPbr = pbrBufferAddr,
                .version = chunkMetadata.addressContentVersion,
                .entityCount = entityGeometryCount,
                .chunkCount = chunkGeometrySlotCount,
                .recording = context->worldRecordingSerial,
            };
            reuse = staticChunkAddressStamp.canReuse(next, context->submittedWorldRecordingSerial);
            // A recording is not reusable until successful submission, plus
            // the next acquisition of the same slot has waited its main fence.
            staticChunkAddressStamp = next;
        } else {
            staticChunkAddressStamp = {};
        }
        MCVR_PROFILE_METRIC("world_prepare.copy_chunk_address_bytes", reuse ? 0 : chunkAddressBytes * 2);
        MCVR_PROFILE_METRIC("world_prepare.reuse_chunk_address_bytes", reuse ? chunkAddressBytes * 2 : 0);
        if (mcvr::ChunkAddressCopyStats::requested() && chunkMetadata.indexBufferAddressBuffer &&
            chunkMetadata.pbrBufferAddressBuffer) {
            staticChunkAddressStats.observe(context->frameIndex, chunkAddressBytes * 2, reuse);
        }
        if (!reuse) {
            copyBufferRange(cmdBuffer, chunkMetadata.indexBufferAddressBuffer, indexBufferAddr, chunkAddressBytes, 0,
                            entityAddressBytes);
            copyBufferRange(cmdBuffer, chunkMetadata.pbrBufferAddressBuffer, pbrBufferAddr, chunkAddressBytes, 0,
                            entityAddressBytes);
        }
    } else if (staticChunkAddressStamp.recording != 0) {
        // An entity-only frame can overwrite any previous static suffix.
        staticChunkAddressStamp = {};
    }


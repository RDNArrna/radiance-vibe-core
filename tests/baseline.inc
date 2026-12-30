// SPDX-License-Identifier: GPL-3.0-only
// Synthetic source fixture; no private project assets or runtime logs.
    if (chunkGeometrySlotCount > 0) {
        MCVR_PROFILE_SCOPE("native.WorldPrepareContext.copyChunkRenderState");
        const size_t chunkAddressBytes = static_cast<size_t>(chunkGeometrySlotCount) * sizeof(uint64_t);
        const size_t entityAddressBytes = static_cast<size_t>(entityGeometryCount) * sizeof(uint64_t);
        MCVR_PROFILE_METRIC("world_prepare.copy_chunk_address_bytes", chunkAddressBytes * 2);
        copyBufferRange(cmdBuffer, chunkMetadata.indexBufferAddressBuffer, indexBufferAddr, chunkAddressBytes, 0,
                        entityAddressBytes);
        copyBufferRange(cmdBuffer, chunkMetadata.pbrBufferAddressBuffer, pbrBufferAddr, chunkAddressBytes, 0,
                        entityAddressBytes);
    }


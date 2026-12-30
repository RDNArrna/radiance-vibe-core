// SPDX-License-Identifier: GPL-3.0-only
// Synthetic source fixture; no private project assets or runtime logs.
            // This is an immutable scalar record copy, not a lifetime pin.
            // Every record write/resize/clear increments renderVersion under
            // the Chunks mutex. The weak owner prevents a coincident version
            // on a newly created world from reusing the old records.
            if (rasterChunkRecordOwner.lock() != chunks ||
                rasterChunkRenderVersion != chunkGeometryMetadataCache.renderVersion ||
                rasterChunkRenderRecords.size() != chunkGeometryMetadataCache.renderRecords.size()) {
                rasterChunkRenderRecords = chunkGeometryMetadataCache.renderRecords;
                rasterChunkRecordOwner = chunks;
            }

// SPDX-License-Identifier: GPL-3.0-only
// Synthetic source fixture; no private project assets or runtime logs.
void Old::updateSectionProof(const std::vector<std::shared_ptr<Chunk1>>& storage,const std::vector<uint32_t>& slots,
        const std::vector<std::shared_ptr<Chunk1>>& live,const std::vector<std::shared_ptr<ChunkRenderData>>& snapshots,
        const std::vector<ChunkRenderRecord>& records,glm::ivec4 grid,glm::ivec4 center,bool enabled,bool fullGrid) {
    std::lock_guard lock(mutex_);
    if(proofMode_!=enabled)coverageRenderVersion_=UINT64_MAX;
    proofMode_=enabled;
    sectionActive_=sectionFullGrid_=false; sectionCenter_=glm::ivec3(center); sectionProof_.clear();
    if(!enabled || grid.x<=0 || grid.y<=0 || grid.z<=0 || grid.x>256 || grid.y>256 || grid.z>256 ||
        uint64_t(grid.x)*grid.y*grid.z>262144 || storage.size()!=size_t(grid.x)*grid.y*grid.z ||
        slots.size()!=storage.size() || live.size()!=snapshots.size() || live.size()!=records.size()) return;
    const auto wrap=[](int n,int size) { return (n%size+size)%size; };
    sectionFullGrid_=fullGrid;
    const int width=fullGrid?grid.x:5, depth=fullGrid?grid.z:5;
    const int height=fullGrid?grid.y:std::min(64,grid.y);
    const int bottom=fullGrid?grid.w:std::clamp(sectionCenter_.y-32,grid.w,grid.w+grid.y-height);
    const int firstX=sectionCenter_.x-(fullGrid?grid.x/2:2), firstZ=sectionCenter_.z-(fullGrid?grid.z/2:2);
    sectionProof_.assign(size_t(width)*depth*height*3,0);
    // Same circular storage mapping and every cell still receives a fresh
    // generation/geometry/address proof. Hoist integer division out of the hot loop.
    const int wrappedFirstX=wrap(firstX,grid.x);
    int wrappedZ=wrap(firstZ,grid.z);
    for(int dz=0;dz<depth;++dz,wrappedZ=(wrappedZ+1==grid.z?0:wrappedZ+1))
    for(int iy=0;iy<height;++iy) {
      const int y=bottom+iy;
      if(y<grid.w || y>=grid.w+grid.y)continue;
      const size_t row=(size_t(wrappedZ)*grid.y+(y-grid.w))*grid.x;
      int wrappedX=wrappedFirstX;
      for(int dx=0;dx<width;++dx,wrappedX=(wrappedX+1==grid.x?0:wrappedX+1)) {
        const glm::ivec3 p(firstX+dx,y,firstZ+dz);
        const size_t source=row+wrappedX;
        const auto& ch=storage[source]; const auto k=slots[source];
        if(!ch || k>=records.size() || live[k]!=ch || !snapshots[k] || snapshots[k]->sourceChunk!=ch.get())continue;
        const auto& s=*snapshots[k]; const auto& r=records[k];
        const glm::ivec3 pos=p*16;
        if(glm::ivec3(ch->x,ch->y,ch->z)!=pos || glm::ivec3(s.x,s.y,s.z)!=pos ||
           glm::ivec3(r.positionAndGeometryCount)!=pos || !ch->terrain || ch->terrainEmpty || !ch->blas ||
           ch->generation<=0 || s.generation!=ch->generation || ch->latestVersion<=0 ||
           ch->blasVersion<0 || ch->blasVersion>=ch->latestVersion ||
           s.blasVersion!=ch->blasVersion || s.blas!=ch->blas || r.positionAndGeometryCount.w<=0 ||
           ch->geometryCount!=uint32_t(r.positionAndGeometryCount.w) || s.geometryCount!=ch->geometryCount ||
           (r.offsetsMaskFlags.z&1u)==0)continue;
        const auto addr=uint64_t(r.blasAddress.x)|(uint64_t(r.blasAddress.y)<<32);
        if(!addr || addr!=ch->blas->blasDeviceAddress()) continue;
        const size_t i=size_t((dz*height+iy)*width+dx)*3;
        sectionProof_[i]=k+1;sectionProof_[i+1]=r.blasAddress.x;sectionProof_[i+2]=r.blasAddress.y;
        sectionActive_=true;
      }
    }
}
void New::updateSectionProof(const std::vector<std::shared_ptr<Chunk1>>& storage,const std::vector<uint32_t>& slots,
        const std::vector<std::shared_ptr<Chunk1>>& live,const std::vector<std::shared_ptr<ChunkRenderData>>& snapshots,
        const std::vector<ChunkRenderRecord>& records,glm::ivec4 grid,glm::ivec4 center,bool enabled,bool fullGrid) {
    std::lock_guard lock(mutex_);
    if(proofMode_!=enabled)coverageRenderVersion_=UINT64_MAX;
    proofMode_=enabled;
    sectionActive_=sectionFullGrid_=false; sectionCenter_=glm::ivec3(center); sectionProof_.clear();
    if(!enabled || grid.x<=0 || grid.y<=0 || grid.z<=0 || grid.x>256 || grid.y>256 || grid.z>256 ||
        uint64_t(grid.x)*grid.y*grid.z>262144 || storage.size()!=size_t(grid.x)*grid.y*grid.z ||
        slots.size()!=storage.size() || live.size()!=snapshots.size() || live.size()!=records.size()) return;
    const auto wrap=[](int n,int size) { return (n%size+size)%size; };
    sectionFullGrid_=fullGrid;
    const int width=fullGrid?grid.x:5, depth=fullGrid?grid.z:5;
    const int height=fullGrid?grid.y:std::min(64,grid.y);
    const int bottom=fullGrid?grid.w:std::clamp(sectionCenter_.y-32,grid.w,grid.w+grid.y-height);
    const int firstX=sectionCenter_.x-(fullGrid?grid.x/2:2), firstZ=sectionCenter_.z-(fullGrid?grid.z/2:2);
    sectionProof_.assign(size_t(width)*depth*height*3,0);
    // Full-grid ring maps each logical coordinate to exactly one storage cell.
    // When authoritative render records are very sparse, invert that mapping.
    // This is not a cache: every potentially valid cell still re-checks its
    // current storage slot, identity, generation, snapshot and BLAS address.
    if(fullGrid && records.size()<=storage.size()/32) {
        for(size_t recordIndex=0;recordIndex<records.size();++recordIndex) {
            const auto& r=records[recordIndex];
            if(r.positionAndGeometryCount.w<=0)continue;
            const glm::ivec3 pos(r.positionAndGeometryCount);
            if(pos.x%16 || pos.y%16 || pos.z%16)continue;
            const glm::ivec3 p(pos.x/16,pos.y/16,pos.z/16);
            const int64_t dx=int64_t(p.x)-firstX,dz=int64_t(p.z)-firstZ,iy=int64_t(p.y)-bottom;
            if(dx<0 || dx>=width || dz<0 || dz>=depth || iy<0 || iy>=height)continue;
            const size_t source=(size_t(wrap(p.z,grid.z))*grid.y+size_t(iy))*grid.x+wrap(p.x,grid.x);
            if(slots[source]!=recordIndex)continue;
            const auto& ch=storage[source]; const auto k=slots[source];
            if(!ch || k>=records.size() || live[k]!=ch || !snapshots[k] || snapshots[k]->sourceChunk!=ch.get())continue;
            const auto& s=*snapshots[k];
            if(glm::ivec3(ch->x,ch->y,ch->z)!=pos || glm::ivec3(s.x,s.y,s.z)!=pos ||
               glm::ivec3(r.positionAndGeometryCount)!=pos || !ch->terrain || ch->terrainEmpty || !ch->blas ||
               ch->generation<=0 || s.generation!=ch->generation || ch->latestVersion<=0 ||
               ch->blasVersion<0 || ch->blasVersion>=ch->latestVersion ||
               s.blasVersion!=ch->blasVersion || s.blas!=ch->blas || r.positionAndGeometryCount.w<=0 ||
               ch->geometryCount!=uint32_t(r.positionAndGeometryCount.w) || s.geometryCount!=ch->geometryCount ||
               (r.offsetsMaskFlags.z&1u)==0)continue;
            const auto addr=uint64_t(r.blasAddress.x)|(uint64_t(r.blasAddress.y)<<32);
            if(!addr || addr!=ch->blas->blasDeviceAddress()) continue;
            const size_t i=size_t((dz*height+iy)*width+dx)*3;
            sectionProof_[i]=k+1;sectionProof_[i+1]=r.blasAddress.x;sectionProof_[i+2]=r.blasAddress.y;
            sectionActive_=true;
        }
        return;
    }
    // Same circular storage mapping and every cell still receives a fresh
    // generation/geometry/address proof. Hoist integer division out of the hot loop.
    const int wrappedFirstX=wrap(firstX,grid.x);
    int wrappedZ=wrap(firstZ,grid.z);
    for(int dz=0;dz<depth;++dz,wrappedZ=(wrappedZ+1==grid.z?0:wrappedZ+1))
    for(int iy=0;iy<height;++iy) {
      const int y=bottom+iy;
      if(y<grid.w || y>=grid.w+grid.y)continue;
      const size_t row=(size_t(wrappedZ)*grid.y+(y-grid.w))*grid.x;
      int wrappedX=wrappedFirstX;
      for(int dx=0;dx<width;++dx,wrappedX=(wrappedX+1==grid.x?0:wrappedX+1)) {
        const glm::ivec3 p(firstX+dx,y,firstZ+dz);
        const size_t source=row+wrappedX;
        const auto& ch=storage[source]; const auto k=slots[source];
        if(!ch || k>=records.size() || live[k]!=ch || !snapshots[k] || snapshots[k]->sourceChunk!=ch.get())continue;
        const auto& s=*snapshots[k]; const auto& r=records[k];
        const glm::ivec3 pos=p*16;
        if(glm::ivec3(ch->x,ch->y,ch->z)!=pos || glm::ivec3(s.x,s.y,s.z)!=pos ||
           glm::ivec3(r.positionAndGeometryCount)!=pos || !ch->terrain || ch->terrainEmpty || !ch->blas ||
           ch->generation<=0 || s.generation!=ch->generation || ch->latestVersion<=0 ||
           ch->blasVersion<0 || ch->blasVersion>=ch->latestVersion ||
           s.blasVersion!=ch->blasVersion || s.blas!=ch->blas || r.positionAndGeometryCount.w<=0 ||
           ch->geometryCount!=uint32_t(r.positionAndGeometryCount.w) || s.geometryCount!=ch->geometryCount ||
           (r.offsetsMaskFlags.z&1u)==0)continue;
        const auto addr=uint64_t(r.blasAddress.x)|(uint64_t(r.blasAddress.y)<<32);
        if(!addr || addr!=ch->blas->blasDeviceAddress()) continue;
        const size_t i=size_t((dz*height+iy)*width+dx)*3;
        sectionProof_[i]=k+1;sectionProof_[i+1]=r.blasAddress.x;sectionProof_[i+2]=r.blasAddress.y;
        sectionActive_=true;
      }
    }
}

// SPDX-License-Identifier: GPL-3.0-only
// Synthetic source fixture; no private project assets or runtime logs.
#include <cassert>
#include <array>
#include <iostream>
using VkImage=unsigned long long;using VkFormat=int;
constexpr VkImage VK_NULL_HANDLE=0;
constexpr VkFormat VK_FORMAT_UNDEFINED=0,VK_FORMAT_R16_SFLOAT=76,VK_FORMAT_R16G16_SFLOAT=83,VK_FORMAT_R16G16B16A16_SFLOAT=97;
#include "core/render/modules/world/dlss/rr_guide_fusion.hpp"

int main(){
    using mcvr::canFuseRRGuides;
    constexpr std::array<VkFormat,6> f={76,76,83,83,97,97};
    std::array<mcvr::RRGuideImageInfo,6> m;
    for (unsigned i=0;i<6;++i)m[i]={i+1,f[i],i%2?2560u:1280u,i%2?1440u:720u,1,1};
    auto valid=[&](auto const &v){return canFuseRRGuides(v,1280,720,2560,1440);};
    assert(valid(m));
    unsigned n=1;
    for(unsigned i=0;i<6;++i){
      for(unsigned j=0;j<6;++j)if(i!=j){auto a=m;a[i].image=a[j].image;assert(!valid(a));++n;}
      for(unsigned field=0;field<6;++field){
        auto a=m; switch(field){case 0:a[i].image=0;break;case 1:a[i].format=0;break;case 2:++a[i].width;break;case 3:++a[i].height;break;case 4:++a[i].depth;break;case 5:++a[i].layers;break;}
        assert(!valid(a));++n;
      }
    }
    assert(!canFuseRRGuides(m,0,720,2560,1440));
    assert(!canFuseRRGuides(m,1280,0,2560,1440));
    assert(!canFuseRRGuides(m,1280,720,0,1440));
    assert(!canFuseRRGuides(m,1280,720,2560,0));
    std::cout<<"guard "<<n+4<<" positive/negative cases passed (format/zero extent/alias/depth/layers/dimensions).\n";
}

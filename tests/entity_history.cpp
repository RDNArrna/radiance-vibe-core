// SPDX-License-Identifier: GPL-3.0-only
// Synthetic source fixture; no private project assets or runtime logs.
#include "core/render/modules/world/main_render/submodules/entity_history_match.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <tuple>
#include <vector>
using namespace std;
struct Key {
    string group, content;
    uint32_t vertices, indices;
    bool operator==(const Key &other) const {
        return group == other.group && content == other.content &&
               vertices == other.vertices && indices == other.indices;
    }
};
using Map = vector<size_t>;
struct Output { Map map; uint64_t slots=0, equal=0; };
Output baseline(const vector<Key> &now, const vector<Key> &old) {
    Output out; vector<bool> matched(old.size(), false);
    for (size_t j=0;j<now.size();j++) {
        size_t k=0;
        for(;k<old.size();k++) {
            ++out.slots;
            if (!matched[k]) { ++out.equal; if (now[j]==old[k]) break; }
        }
        if (k<old.size()) matched[k]=true;
        out.map.push_back(k);
    }
    return out;
}
Output candidate(const vector<Key> &now, const vector<Key> &old) {
    Output out;
    mcvr::world_prepare_detail::forEachPreviousGeometry(now.size(),old.size(),[&](size_t j,size_t k){
        ++out.equal; return now.at(j)==old.at(k);
    },[&](size_t j,size_t k){
        if(j != out.map.size()) abort();
        out.map.push_back(k);
    });
    return out;
}
uint64_t cases=0, parts=0, withDuplicate=0, unmatched=0, checksum=0;
void verify(const vector<Key> &now,const vector<Key> &old) {
    auto a=baseline(now,old), b=candidate(now,old);
    if(a.map!=b.map) abort();
    for(size_t k:a.map) {
        // Native integration emits matched previous index/PBR addresses
        // or two zeros. Simulate distinct addresses to expose duplicate reordering.
        if(k>=old.size()) ++unmatched;
        checksum=checksum*31u + (k<old.size()?1000u+2u*k:0u);
        checksum=checksum*31u + (k<old.size()?3000u+2u*k:0u);
    }
    ++cases; parts+=now.size();
}
int main() {
    const vector<Key> alphabet={{"solid","body",62,90},{"solid","body",62,96},{"solid","wheel",62,90}};
    vector<vector<Key>> sequences={{}};
    size_t previousStart=0,previousEnd=1;
    for (size_t i=0;i<5;++i) {
        size_t nextStart=sequences.size();
        for(size_t j=previousStart;j<previousEnd;++j)
            for(auto &k:alphabet){ auto seq=sequences[j]; seq.push_back(k); sequences.push_back(seq); }
        previousStart=nextStart; previousEnd=sequences.size();
    }
    for(auto &a: sequences) for(auto &b: sequences) verify(a,b);
    mt19937 rng(406042);
    for(size_t test=0;test<12000;++test) {
        size_t n=rng()%260;
        vector<Key> old;
        for (size_t j=0;j<n;++j) old.push_back({
            "group"+to_string(rng()%4), "content"+to_string(rng()%9),
            uint32_t(rng()%6), uint32_t(rng()%7)
        });
        auto now=old;
        switch(test%6) {
          case 0: break;
          case 1: shuffle(now.begin(),now.end(),rng);break;
          case 2: if(!now.empty())now.erase(now.begin()+rng()%now.size());break;
          case 3: now.insert(now.begin()+rng()%(now.size()+1),alphabet[rng()%3]);break;
          case 4: if(!now.empty())now[rng()%now.size()].group="changed";break;
          case 5: fill(old.begin(),old.end(),alphabet[0]);now=old;break;
        }
        verify(now,old);
    }
    cout << "Exhaustive + randomized cases " << cases << ", per-part results " << parts
         << ", unmatched " << unmatched << ", checksum " << checksum << "\n";
    for(size_t n:{1,4,16,64,128,256,512,1024}) {
        vector<Key> same(n,alphabet[0]);
        auto a=baseline(same,same), b=candidate(same,same);
        assert(a.map==b.map);
        assert(a.slots==n*(n+1)/2);
        assert(a.equal==n); assert(b.equal==n);
        cout << "same-order " << n << " old slot visits " << a.slots << " new index checks " << b.equal << "\n";
    }
}

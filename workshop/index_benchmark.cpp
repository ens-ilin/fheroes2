// Isolate lookup time on this installation's real translation keys, excluding MO decoding and rendering.
#include <cstdint>
#include <cstdio>
#include <map>
#include <unordered_map>
#include <chrono>
#include <algorithm>
#include <vector>
#include <random>
#include <utility>
using Index=std::pair<uint32_t,uint32_t>;
template<class T> long long measure(const T & table, const std::vector<uint32_t>& keys,uint64_t &sum) {
    auto t=std::chrono::steady_clock::now();
    for(int i=0;i<100;++i) for(const auto key:keys) sum+=table.find(key)->second.first;
    return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-t).count();
}
int main(){
    std::map<uint32_t, Index> a;
    std::unordered_map<uint32_t, Index> b;
    std::vector<uint32_t> keys;
    uint32_t key,offset,sz;
    b.reserve(2991);
    while(scanf("%u %u %u",&key,&offset,&sz)==3){
        if(!a.emplace(key,Index(offset,sz)).second) return 1;
        b.emplace(key,Index(offset,sz));
        keys.push_back(key);
    }
    if(keys.size()<2000) return 2;
    std::mt19937 rand(1212);
    std::vector<long long> x,y;
    uint64_t s=0,r=0;
    for(int i=0;i<7;++i){
        std::shuffle(keys.begin(),keys.end(),rand);
        if(i%2==0) x.push_back(measure(a,keys,s));
        y.push_back(measure(b,keys,r));
        if(i%2) x.push_back(measure(a,keys,s));
    }
    if(s!=r) return 3;
    std::sort(x.begin(),x.end()); std::sort(y.begin(),y.end());
    printf("keys=%zu lookups=%zu runs=7 median_us map=%lld unordered_map=%lld checksum=%llu\n",keys.size(),100*keys.size(),x[3],y[3],s);
}

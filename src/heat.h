#pragma once
// Adapted from ACDevkit/Kerosene fa6cc9a src/heat.cpp. See Kerosene-LICENSE.txt.
namespace heat {
constexpr uint32_t kTiers[6] = {0xDCE6E966u, 0xB846A9F9u, 0x79899614u, 0x622EEB4Eu, 0x5D81EFFBu, 0x9326A70Cu};
constexpr uint32_t kTierTag = 0x6B1418B5u;              // the dword after the tier
constexpr size_t kPairOff = 0xC0, kTierOff = 0xD0, kRecordSize = 0xD8;
constexpr size_t kFaceFrom = 0x10, kFaceTo = 0x30;      // hair, face, hat, glasses: the appearance icon
constexpr size_t kOutfitFrom = 0x30, kOutfitTo = 0x3C;  // shirt, trousers: the clothing icon
constexpr size_t kCarFrom = 0x70, kCarTo = 0x78;        // the vehicle model the police saw, and a hash after it
#if defined(_WIN32) && defined(_MSC_VER)
constexpr uintptr_t kScanFrom = 0x10000, kScanTo = 0x200000000ull;  // Original Kerosene layout
constexpr uintptr_t vodkaBase=0xD00000000ull, vodkaEnd=0xF00000000ull;
constexpr uintptr_t priorityStart=0xD28000000ull, priorityEnd=0xD40000000ull;
constexpr bool priorityRecord(uintptr_t r){return r>=priorityStart && r+kRecordSize<=priorityEnd && r<priorityEnd;}
constexpr bool vodkaRange(uintptr_t at){return at>=vodkaBase && at<vodkaEnd;}
#else
constexpr uintptr_t kScanFrom = 0x10000, kScanTo = ~uintptr_t(0);    // simulator: its test memory, wherever it is
#endif
constexpr size_t kChunk = 0x10000;                      // searched in one guarded call
constexpr double kBudget = 0.004;                       // seconds of each frame the search may use
constexpr int kMaxRecords = 32, kMaxHits = 64;

bool isTier(uint32_t v) {
    for (uint32_t t : kTiers) if (t == v) return true;
    return false;
}
int tierOf(uint32_t v) {
    for (int i = 0; i < 6; ++i) if (kTiers[i] == v) return i + 1;
    return 0;
}

// ---- memory access: guarded in the game (no C++ objects in these functions: SEH rules), plain in the simulator ------
#if defined(_WIN32) && defined(_MSC_VER)
bool peek(uintptr_t src, void* dst, size_t n) {
    __try {
        memcpy(dst, reinterpret_cast<const void*>(src), n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool swap32(uintptr_t at, uint32_t want, uint32_t put) {  // writes put only if at still holds want (atomic)
    __try {
        return uint32_t(InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(at), LONG(put), LONG(want))) == want;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
// Offsets (8-byte steps) in [p, p + len) where a heat tier is followed by its tag; -1 if the memory faulted.
int scanChunk(uintptr_t p, size_t len, uint32_t* hits, int maxHits) {
    int n = 0;
    __try {
        const uint32_t* d = reinterpret_cast<const uint32_t*>(p);
        for (size_t i = 0; i + 1 < len / 4 && n < maxHits; i += 2)
            if (d[i + 1] == kTierTag && isTier(d[i])) hits[n++] = uint32_t(i * 4);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
    return n;
}
// The region holding at: its end, and whether it's writable private memory to search.
bool region(uintptr_t at, uintptr_t* end, bool* search) {
    MEMORY_BASIC_INFORMATION mi{};
    if (!VirtualQuery(reinterpret_cast<const void*>(at), &mi, sizeof mi)) return false;
    *end = reinterpret_cast<uintptr_t>(mi.BaseAddress) + mi.RegionSize;
    *search = mi.State == MEM_COMMIT && mi.Type == MEM_PRIVATE && (mi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) &&
              !(mi.Protect & (PAGE_GUARD | PAGE_NOACCESS));
    return *end > at;
}
#else
// Simulator: plain access, and only the memory a test hands in (setTestMemory) is searched.
std::vector<std::pair<uintptr_t, uintptr_t>> g_testMemory;
bool peek(uintptr_t src, void* dst, size_t n) { memcpy(dst, reinterpret_cast<const void*>(src), n); return true; }
bool swap32(uintptr_t at, uint32_t want, uint32_t put) {
    return __sync_bool_compare_and_swap(reinterpret_cast<volatile uint32_t*>(at), want, put);
}
int scanChunk(uintptr_t p, size_t len, uint32_t* hits, int maxHits) {
    int n = 0;
    const uint32_t* d = reinterpret_cast<const uint32_t*>(p);
    for (size_t i = 0; i + 1 < len / 4 && n < maxHits; i += 2)
        if (d[i + 1] == kTierTag && isTier(d[i])) hits[n++] = uint32_t(i * 4);
    return n;
}
bool region(uintptr_t at, uintptr_t* end, bool* search) {
    uintptr_t next = 0;
    for (auto& r : g_testMemory) {
        if (at >= r.first && at < r.second) { *end = r.second; *search = true; return true; }
        if (r.first > at && (!next || r.first < next)) next = r.first;
    }
    if (!next) return false;
    *end = next;
    *search = false;
    return true;
}
#endif

bool isRecord(uintptr_t r, uint32_t* tier = nullptr) {
    uint8_t b[kRecordSize];
    if (r < kScanFrom || !peek(r, b, sizeof b)) return false;
    uint32_t head[2], pair[2], t = 0, tag = 0;
    memcpy(head, b, 8);
    memcpy(pair, b + kPairOff, 8);
    memcpy(&t, b + kTierOff, 4);
    memcpy(&tag, b + kTierOff + 4, 4);
    if (head[1] != 1 || head[0] == 0 || head[0] > 255 || pair[1] == 0 || pair[1] > pair[0] || pair[0] > 255 ||
        tag != kTierTag || !isTier(t))
        return false;
    if (tier) *tier = t;
    return true;
}
inline bool clearRecord(uintptr_t r){
 uint32_t tier=0;
 return isRecord(r,&tier) && swap32(r+kTierOff,tier,0);
}
struct Session {
 struct Entry {uintptr_t address; uint32_t tier; uint64_t head,pair;};
 static bool identity(uintptr_t r,Entry& e){
   return peek(r,&e.head,sizeof e.head) && peek(r+kPairOff,&e.pair,sizeof e.pair);
 }
 Entry before[kMaxRecords]{},during[kMaxRecords]{};
 int count=0,added=0;
 bool valid=true;
 void observe(uintptr_t address,bool baseline){
   uint32_t tier;
   if(!isRecord(address,&tier)) return;
   Entry fresh{address,tier,0,0};
   if(!identity(address,fresh)){valid=false;return;}
   for(int i=0;i<count;i++) if(before[i].address==address) return;
   for(int i=0;i<added;i++) if(during[i].address==address){during[i]=fresh;return;}
   int& n=baseline?count:added;
   if(n>=kMaxRecords){valid=false;return;}
   (baseline?before:during)[n++]=fresh;
 }
 int clearNew(){
   int n=0;
   if(valid) for(int i=0;i<added;i++){
     auto e=during[i];
     uint32_t current;
     Entry check{};
     if(isRecord(e.address,&current) && current==e.tier && identity(e.address,check) &&
        check.head==e.head && check.pair==e.pair && swap32(e.address+kTierOff,current,0)) ++n;
   }
   valid=false;
   return n;
 }
};
#ifndef HEAT_TEST
Session session;
bool baseline=false;
uintptr_t cursor=0,scanEnd=kScanTo,regionEnd=0;

bool search=false;
int candidates=0;
size_t searched=0;
void start(bool initial){
 baseline=initial;
 if(initial) session=Session{};
 cursor=0;
 if(!gameHud::bind()){session.valid=false;return;}
 MEMORY_BASIC_INFORMATION mi{};
 bool vodka=VirtualQuery(reinterpret_cast<void*>(vodkaBase),&mi,sizeof mi) &&
   reinterpret_cast<uintptr_t>(mi.AllocationBase)==vodkaBase && mi.Type==MEM_PRIVATE;

 regionEnd=0;
 cursor=vodka?priorityStart:kScanFrom;
 scanEnd=vodka?priorityEnd:kScanTo;
 logLine(vodka?"Rampages: checking Vodka heat region first":"Rampages: legacy heat region");
 candidates=0;searched=0;
}
void tick(){
 if(!cursor) return;
 LARGE_INTEGER freq,begin,end;
 QueryPerformanceFrequency(&freq);QueryPerformanceCounter(&begin);
 do{
   if(cursor>=regionEnd){
     if(!region(cursor,&regionEnd,&search)){session.valid=false;cursor=scanEnd;break;}
   }
   if(!search){cursor=std::min(regionEnd,scanEnd);continue;}
   size_t len=std::min(kChunk,std::min(regionEnd,scanEnd)-cursor);
   uint32_t hits[kMaxHits];
   int n=scanChunk(cursor,len,hits,kMaxHits);
   if(n<0 || n==kMaxHits) session.valid=false;
   if(n>=0){searched+=len;candidates+=n;}
   for(int i=0;i<n;i++){
     uintptr_t at=cursor+hits[i];
     if(at>=kScanFrom+kTierOff) session.observe(at-kTierOff,baseline);
   }
   cursor+=len;

 }while(cursor<scanEnd && QueryPerformanceCounter(&end) && end.QuadPart-begin.QuadPart<freq.QuadPart/500);
 if(cursor>=scanEnd){
   cursor=0;
   char msg[140];snprintf(msg,sizeof msg,"Rampages: heat scan %zu MB candidates=%d tracked=%d",searched>>20,candidates,baseline?session.count:session.added);logLine(msg);
 }
}
#endif
}

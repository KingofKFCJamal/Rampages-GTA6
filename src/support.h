
#include <windows.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <string>
#include "main.h"
#include "natives.h"

static HMODULE g_self = nullptr;   // this plugin's module (state/session file paths)

// Pull in the ScriptHookV-style natives we call.
using PLAYER::GET_PLAYER_PED;
using PLAYER::GET_PLAYER_TARGET_ENTITY;
using PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT;
using PLAYER::GET_PLAYER_INTERACTION_TARGET_ENTITY;
using PLAYER::CLEAR_PLAYER_WANTED_LEVEL;
using PLAYER::GET_MAX_WANTED_LEVEL;
using PLAYER::SET_MAX_WANTED_LEVEL;
using PLAYER::SET_POLICE_IGNORE_PLAYER;
using PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL;
using LAW::_SET_PED_LAW_BEHAVIOUR;
using PED::IS_PED_A_PLAYER;
using PED::IS_PED_HUMAN;
using PED::IS_PED_IN_ANY_VEHICLE;
using PED::IS_PED_IN_COMBAT;
using PED::IS_PED_FLEEING;
using PED::WAS_PED_KNOCKED_OUT;
using PED::WAS_PED_KILLED_BY_TAKEDOWN;
using PED::IS_PED_RAGDOLL;
using PED::SET_COMBAT_FLOAT;
using PED::SET_PED_FLEE_ATTRIBUTES;
using PED::SET_PED_COMBAT_ATTRIBUTES;
using PED::SET_PED_COMBAT_MOVEMENT;
using PED::SET_PED_COMBAT_RANGE;
using PED::SET_PED_COMBAT_ABILITY;
using PED::SET_PED_TARGET_LOSS_RESPONSE;
using PED::GET_PED_MAX_HEALTH;
using PED::SET_PED_KEEP_TASK;
using PED::SET_PED_CONFIG_FLAG;
using PED::SET_PED_CAN_BE_TARGETED_WHEN_INJURED;
using PED::SET_PED_CAN_RAGDOLL;
using PED::SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT;
using PED::REGISTER_TARGET;
using PED::DELETE_PED;
using PED::SET_PED_ACCURACY;
using PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS;
using PED::SET_PED_MAX_HEALTH;
using PED::GET_PED_RELATIONSHIP_GROUP_HASH;
using PED::GET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH;
using PED::SET_PED_RELATIONSHIP_GROUP_HASH;
using PED::SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH;
using PED::SET_CREATE_RANDOM_COPS;
using PED::SET_RELATIONSHIP_BETWEEN_GROUPS;
using ENTITY::DOES_ENTITY_EXIST;
using ENTITY::IS_ENTITY_A_PED;
using ENTITY::IS_ENTITY_DEAD;
using ENTITY::DELETE_ENTITY;
using ENTITY::GET_ENTITY_HEALTH;
using ENTITY::SET_ENTITY_CAN_BE_DAMAGED;
using ENTITY::SET_ENTITY_AS_MISSION_ENTITY;
using ENTITY::GET_ENTITY_COORDS;
using ENTITY::GET_ENTITY_HEADING;
using ENTITY::SET_ENTITY_HEADING;
using ENTITY::SET_ENTITY_HEALTH;
using ENTITY::SET_ENTITY_VISIBLE;
using ENTITY::SET_ENTITY_INVINCIBLE;
using ENTITY::FREEZE_ENTITY_POSITION;
using ENTITY::PLACE_ENTITY_ON_GROUND_PROPERLY;
using ENTITY::IS_ENTITY_IN_AIR;
using ENTITY::GET_ENTITY_SPEED;
using MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD;
using CAM::SHAKE_GAMEPLAY_CAM;
using PAD::SET_CONTROL_SHAKE;
using WEAPON::IS_PED_ARMED;
using WEAPON::IS_WEAPON_MELEE_WEAPON;
using WEAPON::GET_CURRENT_PED_WEAPON;
using WEAPON::SET_CURRENT_PED_WEAPON;
using WEAPON::MAKE_PED_DROP_WEAPON;
using TASK::IS_PED_GETTING_UP;
using TASK::TASK_COMBAT_PED;
using TASK::TASK_STAND_STILL;
using TASK::TASK_TURN_PED_TO_FACE_ENTITY;
using TASK::CLEAR_PED_TASKS_IMMEDIATELY;
using MAP::BLIP_ADD_FOR_COORDS;
using MAP::_BLIP_ADD_STYLE;
using _UNNAMED::_0xDDBB343E2839E45E;
using HUD::DOES_BLIP_EXIST;
using HUD::REMOVE_BLIP;
using HUD::SET_BLIP_SPRITE;
using HUD::SET_BLIP_SCALE;
using INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED;
using INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID;

static constexpr uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (size_t i = 0; s[i] != '\0'; ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c + ('a' - 'A'));
        h += c;
        h += (h << 10);
        h ^= (h >> 6);
    }
    h += (h << 3);
    h ^= (h >> 11);
    h += (h << 15);
    return h;
}
static_assert(joaat("currency_cash") == 0x7C407083u, "joaat currency_cash");
static_assert(joaat("blip_style_objective") == 0x1857A152u, "joaat blip_style_objective");

// ============================================================================
// The wallet — ported from Kerosene's src/wallet.cpp (MIT; the payment
// method is worldsmith's, GPL-3.0-or-later). Only the wallet bucket is
// kept: read the carried cash, add to it, or set it to a value. The guards,
// byte-signature checks and HUD bookkeeping are Kerosene's, unchanged.
// ============================================================================
namespace wallet {

enum class Result { Ok, Unsupported, NoPlayer, NotReady, NoCashItem, Invalid, AtLimit, Faulted, NoOwnWallet, Refused, Unconfirmed };

const char* text(Result r) {
    switch (r) {
        case Result::Ok:          return "ok";
        case Result::Unsupported: return "not available on this game build";
        case Result::NoPlayer:    return "no player character right now";
        case Result::NotReady:    return "the inventory isn't ready yet";
        case Result::NoCashItem:  return "no cash item in your wallet (it's empty at $0)";
        case Result::Invalid:     return "that amount can't be applied (it has to leave at least $1)";
        case Result::AtLimit:     return "already full (the wallet holds at most $20,000)";
        case Result::Faulted:     return "the game code faulted; cash editing is off until you restart";
        case Result::NoOwnWallet: return "this character has no wallet of its own";
        case Result::Refused:     return "the game didn't take the payment";
        case Result::Unconfirmed: return "the game took the payment, but the balance didn't go up in time";
    }
    return "?";
}

constexpr uint32_t kImageSize = 0x0B06D000u;
constexpr uint32_t kMoneyItem = 0x7C407083u;      // joaat("currency_cash"): the item's type
constexpr uint32_t kBucketHash = 0x545AA73Au; // BuckMe bank
constexpr uint64_t kQtyOff = 0x18, kDefOff = 0x38, kDefHashOff = 0x08;
constexpr uint64_t kCashRva = 0x00B7C9E0;         // int64 (): the carried cash
constexpr uint64_t kBankRva = 0x00B7C910, kStashRva = 0x00B7C990, kTotalRva = 0x00B7CA30;
constexpr uint64_t kReadyRva = 0x00129270;
constexpr uint64_t kCurrencyDefRva = 0x03338D40;
constexpr uint64_t kForEachRva = 0x02EB7360;
constexpr uint64_t kItemLookupRva = 0x02EB6CA0;
constexpr uint64_t kCopy16Rva = 0x008D04C0, kNoopRva = 0x00004380;
constexpr uint64_t kHudRva = 0x00B7CA60;
constexpr uint64_t kInfoRva = 0x0AB56E38;
constexpr uint64_t kPedHandleOff = 0x9C;
constexpr uint64_t kEntityFromHandleRva = 0x050AB0D0;
constexpr int64_t kWalletCap = 20000;
constexpr int64_t kMaxCash = 2000000000LL;

// Worldsmith's real inventory payment transaction (ported from Kerosene src/wallet.cpp):
// credits the active character's own inventory via the game's transaction engine,
// which forces the live HUD cash counter to redraw immediately and works even from $0.
constexpr uint64_t kPedEntityRva = 0x0526E340;      // entity* (const 16-byte ped ref*)
constexpr uint64_t kInventoryCashRva = 0x00B7CA10;  // int64 (inventory*)
constexpr uint64_t kPayRva = 0x011FC930;            // void (query*, uint32* tx, uint32 item, int64 amount, uint32 reason, const uint8* flags)
constexpr uint64_t kNoTransactionRva = 0x0AB3CD80;  // uint32: "none" transaction id
constexpr uint64_t kQueryOff = 0x198;               // inventory -> transaction query
constexpr uint32_t kPayReason = 0xBC9403C8u;        // cash credit reason

struct Sig { uint32_t rva; uint8_t b[12]; };
const Sig kSigs[] = {
    {uint32_t(kHudRva), {0x48, 0x83, 0xEC, 0x48, 0x48, 0x8D, 0x44, 0x24, 0x40, 0x4C, 0x8D, 0x5C}},
    {uint32_t(kBankRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x1D, 0xA5, 0xFD, 0x09, 0x48}},
    {uint32_t(kStashRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x9D, 0xA4, 0xFD, 0x09, 0x48}},
    {uint32_t(kCashRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x4D, 0xA4, 0xFD, 0x09, 0x48}},
    {uint32_t(kTotalRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0xFD, 0xA3, 0xFD, 0x09, 0x48}},
    {uint32_t(kReadyRva), {0x48, 0x89, 0xD0, 0x48, 0x85, 0xD2, 0x74, 0x0A, 0x89, 0xCA, 0x48, 0x89}},
    {uint32_t(kCurrencyDefRva), {0x56, 0x48, 0x8B, 0x05, 0x58, 0xE8, 0x87, 0x07, 0x48, 0x85, 0xC0, 0x74}},
    {uint32_t(kForEachRva), {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0xF8, 0x00, 0x00, 0x00}},
    {uint32_t(kItemLookupRva), {0x56, 0x57, 0x66, 0x85, 0xD2, 0x74, 0x6D, 0x0F, 0xB7, 0xD2, 0xC1, 0xE2}},
    {uint32_t(kCopy16Rva), {0x48, 0x85, 0xC9, 0x74, 0x08, 0xC5, 0xF8, 0x10, 0x02, 0xC5, 0xF8, 0x11}},
    {uint32_t(kNoopRva), {0xC3, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC}},
    {uint32_t(kEntityFromHandleRva), {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0}},
};

const Sig kPaySigs[] = {
    {uint32_t(kPedEntityRva), {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x86, 0x8F, 0x1C, 0xFB, 0x48, 0x85}},
    {uint32_t(kInventoryCashRva), {0x48, 0x85, 0xC9, 0x74, 0x10, 0xBA, 0x83, 0x70, 0x40, 0x7C, 0x41, 0xB8}},
    {uint32_t(kPayRva), {0x4D, 0x85, 0xC9, 0x0F, 0x8F, 0xA7, 0x7E, 0xCC, 0x01, 0x8B, 0x05, 0x41}},
};

using PedEntityFn = uint64_t(__fastcall*)(const Ped* ref);
using InventoryCashFn = int64_t(__fastcall*)(uint64_t inventory);
using PayFn = void(__fastcall*)(uint64_t query, uint32_t* transaction, uint32_t item, int64_t amount, uint32_t reason, const uint8_t* flags);

struct Purse {
    uint64_t inventory = 0, storage = 0, query = 0;
    uint32_t id = 0;
};

using BalanceFn = int64_t(__fastcall*)();
using ReadyFn = uint32_t(__fastcall*)(uint32_t id, uint64_t storage);
using CurrencyDefFn = void*(__fastcall*)(uint32_t hash);
using ForEachFn = void(__fastcall*)(uint64_t owner, void* definition, void* callback);
using ItemLookupFn = uint64_t(__fastcall*)(uint64_t items, uint16_t count, uint32_t type, uint32_t variant);
using HudFn = void(__fastcall*)(int64_t total, int64_t cash, int64_t stash, int64_t bank);
using EntityFn = uint64_t(__fastcall*)(uint32_t handle);

struct alignas(16) Callback {
    void* payload[10];
    void* invoke;
    void* copy;
    void* destroy;
};
static_assert(offsetof(Callback, invoke) == 0x50, "callback layout");
static_assert(offsetof(Callback, destroy) == 0x60, "callback layout");

struct Scan {
    ItemLookupFn lookup;
    uint32_t count;
    uint64_t items[8];
};

uint64_t g_base = 0;
int g_state = 0;
int g_payState = 0;
bool g_faulted = false;
std::string g_why;

void vlog(const char* fmt, ...) {
    char line[400];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    char prefixed[420];
    snprintf(prefixed, sizeof prefixed, "wallet: %s", line);
    logLine(prefixed);
}

bool readable(uint64_t p, size_t n) {
    if (p < 0x10000 || p + n < p) return false;
    MEMORY_BASIC_INFORMATION mi;
    for (uint64_t q = p & ~0xFFFull; q < p + n; q += 0x1000)
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof(mi)) || mi.State != MEM_COMMIT ||
            (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(mi.Protect & 0xEE))
            return false;
    return true;
}

bool peek(uint64_t p, void* out, size_t n) {
    if (!readable(p, n)) return false;
    memcpy(out, reinterpret_cast<const void*>(p), n);
    return true;
}

bool check() {
    if (g_state) return g_state > 0;
    g_state = -1;
    g_base = reinterpret_cast<uint64_t>(getGameBase());
    uint32_t pe = 0, stamp = 0, size = 0;
    if (!g_base || !peek(g_base + 0x3C, &pe, 4) || pe < 0x40 || pe > 0x1000 || !peek(g_base + pe + 8, &stamp, 4) ||
        !peek(g_base + pe + 0x18 + 0x38, &size, 4)) {
        g_why = "the game image can't be read";
        return false;
    }
    if (stamp != 1794606036u || size != kImageSize) {
        g_why = "needs game build 1.0.2.1";
        return false;
    }
    for (const Sig& s : kSigs) {
        uint8_t now[12] = {};
        if (!peek(g_base + s.rva, now, 12) || memcmp(now, s.b, 12) != 0) {
            char line[128];
            snprintf(line, sizeof line, "locked: the bytes at RVA %08X don't match", s.rva);
            g_why = line;
            vlog("%s", line);
            return false;
        }
    }
    g_state = 1;
    vlog("bound (image %llX)", static_cast<unsigned long long>(g_base));
    return true;
}

bool guardedBalance(uint64_t rva, int64_t* out) {
    __try {
        *out = reinterpret_cast<BalanceFn>(g_base + rva)();
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool guardedHud(int64_t total, int64_t cash, int64_t stash, int64_t bank) {
    __try {
        reinterpret_cast<HudFn>(g_base + kHudRva)(total, cash, stash, bank);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool guardedPed(uint64_t* out) {
    *out = 0;
    __try {
        const uint64_t info = *reinterpret_cast<const uint64_t*>(g_base + kInfoRva);
        if (!info) return false;
        const uint32_t handle = *reinterpret_cast<const uint32_t*>(info + kPedHandleOff);
        if (!handle) return false;
        *out = reinterpret_cast<EntityFn>(g_base + kEntityFromHandleRva)(handle);
        return *out != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *out = 0;
        return false;
    }
}
uint32_t __fastcall collectItem(void* payload, uint64_t element, uint32_t variant) {
    Scan* scan = *static_cast<Scan**>(payload);
    const uint64_t list = *reinterpret_cast<const uint64_t*>(element + 0x08);
    const uint16_t count = *reinterpret_cast<const uint16_t*>(element + 0x10);
    const uint64_t item = scan->lookup(list, count, kMoneyItem, variant);
    if (item && scan->count < 8) scan->items[scan->count++] = item;
    return 1;
}
int guardedCollect(uint64_t ped, Scan* scan) {
    __try {
        const uint32_t id = *reinterpret_cast<const uint32_t*>(ped + 0x0C);
        const uint64_t storage = *reinterpret_cast<const uint64_t*>(ped + 0x10);
        if (!reinterpret_cast<ReadyFn>(g_base + kReadyRva)(id, storage)) return 1;
        void* def = reinterpret_cast<CurrencyDefFn>(g_base + kCurrencyDefRva)(kBucketHash);
        if (!def) return 2;
        Callback cb{};
        cb.payload[0] = scan;
        cb.invoke = reinterpret_cast<void*>(&collectItem);
        cb.copy = reinterpret_cast<void*>(g_base + kCopy16Rva);
        cb.destroy = reinterpret_cast<void*>(g_base + kNoopRva);
        reinterpret_cast<ForEachFn>(g_base + kForEachRva)(ped, def, &cb);
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 3;
    }
}

Result faulted(const char* where);
Result faulted(const char* where) {
    g_faulted = true;
    vlog("%s faulted; cash editing is off for this session", where);
    return Result::Faulted;
}

struct BankSnapshot {
    uint64_t player=0, address=0;
    int64_t first=0, total=0, stacks=0;
    unsigned count=0;
};
Result readBank(BankSnapshot& snapshot){
    if(g_faulted) return Result::Faulted;
    if(!check()) return Result::Unsupported;
    uint64_t ped = 0;
    if (!guardedPed(&ped)) return Result::NoPlayer;
    Scan scan{};
    scan.lookup = reinterpret_cast<ItemLookupFn>(g_base + kItemLookupRva);
    const int walked = guardedCollect(ped, &scan);
    if (walked == 3) return faulted("the inventory walk");
    if (walked != 0) return Result::NotReady;
    if (scan.count == 0) return Result::NoCashItem;

    int64_t q[8] = {};
    for (uint32_t k = 0; k < scan.count; ++k) {
        uint64_t def = 0;
        uint32_t type = 0;
        if (!peek(scan.items[k] + kDefOff, &def, 8) || !def || !peek(def + kDefHashOff, &type, 4) || type != kMoneyItem ||
            !peek(scan.items[k] + kQtyOff, &q[k], 8) || q[k] < 0 || q[k] > 1000000000000LL) {
            vlog("blocked: a cash item failed its checks (type %08X)", type);
            return Result::Invalid;
        }
    }
    int64_t sum=0,bank=0;
    for(uint32_t i=0;i<scan.count;i++) sum+=q[i];
    if(!guardedBalance(kBankRva,&bank)) return Result::NotReady;
    snapshot={ped,scan.items[0]+kQtyOff,q[0],bank,sum,scan.count};
    return Result::Ok;
}
void reportBank(const BankSnapshot& s){
    vlog("BuckMe read: first=%lld other=%lld aggregate=%lld stacks=%u",
      s.first,s.stacks-s.first,s.total,s.count);
}
#include "buckme.h"
Result deposit(int amount,bool (*prepare)(),void (*serviceFrame)(),int& credited){
    credited=0;
    if(amount<=0) return Result::Invalid;
    if(g_faulted || !check()) return Result::Unsupported;
    for(const auto& sig:kBankPaySigs){
        uint8_t bytes[12]{};
        if(!peek(g_base+sig.rva,bytes,12) || memcmp(bytes,sig.b,12)){
            vlog("BuckMe transaction unsupported at %08X",sig.rva);
            return Result::Unsupported;
        }
    }
    Purse p{};
    if(!guardedPed(&p.inventory)) return Result::NoPlayer;
    if(!peek(p.inventory+12,&p.id,4) || !peek(p.inventory+16,&p.storage,8) ||
       !peek(p.inventory+kQueryOff,&p.query,8) || !readable(p.query,8)) return Result::NotReady;
    int64_t before=0,fits=0;
    if(!guardedBalance(kBankRva,&before) || before<0) return Result::NotReady;
    if(before>=999999999) return Result::AtLimit;
    if(!prepare()) return Result::NotReady;
    int status=guardedBankPay(p,std::min<int64_t>(amount,999999999-before),&fits);
    vlog("BuckMe transaction before=%lld requested=%d fits=%lld status=%d",before,amount,fits,status);
    if(status==3) return faulted("BuckMe transaction");
    if(status==1) return Result::NotReady;
    if(status==2) return Result::Refused;
    if(status==4) return Result::AtLimit;
    if(status || fits<1 || fits>amount) return Result::Unconfirmed;
    const auto started=GetTickCount64();
    do {
        WAIT(0);
        serviceFrame();
        uint64_t current=0;
        int64_t after=0;
        if(!guardedPed(&current) || current!=p.inventory || !guardedBalance(kBankRva,&after)) return Result::Unconfirmed;
        if(after==before+fits){
            credited=int(fits);
            return Result::Ok;
        }
    } while(GetTickCount64()-started<3000);
    return Result::Unconfirmed;
}
}  // namespace wallet

// ============================================================================
// GTA VI's native HUD toast (type-11 toast following VISE's GameUI bridge).
// ============================================================================
#include "trophy.h"
namespace gameHud {

constexpr uint32_t kManagerRva = 0x01390610u;
constexpr uint32_t kPostRva = 0x01CA1CD0u;
constexpr uint32_t kAllocateRva = 0x04F97130u;
constexpr uint32_t kSetStringRva = 0x00C1B970u;
constexpr uint32_t kLockRva = 0x00004B40u;
constexpr uint32_t kUnlockRva = 0x04D9DAB0u;
constexpr uint32_t kToastCtorRva = 0x05A7A130u;
constexpr uint32_t kUiLockRva = 0x0AAD44E0u;
constexpr size_t kToastRecordSize = 0x68u;
constexpr size_t kToastTextOffset = 0x60u;

using ManagerFn = void* (__fastcall*)();
using PostFn = uint32_t (__fastcall*)(void*, uint32_t, void*);
using AllocateFn = void* (__fastcall*)(uint64_t);
using SetStringFn = void (__fastcall*)(void*, const char*);
using LockFn = void (__fastcall*)(void*);
using ToastCtorFn = void* (__fastcall*)(void*);

static uint64_t g_base = 0;
static int g_checked = 0;
static bool g_ready = false;
static bool g_faulted = false;

static bool matches(uint32_t rva, const uint8_t* bytes, const uint8_t* mask, size_t count) {
    uint8_t current[16] = {};
    if (count > sizeof current || !wallet::peek(g_base + rva, current, count)) return false;
    for (size_t i = 0; i < count; ++i)
        if (mask[i] && current[i] != bytes[i]) return false;
    return true;
}

static bool bind() {
    if (g_checked) return g_ready;
    g_checked = 1;
    g_base = reinterpret_cast<uint64_t>(getGameBase());
    uint32_t pe = 0, stamp = 0, imageSize = 0;
    if (!g_base || !wallet::peek(g_base + 0x3C, &pe, sizeof pe) || pe < 0x40 || pe > 0x1000 ||
        !wallet::peek(g_base + pe + 8, &stamp, sizeof stamp) ||
        !wallet::peek(g_base + pe + 0x18 + 0x38, &imageSize, sizeof imageSize) ||
        stamp != 1794606036u || imageSize != wallet::kImageSize ||
        kUiLockRva >= imageSize || kUiLockRva + sizeof(uint64_t) > imageSize) {
        logLine("Rampages HUD: unsupported game image; native toast disabled");
        return false;
    }

    static const uint8_t manager[] = {0x48,0x8B,0x05,0,0,0,0,0xC3};
    static const uint8_t managerMask[] = {1,1,1,0,0,0,0,1};
    static const uint8_t post[] = {0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x38,0x4C,0x89,0xC6,0x45,0x8B,0x40,0x34};
    static const uint8_t postMask[] = {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
    static const uint8_t alloc[] = {0xBA,0x10,0x00,0x00,0x00,0xE9};
    static const uint8_t allocMask[] = {1,1,1,1,1,1};
    static const uint8_t setString[] = {0x56,0x57,0x48,0x83,0xEC,0x28,0x48,0x89,0xCE,0x48,0x89,0xD1,0xBA,0xFF,0xFF,0xFF};
    static const uint8_t setStringMask[] = {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
    static const uint8_t lock[] = {0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x28,0x8B,0x69,0x1C};
    static const uint8_t lockMask[] = {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
    static const uint8_t unlock[] = {0x48,0x8B,0x01,0xFF,0x49,0x10,0x75,0x2A,0x49,0xB8,0,0,0,0,0xFF,0xFF};
    static const uint8_t unlockMask[] = {1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1};
    static const uint8_t ctor[] = {0x56,0x48,0x83,0xEC,0x20,0xBA,0x0B,0,0,0,0x48,0x89,0xCE,0xE8};
    static const uint8_t ctorMask[] = {1,1,1,1,1,1,1,1,1,1,1,1,1,1};
    g_ready = matches(kManagerRva, manager, managerMask, sizeof manager) &&
              matches(kPostRva, post, postMask, sizeof post) &&
              matches(kAllocateRva, alloc, allocMask, sizeof alloc) &&
              matches(kSetStringRva, setString, setStringMask, sizeof setString) &&
              matches(kLockRva, lock, lockMask, sizeof lock) &&
              matches(kUnlockRva, unlock, unlockMask, sizeof unlock) &&
              matches(kToastCtorRva, ctor, ctorMask, sizeof ctor);
    if (!g_ready) logLine("Rampages HUD: 1.0.2.1 HUD signature mismatch; native toast disabled");
    else logLine("Rampages HUD: bound to the game's native toast UI");
    return g_ready;
}

static bool postToast(const char* text, float seconds) {
    if (g_faulted || !bind() || !text || !text[0]) return false;
    void* uiLock = reinterpret_cast<void*>(g_base + kUiLockRva);
    void* manager = nullptr;
    void* record = nullptr;
    volatile LONG locked = 0;
    volatile LONG posted = 0;
    __try {
        reinterpret_cast<LockFn>(g_base + kLockRva)(uiLock);
        locked = 1;
        manager = reinterpret_cast<ManagerFn>(g_base + kManagerRva)();
        if (manager) {
            record = reinterpret_cast<AllocateFn>(g_base + kAllocateRva)(kToastRecordSize);
            if (record) {
                reinterpret_cast<ToastCtorFn>(g_base + kToastCtorRva)(record);
                *reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(record) + 0x34) = 0x68;
                *reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(record) + 0x38) = 0;
                *reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(record) + 0x3C) = 0;
                *reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(record) + 0x40) = 0;
                *reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(record) + 0x48) = 11;
                *reinterpret_cast<float*>(static_cast<uint8_t*>(record) + 0x4C) = seconds;
                reinterpret_cast<SetStringFn>(g_base + kSetStringRva)(
                    static_cast<uint8_t*>(record) + kToastTextOffset, text);
                posted = reinterpret_cast<PostFn>(g_base + kPostRva)(manager, 11, record) != 0;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_faulted = true;
        logLine("Rampages HUD: native toast faulted; disabled for this session");
    }
    if (locked) {
        __try {
            reinterpret_cast<LockFn>(g_base + kUnlockRva)(uiLock);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            g_faulted = true;
            logLine("Rampages HUD: native toast unlock faulted; disabled for this session");
        }
    }
    return posted != 0 && !g_faulted;
}

// Custom map blip display name — uses the exact 4 engine helpers invoked by
// SET_BLIP_NAME_TO_PLAYER_NAME (0x044C2970) and 0x6D506409F43F5177 (0x044BC6E0)
// in Xbox Series build 1.0.2.1 under the same UI lock.
constexpr uint32_t kLookupBlipRva   = 0x015446D0u;
constexpr uint32_t kMakeLabelRva    = 0x0375E010u;
constexpr uint32_t kSetBlipLabelRva = 0x00C1B770u;
constexpr uint32_t kDestroyLabelRva = 0x00C1B950u;

using LookupBlipFn   = void* (__fastcall*)(int);
using MakeLabelFn    = void* (__fastcall*)(void*, const char*, uint8_t);
using SetBlipLabelFn = void  (__fastcall*)(void*, void*);
using DestroyLabelFn = void  (__fastcall*)(void*);

static int  g_blipNameChecked = 0;
static bool g_blipNameReady   = false;
static bool g_blipNameFaulted = false;

static bool bindBlipName() {
    if (g_blipNameChecked) return g_blipNameReady;
    g_blipNameChecked = 1;
    if (!bind()) return false;
    static const uint8_t lookup[]  = {0x56,0x48,0x83,0xEC,0x20,0x89,0xCE,0xE8,0x64,0x44,0x98,0x03};
    static const uint8_t make[]    = {0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x28,0x48,0x89,0xD6};
    static const uint8_t setLbl[]  = {0x56,0x57,0x53,0x48,0x83,0xEC,0x20,0x8A,0x81,0x4B,0x01,0x00};
    static const uint8_t destroy[] = {0x56,0x48,0x83,0xEC,0x20,0x31,0xD2,0x48,0x89,0xCE,0xE8,0x11};
    static const uint8_t all12[]   = {1,1,1,1,1,1,1,1,1,1,1,1};
    g_blipNameReady = matches(kLookupBlipRva, lookup, all12, 12) &&
                      matches(kMakeLabelRva, make, all12, 12) &&
                      matches(kSetBlipLabelRva, setLbl, all12, 12) &&
                      matches(kDestroyLabelRva, destroy, all12, 12);
    logLine(g_blipNameReady ? "Rampages HUD: bound blip label setter"
                            : "Rampages HUD: blip label signature mismatch; keeping default blip name");
    return g_blipNameReady;
}

static bool setBlipName(int blipId, const char* text) {
    if (!blipId || !text || !text[0] || g_blipNameFaulted || !bindBlipName()) return false;
    void* uiLock = reinterpret_cast<void*>(g_base + kUiLockRva);
    volatile LONG locked = 0;
    volatile LONG ok = 0;
    __try {
        reinterpret_cast<LockFn>(g_base + kLockRva)(uiLock);
        locked = 1;
        void* blipObj = reinterpret_cast<LookupBlipFn>(g_base + kLookupBlipRva)(blipId);
        if (blipObj) {
            alignas(16) uint8_t label[0x20] = {};
            reinterpret_cast<MakeLabelFn>(g_base + kMakeLabelRva)(label, text, 1);
            reinterpret_cast<SetBlipLabelFn>(g_base + kSetBlipLabelRva)(blipObj, label);
            reinterpret_cast<DestroyLabelFn>(g_base + kDestroyLabelRva)(label);
            ok = 1;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_blipNameFaulted = true;
        logLine("Rampages HUD: blip label setter faulted; disabled for this session");
    }
    if (locked) {
        __try {
            reinterpret_cast<LockFn>(g_base + kUnlockRva)(uiLock);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            g_blipNameFaulted = true;
            logLine("Rampages HUD: blip label unlock faulted; disabled for this session");
        }
    }
    return ok != 0 && !g_blipNameFaulted;
}

// Scope changes to a single newly created trophy under the same UI lock as its label.
// Require a layout color change at a verified key or a calibrated palette field.
static bool trophyColor(int id,trophy::Snapshot& before,bool apply,trophy::Tint tint={}){
 if(!id || g_blipNameFaulted || !bindBlipName()) return false;
 void* uiLock=reinterpret_cast<void*>(g_base+kUiLockRva);
 volatile LONG locked=0,ok=0;
 __try{
   reinterpret_cast<LockFn>(g_base+kLockRva)(uiLock);
   locked=1;
   auto obj=reinterpret_cast<LookupBlipFn>(g_base+kLookupBlipRva)(id);
   if(obj){
     if(!apply){memcpy(&before,obj,sizeof before);ok=1;}
     else{
       trophy::Snapshot styled{};
       memcpy(&styled,obj,sizeof styled);
       int slot=trophy::colorSlot(before,styled);
       if(slot>=0) tint={slot,~0u,trophy::yellow};
       else if(tint.index>=0 && tint.index<trophy::words &&
               ((before.data[tint.index]^styled.data[tint.index])&tint.mask)) slot=tint.index;
       if(slot>=0){
         auto field=static_cast<volatile LONG*>(obj)+slot;
         auto current=styled.data[slot];
         auto desired=(current&~tint.mask)|tint.value;
         ok=InterlockedCompareExchange(field,LONG(desired),LONG(current))==LONG(current);
       }
     }
   }
 }__except(EXCEPTION_EXECUTE_HANDLER){ok=0;}
 if(locked){
   __try{reinterpret_cast<LockFn>(g_base+kUnlockRva)(uiLock);}
   __except(EXCEPTION_EXECUTE_HANDLER){ok=0;}
 }
 return ok!=0;
}
}  // namespace gameHud
static constexpr uint32_t kUnarmedSpec = 0x5595784Fu;    // verified Unarmed weapon hash in GTA VI 1.0.2.1
// This makes the marker participate in the map's Activity styling/filter. The
// pause-map Activities list is populated by UiMapDataProvider and is separate;
// blip styles and labels alone do not register a row or a new category there.
static constexpr uint32_t kVenueBlipStyle = 0xD369C67Cu;
static std::string pluginPath(const char* file) {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(g_self, path, MAX_PATH);
    std::string dir(path);
    const size_t slash = dir.find_last_of("\\/");
    if (slash != std::string::npos) dir.resize(slash + 1);
    return dir + file;
}
static void deleteEntity(Entity& e) {
    if (!e.valid()) return;
    if (DOES_ENTITY_EXIST(e)) {
        SET_ENTITY_AS_MISSION_ENTITY(e, TRUE, TRUE);
        Entity ref = e;
        if (IS_ENTITY_A_PED(ref))
            DELETE_PED(reinterpret_cast<Any>(&ref));
        else
            DELETE_ENTITY(reinterpret_cast<Any>(&ref));
    }
    e = Entity{};
}
static bool groundZAt(float x, float y, float* z, float fromZ=1000.f) {
    static const bool supported = nativeExists(0x9CE61954D5D63565ull);  // GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD
    if (!supported) return false;
    alignas(16) float found[4] = {};
    alignas(16) float normal[4] = {};
    Vector3 at;
    at.x = x;
    at.y = y;
    at.z = fromZ;
    if (GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(at, reinterpret_cast<Any>(found), reinterpret_cast<Any>(normal)) == FALSE)
        return false;
    *z = found[0];
    return std::isfinite(*z);
}
static uint32_t currentWeapon(const Ped& p) {
    alignas(16) uint64_t out[2] = {};
    GET_CURRENT_PED_WEAPON(p, reinterpret_cast<Any>(out), 0, FALSE);
    return static_cast<uint32_t>(out[0]);
}
static void dropAndDeleteWeapon(const Ped& p) {
    Entity dropped = MAKE_PED_DROP_WEAPON(p, TRUE, 0, FALSE, FALSE);
    if (dropped.valid()) deleteEntity(dropped);
}

#include "model.h"




#include "config.h"
#include <windows.h>
#include <cstdio>
#include <cstdarg>
#include <mutex>
#include <deque>
#include <string>

Config g_cfg;
std::wstring g_dir;

static std::wstring ini() { return g_dir + L"EldenFree.ini"; }

static int geti(const wchar_t* s, const wchar_t* k, int d) {
    wchar_t buf[64];
    GetPrivateProfileStringW(s, k, L"", buf, 64, ini().c_str());
    if (!buf[0]) return d;
    return (int)wcstol(buf, nullptr, 0);
}
static float getf(const wchar_t* s, const wchar_t* k, float d) {
    wchar_t buf[64];
    GetPrivateProfileStringW(s, k, L"", buf, 64, ini().c_str());
    if (!buf[0]) return d;
    return (float)_wtof(buf);
}
static std::string gets(const wchar_t* s, const wchar_t* k) {
    wchar_t buf[2048];
    GetPrivateProfileStringW(s, k, L"", buf, 2048, ini().c_str());
    std::string r;
    for (wchar_t* p = buf; *p; ++p) r += (char)*p;
    return r;
}
static void puts_(const wchar_t* s, const wchar_t* k, const std::string& v) {
    std::wstring w(v.begin(), v.end());
    WritePrivateProfileStringW(s, k, w.c_str(), ini().c_str());
}
static void puti(const wchar_t* s, const wchar_t* k, int v, bool hex = false) {
    wchar_t buf[64];
    if (hex) swprintf(buf, 64, v < 0 ? L"-0x%X" : L"0x%X", v < 0 ? -v : v);
    else swprintf(buf, 64, L"%d", v);
    WritePrivateProfileStringW(s, k, buf, ini().c_str());
}
static void putf(const wchar_t* s, const wchar_t* k, float v) {
    wchar_t buf[64];
    swprintf(buf, 64, L"%.2f", v);
    WritePrivateProfileStringW(s, k, buf, ini().c_str());
}

void cfg_load() {
    Config& c = g_cfg;
    c.toggleKey = geti(L"General", L"ToggleKey", c.toggleKey);
    c.greyollRespawn = geti(L"Boss", L"GreyollRespawn", c.greyollRespawn);
    c.respawnDelay = getf(L"Boss", L"RespawnDelay", c.respawnDelay);
    c.torrentSpeed = geti(L"Torrent", L"Enabled", c.torrentSpeed);
    c.torrentMult = getf(L"Torrent", L"Speed", c.torrentMult);
    c.noFallDamage = geti(L"Player", L"NoFallDamage", c.noFallDamage);
    c.fallSpeed = getf(L"Player", L"FallSpeed", c.fallSpeed);
    c.keepRunes = geti(L"Player", L"KeepRunes", c.keepRunes);
    c.mapCombat = geti(L"World", L"MapInCombat", c.mapCombat);
    c.rideAnywhere = geti(L"World", L"RideAnywhere", c.rideAnywhere);
    c.rideGuard = geti(L"World", L"RideGuardV2", c.rideGuard);
    c.dungeonWarp = geti(L"World", L"DungeonWarp", c.dungeonWarp);
    c.torrentInfJump = geti(L"Torrent", L"InfiniteJump", c.torrentInfJump);
    c.torrentAirJump = geti(L"Torrent", L"JumpWhileFalling", c.torrentAirJump);
    c.jumpKey = geti(L"Torrent", L"JumpKey", c.jumpKey);
    c.pauseUi = gets(L"General", L"PauseMenuUi");
    c.flySpeed = getf(L"Torrent", L"FlySpeed", c.flySpeed);
    c.fastCast = geti(L"Player", L"FastCast", c.fastCast);
    c.castSpeed = getf(L"Player", L"CastSpeed", c.castSpeed);
    c.weightMult = getf(L"Plus", L"EquipLoadMult", c.weightMult);
    c.flailSpin = geti(L"Plus", L"FlailSpin", c.flailSpin);
    c.flailMult = getf(L"Plus", L"FlailSpinMult", c.flailMult);
    if (c.flailMult < 1.f) c.flailMult = 1.f;
    if (c.flailMult > 20.f) c.flailMult = 20.f;
    c.flailAnims = gets(L"Plus", L"FlailSpinAnimsV3");
    c.castAnims = gets(L"Player", L"CastSpellAnimsV3");
    c.castAnimsNo = gets(L"Player", L"CastSpellAnimsAttack");
    c.aowBuff = gets(L"Player", L"AshOfWarBuffAnimsV6");
    c.freeAshDupe = geti(L"Menus", L"FreeAshDupe", c.freeAshDupe);
    c.buildStats = geti(L"Builds", L"RestoreStats", c.buildStats);
    c.fastSprint = geti(L"Player", L"StickSprint", c.fastSprint);
    c.sprintMult = getf(L"Player", L"StickSprintMultV2", c.sprintMult);
    c.uiClassic = geti(L"UI", L"Classic", c.uiClassic);
    c.uiAccent[0] = getf(L"UI", L"AccentR", c.uiAccent[0]);
    c.uiAccent[1] = getf(L"UI", L"AccentG", c.uiAccent[1]);
    c.uiAccent[2] = getf(L"UI", L"AccentB", c.uiAccent[2]);
    c.uiBgAlpha = getf(L"UI", L"BgAlpha", c.uiBgAlpha);
    c.uiRound = getf(L"UI", L"Rounding", c.uiRound);
    c.uiScale = getf(L"UI", L"Scale", c.uiScale);
    c.uiTint = getf(L"UI", L"Tint", c.uiTint);
    c.lookOn = geti(L"Cosmetic", L"Enabled", c.lookOn);
    c.cosDist = getf(L"Cosmetic", L"CamDist", c.cosDist);
    c.look[0] = (uint32_t)geti(L"Cosmetic", L"Head", 0);
    c.look[1] = (uint32_t)geti(L"Cosmetic", L"Chest", 0);
    c.look[2] = (uint32_t)geti(L"Cosmetic", L"Arms", 0);
    c.look[3] = (uint32_t)geti(L"Cosmetic", L"Legs", 0);
    c.aowNo = gets(L"Player", L"AshOfWarAttackAnimsV5");
    c.jumpFlags = gets(L"Torrent", L"DoubleJumpFlags");
    c.fallVelField = gets(L"Torrent", L"FallVelocityField");
    c.jumpHeight = getf(L"Torrent", L"JumpHeight", c.jumpHeight);
    c.jumpHeightOn = geti(L"Torrent", L"JumpHeightOn", c.jumpHeight > 1.001f);
    c.torrentFly = geti(L"Torrent", L"Fly", c.torrentFly);
    c.graceMenu = geti(L"World", L"GraceMenuButtonsExperimental", c.graceMenu);
    c.offTimeActMod = geti(L"Offsets", L"TimeActModule", c.offTimeActMod);
    c.offPgdFp = geti(L"Offsets", L"PgdFp", c.offPgdFp);
    c.offStateInfo = geti(L"Offsets", L"SpEffectStateInfo", c.offStateInfo);
    c.offPlayerIns = geti(L"Offsets", L"PlayerIns", c.offPlayerIns);
    c.offPgd = geti(L"Offsets", L"PlayerGameData", c.offPgd);
    c.offHpPgd = geti(L"Offsets", L"PgdHp", c.offHpPgd);
    c.offRunes = geti(L"Offsets", L"Runes", c.offRunes);
    c.offModules = geti(L"Offsets", L"ChrModules", c.offModules);
    c.offDataMod = geti(L"Offsets", L"DataModule", c.offDataMod);
    c.offPhysMod = geti(L"Offsets", L"PhysicsModule", c.offPhysMod);
    c.offHp = geti(L"Offsets", L"Hp", c.offHp);
    c.offMaxHp = geti(L"Offsets", L"MaxHp", c.offMaxHp);
    c.offPos = geti(L"Offsets", L"Position", c.offPos);
    c.offBehaviorMod = geti(L"Offsets", L"BehaviorModule", c.offBehaviorMod);
    c.offAnimSpeed = geti(L"Offsets", L"AnimSpeed", c.offAnimSpeed);
    c.offFallMod = geti(L"Offsets", L"FallModule", c.offFallMod);
    c.offFallTimer = geti(L"Offsets", L"FallTimer", c.offFallTimer);
    c.offMaterialMod = geti(L"Offsets", L"MaterialModule", c.offMaterialMod);
    c.offMaterialNoFall = geti(L"Offsets", L"MaterialNoFallDamage", c.offMaterialNoFall);
    c.offRideMod = geti(L"Offsets", L"RideModule", c.offRideMod);
    c.offRideLastMounted = geti(L"Offsets", L"RideLastMounted", c.offRideLastMounted);
    c.offRideMounted = geti(L"Offsets", L"RideMounted", c.offRideMounted);
    c.offRideFallHeight = geti(L"Offsets", L"RideFallHeight", c.offRideFallHeight);
    c.offChrFlags = geti(L"Offsets", L"ChrFlags", c.offChrFlags);
    c.offChrId = geti(L"Offsets", L"ChrId", c.offChrId);
    c.offPhysFalling = geti(L"Offsets", L"PhysicsFalling", c.offPhysFalling);
    c.offSummonSet = geti(L"Offsets", L"SummonBuddySet", c.offSummonSet);
    c.itemGibDelta = geti(L"Offsets", L"ItemGibDelta", c.itemGibDelta);
    if (c.torrentMult < 1.f) c.torrentMult = 1.f;
    if (c.torrentMult > 3.f) c.torrentMult = 3.f;
}

void cfg_save() {
    const Config& c = g_cfg;
    puti(L"General", L"ToggleKey", c.toggleKey, true);
    puti(L"Boss", L"GreyollRespawn", c.greyollRespawn);
    putf(L"Boss", L"RespawnDelay", c.respawnDelay);
    puti(L"Torrent", L"Enabled", c.torrentSpeed);
    putf(L"Torrent", L"Speed", c.torrentMult);
    puti(L"Player", L"NoFallDamage", c.noFallDamage);
    putf(L"Player", L"FallSpeed", c.fallSpeed);
    puti(L"Player", L"KeepRunes", c.keepRunes);
    puti(L"World", L"MapInCombat", c.mapCombat);
    puti(L"World", L"RideAnywhere", c.rideAnywhere);
    puti(L"World", L"RideGuardV2", c.rideGuard);
    puti(L"World", L"DungeonWarp", c.dungeonWarp);
    puti(L"Torrent", L"InfiniteJump", c.torrentInfJump);
    puti(L"Torrent", L"JumpWhileFalling", c.torrentAirJump);
    puti(L"Torrent", L"JumpKey", c.jumpKey, true);
    puts_(L"General", L"PauseMenuUi", c.pauseUi);
    putf(L"Torrent", L"FlySpeed", c.flySpeed);
    puti(L"Player", L"FastCast", c.fastCast);
    putf(L"Player", L"CastSpeed", c.castSpeed);
    putf(L"Plus", L"EquipLoadMult", c.weightMult);
    puti(L"Plus", L"FlailSpin", c.flailSpin);
    putf(L"Plus", L"FlailSpinMult", c.flailMult);
    puts_(L"Plus", L"FlailSpinAnimsV3", c.flailAnims);
    puts_(L"Player", L"CastSpellAnimsV3", c.castAnims);
    puts_(L"Player", L"CastSpellAnimsAttack", c.castAnimsNo);
    puts_(L"Player", L"AshOfWarBuffAnimsV6", c.aowBuff);
    puti(L"Menus", L"FreeAshDupe", c.freeAshDupe);
    puti(L"Builds", L"RestoreStats", c.buildStats);
    puti(L"Player", L"StickSprint", c.fastSprint);
    putf(L"Player", L"StickSprintMultV2", c.sprintMult);
    puti(L"UI", L"Classic", c.uiClassic);
    putf(L"UI", L"AccentR", c.uiAccent[0]);
    putf(L"UI", L"AccentG", c.uiAccent[1]);
    putf(L"UI", L"AccentB", c.uiAccent[2]);
    putf(L"UI", L"BgAlpha", c.uiBgAlpha);
    putf(L"UI", L"Rounding", c.uiRound);
    putf(L"UI", L"Scale", c.uiScale);
    putf(L"UI", L"Tint", c.uiTint);
    puti(L"Cosmetic", L"Enabled", c.lookOn);
    putf(L"Cosmetic", L"CamDist", c.cosDist);
    puti(L"Cosmetic", L"Head", (int)c.look[0]);
    puti(L"Cosmetic", L"Chest", (int)c.look[1]);
    puti(L"Cosmetic", L"Arms", (int)c.look[2]);
    puti(L"Cosmetic", L"Legs", (int)c.look[3]);
    puts_(L"Player", L"AshOfWarAttackAnimsV5", c.aowNo);
    puts_(L"Torrent", L"DoubleJumpFlags", c.jumpFlags);
    puts_(L"Torrent", L"FallVelocityField", c.fallVelField);
    putf(L"Torrent", L"JumpHeight", c.jumpHeight);
    puti(L"Torrent", L"JumpHeightOn", c.jumpHeightOn);
    puti(L"Torrent", L"Fly", c.torrentFly);
    puti(L"World", L"GraceMenuButtonsExperimental", c.graceMenu);
    puti(L"Offsets", L"TimeActModule", c.offTimeActMod, true);
    puti(L"Offsets", L"PgdFp", c.offPgdFp, true);
    puti(L"Offsets", L"SpEffectStateInfo", c.offStateInfo, true);
    puti(L"Offsets", L"PlayerIns", c.offPlayerIns, true);
    puti(L"Offsets", L"PlayerGameData", c.offPgd, true);
    puti(L"Offsets", L"PgdHp", c.offHpPgd, true);
    puti(L"Offsets", L"Runes", c.offRunes, true);
    puti(L"Offsets", L"ChrModules", c.offModules, true);
    puti(L"Offsets", L"DataModule", c.offDataMod, true);
    puti(L"Offsets", L"PhysicsModule", c.offPhysMod, true);
    puti(L"Offsets", L"Hp", c.offHp, true);
    puti(L"Offsets", L"MaxHp", c.offMaxHp, true);
    puti(L"Offsets", L"Position", c.offPos, true);
    puti(L"Offsets", L"BehaviorModule", c.offBehaviorMod, true);
    puti(L"Offsets", L"AnimSpeed", c.offAnimSpeed, true);
    puti(L"Offsets", L"FallModule", c.offFallMod, true);
    puti(L"Offsets", L"FallTimer", c.offFallTimer, true);
    puti(L"Offsets", L"MaterialModule", c.offMaterialMod, true);
    puti(L"Offsets", L"MaterialNoFallDamage", c.offMaterialNoFall, true);
    puti(L"Offsets", L"RideModule", c.offRideMod, true);
    puti(L"Offsets", L"RideLastMounted", c.offRideLastMounted, true);
    puti(L"Offsets", L"RideMounted", c.offRideMounted, true);
    puti(L"Offsets", L"RideFallHeight", c.offRideFallHeight, true);
    puti(L"Offsets", L"ChrFlags", c.offChrFlags, true);
    puti(L"Offsets", L"ChrId", c.offChrId, true);
    puti(L"Offsets", L"PhysicsFalling", c.offPhysFalling, true);
    puti(L"Offsets", L"SummonBuddySet", c.offSummonSet, true);
    puti(L"Offsets", L"ItemGibDelta", c.itemGibDelta, true);
}

static std::mutex s_logm;
static std::deque<std::string> s_tail;

std::vector<std::string> log_tail() {
    std::lock_guard<std::mutex> lk(s_logm);
    return std::vector<std::string>(s_tail.begin(), s_tail.end());
}

void elog(const char* fmt, ...) {
    std::lock_guard<std::mutex> lk(s_logm);
    char line[1024];
    SYSTEMTIME st;
    GetLocalTime(&st);
    int n = snprintf(line, sizeof(line), "[%02d:%02d:%02d] ", st.wHour, st.wMinute, st.wSecond);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line + n, sizeof(line) - n, fmt, ap);
    va_end(ap);
    s_tail.push_back(line);
    while (s_tail.size() > 400) s_tail.pop_front();
    FILE* f = _wfopen((g_dir + L"EldenFree.log").c_str(), L"a");
    if (!f) return;
    fputs(line, f);
    fputc('\n', f);
    fclose(f);
}

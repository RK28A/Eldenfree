#pragma once
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace feat {

constexpr uint32_t GREYOLL_FLAG = 1050400800;

enum class Act { ResetGreyoll, UnlockMap, UnlockGraces, UnlockBells, DupWeapon, RefreshInv, SaveCfg, OpenMenu, ResetCast, ResetJump, MapBase, MapDlc, GracesBase, GracesDlc, GiveBloodboil, ResetFlail, BuildSave, BuildLoad, BuildDelete, GiveStones, GiveBells, GiveRemembrances, FixBell, GiveAsh, GiveAllAshes, GiveItem, GiveAllKind, GiveDumpling };

struct Status {
    bool menus = false;
    bool pMap = false, pRide = false, pJump = false, pAir = false, warpOk = false;
    bool pRide2 = false, pRide3 = false, rideGuard = false;
    int dupeRows = -1;
    int malenia = -1;
    int giveLeft = 0;
    bool sprintLock = false, sprintFast = false;
    int dumpling = -2;
    std::string dumplingName;
    bool buildsReady = false, buildBusy = false;
    bool dupeFree = false;
    uint32_t gemR = 0, gemL = 0;
    int rideGuardHits = 0;
    int castLearned = 0;
    bool casting = false;
    bool esd = false;
    bool warp = false;
    int jumpLearned = 0;
    bool flying = false;
    bool fallVelLearned = false;
    bool pauseLearned = false;
    bool mapBase = false, mapDlc = false, gracesBase = false, gracesDlc = false;
    int deaths = -1;
    float equipLoad = 0, equipLoadBase = 0;
    bool flailHeld = false, flailActive = false;
    int flailLearned = 0;
    std::string rightWeapon;
    int castAttack = 0;
    bool core = false, params = false, player = false, itemGib = false, names = false, flags = false;
    int playerOff = -1;
    size_t paramCount = 0;
    bool torrentFound = false, mounted = false;
    float torrentBase = 0.f;
    float torrentMult = 1.f;
    int greyoll = -1;
    uint32_t runes = 0;
    bool fallProtect = false;
    bool runesPending = false;
    uint32_t runesSaved = 0;
    std::string msg;
    double msgTime = 0;
};

struct WeaponRow {
    uint32_t id;
    int count;
    std::string name;
};

extern std::atomic<bool> g_menuOpen;
extern std::atomic<bool> g_wantWeapons;
extern std::atomic<bool> g_gameMenu;
extern std::atomic<bool> g_fromGameMenu;
extern std::atomic<double> g_cosPreviewT;
extern std::atomic<float> g_cosYaw;

void start();
void frame_hook();
void build_save(const std::string& name, int overwrite);
void post(Act a, uint32_t arg = 0);
Status status();
std::vector<WeaponRow> weapons();
double now();

struct GameMenu {
    const char* label;
    const char* group;
    int event;
    std::vector<int> args;
};
const std::vector<GameMenu>& game_menus();

struct BellFamily {
    std::string label;
    bool dlc = false;
    std::vector<uint32_t> ids;
};
std::vector<BellFamily> bell_families();

struct AshEntry {
    uint32_t id;
    std::string name;
    bool dlc;
};
std::vector<AshEntry> ashes();
std::vector<AshEntry> give_list(int kind);

}

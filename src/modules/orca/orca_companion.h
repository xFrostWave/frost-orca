#pragma once

#include "orca_core.h"

#if defined(ORCA_CORE_AVAILABLE) && defined(BUTTONS_IDF_COMPONENT)
#define ORCA_COMPANION_AVAILABLE

class tft_sprite;
namespace frostUI { struct MascotPose; }
namespace orcaCompanion {

struct StateV1 {
    uint32_t magic;
    uint16_t version;
    uint16_t size;
    uint32_t sequence;
    uint32_t totalXP;
    uint16_t unlockedSkins;
    uint8_t level;
    uint8_t activeSkin;
    uint32_t crc32;
};
static_assert(sizeof(StateV1) == 24, "Companion storage layout changed");

const StateV1 &state();
bool save(const StateV1 &value);

constexpr uint8_t maxLevel = 20;
constexpr uint32_t levelStartXP(uint8_t level) { return 25u * level * (level - 1u); }

struct ArcadeReward {
    uint32_t xpGained;
    uint32_t newTotalXP;
    uint8_t oldLevel;
    uint8_t newLevel;
    bool leveledUp;
    bool newSkinUnlocked;
    bool saveFailed;
};

// Pure estimate against the saved state captured before a run, without NVS access.
ArcadeReward previewArcadeXP(const StateV1 &before, uint32_t score, bool newBest);
const char *skinNameAtLevel(uint8_t level);
// Call once at game over, never on a redraw, retry selection or abandoned run.
ArcadeReward awardArcadeXP(uint32_t score, bool newBest);

// The input task requests idle display. Only the foreground menu paints it.
bool claimLegacySaver();
void releaseLegacySaver();
bool consumeWakeGesture(bool pending, bool buttonsIdle);
bool bootSkipRequested();
bool acquireArcade();
void releaseArcade();

class MenuSession {
    bool owned = false;

public:
    explicit MenuSession(bool eligible);
    ~MenuSession() { leave(); }
    void leave();
    bool showIfRequested(bool manual = false);
};

enum class Mood : uint8_t { Neutral, Powered, Energetic, Calm, Tired, Sleepy };
enum Costume : uint8_t { Albino, Arctic, Aurora, Abyss, Neon, Golden, Eclipse, CostumeCount };
struct CostumeInfo {
    uint8_t level;
    const char *name;
};
extern const CostumeInfo skins[CostumeCount];
// Non-owning view of the renderer's PROGMEM rows. Dots are transparent.
struct CostumeArt {
    const uint16_t *palette;
    const char *rows;
    uint8_t width, height, trail;
};
CostumeArt costumeArt(uint8_t skin);
enum class Feedback : uint8_t { None, Equipped, AlreadyActive, Locked, SaveFailed };
void showSelector();
void beginSelector();
void drawDashboardMascot(tft_sprite &g, int x, int y, int w, int h, uint32_t ms, uint8_t skin,
                         const frostUI::MascotPose &pose);
const char *moodName(Mood mood);

void beginScene(uint8_t skin = Albino);
constexpr uint32_t wakeFrames = 7, wakeFrameMs = 20;
void drawWakeFrame(uint32_t step);
} // namespace orcaCompanion
#endif

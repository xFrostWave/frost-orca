#include "arcade_render.h"
#include "arcade_input.h"

namespace arcade {
// Ust kosede ince EXIT dolum cubugu: GPIO 0 > 500 ms basili tutulunca gorunur, 2000 ms'de dolar
void ogDrawExitBar(tft_sprite &g, uint32_t heldMs, uint16_t pri) {
    if (heldMs < OG_EXIT_SHOW_MS) return;
    uint32_t span = OG_EXIT_HOLD_MS - OG_EXIT_SHOW_MS;
    uint32_t p = heldMs - OG_EXIT_SHOW_MS;
    if (p > span) p = span;
    int w = (int)((p * 86U) / span);
    g.drawRect(4, 0, 90, 4, TFT_WHITE);
    g.fillRect(5, 1, 88, 2, TFT_BLACK);
    if (w > 0) g.fillRect(5, 1, w, 2, pri);
    g.setTextDatum(TL_DATUM);
    g.setTextSize(1);
    g.setTextColor(TFT_WHITE);
    g.drawString("EXIT", 97, 0);
}

#ifdef ORCA_COMPANION_AVAILABLE
static uint32_t ogXPBar(tft_sprite &g, const orcaCompanion::ArcadeReward &r, int x, int y, int w, uint16_t pri) {
    const bool maxed = r.newLevel == orcaCompanion::maxLevel;
    const uint32_t start = orcaCompanion::levelStartXP(r.newLevel);
    const uint32_t end = maxed ? start : orcaCompanion::levelStartXP(r.newLevel + 1);
    const int filled = maxed ? w : int((r.newTotalXP - start) * w / (end - start));
    g.fillRect(x, y, w, 4, ogDim(pri, 2));
    if (filled) g.fillRect(x, y, filled, 4, pri);
    return end;
}

// One snapshot per run. A preview never changes the checkpoint or the best score.
void OgArcadeHud::draw(tft_sprite &g, uint32_t now, const RunResult &run, uint32_t held, uint16_t pri,
                       int huntLevel, int energyWidth) {
    const uint32_t score = run.score;
    const uint32_t best = session.highScore(game);
    if (lastScore != score || score == UINT32_MAX) {
        const uint8_t previous = xp.newLevel;
        xp = orcaCompanion::previewArcadeXP(start, run.xpScore(game), score > best);
        if (xp.newLevel > previous) {
            notice = true;
            noticeAt = now;
        }
        lastScore = score;
    }
    if (notice && now - noticeAt >= 1500) notice = false;

    // Only preview in-run milestones. Completed-game counts advance at finish().
    StatsV1 preview = session.stats.data;
    projectFeats(preview, game, run);
    Progress live{preview, session.best, xp.newLevel, start.unlockedSkins};
    if (game < Fishing && score > best) (game == Dash ? live.scores.dash : live.scores.hunt) = score;
    if (xp.newLevel == orcaCompanion::maxLevel) live.skins = 0x7F;
    const char *badge = queue.update(now, live.earned(), notice);

    // Keep the playfield below y=18 and clear any sonar ring behind the text.
    g.fillRect(0, 0, OG_SCREEN_W, 18, TFT_BLACK);
    g.setTextSize(1);
    g.setTextDatum(TL_DATUM);
    const bool exiting = held >= OG_EXIT_SHOW_MS;
    if (exiting) ogDrawExitBar(g, held, pri);
    else {
        g.setTextColor(pri);
        const char *names[] = {"SONAR DASH", "ECHO HUNT", "FISHING", "DEEP DIVE", "ICE BREAKER", "POLAR DRIFT"};
        g.drawString(names[game], 6, 5);
    }
    char text[32];
    g.setTextColor(TFT_WHITE);
    snprintf(text, sizeof(text), "S:%04lu", (unsigned long)score);
    g.drawString(text, exiting ? 6 : 74, exiting ? 10 : 1);
    snprintf(text, sizeof(text), "B:%04lu", (unsigned long)(score > best ? score : best));
    g.drawString(text, exiting ? 82 : 74, 10);

    g.setTextDatum(TC_DATUM);
    if (game == Dive) {
        snprintf(text, sizeof(text), "%lu m   +%lu XP", (unsigned long)score, (unsigned long)xp.xpGained);
        g.drawString(text, 246, 21);
        g.drawString("O2", 177, 1);
        g.drawRect(156, 11, 42, 6, ogDim(pri, 1));
        if (energyWidth) g.fillRect(157, 12, energyWidth, 4, energyWidth < 10 ? 0xF9CB : pri);
    } else if (huntLevel) {
        snprintf(text, sizeof(text), "L%d", huntLevel);
        g.drawString(text, 177, 1);
        g.drawRect(156, 11, 42, 6, ogDim(pri, 1));
        if (energyWidth) g.fillRect(157, 12, energyWidth, 4, energyWidth < 12 ? TFT_WHITE : pri);
    } else {
        snprintf(text, sizeof(text), "+%lu XP", (unsigned long)xp.xpGained);
        g.drawString(text, 177, 5);
    }

    const uint32_t end = ogXPBar(g, xp, 206, 12, 108, pri);
    if (badge) {
        g.fillRect(206, 0, 108, 10, 0xFE00);
        g.setTextColor(TFT_BLACK);
        snprintf(text, sizeof(text), "+ %s", badge);
    } else if (notice) {
        g.fillRect(206, 0, 108, 10, pri);
        g.setTextColor(TFT_BLACK);
        if (xp.newSkinUnlocked)
            snprintf(text, sizeof(text), "SKIN: %s", orcaCompanion::skinNameAtLevel(xp.newLevel));
        else snprintf(text, sizeof(text), "LVL UP!  LVL %u", (unsigned)xp.newLevel);
    } else {
        g.setTextColor(TFT_WHITE);
        snprintf(text, sizeof(text), "LVL%u %lu/%lu XP", (unsigned)xp.newLevel,
                 (unsigned long)xp.newTotalXP, (unsigned long)end);
    }
    g.drawString(text, 260, 1);
    g.setTextDatum(TL_DATUM);
}

static void ogDrawArcadeReward(tft_sprite &g, const orcaCompanion::ArcadeReward &reward, int y, uint16_t pri) {
    const bool maxed = reward.newLevel == orcaCompanion::maxLevel;
    const char *notice = "";
    if (reward.saveFailed) notice = "  SAVE FAILED";
    else if (reward.newSkinUnlocked) notice = "  LEVEL UP! +SKIN";
    else if (reward.leveledUp) notice = "  LEVEL UP!";
    else if (maxed) notice = "  MAX LEVEL";

    char line[40];
    snprintf(line, sizeof(line), "+%lu XP  LVL %u%s", (unsigned long)reward.xpGained,
             (unsigned)reward.newLevel, notice);
    g.setTextColor(reward.saveFailed ? 0xF9CB : reward.leveledUp ? pri : TFT_WHITE, TFT_BLACK);
    g.drawString(line, 160, y);
    const uint32_t end = ogXPBar(g, reward, 70, y + 11, 180, pri);
    snprintf(line, sizeof(line), "%lu / %lu XP", (unsigned long)reward.newTotalXP, (unsigned long)end);
    g.setTextColor(TFT_WHITE, TFT_BLACK);
    g.drawString(line, 160, y + 18);
}
#endif

bool ogGameOverModal(tft_sprite &canvas, const char *title, uint32_t score, uint32_t best,
                     const Outcome &result, uint16_t pri) {
    const bool isNewBest = result.newBest;
#ifdef ORCA_COMPANION_AVAILABLE
    const auto &reward = result.xp;
    auto &panel = canvas;
    const int bx = 46, by = 19, bw = 228, bh = 132;
#else
    (void)canvas;
    auto &panel = tft;
    const int bx = 46, by = 32, bw = 228, bh = 108;
#endif
    panel.fillRect(bx, by, bw, bh, TFT_BLACK);
    panel.drawRect(bx, by, bw, bh, pri);
    panel.drawRect(bx + 2, by + 2, bw - 4, bh - 4, TFT_WHITE);

    panel.setTextDatum(TC_DATUM);
    panel.setTextSize(2);
    panel.setTextColor(TFT_WHITE, TFT_BLACK);
    panel.drawString("GAME OVER", 160, by + 10);

    panel.setTextSize(1);
    panel.setTextColor(pri, TFT_BLACK);
    panel.drawString(title, 160, by + 30);

    char sBuf[32];
    snprintf(sBuf, sizeof(sBuf), "SCORE: %04lu", (unsigned long)score);
    panel.setTextSize(strlen(sBuf) > 17 ? 1 : 2);
    panel.setTextColor(TFT_WHITE, TFT_BLACK);
    panel.drawString(sBuf, 160, by + 46);

    char bBuf[36];
    if (isNewBest) {
        snprintf(bBuf, sizeof(bBuf), "BEST: %04lu  [NEW!]", (unsigned long)best);
        panel.setTextColor(pri, TFT_BLACK);
    } else {
        snprintf(bBuf, sizeof(bBuf), "BEST: %04lu", (unsigned long)best);
        panel.setTextColor(ogDim(pri, 1), TFT_BLACK);
    }
    panel.setTextSize(1);
    panel.drawString(bBuf, 160, by + 68);

#ifdef ORCA_COMPANION_AVAILABLE
    ogDrawArcadeReward(canvas, reward, by + 83, pri);
#endif
    panel.setTextColor(TFT_WHITE, TFT_BLACK);
    panel.drawString("[14: RETRY]    [0: MENU]", 160, by + bh - 18);
    panel.setTextDatum(TL_DATUM);
#ifdef ORCA_COMPANION_AVAILABLE
    if (result.saveFailed || result.badges) {
        char banner[48];
        if (result.saveFailed) snprintf(banner, sizeof(banner), "SAVE FAILED");
        else if (__builtin_popcountll(result.badges) == 1)
            snprintf(banner, sizeof(banner), "BADGE UNLOCKED / %s", badges[__builtin_ctzll(result.badges)].name);
        else snprintf(banner, sizeof(banner), "%d BADGES UNLOCKED", __builtin_popcountll(result.badges));
        panel.fillRect(0, 152, 320, 18, TFT_BLACK);
        panel.setTextDatum(TC_DATUM);
        panel.setTextColor(result.saveFailed ? 0xF9CB : 0xFE00, TFT_BLACK);
        panel.drawString(banner, 160, 156);
        panel.setTextDatum(TL_DATUM);
    }
    ogPush(canvas);
#endif

    const uint32_t guard = millis();
    while (millis() - guard < 350) {
        previousMillis = millis();
        delay(10);
    }
    waitNeutral();
    uint32_t now = millis();
    OgActBtn actBtn = {ORCA_GAME_BTN_ACT, false, false, now};
    OgActBtn exitBtn = {ORCA_GAME_BTN_EXIT, false, false, now};

    while (true) {
        now = millis();
        bool woke = false;
        ogKeepAwake(woke);
        ogClearFlags();

        if (ogActBtnEdge(actBtn, now)) {
            waitNeutral();
            return true;
        }
        if (ogActBtnEdge(exitBtn, now)) {
            waitNeutral();
            return false;
        }
        delay(10);
    }
}

static void label(tft_sprite &g, int x, int y, const char *s, uint16_t color, int size = 1,
                  uint8_t datum = TL_DATUM) {
    g.setTextDatum(datum);
    g.setTextColor(color, TFT_BLACK);
    g.setTextSize(size);
    g.drawString(s, x, y);
}

static void frame(tft_sprite &g, const char *title, const char *page, const char *hint, uint16_t pri) {
    g.fillScreen(TFT_BLACK);
    label(g, 7, 2, title, TFT_WHITE, 2);
    label(g, 312, 6, page, pri, 1, TR_DATUM);
    ogHLine(g, 0, 20, 320, ogDim(pri, 1));
    ogHLine(g, 0, 146, 320, ogDim(pri, 1));
    label(g, 160, 155, hint, TFT_WHITE, 1, TC_DATUM);
    g.setTextDatum(TL_DATUM);
}

static void menuCard(tft_sprite &g, unsigned idx, bool selected, const Session &session, uint16_t pri) {
    const int cx = (idx & 1) ? 164 : 8, cy = 26, cw = 148, ch = 114;
    const int center = cx + cw / 2;
    const uint16_t edge = selected ? pri : ogDim(pri, 1);
    const uint16_t text = selected ? TFT_WHITE : 0x9DF7;
    const char *titles[] = {"SONAR DASH", "ECHOLOCATION HUNT", "ORCA FISHING", "DEEP DIVE", "ICE BREAKER", "POLAR DRIFT", "ORCA STATS", "ACHIEVEMENTS"};
    const char *hints[] = {"RISE & DIVE", "STEER & PING", "CAST & REEL", "DODGE & BREATHE", "BREAK & COMBO", "GLIDE & COLLECT", "LIFETIME", "COLLECTION"};
    g.drawRect(cx, cy, cw, ch, selected ? TFT_WHITE : ogDim(pri, 2));
    if (selected) g.drawRect(cx + 1, cy + 1, cw - 2, ch - 2, pri);
    label(g, center, cy + 8, titles[idx], text, 1, TC_DATUM);
    ogHLine(g, cx + 8, cy + 20, cw - 16, edge);
    char buf[24]{};
    uint8_t skin = 0;
#ifdef ORCA_COMPANION_AVAILABLE
    skin = orcaCompanion::state().activeSkin;
#endif
    if (idx == 0) {
        ogHLine(g, cx + 12, cy + 56, cw - 24, pri);
        ogDrawAlbinoOrcaSide(g, cx + 20, cy + 32, pri, 0, skin, 0);
        ogDrawIceberg(g, cx + 100, cy + 56, pri);
        ogDrawFish(g, cx + 66, cy + 70, pri, TFT_WHITE);
    } else if (idx == 1) {
        int rcx = cx + 52, rcy = cy + 54;
        g.drawCircle(rcx, rcy, 15, pri);
        g.drawCircle(rcx, rcy, 25, ogDim(pri, 1));
        ogDrawArenaOrca(g, rcx, rcy, -0.3f, pri, skin, 0);
        ogDrawFish(g, cx + 96, cy + 40, pri, TFT_WHITE);
        ogDrawMine(g, cx + 108, cy + 66, pri, true);
    }
    if (idx < 2) {
        snprintf(buf, sizeof(buf), "BEST: %lu", (unsigned long)(idx ? session.best.hunt : session.best.dash));
    }
#ifdef ORCA_COMPANION_AVAILABLE
    else if (idx < GameCount) {
        if (idx == Fishing) {
            ogHLine(g, cx + 12, 76, cw - 24, edge);
            ogDrawAlbinoOrcaSide(g, cx + 29, 53, pri, 0, skin, 0);
            g.drawLine(cx + 58, 66, center + 16, 54, TFT_WHITE);
            ogVLine(g, center + 16, 54, 42, pri);
            g.drawCircle(center + 16, 76, 3, 0xFE00);
            ogDrawFish(g, center + 10, 93, pri, 0xFE00);
        } else if (idx == Ice) {
            for (int i = 0; i < 18; ++i) {
                const int x = center - 47 + (i % 6) * 16, y = 53 + (i / 6) * 7;
                if (i == 14 || i == 15) continue;
                g.fillRect(x, y, 14, 5, i % 4 ? edge : TFT_WHITE);
                ogHLine(g, x, y, 14, pri);
            }
            g.fillCircle(center + 11, 77, 2, 0xFE00);
            ogDrawAlbinoOrcaSide(g, center - 21, 81, pri, 0, skin, 0);
            ogHLine(g, center - 30, 105, 60, pri);
        } else if (idx == Drift) {
            g.fillTriangle(cx + 17, 54, cx + 17, 102, center - 14, 82, edge);
            g.fillTriangle(cx + cw - 17, 54, cx + cw - 17, 98, center + 22, 62, edge);
            g.fillTriangle(center, 55, center - 4, 61, center + 4, 61, 0xFE00);
            g.fillTriangle(center, 67, center - 4, 61, center + 4, 61, TFT_WHITE);
            ogDrawArenaOrca(g, center, 82, -1.57f, pri, skin, 0);
        } else {
            g.fillTriangle(cx + 12, 55, cx + 12, 82, center - 20, 66, edge);
            g.fillTriangle(cx + cw - 12, 72, cx + cw - 12, 99, center + 20, 87, edge);
            ogDrawArenaOrca(g, center, 77, 1.57f, pri, skin, 0);
            g.drawCircle(center - 5, 98, 5, pri);
            g.drawCircle(center + 3, 91, 2, TFT_WHITE);
        }
        snprintf(buf, sizeof(buf), "BEST: %lu", (unsigned long)session.highScore(static_cast<Game>(idx)));
    } else if (idx == GameCount) {
        for (int i = 0; i < 5; ++i) {
            const int height[] = {10, 22, 15, 30, 39};
            g.fillRect(center - 29 + i * 12, 101 - height[i], 8, height[i], i == 4 ? TFT_WHITE : edge);
        }
        ogHLine(g, center - 35, 103, 68, edge);
        snprintf(buf, sizeof(buf), "%lu RUNS", (unsigned long)session.stats.data.completedRuns);
    } else {
        g.fillTriangle(center - 14, 93, center - 5, 105, center, 88, edge);
        g.fillTriangle(center + 14, 93, center + 5, 105, center, 88, edge);
        g.fillCircle(center, 75, 17, TFT_BLACK);
        g.drawCircle(center, 75, 17, edge);
        g.drawCircle(center, 75, 14, 0xFE00);
        ogDrawAlbinoOrcaSide(g, center - 16, 63, pri, 0, skin, 0);
        snprintf(buf, sizeof(buf), "%d / %u", __builtin_popcountll(session.unlocked() & activeBadges), badgeCount);
    }
#endif
    label(g, center, cy + 84, hints[idx], edge, 1, TC_DATUM);
    label(g, center, cy + 98, buf, text, 1, TC_DATUM);
}

void drawMenu(tft_sprite &g, const Session &session, unsigned selected, uint16_t pri) {
#ifdef ORCA_COMPANION_AVAILABLE
    const char *pages[] = {"01 / 04", "02 / 04", "03 / 04", "04 / 04"};
    const char *page = pages[selected / 2];
#else
    const char *page = "2 GAMES";
#endif
    frame(g, "ORCA ARCADE", page, "G14 NEXT   G0 PREV   HOLD G14 OPEN   HOLD G0 EXIT", pri);
    const unsigned first = selected & ~1u;
    menuCard(g, first, selected == first, session, pri);
    menuCard(g, first + 1, selected != first, session, pri);
    g.setTextDatum(TL_DATUM);
    ogPush(g);
}

#ifdef ORCA_COMPANION_AVAILABLE
static void statLine(tft_sprite &g, int y, const char *key, const char *value, uint16_t pri) {
    label(g, 12, y, key, 0x9DF7);
    label(g, 306, y, value, pri, 1, TR_DATUM);
}

void drawViewer(tft_sprite &g, const Session &session, bool achievements, unsigned page, uint16_t pri) {
    const auto &s = session.stats.data;
    const auto &pet = orcaCompanion::state();
    Progress p{s, session.best, pet.level, pet.unlockedSkins};
    char buf[48];
    const char *pages[] = {"OVERVIEW", "HIGH SCORES", "LIFETIME FEATS"};
    snprintf(buf, sizeof(buf), "%02u / %02u", page + 1, achievements ? badgeCount : 3u);
    frame(g, achievements ? "ACHIEVEMENTS" : "ORCA STATS", buf, "G14 NEXT      G0 PREV      HOLD G0 BACK", pri);
    if (achievements) {
        const Badge &b = badges[page];
        const bool unlocked = p.earned() & (1ULL << page);
        const auto progress = p.value(page);
        const unsigned count = unlocked || progress > b.target ? b.target : unsigned(progress);
        const uint16_t color = unlocked ? 0xFE00 : 0x9DF7;
        label(g, 160, 33, b.name, TFT_WHITE, 2, TC_DATUM);
        label(g, 160, 62, b.goal, pri, 1, TC_DATUM);
        g.drawRect(50, 83, 220, 9, ogDim(pri, 1));
        if (count) g.fillRect(52, 85, 216 * count / b.target, 5, color);
        snprintf(buf, sizeof(buf), "%s    %u / %lu", unlocked ? "UNLOCKED" : "LOCKED", count, (unsigned long)b.target);
        label(g, 160, 110, buf, color, 1, TC_DATUM);
    } else {
        label(g, 12, 29, pages[page], TFT_WHITE);
        if (!page) {
            const uint64_t minutes = s.activePlayMs / 60000;
            snprintf(buf, sizeof(buf), "%lluh %02um %02us", (unsigned long long)(minutes / 60),
                     unsigned(minutes % 60), unsigned(s.activePlayMs / 1000 % 60));
            statLine(g, 48, "PLAY TIME", buf, pri);
            snprintf(buf, sizeof(buf), "%lu", (unsigned long)s.completedRuns);
            statLine(g, 67, "COMPLETED RUNS", buf, pri);
            snprintf(buf, sizeof(buf), "LVL %u", unsigned(pet.level));
            statLine(g, 86, "COMPANION", buf, pri);
            snprintf(buf, sizeof(buf), "%u / 7", unsigned(p.value(9)));
            statLine(g, 105, "COSTUMES", buf, pri);
            snprintf(buf, sizeof(buf), "%d / %u", __builtin_popcountll(p.earned() & activeBadges), badgeCount);
            statLine(g, 124, "ACHIEVEMENTS", buf, pri);
        } else {
            label(g, 306, 29, page == 1 ? "RUNS / BEST SCORE" : "TOTAL / RUN BEST", pri, 1, TR_DATUM);
            const char *names[] = {"SONAR DASH", "ECHOLOCATION HUNT", "ORCA FISHING", "DEEP DIVE", "ICE BREAKER", "POLAR DRIFT"};
            const char *feats[] = {"DASH FISH", "HUNT FISH", "FISH / PERFECT STREAK", "DIVE METRES", "BLOCKS / COMBO", "GLACIERS / CLEAN"};
            for (unsigned i = 0; i < GameCount; ++i) {
                const uint32_t total = page == 1 ? s.runsPerGame[i] : s.lifetimeFeats[i];
                const uint32_t best = page == 1 ? session.highScore(static_cast<Game>(i)) : s.bestFeats[i];
                snprintf(buf, sizeof(buf), "%lu / %lu", (unsigned long)total, (unsigned long)best);
                statLine(g, 44 + i * 17, page == 1 ? names[i] : feats[i], buf, TFT_WHITE);
                ogHLine(g, 12, 56 + i * 17, 296, ogDim(pri, 2));
            }
        }
    }
    g.setTextDatum(TL_DATUM);
    ogPush(g);
}
#endif
} // namespace arcade

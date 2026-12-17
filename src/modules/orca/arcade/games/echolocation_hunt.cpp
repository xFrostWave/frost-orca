#include "../arcade_input.h"
#include "../arcade_render.h"

namespace arcade {
// ============================================================================
// OYUN 2: ECHOLOCATION HUNT (Sonar Avi - 320x170, TFT_eSprite tamponlu)
// GPIO 0 = sola don, GPIO 14 = saga don, ikisi birden = ekstra sonar
// ============================================================================
struct OgHuntItem {
    bool active;
    bool isMine;
    int16_t x;
    int16_t y;
    uint8_t litTicks;
};

static void ogSpawnHuntItem(OgHuntItem &it, bool isMine, float ox, float oy, float minDist) {
    it.active = true;
    it.isMine = isMine;
    it.litTicks = 0;
    float md2 = minDist * minDist;
    for (int tries = 0; tries < 30; tries++) {
        uint32_t r = esp_random();
        int nx = 22 + (int)(r % 276U);
        int ny = 34 + (int)((r >> 10) % 120U);
        float dx = (float)nx - ox;
        float dy = (float)ny - oy;
        if ((dx * dx + dy * dy) >= md2) {
            it.x = (int16_t)nx;
            it.y = (int16_t)ny;
            return;
        }
    }
    it.x = (ox < 160.0f) ? 270 : 50;
    it.y = (oy < 95.0f) ? 140 : 44;
}

RunResult ogPlayEcholocationHunt(tft_sprite &g, uint16_t pri, const Session &session) {
    const int MAX_FISH = 7;
    const int MAX_MINES = 7;
    const int TOTAL_ITEMS = MAX_FISH + MAX_MINES;
    const float maxEnergy = 30.0f;
    const uint32_t PING_INTERVAL_MS = 1600;
    RunResult run;
    auto &score = run.score;
#ifdef ORCA_COMPANION_AVAILABLE
    OgArcadeHud hud(session, Hunt);
    const uint8_t skin = hud.start.activeSkin;
#else
    const uint8_t skin = 0;
    const uint32_t bestHunt = session.best.hunt;
#endif
    float energy = maxEnergy;

    float ox = 160.0f, oy = 96.0f;
    float ang = -0.35f;

    bool ringActive = true;
    int ringCx = (int)ox, ringCy = (int)oy;
    float ringR = 8.0f;
    uint32_t lastPingMs = millis();

    OgHuntItem items[TOTAL_ITEMS];
    memset(items, 0, sizeof(items));
    for (int i = 0; i < MAX_FISH; i++) ogSpawnHuntItem(items[i], false, ox, oy, 45.0f);
    for (int i = 0; i < 2; i++) ogSpawnHuntItem(items[MAX_FISH + i], true, ox, oy, 80.0f);

    uint32_t now = millis();
    OgActBtn leftBtn = {ORCA_GAME_BTN_EXIT, false, false, now};  // GPIO 0: sola
    OgActBtn rightBtn = {ORCA_GAME_BTN_ACT, false, false, now}; // GPIO 14: saga
    uint32_t leftDownAt = now;
    uint32_t bothSince = 0;
    bool comboLatched = false;
    uint32_t started = now;
    uint32_t lastFrameMs = now;
    uint8_t tick = 0;
    bool gameOver = false;

    while (true) {
        now = millis();
        bool woke = false;
        ogKeepAwake(woke);
        ogClearFlags();
        if (woke) {
            started += millis() - now;
            lastFrameMs = millis();
            lastPingMs = lastFrameMs;
            bothSince = 0;
            comboLatched = false;
            leftBtn = {ORCA_GAME_BTN_EXIT, false, false, lastFrameMs};
            rightBtn = {ORCA_GAME_BTN_ACT, false, false, lastFrameMs};
            continue;
        }

        bool leftEdge = ogActBtnEdge(leftBtn, now);
        ogActBtnEdge(rightBtn, now);

        uint32_t exitHeld = ogExitHeld(leftBtn, leftEdge, leftDownAt, now);
        if (exitHeld >= OG_EXIT_HOLD_MS) {
            return {}; // Abandoned run
        }

        bool l = leftBtn.stable;
        bool r = rightBtn.stable;

        // Iki tus birlikte: anlik ekstra sonar dalgasi
        if (l && r) {
            if (bothSince == 0) bothSince = now;
            if (!comboLatched && (now - bothSince) >= 40) {
                comboLatched = true;
                if ((now - lastPingMs) >= 400) {
                    ringActive = true;
                    ringCx = (int)(ox + 0.5f);
                    ringCy = (int)(oy + 0.5f);
                    ringR = 8.0f;
                    lastPingMs = now;
                }
            }
        } else {
            bothSince = 0;
            comboLatched = false;
        }

        if ((now - lastFrameMs) < 30) {
            delay(1);
            continue;
        }
        float k = (float)(now - lastFrameMs) / 30.0f;
        if (k < 0.7f) k = 0.7f;
        if (k > 2.2f) k = 2.2f;
        float dt = (float)(now - lastFrameMs) * 0.001f;
        lastFrameMs = now;
        tick++;

        // Kademeli zorluk seviyesi (skorla yumusakca artar)
        int level = (int)(score / 60U);
        if (level > 8) level = 8;
        float swimSpd = 1.7f + 0.16f * (float)level;
        uint8_t litFrames = (uint8_t)(105 - 6 * level);
        float drain = 0.75f + 0.07f * (float)level;
        int wantMines = 2 + level;
        if (wantMines > MAX_MINES) wantMines = MAX_MINES;

        int activeMines = 0;
        for (int i = 0; i < MAX_MINES; i++) {
            if (items[MAX_FISH + i].active) activeMines++;
        }
        if (activeMines < wantMines) {
            for (int i = 0; i < MAX_MINES; i++) {
                if (!items[MAX_FISH + i].active) {
                    ogSpawnHuntItem(items[MAX_FISH + i], true, ox, oy, 80.0f);
                    break;
                }
            }
        }

        // Enerji tuketimi
        energy -= dt * drain;
        if (energy <= 0.0f) {
            energy = 0.0f;
            gameOver = true;
        }

        // Direksiyon: GPIO 0 sola, GPIO 14 saga (seri donus)
        if (!(l && r)) {
            if (l) ang -= 0.13f * k;
            else if (r) ang += 0.13f * k;
            if (ang > 3.14159265f) ang -= 6.2831853f;
            if (ang < -3.14159265f) ang += 6.2831853f;
        }

        // Otomatik sonar (~1.6 sn'de bir)
        if ((now - lastPingMs) >= PING_INTERVAL_MS) {
            ringActive = true;
            ringCx = (int)(ox + 0.5f);
            ringCy = (int)(oy + 0.5f);
            ringR = 8.0f;
            lastPingMs = now;
        }

        ox += cosf(ang) * swimSpd * k;
        oy += sinf(ang) * swimSpd * k;
        if (ox < 16.0f) {
            ox = 16.0f;
            ang = 3.14159265f - ang;
        } else if (ox > 303.0f) {
            ox = 303.0f;
            ang = 3.14159265f - ang;
        }
        if (oy < 32.0f) {
            oy = 32.0f;
            ang = -ang;
        } else if (oy > 155.0f) {
            oy = 155.0f;
            ang = -ang;
        }

        // Sonar halkasi genisler ve gectigi cisimleri aydinlatir
        float prevR = ringR;
        if (ringActive) {
            ringR += 5.0f * k;
            for (int i = 0; i < TOTAL_ITEMS; i++) {
                if (!items[i].active) continue;
                float dx = (float)items[i].x - (float)ringCx;
                float dy = (float)items[i].y - (float)ringCy;
                float dist = sqrtf(dx * dx + dy * dy);
                if (dist >= prevR - 1.5f && dist <= ringR + 1.5f) items[i].litTicks = litFrames;
            }
            if (ringR > 150.0f) ringActive = false;
        }

        // Balik toplama, mayin carpmasi ve gorunurluk sonumu
        for (int i = 0; i < TOTAL_ITEMS; i++) {
            OgHuntItem &it = items[i];
            if (!it.active) continue;
            float dx = (float)it.x - ox;
            float dy = (float)it.y - oy;
            float d2 = dx * dx + dy * dy;
            if (it.isMine) {
                if (d2 <= 81.0f) { // r <= 9 px (affedici)
                    gameOver = true;
                    it.litTicks = litFrames;
                }
            } else if (it.litTicks > 0 && d2 <= 256.0f) { // r <= 16 px
                score += 10;
                ++run.catches;
                energy += 4.5f;
                if (energy > maxEnergy) energy = maxEnergy;
                ogSpawnHuntItem(it, false, ox, oy, 45.0f);
                continue;
            }
            if (it.litTicks > 0) it.litTicks--;
        }

        // Tum kareyi bellekte ciz
        g.fillScreen(TFT_BLACK);
        uint16_t gridCol = ogDim(pri, 3);
        for (int gy = 40; gy < 165; gy += 40) {
            for (int gx = 40; gx < 310; gx += 40) g.drawPixel(gx, gy, gridCol);
        }

        for (int i = 0; i < TOTAL_ITEMS; i++) {
            OgHuntItem &it = items[i];
            if (!it.active || it.litTicks == 0) continue;
            bool fading = it.litTicks < 20;
            if (it.isMine) {
                ogDrawMine(g, it.x, it.y, fading ? ogDim(pri, 1) : pri, ((tick >> 2) & 1) != 0);
            } else {
                ogDrawFish(g, it.x - 5, it.y - 3, fading ? ogDim(pri, 2) : pri, fading ? ogDim(pri, 1) : TFT_WHITE);
            }
        }

        if (ringActive) {
            int rr = (int)(ringR + 0.5f);
            uint16_t rc = (ringR > 105.0f) ? ogDim(pri, 1) : pri;
            g.drawCircle(ringCx, ringCy, rr, rc);
            g.drawCircle(ringCx, ringCy, rr - 1, rc);
        }

        ogDrawArenaOrca(g, (int)(ox + 0.5f), (int)(oy + 0.5f), ang, pri, skin, now);

        run.elapsedMs = now - started;
        // HUD
#ifdef ORCA_COMPANION_AVAILABLE
        hud.draw(g, now, run, exitHeld, pri, level + 1,
                 constrain(int(energy * 40 / maxEnergy + 0.5f), 0, 40));
#else
        g.setTextDatum(TL_DATUM);
        g.setTextSize(1);
        g.setTextColor(pri);
        g.drawString("ECHO HUNT", 6, 5);
        g.drawRect(122, 5, 86, 8, ogDim(pri, 1));
        int bw = (int)((energy / maxEnergy) * 84.0f + 0.5f);
        if (bw < 0) bw = 0;
        if (bw > 84) bw = 84;
        if (bw > 0) g.fillRect(123, 6, bw, 6, (bw < 24) ? (uint16_t)TFT_WHITE : pri);
        char sBuf[24];
        snprintf(sBuf, sizeof(sBuf), "S:%04lu", (unsigned long)score);
        g.setTextColor(TFT_WHITE);
        g.drawString(sBuf, 70, 5);
        snprintf(sBuf, sizeof(sBuf), "L%d", level + 1);
        g.drawString(sBuf, 222, 5);
        uint32_t liveBest = (score > bestHunt) ? score : bestHunt;
        char bBuf[20];
        snprintf(bBuf, sizeof(bBuf), "BEST:%04lu", (unsigned long)liveBest);
        g.setTextDatum(TR_DATUM);
        g.drawString(bBuf, 314, 5);
        g.setTextDatum(TL_DATUM);
#endif
        ogHLine(g, 0, 18, OG_SCREEN_W, ogDim(pri, 1));
        ogDrawHudCorners(g, 20, 167, ogDim(pri, 1));
#ifndef ORCA_COMPANION_AVAILABLE
        ogDrawExitBar(g, exitHeld, pri);
#endif

        ogPush(g);

        if (gameOver) break;
    }
    run.completed = true;
    return run;
}
} // namespace arcade

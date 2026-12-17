#include "../arcade_input.h"
#include "../arcade_render.h"

namespace arcade {
// ============================================================================
// OYUN 1: SONAR DASH (Yukselme + Dalma - 320x170, TFT_eSprite tamponlu)
// GPIO 0 = yuksel / su ustune hamle, GPIO 14 = dal / derinlige in
// ============================================================================
struct OgDashEntity {
    bool active;
    uint8_t type; // 0 = buz kutlesi, 1 = deniz mayini, 2 = parlak balik
    float x;
    int16_t y;
};

RunResult ogPlaySonarDash(tft_sprite &g, uint16_t pri, const Session &session) {
    const int waterY = 56; // su yuzeyi yukari alindi: genis su alti, yeterli gokyuzu
    const int orcaX = 26;
    const float minY = 20.0f;
    const float maxY = 142.0f;
    const float cruiseY = 92.0f;
    const int MAXE = 8;
    RunResult run;
    auto &score = run.score;
#ifdef ORCA_COMPANION_AVAILABLE
    OgArcadeHud hud(session, Dash);
    const uint8_t skin = hud.start.activeSkin;
#else
    const uint8_t skin = 0;
    const uint32_t bestDash = session.best.dash;
#endif
    float distAcc = 0.0f;
    float orcaY = cruiseY;
    float vy = 0.0f;
    float impulse = 0.0f;
    uint8_t animTick = 0;

    OgDashEntity ents[MAXE];
    memset(ents, 0, sizeof(ents));
    float nextObsDist = 60.0f;
    float nextFishDist = 130.0f;
    uint8_t lastType = 255;
    uint8_t sameCount = 0;
    int glintX[5] = {20, 84, 152, 218, 282};

    uint32_t now = millis();
    OgActBtn upBtn = {ORCA_GAME_BTN_EXIT, false, false, now}; // GPIO 0: yuksel
    OgActBtn dnBtn = {ORCA_GAME_BTN_ACT, false, false, now};  // GPIO 14: dal
    uint32_t upDownAt = now;
    uint32_t started = now;
    uint32_t lastFrameMs = now;
    bool collided = false;

    while (true) {
        now = millis();
        bool woke = false;
        ogKeepAwake(woke);
        ogClearFlags();
        if (woke) {
            started += millis() - now;
            lastFrameMs = millis();
            upBtn = {ORCA_GAME_BTN_EXIT, false, false, lastFrameMs};
            dnBtn = {ORCA_GAME_BTN_ACT, false, false, lastFrameMs};
            continue;
        }

        // Orca govde merkezi su cizgisinin altindaysa "suda" sayilir
        bool inWater = (orcaY + 12.0f) >= (float)waterY;
        bool upEdge = ogActBtnEdge(upBtn, now);
        bool dnEdge = ogActBtnEdge(dnBtn, now);
        if (upEdge && inWater) impulse -= 1.3f; // havada ekstra itme yok
        if (dnEdge) impulse += 1.3f;

        uint32_t exitHeld = ogExitHeld(upBtn, upEdge, upDownAt, now);
        if (exitHeld >= OG_EXIT_HOLD_MS) {
            return {}; // Abandoned run
        }

        if ((now - lastFrameMs) < 30) {
            delay(1);
            continue;
        }
        float k = (float)(now - lastFrameMs) / 30.0f;
        if (k < 0.7f) k = 0.7f;
        if (k > 2.2f) k = 2.2f;
        lastFrameMs = now;
        animTick++;

        // Yumusak hiz egrisi: yavas baslar, skorla dogru doygunluga yaklasir
        float prog = (float)score / ((float)score + 350.0f);
        float speed = 1.8f + 2.9f * prog;
        float step = speed * k;

        // 1) Orca fizigi (yumusak, hizli yapismayan)
        float ay = 0.0f;
        if (inWater) {
            if (upBtn.stable) ay -= 0.50f; // yukselme kuvveti yalnizca suda
            if (dnBtn.stable) ay += 0.50f;
            if (ay == 0.0f) ay += (cruiseY - orcaY) * 0.0045f; // hafif dengeye donus
        } else {
            ay += 0.28f; // havada yalnizca yercekimi (GPIO 0 etkisiz)
            if (dnBtn.stable) ay += 0.25f;
        }
        vy += impulse;
        impulse = 0.0f;
        vy += ay * k;
        vy *= inWater ? (1.0f - 0.10f * k) : (1.0f - 0.015f * k);
        if (vy > 4.2f) vy = 4.2f;
        if (vy < -4.2f) vy = -4.2f;
        orcaY += vy * k;
        if (orcaY < minY) {
            orcaY = minY;
            if (vy < 0.0f) vy = -vy * 0.25f;
        }
        if (orcaY > maxY) {
            orcaY = maxY;
            if (vy > 0.0f) vy = -vy * 0.25f;
        }
        int iy = (int)(orcaY + 0.5f);

        // 2) Skor (mesafe bazli)
        distAcc += step;
        while (distAcc >= 36.0f) {
            distAcc -= 36.0f;
            score++;
        }

        // 3) Engel uretimi (genis ve adil aralik)
        nextObsDist -= step;
        if (nextObsDist <= 0.0f) {
            int slot = -1;
            for (int i = 0; i < MAXE; i++) {
                if (!ents[i].active) {
                    slot = i;
                    break;
                }
            }
            uint32_t r = esp_random();
            if (slot >= 0) {
                uint8_t t = ((r % 100U) < 45U) ? 0 : 1;
                if (t == lastType && sameCount >= 2) t = (t == 0) ? 1 : 0;
                if (t == lastType) sameCount++;
                else sameCount = 1;
                lastType = t;
                OgDashEntity &e = ents[slot];
                e.active = true;
                e.type = t;
                e.x = (t == 1) ? (float)(OG_SCREEN_W + 8) : (float)(OG_SCREEN_W + 4);
                e.y = (t == 0) ? (int16_t)waterY : (int16_t)(waterY + 24 + (int)((r >> 8) % 6U) * 16);
            }
            float gap = (150.0f + speed * 14.0f) * (1.0f - 0.2f * prog) + (float)((r >> 16) % 50U);
            nextObsDist = gap;
        }

        // 4) Parlak balik uretimi (engellere yakin dogmaz)
        nextFishDist -= step;
        if (nextFishDist <= 0.0f) {
            bool clear = true;
            for (int i = 0; i < MAXE; i++) {
                if (ents[i].active && ents[i].type != 2 && fabsf(ents[i].x - (float)(OG_SCREEN_W + 4)) < 70.0f) {
                    clear = false;
                }
            }
            int slot = -1;
            for (int i = 0; i < MAXE; i++) {
                if (!ents[i].active) {
                    slot = i;
                    break;
                }
            }
            if (!clear || slot < 0) {
                nextFishDist = 15.0f;
            } else {
                uint32_t r = esp_random();
                // Balik yalnizca su altinda: waterY + 12 ... ekran tabani - 12 (balik 6 px yuksek)
                const int fyMin = waterY + 12;
                const int fyMax = OG_SCREEN_H - 12 - 6;
                OgDashEntity &e = ents[slot];
                e.active = true;
                e.type = 2;
                e.x = (float)(OG_SCREEN_W + 4);
                e.y = (int16_t)(fyMin + (int)((r >> 4) % (uint32_t)(fyMax - fyMin + 1)));
                nextFishDist = 90.0f + (float)((r >> 12) % 110U);
            }
        }

        // 5) Cisimleri ilerlet ve carpisma testi (affedici hitbox)
        int ox0 = orcaX + 7, ox1 = orcaX + 24, oy0 = iy + 8, oy1 = iy + 17;
        for (int i = 0; i < MAXE; i++) {
            OgDashEntity &e = ents[i];
            if (!e.active) continue;
            e.x -= step;
            int cx = (int)(e.x + 0.5f);
            if (cx < -24) {
                e.active = false;
                continue;
            }
            if (e.type == 2) {
                int fx0 = cx - 2, fy0 = e.y - 2, fx1 = cx + 11, fy1 = e.y + 8;
                if (ox1 >= fx0 && ox0 <= fx1 && oy1 >= fy0 && oy0 <= fy1) {
                    score += 10;
                    ++run.catches;
                    e.active = false;
                }
            } else if (e.type == 0) {
                int ix0 = cx + 4, ix1 = cx + 11, iy0 = waterY - 9, iy1 = waterY + 22;
                if (ox1 >= ix0 && ox0 <= ix1 && oy1 >= iy0 && oy0 <= iy1) collided = true;
            } else {
                int mx0 = cx - 3, mx1 = cx + 3, my0 = e.y - 3, my1 = e.y + 3;
                if (ox1 >= mx0 && ox0 <= mx1 && oy1 >= my0 && oy0 <= my1) collided = true;
            }
        }

        // 6) Tum kareyi bellekte ciz (siyah yirtilma yok)
        g.fillScreen(TFT_BLACK);
        g.fillRect(0, waterY + 1, OG_SCREEN_W, OG_SCREEN_H - waterY - 1, 0x0003);
        ogHLine(g, 0, waterY, OG_SCREEN_W, pri);
        for (int gl = 0; gl < 5; gl++) {
            glintX[gl] -= (int)(speed * 0.7f * k + 1.0f);
            if (glintX[gl] < 8) glintX[gl] += 304;
            ogHLine(g, glintX[gl], waterY, 3, TFT_WHITE);
        }

        for (int i = 0; i < MAXE; i++) {
            OgDashEntity &e = ents[i];
            if (!e.active) continue;
            int cx = (int)(e.x + 0.5f);
            if (e.type == 0) ogDrawIceberg(g, cx, waterY, pri);
            else if (e.type == 1) ogDrawMine(g, cx, e.y, pri, ((animTick >> 3) & 1) != 0);
            else ogDrawFish(g, cx, e.y, pri, TFT_WHITE);
        }

        ogDrawAlbinoOrcaSide(g, orcaX, iy, pri, animTick >> 2, skin, now);

        run.elapsedMs = now - started;
        // HUD
#ifdef ORCA_COMPANION_AVAILABLE
        hud.draw(g, now, run, exitHeld, pri);
        ogHLine(g, 0, 18, OG_SCREEN_W, ogDim(pri, 1));
        ogDrawHudCorners(g, 20, 167, ogDim(pri, 1));
#else
        g.setTextDatum(TL_DATUM);
        g.setTextSize(1);
        g.setTextColor(pri);
        g.drawString("SONAR DASH", 6, 5);
        ogHLine(g, 0, 18, OG_SCREEN_W, ogDim(pri, 1));
        ogDrawHudCorners(g, 20, 167, ogDim(pri, 1));
        uint32_t liveBest = (score > bestDash) ? score : bestDash;
        char buf[36];
        snprintf(buf, sizeof(buf), "SCORE:%04lu  BEST:%04lu", (unsigned long)score, (unsigned long)liveBest);
        g.setTextDatum(TR_DATUM);
        g.setTextColor(TFT_WHITE);
        g.drawString(buf, 314, 5);
        g.setTextDatum(TL_DATUM);
        ogDrawExitBar(g, exitHeld, pri);
#endif

        ogPush(g);

        if (collided) break;
    }
    run.completed = true;
    return run;
}
} // namespace arcade

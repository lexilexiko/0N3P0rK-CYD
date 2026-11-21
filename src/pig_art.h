#pragma once
// Original procedural pig artwork, extracted from your avatar.cpp.
enum class AvatarState { NEUTRAL,HAPPY,EXCITED,HUNTING,SLEEPY,SAD,ANGRY };
static constexpr int PX=3;
static uint32_t s_digStartMs=0;
static uint16_t s_deadBlend=0;
static bool s_walkKick=true;
static uint16_t maybeFlash(uint16_t c){return c;}
static constexpr uint16_t PIG_OUT  = 0xE28C;
static constexpr uint16_t PIG_BODY = 0xFDB5;
static constexpr uint16_t PIG_HI   = 0xFDBF;
static constexpr uint16_t PIG_SH   = 0xE28C;
static constexpr uint16_t PIG_SN   = 0xFB92;
static constexpr uint16_t PIG_EAR  = 0xFA90;
static constexpr uint16_t PIG_IRIS = 0x9B48;
static constexpr uint16_t PIG_PUP  = 0x4185;
static constexpr uint16_t PIG_WHT  = 0xFFFF;
static constexpr uint16_t PIG_NOS  = 0xC24A;
static constexpr uint16_t PIG_HOOF = 0xD28A;
static constexpr uint16_t PIG_BLUSH= 0xF98C;

struct PigPalette {
    uint16_t out, body, hi, sh, sn, ear, iris, pup, wht, nos, hoof, blush;
};
static const PigPalette palette = {PIG_OUT,PIG_BODY,PIG_HI,PIG_SH,PIG_SN,PIG_EAR,PIG_IRIS,PIG_PUP,PIG_WHT,PIG_NOS,PIG_HOOF,PIG_BLUSH};
static const PigPalette& activePigPalette(){ return palette; }
// Blend two RGB565 colors (t=0..16 toward b)
static uint16_t pigMix(uint16_t a, uint16_t b, uint8_t t /*0..16*/) {
    int r0 = (a >> 11) & 0x1F, g0 = (a >> 5) & 0x3F, b0 = a & 0x1F;
    int r1 = (b >> 11) & 0x1F, g1 = (b >> 5) & 0x3F, b1 = b & 0x1F;
    int r = r0 + ((r1 - r0) * (int)t) / 16;
    int g = g0 + ((g1 - g0) * (int)t) / 16;
    int bb = b0 + ((b1 - b0) * (int)t) / 16;
    return (uint16_t)((r << 11) | (g << 5) | bb);
}

// ONE silhouette for ALL skins (BLUSH geometry). Only palette differs.
// Zombie = same pig, sick green/gray body; eyes green+red (not plain white).
// Sniff = bigger nostrils only (NO air puff / booger pixels in front of snout).
// Faces are state-aware: Happy ≠ Blink ≠ Sniff ≠ Jump ≠ Neutral, etc.
// Poses (cheap): false = flip same pig upside-down; sit = lower oy at call site.
static void drawPixelPigDetailed(lgfx::LGFX_Sprite& canvas, int16_t ox, int16_t oy,
                         AvatarState state, bool faceRight, bool blink, bool sniff,
                         uint8_t sniffPhase, bool earPerk, bool tailAlt, bool jumping,
                         uint16_t /*fg*/, uint16_t /*bg*/, bool digging) {
    const int s = PX;
    const uint32_t digPhase = digging ? (millis() - s_digStartMs) % 820u : 0;
    float headTilt = 0.0f;
    if (digging) {
        if (digPhase < 260u) headTilt = 0.62f * (float)digPhase / 260.0f;
        else if (digPhase < 370u) headTilt = 0.62f;
        else if (digPhase < 650u) headTilt = 0.62f * (float)(650u - digPhase) / 280.0f;
    }
    float tiltSin = 0.0f;
    float tiltCos = 1.0f;
    if (headTilt > 0.001f) {
        tiltSin = sinf(headTilt);
        tiltCos = cosf(headTilt);
    }
    bool headLayer = false;
    static uint16_t headColors[16][16];
    static uint32_t headPixelMask[8];
    // Play-dead: blend normal → upside-down (same silhouette, no hard snap)
    // a=0 normal: y = oy + ly*s
    // a=256 flip:  y = oy - (ly+18)*s
    const uint16_t deadA = s_deadBlend;  // 0..256
    auto drawCell = [&](int lx, int ly, uint16_t col) {
        int x = faceRight ? (ox + lx * s) : (ox - (lx + 1) * s);
        int yN = oy + ly * s;
        int yD = oy - (ly + 18) * s;
        int y = yN + ((yD - yN) * (int)deadA) / 256;
        if (x < -s || x > 240 || y < -s || y > 135) return;
        canvas.fillRect(x, y, s, s, maybeFlash(col));
    };
    auto P = [&](int lx, int ly, uint16_t col) {
        if (headLayer && headTilt > 0.001f) {
            const int px = lx + 1;
            const int py = ly + 22;
            if (px >= 0 && px < 16 && py >= 0 && py < 16) {
                headColors[py][px] = col;
                const unsigned bit = (unsigned)(py * 16 + px);
                headPixelMask[bit >> 5] |= 1u << (bit & 31u);
            }
            return;
        }
        drawCell(lx, ly, col);
    };
    auto block = [&](int lx, int ly, int w, int h, uint16_t col) {
        for (int yy = 0; yy < h; yy++)
            for (int xx = 0; xx < w; xx++)
                P(lx + xx, ly + yy, col);
    };

    const bool isHappy   = (state == AvatarState::HAPPY);
    const bool isExcited = (state == AvatarState::EXCITED) || jumping;
    const bool isSad     = (state == AvatarState::SAD);
    const bool isSleepy  = (state == AvatarState::SLEEPY);
    const bool isAngry   = (state == AvatarState::ANGRY);
    const bool isHunt    = (state == AvatarState::HUNTING);
    // Happy squint only when calmly happy (not mid-jump / sniff / blink)
    const bool happySquint = isHappy && !jumping && !sniff && !blink;
    const int leg = ((s_walkKick || digging) && tailAlt) ? 1 : 0;
    const int earY = earPerk ? -1 : 0;
    // subtle snout bob only — never draw floating pixels past the nose tip
    const int sniffPush = sniff ? ((sniffPhase % 3 == 1) ? 1 : 0) : 0;
    const int sniffDy   = sniff ? ((sniffPhase % 3 == 2) ? -1 : 0) : 0;

    const PigPalette& pal = activePigPalette();
    const uint8_t skin = ((-1) >= 0) ? (uint8_t)(-1)
                       : 0;
    const bool zombie = (false);
    const bool boar = (false);

    const uint16_t O  = pal.out;
    const uint16_t B  = pal.body;
    const uint16_t H  = pal.hi;
    const uint16_t S  = pal.sh;
    const uint16_t SN = pal.sn;
    const uint16_t N  = pal.nos;
    const uint16_t F  = pal.hoof;
    const uint16_t A  = pal.ear;
    const uint16_t BL = pal.blush;
    const uint16_t Sb = pigMix(S, B, 10);
    const uint16_t Bh = pigMix(B, H, 10);
    const uint16_t SNh = pigMix(SN, H, 8);

    // Eye colors — soft brown for living pigs; zombie = green sclera + red pupil
    // (no plain white zombie eyes — undead glow)
    const uint16_t EW = zombie ? (uint16_t)0x5FEA : pal.wht;   // sclera
    const uint16_t EI = zombie ? (uint16_t)0x2DE4 : pal.iris;  // iris
    const uint16_t EP = zombie ? (uint16_t)0xF800 : pal.pup;   // pupil
    const uint16_t EG = zombie ? (uint16_t)0xFFE0 : pal.wht;   // glint

    const bool wet = false;
    const int earFlat = wet ? 1 : 0;

    // soft shadow (fade out as play-dead flips)
    if (deadA < 200) {
        for (int dx = -7; dx <= 8; dx++) {
            if ((dx + 16) & 1) continue;
            int x = faceRight ? (ox + dx * s + s / 2) : (ox - dx * s - s / 2);
            if (x >= 0 && x < 240)
                canvas.drawPixel(x, oy + 1, maybeFlash(zombie ? 0x4208 : 0xE38E));
        }
    }

    // ========== BODY (same for every skin including ZOMBIE) ==========
    block(-7, -15, 14, 1, O);
    block(-8, -14, 1, 8, O);
    block(7, -14, 1, 8, O);
    block(-7, -6, 14, 1, O);
    P(-7, -14, O); P(6, -14, O);
    P(-7, -7, O);  P(6, -7, O);
    block(-7, -14, 14, 8, B);
    block(-6, -15, 12, 1, B);
    block(-6, -6, 12, 1, B);
    block(-9, -12, 2, 5, B);
    P(-9, -13, O); P(-10, -12, O); P(-10, -11, B); P(-10, -10, B);
    P(-10, -9, B); P(-9, -8, O);
    block(6, -13, 2, 5, B);
    block(-5, -13, 7, 2, Bh);
    block(-4, -14, 5, 1, H);
    block(-5, -8, 10, 2, Sb);
    block(-4, -7, 8, 1, S);

    // ========== HEAD ==========
    if (headTilt > 0.001f) memset(headPixelMask, 0, sizeof(headPixelMask));
    headLayer = true;
    block(0, -17, 9, 1, O);
    block(-1, -16, 1, 7, O);
    block(9, -16, 1, 7, O);
    block(0, -9, 9, 1, O);
    block(0, -16, 9, 7, B);
    block(1, -17, 7, 1, B);
    block(0, -14, 4, 4, B);
    block(2, -13, 3, 2, Bh);
    // Cheeks — stronger blush when happy / excited / jump
    P(5, -11, BL); P(6, -11, BL);
    P(5, -12, BL); P(6, -10, BL);
    if (isHappy || isExcited || sniff) {
        P(4, -11, BL); P(7, -11, BL);
    }
    block(3, -10, 5, 1, S);

    // ========== EARS ==========
    int ey = -20 + earY + earFlat;
    P(0, ey + 1, O);
    P(1, ey, O);     P(2, ey, O);
    P(0, ey + 2, O); P(1, ey + 1, A); P(2, ey + 1, A); P(3, ey + 1, O);
    P(1, ey + 2, A); P(2, ey + 2, A); P(3, ey + 2, O);
    P(2, ey + 3, B); P(3, ey + 3, B);
    P(5, ey, O);     P(6, ey, O);
    P(4, ey + 1, O); P(5, ey + 1, A); P(6, ey + 1, A); P(7, ey + 1, O);
    P(5, ey + 2, A); P(6, ey + 2, A); P(7, ey + 2, O);
    P(5, ey + 3, B); P(6, ey + 3, B);
    if (!earPerk && !wet) { P(1, ey - 1, O); P(6, ey - 1, O); }
    else if (earPerk && !wet) { P(1, ey - 1, A); P(6, ey - 1, A); }

    // ========== EYES — soft round chibi (not angular cone/drop) ==========
    // Priority: blink > happy-squint > sniff focus > sleepy > sad > angry > hunt > excited > neutral
    if (blink) {
        // Lift the closed curve one cell so it sits clearly above the cheek.
        P(2, -14, O); P(3, -15, O); P(4, -15, O); P(5, -14, O);
        P(3, -14, B); P(4, -14, B);
    } else if (happySquint) {
        // Happy closed arc with the sclera and pupil left visible inside it.
        P(2, -14, O); P(3, -15, O); P(4, -15, O); P(5, -14, O);
        P(3, -14, EW); P(4, -14, EP);
    } else if (sniff) {
        // Half-open lid, but full white+iris+pupil showing — "curious
        // focus", not a flat black bar on top. Top row gets a bright glint
        // instead of a flat two-pixel sclera stripe, so the eye reads as
        // "lit up with interest" rather than a blank white bar.
        P(2, -14, O); P(3, -14, EG); P(4, -14, EW); P(5, -14, O);
        P(2, -13, O); P(3, -13, EI); P(4, -13, EP); P(5, -13, O);
        P(3, -12, O); P(4, -12, O);
        // content brow
        P(2, -15, S); P(5, -15, S);
    } else if (isSleepy) {
        // Heavy lids — mostly shadowed, just a sliver of white+pupil peeking
        // through (distinct from sniff: no iris ring, barely open) — but
        // still a visible sliver, not a solid black bar
        P(2, -14, O); P(3, -14, S); P(4, -14, S); P(5, -14, O);
        P(2, -13, O); P(3, -13, EW); P(4, -13, EP); P(5, -13, O);
        P(3, -12, O); P(4, -12, O);
    } else if (isSad) {
        // Big watery eyes (full sclera+iris+pupil, like neutral) + downturned
        // brow, with a tear that actually hangs off the bottom rim instead
        // of floating beside the eye. Top row mirrors NEUTRAL's glint+iris
        // treatment (matches the "like neutral" shape below) instead of a
        // flat sclera stripe, so the eye still reads as a proper eye even
        // when it's brimming with a tear.
        P(2, -15, O); P(3, -15, S);                 // brow down-in
        P(2, -14, O); P(3, -14, EG); P(4, -14, EI); P(5, -14, O);
        P(2, -13, O); P(3, -13, EI); P(4, -13, EP); P(5, -13, O);
        P(3, -12, O); P(4, -12, O);
        // tear — attached directly under the bottom rim, drips down
        P(4, -11, zombie ? EG : EW);
    } else if (isAngry) {
        // Soft slant brows (cute mad, not demon cones) + narrowed glaring
        // eye — thin white base under the iris so it still reads as an
        // eye, not a solid black/iris smear
        P(2, -15, O); P(3, -15, O); P(4, -16, O);   // / brow
        P(2, -14, O); P(3, -14, EW); P(4, -14, EI); P(5, -14, O);
        P(2, -13, O); P(3, -13, EI); P(4, -13, EP); P(5, -13, O);
        P(3, -12, O); P(4, -12, O);
    } else if (isHunt) {
        // Determined narrowed eye + slight brow — white sclera stays
        // visible above the iris instead of a flat black bar
        P(2, -15, S); P(3, -15, S);
        P(2, -14, O); P(3, -14, EW); P(4, -14, EI); P(5, -14, O);
        P(2, -13, O); P(3, -13, EI); P(4, -13, EP); P(5, -13, O);
        P(3, -12, O); P(4, -12, O);
    } else if (isExcited) {
        // Big sparkly round eyes (jump / excited)
        P(2, -15, O); P(3, -15, EW); P(4, -15, EW); P(5, -15, O);
        P(2, -14, O); P(3, -14, EG); P(4, -14, EI); P(5, -14, O);
        P(2, -13, O); P(3, -13, EI); P(4, -13, EP); P(5, -13, O);
        P(3, -12, O); P(4, -12, O);
        // extra star glint
        P(3, -15, EG);
    } else {
        // NEUTRAL — soft round eye: outline circle, sclera, iris, pupil, glint.
        // Top cap uses a small iris peek + sclera instead of two flat white
        // pixels, so the resting eye still has depth instead of a plain bar.
        P(2, -15, O); P(5, -15, O);
        P(3, -15, EI); P(4, -15, EW);
        P(2, -14, O); P(3, -14, EG); P(4, -14, EI); P(5, -14, O);
        P(2, -13, O); P(3, -13, EI); P(4, -13, EP); P(5, -13, O);
        P(3, -12, O); P(4, -12, O);
    }

    // ========== SNOUT — no floating "booger" puffs ==========
    int sx = 8 + sniffPush;
    int sy = -14 + sniffDy;

    P(sx + 1, sy, SN); P(sx + 2, sy, SN); P(sx + 3, sy, SN);
    block(sx, sy + 1, 5, 2, SN);
    P(sx + 1, sy + 3, SN); P(sx + 2, sy + 3, SN); P(sx + 3, sy + 3, SN);
    P(sx + 1, sy, O); P(sx + 2, sy, O); P(sx + 3, sy, O);
    P(sx, sy + 1, O); P(sx + 4, sy + 1, O);
    P(sx, sy + 2, O); P(sx + 4, sy + 2, O);
    P(sx + 2, sy + 3, O);
    // nostrils only (bigger when sniffing) — never draw beyond snout tip
    if (sniff) {
        P(sx + 1, sy + 1, N); P(sx + 1, sy + 2, N);
        P(sx + 3, sy + 1, N); P(sx + 3, sy + 2, N);
    } else {
        P(sx + 1, sy + 1, N);
        P(sx + 3, sy + 1, N);
    }
    P(sx + 2, sy + 2, SNh);
    if (false) {
        const uint16_t tusk = 0xF6B4;
        P(sx - 1, sy + 1, tusk); P(sx - 1, sy + 2, tusk);
        P(sx + 5, sy + 1, tusk); P(sx + 5, sy + 2, tusk);
    }

    // ========== MOUTH — unique per mood / FX ==========
    int my = sy + 4;
    if (sniff) {
        // tiny "o" focus on the sniff
        P(sx + 2, my, O);
    } else if (blink) {
        // gentle smile while blinking
        P(sx + 1, my, O); P(sx + 2, my, O); P(sx + 3, my, O);
    } else if (isExcited || jumping) {
        // open happy mouth
        P(sx + 1, my, O); P(sx + 2, my, O); P(sx + 3, my, O);
        P(sx, my - 1, O); P(sx + 4, my - 1, O);
        P(sx + 2, my + 1, O);
        if (!zombie) P(sx + 2, my, BL);  // soft tongue hint
    } else if (happySquint || isHappy) {
        // big U smile
        P(sx + 1, my, O); P(sx + 2, my, O); P(sx + 3, my, O);
        P(sx, my - 1, O); P(sx + 4, my - 1, O);
    } else if (isAngry) {
        // tight flat frown
        P(sx + 1, my, O); P(sx + 2, my, O); P(sx + 3, my, O);
        P(sx + 1, my - 1, O); P(sx + 3, my - 1, O);
    } else if (isHunt) {
        // determined little smirk
        P(sx + 1, my, O); P(sx + 2, my, O); P(sx + 3, my - 1, O);
    } else if (isSad) {
        // downturned
        P(sx + 1, my - 1, O); P(sx + 2, my - 1, O); P(sx + 3, my, O);
    } else if (isSleepy) {
        // tiny sleepy o
        P(sx + 2, my, O); P(sx + 1, my, O);
    } else {
        // neutral soft line
        P(sx + 1, my, O); P(sx + 2, my, O); P(sx + 3, my, O);
    }

    // ========== TAIL ==========
    headLayer = false;
    if (headTilt > 0.001f) {
        for (int ly = -27; ly <= 4; ++ly) {
            for (int lx = -8; lx <= 24; ++lx) {
                const float dx = (float)(lx - 2);
                const float dy = (float)(ly + 9);
                const float sourceX = dx * tiltCos + dy * tiltSin;
                const float sourceY = -dx * tiltSin + dy * tiltCos;
                const int srcX = (int)(2.0f + sourceX + (sourceX >= 0.0f ? 0.5f : -0.5f));
                const int srcY = (int)(-9.0f + sourceY + (sourceY >= 0.0f ? 0.5f : -0.5f));
                const int mapX = srcX + 1;
                const int mapY = srcY + 22;
                if (mapX >= 0 && mapX < 16 && mapY >= 0 && mapY < 16) {
                    const unsigned bit = (unsigned)(mapY * 16 + mapX);
                    if (headPixelMask[bit >> 5] & (1u << (bit & 31u)))
                        drawCell(lx, ly, headColors[mapY][mapX]);
                }
            }
        }
    }
    int tw = ((s_walkKick || digging) && leg) ? 1 : 0;
    block(-10, -11 + tw, 3, 3, B);
    P(-9, -12 + tw, B);
    P(-9, -9 + tw, B);
    P(-11, -11 + tw, B);
    P(-11, -12 + tw, O);
    P(-12, -11 + tw, B);
    P(-12, -12 + tw, O);
    P(-13, -11 + tw, B);
    P(-13, -10 + tw, B);
    P(-13, -9 + tw, O);
    P(-12, -9 + tw, B);
    P(-12, -8 + tw, O);
    P(-11, -8 + tw, B);
    P(-11, -9 + tw, S);
    P(-14, -10 + tw, O);
    P(-14, -11 + tw, O);

    // ========== LEGS ==========
    auto foot = [&](int lx, int lift) {
        block(lx, -5, 3, 3 + lift, B);
        block(lx, -2 + lift, 3, 1, F);
        P(lx, -1 + lift, O);
        P(lx + 2, -1 + lift, O);
    };
    foot(-7, 1 - leg);
    foot(-3, leg);
    foot(1, 1 - leg);
    foot(5, leg);
    block(-2, -6, 3, 1, B);
}


// =============================================================================
//  platform/Art.cpp — every texture and character, drawn by code.
//
//  Find drawKato or drawUmbra: a character is a list of ellipses, circles and lines
//  around the point (0, 0), which is then moved, flipped and stretched into place.
//  Change one number and look: this is the friendliest file to play with.
// =============================================================================
#include "platform/Art.hpp"

#include "core/MathUtil.hpp"
#include "core/Rng.hpp"
#include "platform/Gfx.hpp"
#include "platform/Ui.hpp"

#include <rlgl.h>

#include <cmath>
#include <cstring>
#include <vector>

namespace lumbra {

using namespace gfx;

namespace {

// ---- Value noise: smooth pseudo-random hills, the basis of "natural" texture.
float valueNoise(float x, float y, int seed) {
    const int xi = static_cast<int>(std::floor(x));
    const int yi = static_cast<int>(std::floor(y));
    const float fx = x - static_cast<float>(xi);
    const float fy = y - static_cast<float>(yi);
    const float u = fx * fx * (3 - 2 * fx);
    const float v = fy * fy * (3 - 2 * fy);
    const float a = hash01(xi, yi, seed);
    const float b = hash01(xi + 1, yi, seed);
    const float c = hash01(xi, yi + 1, seed);
    const float d = hash01(xi + 1, yi + 1, seed);
    return lerpf(lerpf(a, b, u), lerpf(c, d, u), v);
}
/// Fractal (layered) noise: big shapes + smaller detail.
float fbm(float x, float y, int seed, int octaves = 4) {
    float sum = 0.0f;
    float amp = 0.5f;
    float freq = 1.0f;
    for (int o = 0; o < octaves; ++o) {
        sum += amp * valueNoise(x * freq, y * freq, seed + o * 17);
        amp *= 0.5f;
        freq *= 2.0f;
    }
    return sum;
}
/// Same, but tileable horizontally with period `px` (for scrolling layers).
float fbmTileX(float x, float y, float period, int seed) {
    const float t = x / period;
    return lerpf(fbm(x, y, seed), fbm(x - period, y, seed), t);
}

/// An image we write directly, pixel by pixel.
struct Canvas {
    int w, h;
    std::vector<Color> px;
    Canvas(int width, int height, Color fill = BLANK)
        : w(width), h(height), px(static_cast<std::size_t>(width * height), fill) {}
    Color& at(int x, int y) { return px[static_cast<std::size_t>(y * w + x)]; }
    void blend(int x, int y, Color c) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        Color& d = at(x, y);
        const float a = c.a / 255.0f;
        d.r = static_cast<unsigned char>(d.r + (c.r - d.r) * a);
        d.g = static_cast<unsigned char>(d.g + (c.g - d.g) * a);
        d.b = static_cast<unsigned char>(d.b + (c.b - d.b) * a);
        d.a = static_cast<unsigned char>(std::min(255.0f, d.a + c.a * (1.0f - d.a / 255.0f)));
    }
    void disc(float cx, float cy, float r, Color c) {
        for (int y = static_cast<int>(cy - r - 1); y <= static_cast<int>(cy + r + 1); ++y)
            for (int x = static_cast<int>(cx - r - 1); x <= static_cast<int>(cx + r + 1); ++x) {
                const float d = std::sqrt((x + 0.5f - cx) * (x + 0.5f - cx) +
                                          (y + 0.5f - cy) * (y + 0.5f - cy));
                const float cover = clampv(r - d + 0.5f, 0.0f, 1.0f); // soft (anti-aliased) edge
                if (cover > 0) blend(x, y, fade(c, cover));
            }
    }
    rl::Texture upload(bool repeat, bool mipmaps = false) const {
        Image img{};
        img.width = w;
        img.height = h;
        img.mipmaps = 1;
        img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        img.data = const_cast<Color*>(px.data()); // LoadTextureFromImage copies to the GPU
        rl::Texture t(LoadTextureFromImage(img));
        // OpenGL ES 2 (Android) only allows mipmaps and REPEAT on power-of-two
        // textures; anything else would render black on the phone.
        const bool pot = (w & (w - 1)) == 0 && (h & (h - 1)) == 0;
        if (mipmaps && pot) GenTextureMipmaps(&t.get());
        SetTextureFilter(t.get(),
                         t.get().mipmaps > 1 ? TEXTURE_FILTER_TRILINEAR : TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(t.get(), repeat && pot ? TEXTURE_WRAP_REPEAT : TEXTURE_WRAP_CLAMP);
        return t;
    }
};

/// A root that hangs and wanders downwards, drawn as a chain of shrinking discs.
void drawRootInto(Canvas& c, float x, float y, float length, float thick, Color col, Rng& rng) {
    float angle = kPi * 0.5f + rng.range(-0.3f, 0.3f);
    for (float d = 0; d < length; d += 1.5f) {
        const float t = d / length;
        c.disc(x, y, thick * (1.0f - t * 0.85f), col);
        angle += rng.range(-0.08f, 0.08f);
        angle = clampv(angle, kPi * 0.25f, kPi * 0.75f);
        x += std::cos(angle) * 1.5f;
        y += std::sin(angle) * 1.5f;
        if (rng.chance(0.012f) && t < 0.7f) // a little side rootlet
            drawRootInto(c, x, y, length * (1 - t) * 0.45f, thick * 0.5f, col, rng);
    }
}

} // namespace

Friend friendFromName(const char* name) {
    if (std::strcmp(name, "Mukisa") == 0) return Friend::Mukisa;
    if (std::strcmp(name, "Okello") == 0) return Friend::Okello;
    if (std::strcmp(name, "Jjajja") == 0) return Friend::Jjajja;
    if (std::strcmp(name, "Opio") == 0) return Friend::Opio;
    if (std::strcmp(name, "Akello") == 0) return Friend::Akello;
    if (std::strcmp(name, "Apio") == 0) return Friend::Apio;
    if (std::strcmp(name, "Wanjala") == 0) return Friend::Wanjala;
    return Friend::Nakato;
}

const Texture2D& Art::kitenge(int pattern, int palette) const {
    return kitenge_[static_cast<std::size_t>((pattern % 3) * 5 + (palette % 5))].get();
}

void Art::build() {
    // ---- 1. Kitenge / barkcloth patterns (3 motifs x 5 colourways), tileable 64x64.
    for (int pattern = 0; pattern < 3; ++pattern)
        for (int palette = 0; palette < 5; ++palette) {
            const auto& p = pal::kKitenge[palette];
            Canvas c(64, 64, p[0]);
            for (int y = 0; y < 64; ++y)
                for (int x = 0; x < 64; ++x) {
                    const float fx = static_cast<float>(x) + 0.5f;
                    const float fy = static_cast<float>(y) + 0.5f;
                    Color col = p[0];
                    if (pattern == 0) { // zig-zag chevrons
                        const float tri =
                            std::fabs(std::fmod(fx, 16.0f) - 8.0f); // 0..8 triangle wave
                        const float band = std::fmod(fy + tri * 1.2f, 16.0f);
                        if (band < 5)
                            col = p[1];
                        else if (band < 7)
                            col = p[2];
                        else if (band > 12 && band < 13.5f)
                            col = p[3];
                    } else if (pattern == 1) { // diamonds
                        const float cx = std::fmod(fx, 32.0f) - 16.0f;
                        const float cy = std::fmod(fy, 32.0f) - 16.0f;
                        const float d = std::fabs(cx) + std::fabs(cy);
                        if (d < 4)
                            col = p[3];
                        else if (d < 9)
                            col = p[2];
                        else if (d < 14)
                            col = p[1];
                        else if (d > 15.0f && d < 16.5f)
                            col = p[3];
                    } else { // concentric circles (like a woven basket lid)
                        const float cx = std::fmod(fx, 32.0f) - 16.0f;
                        const float cy = std::fmod(fy, 32.0f) - 16.0f;
                        const float d = std::sqrt(cx * cx + cy * cy);
                        if (d < 3)
                            col = p[3];
                        else if (d < 15) {
                            const int ring = static_cast<int>(d / 3.0f);
                            col = (ring % 2) ? p[1] : p[2];
                        }
                    }
                    // A little cloth grain so it does not look like flat vector art.
                    const float grain = 0.9f + 0.1f * hash01(x, y, pattern * 31 + palette);
                    c.at(x, y) = {static_cast<unsigned char>(col.r * grain),
                                  static_cast<unsigned char>(col.g * grain),
                                  static_cast<unsigned char>(col.b * grain), 255};
                }
            kitenge_[static_cast<std::size_t>(pattern * 5 + palette)] = c.upload(true);
        }

    // ---- 2. Soft radial light (white centre fading to transparent).
    {
        Canvas c(128, 128);
        for (int y = 0; y < 128; ++y)
            for (int x = 0; x < 128; ++x) {
                const float dx = (static_cast<float>(x) + 0.5f - 64.0f) / 64.0f;
                const float dy = (static_cast<float>(y) + 0.5f - 64.0f) / 64.0f;
                const float d = clampv(std::sqrt(dx * dx + dy * dy), 0.0f, 1.0f);
                const float a = (1.0f - d) * (1.0f - d);
                c.at(x, y) = {255, 255, 255, static_cast<unsigned char>(a * 255)};
            }
        light_ = c.upload(false);
    }

    // ---- 3. Vignette: darkens the corners to focus the eye on the middle.
    {
        Canvas c(320, 180);
        for (int y = 0; y < 180; ++y)
            for (int x = 0; x < 320; ++x) {
                const float dx = (static_cast<float>(x) / 319.0f - 0.5f) * 2.0f;
                const float dy = (static_cast<float>(y) / 179.0f - 0.5f) * 2.0f;
                const float d = std::sqrt(dx * dx * 0.8f + dy * dy * 1.1f);
                const float a = smoothstep(0.6f, 1.45f, d) * 0.62f;
                c.at(x, y) = {pal::kNight.r, pal::kNight.g, pal::kNight.b,
                              static_cast<unsigned char>(a * 255)};
            }
        vignette_ = c.upload(false);
    }

    // ---- 4. Far burrow wall: layered murram strata, pebbles and warm glowing
    //         tunnel openings in the distance. Tileable horizontally (1024 px).
    {
        constexpr int W = 1024;
        constexpr int H = 720;
        Canvas c(W, H);
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                const float fx = static_cast<float>(x);
                const float fy = static_cast<float>(y);
                const float n = fbmTileX(fx / 110.0f, fy / 110.0f, W / 110.0f, 3);
                const float strata = 0.5f + 0.5f * std::sin(fy / 26.0f + n * 5.0f);
                const float depth = fy / H; // deeper = darker
                Color base = mix(rgb(0x4A2016), rgb(0x24100B), depth * 0.9f);
                base = mix(base, rgb(0x5A2A1C), strata * 0.35f);
                const float grain = 0.88f + 0.12f * hash01(x, y, 5);
                c.at(x, y) = {static_cast<unsigned char>(base.r * grain),
                              static_cast<unsigned char>(base.g * grain),
                              static_cast<unsigned char>(base.b * grain), 255};
            }
        Rng rng(77);
        for (int i = 0; i < 260; ++i) { // pebbles and laterite nodules
            const float x = rng.range(0, W);
            const float y = rng.range(0, H);
            const float r = rng.range(1.5f, 5.0f);
            const Color pc = rng.chance(0.5f) ? rgb(0x6A3A26) : rgb(0x2A120B);
            c.disc(x, y, r, fade(pc, 0.5f));
            if (x < 8) c.disc(x + W, y, r, fade(pc, 0.5f));
            if (x > W - 8) c.disc(x - W, y, r, fade(pc, 0.5f));
        }
        for (int i = 0; i < 2; ++i) { // two distant tunnel openings, faintly lit by dawn
            const float x = 260.0f + static_cast<float>(i) * 512.0f + rng.range(-40, 40);
            const float y = rng.range(200, 420);
            const float r = rng.range(22, 34);
            for (float g = r * 2.2f; g > r; g -= 2.0f)
                c.disc(x, y, g, fade(pal::kDawn, 0.010f));
            c.disc(x, y, r, rgb(0x1C0C09));
            c.disc(x - r * 0.15f, y - r * 0.1f, r * 0.7f, fade(pal::kDawn, 0.10f));
        }
        farWall_ = c.upload(true, true);
    }

    // ---- 5. Middle layer: hanging roots (transparent background), tileable 1280 px.
    {
        constexpr int W = 1280;
        constexpr int H = 720;
        Canvas c(W, H);
        Rng rng(1234);
        for (int i = 0; i < 26; ++i) {
            const float x = rng.range(20, W - 20);
            drawRootInto(c, x, -4, rng.range(80, 300), rng.range(3, 7), fade(rgb(0x2E140C), 0.75f),
                         rng);
        }
        for (int i = 0; i < 10; ++i) { // roots reaching up from below
            Rng r2(900 + static_cast<std::uint32_t>(i));
            const float x = rng.range(20, W - 20);
            float y = H + 4.0f;
            float px = x;
            const float len = rng.range(60, 160);
            for (float d = 0; d < len; d += 1.5f) {
                c.disc(px, y, 4.0f * (1 - d / len), fade(rgb(0x2E140C), 0.6f));
                y -= 1.5f;
                px += r2.range(-1.0f, 1.0f);
            }
        }
        midLayer_ = c.upload(true, true);
    }

    // ---- 6. Soil detail: grain + clumps, multiplied over the murram tiles.
    {
        Canvas c(256, 256);
        for (int y = 0; y < 256; ++y)
            for (int x = 0; x < 256; ++x) {
                const float n =
                    fbm(static_cast<float>(x) / 32.0f, static_cast<float>(y) / 32.0f, 9);
                const float tile = lerpf(
                    n, fbm((static_cast<float>(x) - 256) / 32.0f, static_cast<float>(y) / 32.0f, 9),
                    static_cast<float>(x) / 256.0f);
                const float g = 0.78f + 0.3f * tile + 0.08f * hash01(x, y, 3);
                const auto v = static_cast<unsigned char>(clampv(g, 0.0f, 1.0f) * 255);
                c.at(x, y) = {v, v, v, 255};
            }
        soilNoise_ = c.upload(true);
    }
}

// =============================================================================
//  Characters
// =============================================================================
void Art::drawCritter(Vec2 foot, const CritterPose& pose, Color skin, Color shade, float time,
                      Species species) {
    const Color line = pal::kKatoLine;
    rlPushMatrix();
    rlTranslatef(foot.x, foot.y, 0);
    rlRotatef(pose.lean * RAD2DEG, 0, 0, 1);
    rlScalef(pose.facing * pose.squashX, pose.squashY, 1);

    const float run = pose.runAmount;
    const float bob = pose.airborne ? 0.0f : -std::fabs(std::sin(pose.runPhase)) * 3.0f * run;
    const float breathe = std::sin(time * 2.4f) * 0.8f * (1.0f - run);
    const float stepA = std::sin(pose.runPhase) * 7.0f * run;
    const float liftA = std::max(0.0f, std::cos(pose.runPhase)) * 4.0f * run;
    const float liftB = std::max(0.0f, -std::cos(pose.runPhase)) * 4.0f * run;

    // Tail: a pangolin's is long, heavy and tapered; the others have short ones.
    if (species == Species::Pangolin) {
        const float lift = pose.airborne ? -8.0f : std::sin(pose.runPhase) * 2.0f * run;
        for (int pass = 0; pass < 2; ++pass)
            for (int i = 0; i <= 12; ++i) {
                const float t = static_cast<float>(i) / 12.0f;
                const Vec2 c{-20.0f - 30.0f * t,
                             -15.0f + bob + 10.0f * t + lift * t + std::sin(time * 2 + t * 3) * t};
                const float rad = lerpf(11.0f, 2.5f, t);
                if (pass == 0)
                    DrawCircleV(rv(c), rad + 2.0f, line);
                else
                    DrawCircleV(rv(c), rad, i % 2 ? shade : mix(shade, line, 0.25f));
            }
    } else if (species == Species::Hare) {
        DrawCircleV({-26, -20 + bob}, 6.5f, line);
        DrawCircleV({-26, -20 + bob}, 5.0f, mix(skin, WHITE, 0.6f));
    } else if (species != Species::Tortoise) {
        DrawSplineSegmentBezierQuadratic({-24, -12 + bob}, {-34, -14 + bob}, {-38, -6 + bob}, 3.0f,
                                         shade);
    }
    // Long ears sit behind the head.
    if (species == Species::Hare)
        for (int e = 0; e < 2; ++e) {
            const float x = 9.0f + static_cast<float>(e) * 6.0f;
            const float flop = std::sin(pose.runPhase + static_cast<float>(e)) * 3.0f * run;
            for (int pass = 0; pass < 3; ++pass) {
                const float wide = pass == 0 ? 10.0f : (pass == 1 ? 7.0f : 2.6f);
                const Color col = pass == 0 ? line : (pass == 1 ? skin : pal::kDawnPink);
                const Vector2 tip{x - 6 - flop, -60 + bob + flop};
                DrawLineEx({x, -38 + bob}, tip, wide, col);
                DrawCircleV(tip, wide * 0.5f, col);
            }
        }
    if (species == Species::Bushbaby)
        for (int e = -1; e <= 1; e += 2) {
            const Vec2 c{15.0f + static_cast<float>(e) * 9.0f, -43.0f + bob};
            DrawCircleV(rv(c), 8.5f, line);
            DrawCircleV(rv(c), 6.5f, shade);
            DrawCircleV(rv(c), 3.8f, mix(pal::kDawnPink, skin, 0.4f));
        }
    // Back feet (behind the body)
    ellipse({-12 - stepA, -3 - liftB}, 8, 4.5f, line);
    ellipse({-12 - stepA, -3.5f - liftB}, 6.5f, 3.2f, shade);

    // Outline pass: slightly bigger shapes in the line colour, drawn first.
    const Vec2 body{-2, -21 + bob + breathe};
    const Vec2 head{17, -29 + bob};
    const Vec2 snout{28, -24.5f + bob};
    ellipse(body, 27, 19.5f + breathe * 0.4f, line);
    DrawCircleV(rv(head), 16.5f, line);
    ellipse(snout, 10.5f, 9.0f, line);
    // Fill pass
    ellipse(body, 24.5f, 17.0f + breathe * 0.4f, skin);
    DrawCircleV(rv(head), 14.0f, skin);
    ellipse(snout, 8.5f, 7.2f, skin);
    // Soft belly light and back shading = roundness
    ellipse({body.x + 2, body.y + 6}, 18, 8, mix(skin, WHITE, 0.25f));
    ellipse({body.x - 6, body.y - 7}, 14, 6, fade(shade, 0.6f));
    // What makes each animal itself: scales, spines or a shell on the back.
    if (species == Species::Pangolin) {
        // Overlapping scales, back row first, following the curve of the back.
        for (int row = 0; row < 3; ++row)
            for (int i = 0; i < 6; ++i) {
                const float u = (static_cast<float>(i) + (row % 2 ? 0.5f : 0.0f)) / 6.0f;
                const float ang = kPi * (1.08f + 0.78f * u);
                const float rad = 1.0f - static_cast<float>(row) * 0.24f;
                const Vec2 c{body.x + std::cos(ang) * 23.0f * rad,
                             body.y + 1.0f + std::sin(ang) * 17.5f * rad};
                DrawCircleV(rv(c), 6.4f, line);
                DrawCircleV(rv(c), 5.0f, (i + row) % 2 ? shade : mix(shade, skin, 0.35f));
                DrawCircleV({c.x - 1.2f, c.y - 1.8f}, 1.4f, fade(WHITE, 0.25f));
            }
        for (int i = 0; i < 3; ++i) { // a few small ones over the forehead
            const Vec2 c{head.x - 9 + static_cast<float>(i) * 6.0f,
                         head.y - 12.0f + (i == 1 ? -1.5f : 0.5f)};
            DrawCircleV(rv(c), 4.8f, line);
            DrawCircleV(rv(c), 3.6f, i % 2 ? mix(shade, skin, 0.35f) : shade);
        }
    } else if (species == Species::Hedgehog) {
        for (int i = 0; i < 15; ++i) {
            const float ang = kPi * (1.02f + 0.86f * static_cast<float>(i) / 14.0f);
            const float len = 1.28f + 0.10f * static_cast<float>(i % 2);
            const Vec2 in{body.x + std::cos(ang) * 17.0f, body.y + std::sin(ang) * 12.0f};
            const Vec2 out{body.x + std::cos(ang) * 24.5f * len,
                           body.y + std::sin(ang) * 18.0f * len};
            DrawLineEx(rv(in), rv(out), 4.0f, line);
            DrawLineEx(rv(in), rv(lerp(in, out, 0.9f)), 2.0f, i % 2 ? shade : rgb(0xE8D7B0));
        }
    } else if (species == Species::Tortoise) {
        const Vec2 sh{body.x - 3, body.y - 5};
        ellipse(sh, 30, 22, line);
        ellipse(sh, 27.5f, 19.5f, rgb(0x6B6A35));
        ellipse({sh.x, sh.y - 3}, 22, 13, rgb(0x858445));
        for (int i = -1; i <= 1; ++i) { // the plates of the shell
            const Vec2 c{sh.x + static_cast<float>(i) * 15.0f, sh.y - (i == 0 ? 6.0f : 1.0f)};
            ellipse(c, 6.5f, 6.0f, line);
            ellipse(c, 5.0f, 4.6f, rgb(0xA9A45A));
        }
        ellipse({sh.x, sh.y + 15}, 25, 4, rgb(0xC9B66A));
    }
    // Ear, blush, nose
    DrawCircleV({head.x - 8, head.y - 6}, 3.6f, shade);
    ellipse({head.x + 4, head.y + 5}, 4.5f, 2.6f, fade(pal::kDawnPink, 0.55f));
    DrawCircleV({snout.x + 6.5f, snout.y - 2.5f}, 2.4f, rgb(0xC9566A));
    // Eye, with a blink. The expression
    // changes its shape, and adds a brow and a mouth.
    const Vec2 eye{head.x + 2.5f, head.y - 4.0f};
    if (species == Species::Bushbaby) { // huge night eyes
        DrawCircleV(rv(eye), 6.0f, line);
        DrawCircleV(rv(eye), 4.8f, rgb(0xE8A23A));
    }
    const Expression ex = pose.expression;
    if (ex == Expression::Happy && pose.blink < 0.5f) {
        // Smiling eyes: an upside-down arc, like ^
        DrawSplineSegmentBezierQuadratic({eye.x - 2.8f, eye.y + 0.8f}, {eye.x, eye.y - 3.2f},
                                         {eye.x + 2.8f, eye.y + 0.8f}, 1.6f, pal::kNight);
    } else {
        const float big = ex == Expression::Surprised ? 1.45f : 1.0f;
        const float eyeH = 2.8f * big * (1.0f - pose.blink * 0.9f);
        ellipse(eye, 2.6f * big, eyeH, pal::kNight);
        if (pose.blink < 0.5f) DrawCircleV({eye.x + 0.8f, eye.y - 0.8f}, 0.9f * big, WHITE);
    }
    // Brow: the front end (towards the snout) up = worried, down = determined.
    if (ex == Expression::Sad || ex == Expression::Determined || ex == Expression::Surprised) {
        const float front =
            ex == Expression::Sad ? -2.5f : (ex == Expression::Determined ? 2.0f : -1.0f);
        const float back =
            ex == Expression::Sad ? 1.0f : (ex == Expression::Determined ? -1.5f : -1.0f);
        const float lift = ex == Expression::Surprised ? -2.5f : 0.0f;
        DrawLineEx({eye.x - 3.5f, eye.y - 5.0f + back + lift},
                   {eye.x + 4.0f, eye.y - 5.0f + front + lift}, 1.5f, fade(line, 0.85f));
    }
    // Mouth, just behind the teeth: a smile, a small frown or a little "o".
    const Vec2 mouth{snout.x - 5.0f, snout.y + 5.0f};
    if (ex == Expression::Happy)
        DrawSplineSegmentBezierQuadratic({mouth.x - 3, mouth.y - 1}, {mouth.x, mouth.y + 2.5f},
                                         {mouth.x + 3.5f, mouth.y - 0.5f}, 1.3f, line);
    else if (ex == Expression::Sad)
        DrawSplineSegmentBezierQuadratic({mouth.x - 3, mouth.y + 1.5f}, {mouth.x, mouth.y - 1.0f},
                                         {mouth.x + 3.5f, mouth.y + 1.5f}, 1.3f, line);
    else if (ex == Expression::Surprised)
        ellipse(mouth, 1.8f, 2.2f, line);
    if (species == Species::Hare || species == Species::CaneRat) { // whiskers
        DrawLineEx({snout.x + 4, snout.y}, {snout.x + 14, snout.y - 3}, 1.0f, fade(line, 0.6f));
        DrawLineEx({snout.x + 4, snout.y + 2}, {snout.x + 14, snout.y + 3}, 1.0f, fade(line, 0.6f));
    }

    // Front feet
    ellipse({11 + stepA, -3 - liftA}, 8, 4.5f, line);
    ellipse({11 + stepA, -3.5f - liftA}, 6.5f, 3.2f, mix(skin, shade, 0.4f));

    // Arm (+ brush for Kato), reaching out when hugging
    const float hug = pose.hug;
    const Vec2 shoulder{8, -18 + bob};
    const Vec2 hand{shoulder.x + 10 + hug * 8,
                    shoulder.y + 6 - hug * 14 + std::sin(time * 3) * 0.8f};
    DrawLineEx(rv(shoulder), rv(hand), 6.0f, line);
    DrawLineEx(rv(shoulder), rv(hand), 4.0f, mix(skin, shade, 0.3f));
    if (pose.brush.a > 0 && hug < 0.5f) {
        const Vec2 tip{hand.x + 12, hand.y - 20};
        DrawLineEx({hand.x - 3, hand.y + 4}, rv(tip), 3.2f, rgb(0x7A4A24)); // wooden ekkalaamu
        DrawCircleV({tip.x + 1, tip.y - 2}, 4.6f, pal::kInk);
        DrawCircleV({tip.x + 1, tip.y - 2}, 3.6f, pose.brush);
        DrawCircleV({tip.x, tip.y - 3}, 1.2f, fade(WHITE, 0.6f));
    }
    DrawCircleV(rv(hand), 3.4f, skin);
    rlPopMatrix();
}

void Art::drawKato(Vec2 foot, const CritterPose& pose, float time) {
    drawCritter(foot, pose, pal::kKatoSkin, pal::kKatoShade, time, Species::Pangolin);

    // A kitenge scarf and dabs of dried paint. They must move with the body, so
    // we repeat drawCritter's transform and bob.
    rlPushMatrix();
    rlTranslatef(foot.x, foot.y, 0);
    rlRotatef(pose.lean * RAD2DEG, 0, 0, 1);
    rlScalef(pose.facing * pose.squashX, pose.squashY, 1);
    const float bob =
        pose.airborne ? 0.0f : -std::fabs(std::sin(pose.runPhase)) * 3.0f * pose.runAmount;
    const Vec2 neck{9, -18 + bob};
    const auto& k = pal::kKitenge[0]; // orange, gold and indigo
    const float flutter =
        std::sin(time * 9.0f) * (1.5f + 3.0f * pose.runAmount) + (pose.airborne ? -5.0f : 0.0f);
    DrawLineEx({neck.x - 5, neck.y - 2}, {neck.x - 20, neck.y + 2 + flutter}, 7.0f, pal::kKatoLine);
    DrawLineEx({neck.x - 5, neck.y - 2}, {neck.x - 19, neck.y + 2 + flutter}, 4.6f, k[2]);
    ellipse(neck, 11.5f, 6.5f, pal::kKatoLine);
    ellipse(neck, 9.8f, 5.0f, k[0]);
    for (int i = 0; i < 3; ++i)
        DrawCircleV({neck.x - 5 + static_cast<float>(i) * 5, neck.y + 0.5f}, 1.5f, k[1]);
    DrawCircleV({-14, -33 + bob}, 2.4f, pal::kTeal); // paint on the scales: a keen painter
    DrawCircleV({-4, -36 + bob}, 1.8f, pal::kFfene);
    rlPopMatrix();
}

void Art::drawFriend(Vec2 foot, Friend who, const CritterPose& pose, float time) {
    Color skin = pal::kKatoSkin;
    Color shade = pal::kKatoShade;
    Species species = Species::CaneRat;
    CritterPose body = pose;
    switch (who) {
    case Friend::Nakato: // the twin: a pangolin too, with redder scales
        species = Species::Pangolin;
        shade = rgb(0xA8653F);
        break;
    case Friend::Mukisa: // a hare who is good at sitting still
        species = Species::Hare;
        skin = rgb(0xC9A27C);
        shade = rgb(0x96704E);
        break;
    case Friend::Apio: // a cheerful hedgehog
        species = Species::Hedgehog;
        skin = rgb(0xEBCFA8);
        shade = rgb(0x8A6A4C);
        break;
    case Friend::Wanjala: // a quiet bushbaby
        species = Species::Bushbaby;
        skin = rgb(0xA9A09A);
        shade = rgb(0x7B716C);
        break;
    case Friend::Okello: // Mzee Okello, the teacher: an old tortoise
        species = Species::Tortoise;
        skin = rgb(0xB5A878);
        shade = rgb(0x857A50);
        body.squashX *= 1.15f;
        body.squashY *= 1.15f;
        break;
    case Friend::Jjajja: // the village's grandmother: paler, a little stooped
        skin = rgb(0xE9CBC0);
        shade = rgb(0xC49E92);
        body.lean += -0.12f * pose.facing;
        break;
    case Friend::Opio: // a digger, always carrying the village's food
        skin = rgb(0xEFAE98);
        shade = rgb(0xCC8670);
        break;
    case Friend::Akello: // the youngest: small, with a talking drum
        skin = rgb(0xF7C6B0);
        shade = rgb(0xDE9C86);
        body.squashX *= 0.78f;
        body.squashY *= 0.78f;
        break;
    }
    // Drawn behind the body: Opio's basket of tubers, and the elders' walking sticks.
    if (who == Friend::Opio || who == Friend::Jjajja || who == Friend::Okello) {
        rlPushMatrix();
        rlTranslatef(foot.x, foot.y, 0);
        rlScalef(body.facing * body.squashX, body.squashY, 1);
        if (who == Friend::Opio) {
            for (int i = 0; i < 3; ++i) // tubers peeping out of the top
                ellipse({-16.0f + static_cast<float>(i) * 7.0f, -46.0f - (i == 1 ? 3.0f : 0.0f)},
                        4.5f, 6.5f, rgb(0x9C3D54));
            DrawRectangleRounded({-28, -46, 26, 24}, 0.35f, 6, pal::kKatoLine);
            DrawRectangleRounded({-26, -44, 22, 20}, 0.35f, 6, rgb(0xC9A15A));
            for (float y = -40; y < -26; y += 5) // woven bands
                DrawLineEx({-26, y}, {-4, y}, 1.5f, rgb(0x8A6A32));
        } else {
            DrawLineEx({34, 0}, {28, -40}, 3.5f, pal::kKatoLine); // walking stick
            DrawLineEx({34, 0}, {28, -40}, 2.0f, rgb(0x9C6B35));
            ellipse({28, -41}, 4, 3, rgb(0x7A4A24));
        }
        rlPopMatrix();
    }
    drawCritter(foot, body, skin, shade, time, species);

    // Accessories, in the same local frame as the body.
    rlPushMatrix();
    rlTranslatef(foot.x, foot.y, 0);
    rlRotatef(body.lean * RAD2DEG, 0, 0, 1);
    rlScalef(body.facing * body.squashX, body.squashY, 1);
    const Vec2 head{17, -29};
    switch (who) {
    case Friend::Okello: // round spectacles
        DrawRing({head.x + 3, head.y - 4}, 4.6f, 6.2f, 0, 360, 20, pal::kInk);
        DrawLineEx({head.x - 2, head.y - 5}, {head.x - 11, head.y - 7}, 1.6f, pal::kInk);
        break;
    case Friend::Nakato: // a woven satchel on a strap across the body
        DrawLineEx({head.x - 6, head.y + 6}, {-14, -10}, 2.5f, rgb(0x7A4A24));
        DrawRectangleRounded({-22, -16, 16, 12}, 0.4f, 4, pal::kKatoLine);
        DrawRectangleRounded({-21, -15, 14, 10}, 0.4f, 4, rgb(0xC9A15A));
        DrawLineEx({-21, -11}, {-7, -11}, 1.5f, pal::kKitenge[1][2]);
        break;
    case Friend::Jjajja: { // a striped woven shawl (gold, green, red bands) and grey whiskers
        const Color bands[] = {rgb(0xE0A82E), rgb(0x2B7A3D), rgb(0xB8322A), rgb(0xE0A82E)};
        for (int i = 0; i < 4; ++i)
            ellipse({-6, -32 + static_cast<float>(i) * 3.2f}, 20 - static_cast<float>(i) * 1.5f,
                    3.0f, bands[i]);
        DrawLineEx({head.x + 15, head.y + 5}, {head.x + 25, head.y + 3}, 1.2f, fade(WHITE, 0.8f));
        DrawLineEx({head.x + 15, head.y + 7}, {head.x + 25, head.y + 9}, 1.2f, fade(WHITE, 0.8f));
        break;
    }
    case Friend::Opio: // a calabash cap
        ellipse({head.x - 2, head.y - 11}, 12, 7, pal::kKatoLine);
        ellipse({head.x - 2, head.y - 11}, 10.5f, 5.8f, rgb(0xD98E3A));
        ellipse({head.x - 5, head.y - 13}, 4, 2, fade(WHITE, 0.35f));
        break;
    case Friend::Akello: { // red headband and a little talking drum under one arm
        DrawRectangleRounded({head.x - 14, head.y - 12, 24, 5}, 0.6f, 4, rgb(0xD7263D));
        const Vec2 d{6, -12};
        DrawTriangle({d.x - 7, d.y - 8}, {d.x, d.y}, {d.x + 7, d.y - 8}, rgb(0x8A5A2B));
        DrawTriangle({d.x - 7, d.y + 8}, {d.x + 7, d.y + 8}, {d.x, d.y}, rgb(0x8A5A2B));
        for (int i = -1; i <= 1; ++i) // the tension cords
            DrawLineEx({d.x + static_cast<float>(i) * 4.0f, d.y - 8},
                       {d.x - static_cast<float>(i) * 4.0f, d.y + 8}, 0.8f, rgb(0xE8D7B0));
        ellipse({d.x, d.y - 8}, 7, 2, rgb(0xE8D7B0));
        break;
    }
    case Friend::Mukisa: // a barkcloth waistcoat
        ellipse({-2, -17}, 17, 9, rgb(0xA8552E));
        DrawLineEx({-2, -26}, {0, -8}, 1.6f, pal::kKitenge[1][1]);
        break;
    case Friend::Apio: // colourful bead necklace
        for (int i = 0; i < 7; ++i) {
            const float a = 0.4f + static_cast<float>(i) * 0.35f;
            DrawCircleV({head.x - 6 + std::cos(a) * 10, head.y + 9 + std::sin(a) * 5}, 2.4f,
                        pal::kKitenge[i % 5][1 + i % 2]);
        }
        break;
    case Friend::Wanjala: // green and gold scarf
        ellipse({head.x - 6, head.y + 11}, 12, 5, rgb(0x2B9348));
        DrawRectangleRounded({head.x - 16, head.y + 10, 7, 16}, 0.5f, 4, rgb(0x2B9348));
        DrawRectangle(static_cast<int>(head.x - 16), static_cast<int>(head.y + 20), 7, 3,
                      rgb(0xFFBA08));
        break;
    }
    rlPopMatrix();
}

void Art::drawUmbra(Vec2 c, const UmbraPose& p, float time) {
    // A drifting cloak of smoke: a hood, a long draped body and a ragged hem
    // that never holds still. No face, only two ember eyes under the hood.
    const float s = p.scale;
    const bool asleep = p.mood == 3;
    const bool eating = p.mood == 2;
    const float a = p.alpha;
    rlPushMatrix();
    rlTranslatef(c.x, c.y, 0);
    rlScalef(s, s, 1);

    if (asleep) {
        // Heavy and settled: the cloak lies in folds, a solid heap to stand on.
        const float breathe = 1.0f + 0.03f * std::sin(time * 1.8f);
        for (int pass = 0; pass < 2; ++pass) {
            const float grow = pass == 0 ? 3.0f : 0.0f;
            const Color col = fade(pass == 0 ? pal::kShadowEdge : pal::kShadow, a);
            ellipse({0, 9}, 32 + grow, 11 + grow, col);
            ellipse({-10, 0}, 19 + grow, 15 * breathe + grow, col);
            ellipse({11, 1}, 18 + grow, 14 * breathe + grow, col);
            ellipse({0, -4}, 17 + grow, 14 * breathe + grow, col);
        }
        for (int i = -1; i <= 1; ++i) // folds in the cloth
            DrawSplineSegmentBezierQuadratic(
                {static_cast<float>(i) * 13.0f, -6}, {static_cast<float>(i) * 16.0f + 4, 4},
                {static_cast<float>(i) * 19.0f, 15}, 2.0f, fade(pal::kShadowEdge, 0.8f * a));
        for (int e = -1; e <= 1; e += 2) // embers banked for the night
            DrawLineEx({static_cast<float>(e) * 7.0f - 4, -3},
                       {static_cast<float>(e) * 7.0f + 4, -3}, 2.4f,
                       fade(pal::kEmber, (0.45f + 0.15f * std::sin(time * 1.8f)) * a));
        // Countdown ring: how long until Umbra wakes.
        if (p.sleepFraction > 0.0f)
            DrawRing({0, 0}, 38.0f, 42.0f, -90.0f, -90.0f + 360.0f * p.sleepFraction, 40,
                     fade(pal::kFfene, 0.85f * a));
        rlPopMatrix();
        return;
    }

    const float hurry = p.mood == 1 ? 2.4f : 1.0f;
    // Loose wisps peeling away behind the hem.
    for (int i = 0; i < 6; ++i) {
        const float f = std::fmod(time * 0.45f * hurry + static_cast<float>(i) / 6.0f, 1.0f);
        const float x =
            -22.0f + 44.0f * hash01(i, 7) + std::sin(time * 2 + static_cast<float>(i)) * 5;
        DrawCircleV({x - p.lookX * 14.0f * f, 20.0f + 22.0f * f}, 7.0f * (1.0f - f) + 1.0f,
                    fade(pal::kShadow, 0.5f * (1.0f - f) * a));
    }
    // The cloak, built from vertical strips whose lower ends sway: rim, then fill.
    constexpr int kStrips = 11;
    for (int pass = 0; pass < 2; ++pass) {
        const Color col = fade(pass == 0 ? pal::kShadowEdge : pal::kShadow, a);
        const float grow = pass == 0 ? 4.5f : 0.0f;
        for (int i = 0; i < kStrips; ++i) {
            const float u = static_cast<float>(i) / (kStrips - 1) * 2.0f - 1.0f; // -1..1
            const float sway = std::sin(time * 2.6f * hurry + u * 4.0f) * 4.0f - p.lookX * 5.0f;
            const float spread = eating ? 1.35f + 0.25f * p.chew : 1.0f; // it opens to swallow
            const float hem = 25.0f - 7.0f * u * u + std::sin(time * 3.1f + u * 9.0f) * 4.0f;
            const Vec2 top{u * 12.0f, -14.0f + 5.0f * u * u};
            const Vec2 low{u * 25.0f * spread + sway, hem};
            DrawLineEx(rv(top), rv(low), 9.5f + grow, col);
            DrawCircleV(rv(low), (4.4f + grow * 0.5f) * (i % 2 ? 1.0f : 0.7f), col);
        }
        ellipse({p.lookX * 2.0f, -15}, 16.5f + grow * 0.6f, 15.5f + grow * 0.6f, col); // hood
    }
    if (p.full) { // the cloak bulges after a meal
        const float swell = 1.0f + 0.05f * std::sin(time * 2.0f);
        ellipse({0, 8}, 21 * swell, 15 * swell, fade(pal::kShadowEdge, 0.55f * a));
        ellipse({0, 7.5f}, 18.5f * swell, 13 * swell, fade(pal::kShadow, a));
    }
    if (eating) { // the inside of the cloak glows while it swallows the paint
        ellipse({0, 9}, 11.0f + 5.0f * p.chew, 9.0f + 5.0f * p.chew, fade(rgb(0x6E1F12), a));
        ellipse({0, 10}, 6.5f + 4.0f * p.chew, 5.5f + 4.0f * p.chew, fade(pal::kEmber, 0.75f * a));
    }
    // Darkness under the hood, then the eyes: they flare when it wants something.
    ellipse({p.lookX * 3.0f, -13}, 12.5f, 9.5f, fade(rgb(0x08070C), a));
    const float flare = p.mood == 1 || p.mood == 4 ? 1.35f : (p.full ? 0.75f : 1.0f);
    const float flicker = 0.9f + 0.1f * std::sin(time * 11.0f);
    const float blink = std::fmod(time, 4.3f) < 0.12f ? 0.15f : 1.0f;
    const float eyeH = (p.full ? 1.6f : (p.mood == 1 ? 2.2f : 3.1f)) * blink;
    for (int e = -1; e <= 1; e += 2) {
        const Vec2 ec{static_cast<float>(e) * 6.4f + p.lookX * 4.0f, -13.5f};
        ellipse(ec, 4.8f * flare, (eyeH + 2.0f) * flare, fade(pal::kEmber, 0.22f * flicker * a));
        ellipse(ec, 2.6f * flare, eyeH * flare, fade(pal::kEmber, flicker * a));
        ellipse(ec, 1.1f * flare, eyeH * 0.5f * flare, fade(rgb(0xFFE0A0), a));
    }
    rlPopMatrix();
}

void Art::drawTether(Vec2 from, Vec2 to, float time, float alpha) {
    // A drooping, rippling thread of shadow between Kato and Umbra.
    constexpr int kSegs = 14;
    Vec2 prev = from;
    for (int i = 1; i <= kSegs; ++i) {
        const float t = static_cast<float>(i) / kSegs;
        Vec2 p = lerp(from, to, t);
        p.y += std::sin(t * kPi) * 18.0f;                                   // sag
        p.x += std::sin(time * 4.0f + t * 9.0f) * 2.5f * std::sin(t * kPi); // ripple
        DrawLineEx(rv(prev), rv(p), 4.0f - 2.5f * t,
                   fade(pal::kShadow, alpha * (0.55f - 0.25f * t)));
        prev = p;
    }
}

void Art::drawFfene(Vec2 c, float time, float scale) {
    const float bob = std::sin(time * 3.0f) * 3.0f;
    const Vec2 p{c.x, c.y + bob};
    const float s = scale;
    // Glow
    DrawCircleV(rv(p), 22 * s, fade(pal::kFfene, 0.18f + 0.06f * std::sin(time * 5)));
    // A jackfruit bulb: golden, slightly lumpy, with a highlight and seed tip
    ellipse(p, 11.5f * s, 14.5f * s, rgb(0xB8741A));
    ellipse(p, 10.0f * s, 13.0f * s, pal::kFfene);
    ellipse({p.x + 3 * s, p.y + 3 * s}, 6 * s, 8 * s, rgb(0xF5A800));
    ellipse({p.x - 3.5f * s, p.y - 5 * s}, 3 * s, 4.5f * s, fade(WHITE, 0.6f));
    ellipse({p.x + 1 * s, p.y - 12 * s}, 3 * s, 2.2f * s, rgb(0x7A4A24));
    // Sparkle
    const float sp = std::fmod(time * 0.7f, 1.0f);
    if (sp < 0.25f) {
        const float r = std::sin(sp / 0.25f * kPi) * 6.0f * s;
        DrawLineEx({p.x + 10 * s - r, p.y - 10 * s}, {p.x + 10 * s + r, p.y - 10 * s}, 2, WHITE);
        DrawLineEx({p.x + 10 * s, p.y - 10 * s - r}, {p.x + 10 * s, p.y - 10 * s + r}, 2, WHITE);
    }
}

void Art::drawTuber(Vec2 c, float time, float scale) {
    const float s = scale;
    const float bob = std::sin(time * 2.6f) * 2.0f * s;
    const Vec2 p{c.x, c.y + bob};
    DrawCircleV(rv(p), 20 * s, fade(rgb(0xD06A86), 0.14f + 0.05f * std::sin(time * 4)));
    rlPushMatrix();
    rlTranslatef(p.x, p.y, 0);
    rlRotatef(-18.0f, 0, 0, 1);
    // Two leaves sprouting from the top (heart-shaped, like sweet-potato leaves).
    for (int side = -1; side <= 1; side += 2) {
        const float sway = std::sin(time * 3.0f + static_cast<float>(side)) * 0.12f;
        rlPushMatrix();
        rlTranslatef(-11 * s, -4 * s, 0);
        rlRotatef((static_cast<float>(side) * 35.0f - 55.0f + sway * 57.3f), 0, 0, 1);
        ellipse({0, -7 * s}, 3.6f * s, 7.0f * s, pal::kLeafDark);
        ellipse({0, -7 * s}, 2.8f * s, 6.0f * s, rgb(0x4E8C3A));
        rlPopMatrix();
    }
    // The tuber: a lumpy purple-red spindle with a pale highlight and "eyes".
    ellipse({0, 0}, 14.5f * s, 8.5f * s, rgb(0x5E1E30));
    ellipse({0, 0}, 13.0f * s, 7.2f * s, rgb(0x9C3D54));
    ellipse({3 * s, 1.5f * s}, 8 * s, 4.5f * s, rgb(0xB24A62));
    ellipse({-4 * s, -3 * s}, 5 * s, 1.8f * s, fade(WHITE, 0.4f));
    for (int i = 0; i < 3; ++i)
        DrawCircleV({(-4.0f + static_cast<float>(i) * 5.0f) * s, (i == 1 ? 3.0f : 1.0f) * s},
                    0.9f * s, rgb(0x5E1E30));
    DrawLineEx({13 * s, 1 * s}, {19 * s, 3 * s}, 1.0f * s, rgb(0x7A4A24)); // a root tail
    rlPopMatrix();
}

void Art::drawBubble(Vec2 tail, Bubble what, float alpha, float time) {
    if (alpha <= 0.01f) return;
    const bool wide = what == Bubble::Trade;
    const float w = wide ? 96.0f : 56.0f;
    const float h = 46.0f;
    const float pop = 1.0f + 0.04f * std::sin(time * 5.0f);
    const Rect r{tail.x - w * 0.5f * pop, tail.y - 14 - h * pop, w * pop, h * pop};
    // Outline, then fill, then the little tail pointing at the speaker.
    DrawRectangleRounded(rr(r.expanded(2.5f)), 0.6f, 8, fade(pal::kInk, alpha));
    DrawTriangle({tail.x - 9, r.bottom() - 1}, {tail.x + 1, tail.y + 2},
                 {tail.x + 9, r.bottom() - 1}, fade(pal::kInk, alpha));
    DrawRectangleRounded(rr(r), 0.6f, 8, fade(pal::kCream, alpha));
    DrawTriangle({tail.x - 6, r.bottom() - 2}, {tail.x + 1, tail.y - 1},
                 {tail.x + 6, r.bottom() - 2}, fade(pal::kCream, alpha));
    const Vec2 c = r.center();
    switch (what) {
    case Bubble::Hello: {
        const float wave = std::sin(time * 8.0f) * 0.35f;
        rlPushMatrix();
        rlTranslatef(c.x, c.y + 10, 0);
        rlRotatef(wave * RAD2DEG, 0, 0, 1);
        Ui::icon(Icon::Hand, {0, -10}, 30, fade(pal::kInk, alpha));
        rlPopMatrix();
        break;
    }
    case Bubble::WantsFood:
        drawTuber({c.x, c.y + 1}, time, 0.85f);
        break;
    case Bubble::Trade: { // tuber -> paint drop: "share food, and I'll share paint"
        drawTuber({c.x - 26, c.y + 1}, time, 0.7f);
        DrawLineEx({c.x - 8, c.y}, {c.x + 6, c.y}, 3.0f, fade(pal::kInk, alpha));
        DrawTriangle({c.x + 4, c.y - 6}, {c.x + 4, c.y + 6}, {c.x + 12, c.y},
                     fade(pal::kInk, alpha));
        const Vec2 d{c.x + 28, c.y + 3};
        const Color paint = pal::kKitenge[static_cast<int>(time * 1.5f) % 5][0];
        DrawCircleV(rv(d), 9.5f, fade(pal::kInk, alpha));
        DrawTriangle({d.x - 8.5f, d.y - 3}, {d.x + 8.5f, d.y - 3}, {d.x, d.y - 19},
                     fade(pal::kInk, alpha));
        DrawCircleV(rv(d), 8, fade(paint, alpha));
        DrawTriangle({d.x - 7, d.y - 3}, {d.x + 7, d.y - 3}, {d.x, d.y - 16.5f},
                     fade(paint, alpha));
        DrawCircleV({d.x - 3, d.y - 2}, 2, fade(WHITE, 0.6f * alpha));
        break;
    }
    case Bubble::Listens: { // an ear, and a small heart
        const Vec2 e{c.x - 7, c.y};
        DrawRing(rv(e), 8.5f, 12.0f, -200, 60, 24, fade(pal::kInk, alpha));
        DrawLineEx({e.x + 5, e.y + 9}, {e.x - 1, e.y + 15}, 3.4f, fade(pal::kInk, alpha));
        DrawRing({e.x + 1, e.y}, 3.0f, 5.2f, -180, 60, 16, fade(pal::kInk, alpha));
        Ui::icon(Icon::Heart, {c.x + 14, c.y + 3}, 15 + 2 * std::sin(time * 5.0f),
                 fade(pal::kDawnPink, alpha));
        break;
    }
    case Bubble::Presses: { // sharp marks all round a finger that points
        for (int i = 0; i < 7; ++i) {
            const float ang = kPi + static_cast<float>(i) / 6.0f * kPi;
            const float jab = 13.0f + 3.0f * std::sin(time * 14.0f + static_cast<float>(i) * 2.0f);
            DrawLineEx({c.x + std::cos(ang) * 11, c.y + 6 + std::sin(ang) * 11},
                       {c.x + std::cos(ang) * (jab + 6), c.y + 6 + std::sin(ang) * (jab + 6)}, 3.0f,
                       fade(pal::kBad, alpha));
        }
        DrawRectangleRounded({c.x - 9, c.y + 2, 15, 11}, 0.5f, 6, fade(pal::kInk, alpha));
        DrawRectangleRounded({c.x - 9, c.y + 2, 24, 5}, 0.9f, 6, fade(pal::kInk, alpha));
        break;
    }
    case Bubble::NeedFood: { // an empty basket, with a blinking tuber above it
        for (int i = 0; i < 9; ++i) {
            const float y = c.y + 2 + static_cast<float>(i) * 1.6f;
            const float half = 15.0f - static_cast<float>(i) * 0.7f;
            DrawLineEx({c.x - half, y}, {c.x + half, y}, 1.8f,
                       fade(i % 3 == 0 ? pal::kInk : rgb(0xC9A15A), alpha));
        }
        if (std::fmod(time, 1.0f) < 0.6f) drawTuber({c.x, c.y - 9}, time, 0.62f);
        break;
    }
    case Bubble::Thanks:
        Ui::icon(Icon::Heart, c, 30 + 3 * std::sin(time * 6.0f), fade(pal::kDawnPink, alpha));
        break;
    }
}

void Art::drawVillageHome(Vec2 foot, int style) {
    // Earth-plaster facade colours: pale clay, with red ochre, charcoal and
    // white for the painted bands.
    static const Color kClay[3] = {rgb(0xB9835A), rgb(0xA8704A), rgb(0xC4915F)};
    static const Color kOchre[3] = {rgb(0x9E3B22), rgb(0x8A2E1C), rgb(0xA8462A)};
    const Color clay = kClay[style % 3];
    const Color ochre = kOchre[style % 3];
    const Color charcoal = rgb(0x2A1A14);
    const Color chalk = rgb(0xF2E6D0);
    const float w = 168.0f;
    const float h = 132.0f;
    const Rect wall{foot.x - w * 0.5f, foot.y - h, w, h};

    // Wooden beams sticking out of the top (like Sahelian mud-brick walls).
    for (int i = 0; i < 5; ++i) {
        const float x = wall.x + 14 + static_cast<float>(i) * (w - 28) / 4.0f;
        DrawRectangleRec({x - 3, wall.y - 10, 6, 16}, rgb(0x6A4424));
    }
    // The wall itself, with soft rounded top corners (hand-smoothed plaster).
    DrawRectangleRounded(rr(wall.expanded(3)), 0.12f, 6, fade(charcoal, 0.6f));
    DrawRectangleRounded(rr(wall), 0.12f, 6, clay);
    DrawRectangleRec({wall.x, wall.y + 6, w, 4}, fade(WHITE, 0.12f));

    // Top band: a row of triangles, black and white, outlined in ochre.
    const float bandY = wall.y + 16;
    DrawRectangleRec({wall.x + 6, bandY - 2, w - 12, 20}, ochre);
    for (float x = wall.x + 8; x + 14 <= wall.right() - 8; x += 14) {
        DrawTriangle({x, bandY + 16}, {x + 14, bandY + 16}, {x + 7, bandY}, charcoal);
        DrawTriangle({x + 3.5f, bandY + 16}, {x + 10.5f, bandY + 16}, {x + 7, bandY + 7}, chalk);
    }
    // Lower band: lozenges (diamonds) and dots.
    const float lowY = foot.y - 26;
    DrawRectangleRec({wall.x + 6, lowY - 8, w - 12, 16}, charcoal);
    for (float x = wall.x + 14; x < wall.right() - 10; x += 16) {
        DrawTriangle({x - 6, lowY}, {x + 6, lowY}, {x, lowY - 6}, chalk);
        DrawTriangle({x - 6, lowY}, {x, lowY + 6}, {x + 6, lowY}, chalk);
        DrawCircleV({x + 8, lowY}, 1.6f, ochre);
    }

    // The arched doorway, glowing warm from a fire inside.
    const float dw = 56.0f;
    const float dh = 74.0f;
    const Vec2 dc{foot.x, foot.y - dh + dw * 0.5f};
    DrawCircleV(rv(dc), dw * 0.5f + 4, chalk);
    DrawRectangleRec({foot.x - dw * 0.5f - 4, dc.y, dw + 8, foot.y - dc.y}, chalk);
    DrawCircleV(rv(dc), dw * 0.5f, rgb(0x2A100A));
    DrawRectangleRec({foot.x - dw * 0.5f, dc.y, dw, foot.y - dc.y}, rgb(0x2A100A));
    for (int k = 5; k >= 1; --k) // the fire's glow, strongest near the floor
        DrawCircleV({foot.x, foot.y - 10}, 6.0f * static_cast<float>(k),
                    fade(pal::kDawn, 0.07f * static_cast<float>(6 - k)));

    // A woven mat in front, calabash bowls on one side, tubers on the other.
    ellipse({foot.x, foot.y - 2}, 54, 6, fade(charcoal, 0.6f));
    for (int i = 0; i < 6; ++i)
        ellipse({foot.x, foot.y - 2}, 52 - static_cast<float>(i) * 8.0f,
                5.0f - static_cast<float>(i) * 0.6f, i % 2 ? rgb(0xC9A15A) : rgb(0x9C7A3A));
    for (int i = 0; i < 2; ++i) {
        const Vec2 b{wall.x + 20 + static_cast<float>(i) * 16, foot.y - 2};
        DrawCircleSector(rv(b), 9 - static_cast<float>(i) * 2, 0, 180, 12, charcoal);
        DrawCircleSector(rv(b), 7.5f - static_cast<float>(i) * 2, 0, 180, 12, rgb(0xD98E3A));
    }
    for (int i = 0; i < 4; ++i)
        ellipse({wall.right() - 30 + static_cast<float>(i % 3) * 8,
                 foot.y - 5 - static_cast<float>(i / 3) * 6},
                6, 3.5f, rgb(0x9C3D54));
}

void Art::drawBananaLeaf(Vec2 base, float length, float angle, Color c) {
    // A banana leaf is a long, wide paddle that arches out and droops, with a
    // pale midrib and edges torn into strips by the wind.
    const Vec2 dir{std::cos(angle), std::sin(angle)};
    constexpr int kSegs = 18;
    const auto spine = [&](float t) {
        // Arch up a little, then droop under its own weight.
        return base + dir * (length * t) +
               Vec2{0, -std::sin(t * kPi * 0.6f) * length * 0.10f + t * t * length * 0.45f};
    };
    const auto width = [&](float t) {
        return std::sin(std::min(1.0f, 0.12f + t * 0.95f) * kPi) * length * 0.21f;
    };
    for (int i = 0; i < kSegs; ++i) {
        const float t0 = static_cast<float>(i) / kSegs;
        const float t1 = static_cast<float>(i + 1) / kSegs;
        const Vec2 a0 = spine(t0);
        const Vec2 a1 = spine(t1);
        const Vec2 d = (a1 - a0).normalized();
        const Vec2 nrm{-d.y, d.x};
        const float tearL = (i == 11) ? 0.6f : 1.0f; // one or two wind tears
        const float tearR = (i == 7 || i == 14) ? 0.65f : 1.0f;
        const Vec2 l0 = a0 + nrm * width(t0);
        const Vec2 l1 = a1 + nrm * width(t1) * tearL;
        const Vec2 r0 = a0 - nrm * width(t0);
        const Vec2 r1 = a1 - nrm * width(t1) * tearR;
        DrawTriangle(rv(a0), rv(l1), rv(l0), c);
        DrawTriangle(rv(a0), rv(a1), rv(l1), c);
        DrawTriangle(rv(a0), rv(r0), rv(r1), mix(c, BLACK, 0.12f));
        DrawTriangle(rv(a0), rv(r1), rv(a1), mix(c, BLACK, 0.12f));
        DrawLineEx(rv(a0), rv(a1), 2.0f, mix(c, WHITE, 0.25f)); // midrib
    }
}

} // namespace lumbra

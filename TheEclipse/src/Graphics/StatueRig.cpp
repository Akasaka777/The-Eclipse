//==============================================================================
// StatueRig.cpp : 金属の仏像（ヴァジュラ・ラグナシュラ）の 2D パーツアニメーション
//   上半身だけが宙に浮く。背に炎の付いた光背、頭は螺髪と肉髻、長い耳たぶ、閉じた目と白毫。
//   腕は六本：上の二本は金剛杵、下の二本は小さな光輪を持ち、残りの二本は胸の前で腕組み。
//   腰から下は蓮の花びら（奥と手前の 2 列）で終わり、その下から光が漏れる。
//
//   部品：光背の輪・光背の光・胴・頭（閉じた目 / 開いた目）・上腕・前腕・手・金剛杵・小さな光輪・
//         蓮の花びら・下からの光。motion（kStatueMotion*）で攻撃の構えが変わる。
//==============================================================================
#include "Graphics/RigModels.h"

#include "Common/MathUtil.h"
#include "Graphics/DrawUtil.h"
#include "Graphics/RigCommon.h"
#include "Graphics/RigKit.h"

#include <cmath>
#include <cstdio>

namespace ecl {
namespace rig {

namespace {

using namespace kit;

constexpr float kTwoPi = 6.2831853f;

// 寸法（右向き・足元が原点。幅 130 × 高さ 160 の枠）
const Vec2 kHaloC(-3.0f, -117.0f);
constexpr float kHaloR = 64.0f;
const Vec2 kChest(0.0f, -62.0f);         // 胴の支点
const Vec2 kNeck(0.0f, -104.0f);         // 頭の支点
const Vec2 kUpperRoot(39.0f, -94.0f);    // 上の腕の付け根（x は左右で反転）
const Vec2 kLowerRoot(43.0f, -85.0f);
const Vec2 kFoldRoot(36.0f, -91.0f);     // 腕組みの腕
constexpr float kUpperLen = 35.0f;       // 上の腕の 1 節
constexpr float kLowerLen = 30.0f;
constexpr float kBaseY = -3.0f;          // 蓮の花びらの付け根

struct SLook
{
    ColorRGB metal, light, shade, face, glow;
    unsigned int seed = 51u;
};

SLook MakeSLook(const ActorArt& art)
{
    SLook L;
    L.metal = art.main;
    L.light = art.accent;
    L.shade = art.main.Scaled(0.62f);
    L.face = ColorRGB::Lerp(art.main, art.accent, 0.45f);
    L.glow = art.trim;
    return L;
}

std::string SKey(const SLook& L, float d)
{
    std::string key = "statue";
    AppendKey(key, L.metal);
    AppendKey(key, L.light);
    AppendKey(key, L.glow);
    return key + DensityKey(d);
}

Mat Bronze(const ColorRGB& c, unsigned int seed, float grain = kDown, float round = 4.0f)
{
    Mat m(c, Tex::Bronze, seed, grain);
    m.round = round;
    return m;
}

// 光背（中心が原点）：輪と、外へ伸びる炎
Part PaintHaloRing(const SLook& L, float d)
{
    const float R = kHaloR;
    PartPainter p(d, -R - 14.0f, -R - 14.0f, R + 14.0f, R + 14.0f);
    Mask m = p.Empty();
    const int flames = 18;
    for (int i = 0; i < flames; ++i) {
        const float a = static_cast<float>(i) * (kTwoPi / static_cast<float>(flames));
        const float len = (i % 2 == 0) ? 12.0f : 7.5f;
        const Vec2 dir(std::cos(a), std::sin(a));
        const Vec2 side(-dir.y, dir.x);
        const Vec2 base = dir * (R - 1.0f);
        m.Add(p.Shape(SP({ base + side * 3.4f, base + dir * (len * 0.5f) + side * 2.4f, base + dir * len + side * 1.2f,
                           base + dir * (len * 0.5f) - side * 1.0f, base - side * 3.4f }, 3)));
    }
    Path ring = paint::Ellipse(V(0.0f, 0.0f), R, R, 0.0f, 96);
    m.Add(p.Line(ring, 5.0f, true));
    p.Fill(m, Bronze(ColorRGB::Lerp(L.light, L.glow, 0.35f), L.seed + 1u, 0.0f, 2.0f));
    // 内側の細い輪
    p.Stroke(paint::Ellipse(V(0.0f, 0.0f), R * 0.86f, R * 0.86f, 0.0f, 96), 1.0f, L.glow, 0.9f, true);
    p.Stroke(ring, 1.0f, ColorRGB::Lerp(L.light, ColorRGB(255, 255, 255), 0.4f), 0.6f, true);
    return p.Finish();
}

Part PaintHaloGlow(const SLook& L, float d)
{
    const float R = kHaloR;
    PartPainter p(d, -R - 20.0f, -R - 20.0f, R + 20.0f, R + 20.0f, 0.5f);
    Mask m = p.Line(paint::Ellipse(V(0.0f, 0.0f), R, R, 0.0f, 96), 10.0f, true);
    p.Flat(paint::Blur(m, std::max(1, static_cast<int>(6.0f * d))), L.glow);
    return p.Finish(false);
}

// 胴（胸の中ほどが原点）
Part PaintTorso(const SLook& L, float d)
{
    PartPainter p(d, -52.0f, -56.0f, 52.0f, 44.0f);
    const unsigned int sd = L.seed + 11u;
    // 首（三道）
    const Path neck = SP({ V(-10.0f, -36.0f), V(-9.0f, -52.0f), V(9.0f, -52.0f), V(10.0f, -36.0f) }, 3);
    const Mask nm = p.Shape(neck);
    p.Fill(nm, Bronze(L.face.Scaled(0.92f), sd + 1u));
    for (int i = 0; i < 3; ++i) {
        const float y = -50.0f + 4.4f * static_cast<float>(i);
        p.Stroke(SO({ V(-8.0f, y + 1.0f), V(0.0f, y + 1.8f), V(8.0f, y + 1.0f) }), 0.5f, L.shade, 0.8f);
    }
    // なで肩から丸い肩、脇で締まり、腹はふくよかに、腰で少し広がる
    const Path body = SP({ V(-12.0f, -46.0f), V(-26.0f, -43.0f), V(-40.0f, -38.0f), V(-47.0f, -30.0f), V(-46.0f, -19.0f),
                           V(-39.0f, -11.0f), V(-35.0f, 2.0f), V(-32.0f, 18.0f), V(-34.0f, 38.0f), V(34.0f, 38.0f), V(32.0f, 18.0f),
                           V(35.0f, 2.0f), V(39.0f, -11.0f), V(46.0f, -19.0f), V(47.0f, -30.0f), V(40.0f, -38.0f), V(26.0f, -43.0f),
                           V(12.0f, -46.0f) }, 5);
    const Mask bm = p.Shape(body);
    p.Fill(bm, Bronze(L.metal, sd, kDown, 12.0f));
    BlendIn(p, bm, p.Box(-60.0f, -60.0f, -6.0f, 50.0f), L.light, 0.22f, 8.0f);
    BlendIn(p, bm, p.Box(14.0f, -60.0f, 60.0f, 50.0f), L.shade, 0.35f, 8.0f);
    // 肩の丸み・胸と腹の線
    for (int sgn = -1; sgn <= 1; sgn += 2) {
        const float sx = static_cast<float>(sgn);
        p.Stroke(SO({ V(sx * 38.0f, -36.0f), V(sx * 36.0f, -26.0f), V(sx * 39.0f, -14.0f) }), 0.6f, L.shade.Scaled(0.85f), 0.6f);
        p.Shade(p.Oval(sx * 22.0f, -6.0f, 13.0f, 4.0f), 0.18f, 2);
    }
    p.Stroke(SO({ V(-28.0f, -14.0f), V(-14.0f, -9.0f), V(-3.0f, -12.0f) }), 0.8f, L.shade.Scaled(0.8f), 0.8f);
    p.Stroke(SO({ V(3.0f, -12.0f), V(14.0f, -9.0f), V(28.0f, -14.0f) }), 0.8f, L.shade.Scaled(0.8f), 0.8f);
    p.Stroke(SO({ V(-12.0f, 14.0f), V(0.0f, 16.0f), V(12.0f, 14.0f) }), 0.6f, L.shade.Scaled(0.8f), 0.6f);
    p.Flat(p.Oval(0.0f, 22.0f, 1.4f, 1.0f), L.shade.Scaled(0.6f));
    // 条帛（肩から腰へ掛けた帯）
    const Path sash = SO({ V(-40.0f, -36.0f), V(-12.0f, -6.0f), V(12.0f, 18.0f), V(30.0f, 34.0f) });
    Mask band = p.Line(sash, 6.0f);
    band.Keep(paint::Dilate(bm, 0.4f * d));
    p.Fill(band, Bronze(L.shade.Scaled(1.1f), sd + 2u, 0.8f, 2.0f));
    Edge(p, SO({ V(-42.0f, -33.0f), V(-14.0f, -3.0f), V(10.0f, 21.0f), V(28.0f, 37.0f) }), 0.45f, 0.7f, false);
    Edge(p, SO({ V(-38.0f, -39.0f), V(-10.0f, -9.0f), V(14.0f, 15.0f), V(32.0f, 31.0f) }), 0.45f, 0.7f, false);
    // 首飾り（玉を連ねた弧）
    for (int i = 0; i <= 8; ++i) {
        const float t = static_cast<float>(i) / 8.0f;
        const float x = (t - 0.5f) * 44.0f;
        const float y = -39.0f + std::sin(t * 3.14159f) * 11.0f;
        const float r = (i == 4) ? 2.6f : 1.8f;
        p.Flat(p.Oval(x + 0.3f, y + 0.4f, r, r), kInkColor, 0.7f);
        p.Fill(p.Oval(x, y, r, r), Bronze(i == 4 ? L.glow : L.light, sd + 3u + static_cast<unsigned int>(i), 0.0f, 1.0f));
    }
    // 金属のつや
    p.Shine(paint::Blur(p.Line(SO({ V(-34.0f, -30.0f), V(-30.0f, -8.0f), V(-26.0f, 20.0f) }), 1.4f),
                        std::max(1, static_cast<int>(1.0f * d))), 0.35f);
    return p.Finish();
}

// 頭（首の付け根が原点）
Part PaintHead(const SLook& L, float d, bool open)
{
    PartPainter p(d, -28.0f, -60.0f, 28.0f, 4.0f);
    const unsigned int sd = L.seed + 21u;
    const Vec2 c(0.0f, -24.0f);
    const float r = 19.0f;
    // 長い耳たぶ
    for (int sgn = -1; sgn <= 1; sgn += 2) {
        const float sx = static_cast<float>(sgn);
        // 頭の横に沿って垂れる耳と、ふくらんだ耳たぶ
        const Path ear = SP({ V(sx * 16.5f, -33.0f), V(sx * 20.0f, -31.0f), V(sx * 20.5f, -22.0f), V(sx * 20.0f, -13.0f),
                              V(sx * 20.6f, -7.0f), V(sx * 18.6f, -3.6f), V(sx * 16.2f, -5.0f), V(sx * 16.0f, -14.0f),
                              V(sx * 15.6f, -24.0f) }, 4);
        p.Fill(p.Shape(ear), Bronze(L.face.Scaled(0.95f), sd + 1u));
        Edge(p, ear, 0.45f, 0.8f);
        p.Stroke(SO({ V(sx * 18.4f, -29.0f), V(sx * 18.8f, -20.0f), V(sx * 18.0f, -12.0f) }), 0.45f, L.shade, 0.7f);
        p.Flat(p.Oval(sx * 18.4f, -6.4f, 1.0f, 1.4f), L.shade, 0.6f);
    }
    // 肉髻（頭頂の盛り上がり）
    const Mask bump = p.Oval(c.x, c.y - r * 1.0f, r * 0.52f, r * 0.46f);
    p.Fill(bump, Bronze(L.metal.Scaled(0.75f), sd + 2u));
    // 顔
    const Mask face = p.Shape(paint::Ellipse(c, r * 0.95f, r, 0.0f, 64));
    p.Fill(face, Bronze(L.face, sd + 3u, kDown, 7.0f));
    // 螺髪（頭の上半分。小さな巻き毛の粒を並べる）
    Mask cap = p.Shape(paint::Ellipse(c, r * 0.99f, r * 1.02f, 0.0f, 64));
    cap.Keep(p.Shape(SP({ V(-24.0f, -60.0f), V(24.0f, -60.0f), V(24.0f, -27.0f), V(12.0f, -30.0f), V(0.0f, -31.5f), V(-12.0f, -30.0f),
                          V(-24.0f, -27.0f) }, 3)));
    cap.Add(bump);
    p.Fill(cap, Bronze(L.metal.Scaled(0.72f), sd + 4u, kDown, 5.0f));
    {
        const Vec2 bc(c.x, c.y - r * 1.0f);
        const float step = 2.6f;
        int rowIndex = 0;
        for (float y = c.y - r * 1.48f; y < -26.0f; y += step * 0.86f, ++rowIndex) {
            const float off = (rowIndex % 2 == 0) ? 0.0f : step * 0.5f;
            for (float x = -r - step + off; x <= r + step; x += step) {
                const float ex = (x - c.x) / (r * 0.95f), ey = (y - c.y) / (r * 1.0f);
                const float bx = (x - bc.x) / (r * 0.5f), by = (y - bc.y) / (r * 0.44f);
                const bool inHead = (ex * ex + ey * ey < 0.92f) && (y < -31.0f + 0.0078f * x * x);
                const bool inBump = (bx * bx + by * by < 0.85f);
                if (!inHead && !inBump) continue;
                p.Flat(p.Oval(x + 0.3f, y + 0.4f, 1.3f, 1.2f), L.shade.Scaled(0.7f), 0.8f);
                p.Flat(p.Oval(x, y, 1.15f, 1.05f), L.metal.Scaled(0.92f));
                p.Shine(p.Oval(x - 0.4f, y - 0.4f, 0.4f, 0.35f), 0.45f);
            }
        }
    }
    // 肉髻の珠
    p.Flat(p.Oval(c.x, c.y - r * 1.16f, 2.2f, 2.0f), L.glow);
    p.Shine(p.Oval(c.x - 0.6f, c.y - r * 1.2f, 0.7f, 0.6f), 0.8f);
    // 眉・目・白毫・鼻・口
    for (int sgn = -1; sgn <= 1; sgn += 2) {
        const float ex = c.x + static_cast<float>(sgn) * r * 0.36f + r * 0.04f;
        p.Stroke(SO({ V(ex - r * 0.26f, c.y - r * 0.02f), V(ex, c.y - r * 0.1f), V(ex + r * 0.26f, c.y - r * 0.02f) }), 0.6f, L.shade,
                 0.9f);
        if (open) {
            const Path eye = PL({ V(ex - r * 0.2f, c.y + r * 0.14f), V(ex + r * 0.2f, c.y + r * 0.1f), V(ex + r * 0.12f, c.y + r * 0.2f),
                                  V(ex - r * 0.14f, c.y + r * 0.22f) });
            p.Flat(p.Shape(eye), ColorRGB(255, 250, 230));
            p.Flat(paint::Blur(p.Shape(eye), std::max(1, static_cast<int>(1.0f * d))), L.glow, 0.6f);
        } else {
            p.Stroke(SO({ V(ex - r * 0.2f, c.y + r * 0.1f), V(ex, c.y + r * 0.18f), V(ex + r * 0.2f, c.y + r * 0.1f) }), 0.6f, kInkColor,
                     0.9f);
        }
    }
    p.Flat(p.Oval(c.x + r * 0.04f, c.y - r * 0.26f, 1.4f, 1.4f), L.glow);
    p.Stroke(SO({ V(c.x + r * 0.04f, c.y + r * 0.02f), V(c.x + r * 0.1f, c.y + r * 0.3f), V(c.x - r * 0.02f, c.y + r * 0.36f) }), 0.5f,
             L.shade, 0.8f);
    p.Stroke(SO({ V(c.x - r * 0.16f, c.y + r * 0.54f), V(c.x + r * 0.04f, c.y + r * 0.58f), V(c.x + r * 0.2f, c.y + r * 0.54f) }), 0.6f,
             kInkColor, 0.85f);
    return p.Finish();
}

Part PaintArmSeg(const SLook& L, float d, float len, float ra, float rb, unsigned int seed, bool bracelet)
{
    const float wmax = std::max(ra, rb) + 4.0f;
    PartPainter p(d, -wmax, -ra - 4.0f, wmax, len + rb + 4.0f);
    const Vec2 a(0.0f, 0.0f), b(0.0f, len);
    const Mask shape = p.Shape(paint::Limb(a, b, ra, rb, 0.6f, 0.4f));
    const Mask shade = p.LimbShade(a, b, ra, rb, shape, true, true);
    p.Fill(shape, Bronze(L.metal, L.seed + seed, kDown, 3.0f), &shade);
    if (bracelet) {
        Mask band = p.Box(-wmax, len - 6.0f, wmax, len - 3.0f);
        band.Keep(shape);
        p.Fill(band, Bronze(L.light, L.seed + seed + 1u, 0.0f, 1.0f));
        Edge(p, PL({ V(-rb, len - 6.0f), V(rb, len - 6.0f) }), 0.4f, 0.6f, false);
    }
    return p.Finish();
}

// 手（手首が原点、指先は下）
Part PaintHand(const SLook& L, float d)
{
    PartPainter p(d, -8.0f, -4.0f, 8.0f, 14.0f);
    const Path palm = SP({ V(-4.6f, -1.0f), V(4.6f, -1.0f), V(5.6f, 6.0f), V(3.4f, 11.0f), V(-1.0f, 12.0f), V(-5.0f, 8.0f) }, 4);
    p.Fill(p.Shape(palm), Bronze(L.face, L.seed + 31u, kDown, 2.0f));
    for (int i = 0; i < 3; ++i) {
        const float x = -2.4f + 2.4f * static_cast<float>(i);
        p.Stroke(SO({ V(x, 6.0f), V(x + 0.3f, 10.6f) }), 0.35f, L.shade, 0.8f);
    }
    return p.Finish();
}

// 金剛杵（握りが原点、縦長）
Part PaintVajra(const SLook& L, float d)
{
    PartPainter p(d, -8.0f, -18.0f, 8.0f, 18.0f);
    Mask m = p.Shape(paint::Limb(V(0.0f, -10.0f), V(0.0f, 10.0f), 1.6f, 1.6f));
    m.Add(p.Oval(0.0f, 0.0f, 3.0f, 2.4f));
    for (int end = -1; end <= 1; end += 2) {
        const float e = static_cast<float>(end);
        m.Add(p.Oval(0.0f, e * 9.0f, 2.6f, 1.6f));
        for (int prong = -1; prong <= 1; ++prong) {
            const float px = static_cast<float>(prong);
            m.Add(p.Line(SO({ V(px * 1.0f, e * 9.6f), V(px * 4.2f, e * 13.0f), V(px * 2.0f, e * 16.6f) }), 1.1f));
        }
    }
    p.Fill(m, Bronze(L.light, L.seed + 41u, kDown, 1.2f));
    return p.Finish();
}

// 小さな光輪（中心が原点）
Part PaintRing(const SLook& L, float d)
{
    PartPainter p(d, -12.0f, -12.0f, 12.0f, 12.0f);
    Mask m = p.Line(paint::Ellipse(V(0.0f, 0.0f), 7.6f, 7.6f, 0.0f, 48), 1.8f, true);
    for (int i = 0; i < 8; ++i) {
        const float a = static_cast<float>(i) * (kTwoPi / 8.0f);
        const Vec2 dir(std::cos(a), std::sin(a));
        const Vec2 side(-dir.y, dir.x);
        m.Add(p.Shape(PL({ dir * 8.0f + side * 1.4f, dir * 11.0f, dir * 8.0f - side * 1.4f })));
    }
    p.Fill(m, Bronze(ColorRGB::Lerp(L.light, L.glow, 0.5f), L.seed + 51u, 0.0f, 1.0f));
    return p.Finish();
}

// 蓮の花びら（付け根が原点、上へ）
Part PaintPetal(const SLook& L, float d)
{
    PartPainter p(d, -14.0f, -30.0f, 14.0f, 3.0f);
    const float w = 12.0f, h = 26.0f;
    const Path petal = SP({ V(-w, 0.0f), V(-w * 0.75f, -h * 0.55f), V(0.0f, -h), V(w * 0.75f, -h * 0.55f), V(w, 0.0f) }, 5);
    const Mask m = p.Shape(petal);
    p.Fill(m, Bronze(ColorRGB::Lerp(L.metal, L.light, 0.3f), L.seed + 61u, -kDown, 4.0f));
    BlendIn(p, m, p.Box(-14.0f, -30.0f, 14.0f, -h * 0.6f), L.light, 0.35f, 3.0f);
    p.Stroke(SO({ V(0.0f, -h * 0.88f), V(0.0f, -h * 0.15f) }), 0.6f, L.light, 0.8f);
    p.Stroke(SO({ V(-w * 0.45f, -h * 0.3f), V(0.0f, -h * 0.75f) }), 0.4f, L.shade, 0.6f);
    p.Stroke(SO({ V(w * 0.45f, -h * 0.3f), V(0.0f, -h * 0.75f) }), 0.4f, L.shade, 0.6f);
    return p.Finish();
}

Part PaintUnderLight(const SLook& L, float d)
{
    PartPainter p(d, -70.0f, -30.0f, 70.0f, 30.0f, 0.5f);
    p.Flat(paint::Blur(p.Oval(0.0f, 0.0f, 50.0f, 14.0f), std::max(1, static_cast<int>(10.0f * d))), L.glow);
    return p.Finish(false);
}

Part PaintHandGlow(const SLook& L, float d)
{
    PartPainter p(d, -24.0f, -24.0f, 24.0f, 24.0f, 0.5f);
    p.Flat(paint::Blur(p.Oval(0.0f, 0.0f, 10.0f, 10.0f), std::max(1, static_cast<int>(6.0f * d))), L.glow);
    return p.Finish(false);
}

PartSet BuildStatue(const SLook& L, float d)
{
    PartSet set;
    set.parts["halo"] = PaintHaloRing(L, d);
    set.parts["halo_glow"] = PaintHaloGlow(L, d);
    set.parts["torso"] = PaintTorso(L, d);
    set.parts["head"] = PaintHead(L, d, false);
    set.parts["head_open"] = PaintHead(L, d, true);
    set.parts["arm_u"] = PaintArmSeg(L, d, kUpperLen, 5.4f, 4.6f, 71u, false);
    set.parts["arm_l"] = PaintArmSeg(L, d, kUpperLen, 4.6f, 4.0f, 81u, true);
    set.parts["arm_u2"] = PaintArmSeg(L, d, kLowerLen, 5.0f, 4.4f, 91u, false);
    set.parts["arm_l2"] = PaintArmSeg(L, d, kLowerLen, 4.4f, 3.8f, 101u, true);
    set.parts["hand"] = PaintHand(L, d);
    set.parts["vajra"] = PaintVajra(L, d);
    set.parts["ring"] = PaintRing(L, d);
    set.parts["petal"] = PaintPetal(L, d);
    set.parts["under"] = PaintUnderLight(L, d);
    set.parts["hand_glow"] = PaintHandGlow(L, d);
    return set;
}

} // namespace

void DrawStatueRig(const Rect& rect, int facing, PoseKind pose, float phase, const ActorArt& art, int alpha, float flash,
                   int variant)
{
    const SLook L = MakeSLook(art);
    const float s = rect.Height() / kBaseHeight;
    if (s <= 0.0f) return;
    const float aspect = rect.Width() / rect.Height();
    const float sx = s * math::Clamp(aspect / 0.81f, 0.85f, 1.2f);
    const float density = DensityFor(std::max(s, sx));
    const std::string key = SKey(L, density);
    const PartSet& set = *CachedSet(key, [&]() { return BuildStatue(L, density); });

    const bool dead = (pose == PoseKind::Dead);
    const bool attacking = (pose == PoseKind::Attack || pose == PoseKind::Skill);
    const float deadT = dead ? Ease(phase) : 0.0f;
    // ふだんはゆっくり上下に揺れる（攻撃中は止める）。倒れると沈む
    const float bob = (!attacking && !dead) ? std::sin(phase * kTwoPi) * 2.4f : 0.0f;
    const Xf world = Translate(rect.CenterX(), rect.bottom + (bob + deadT * 8.0f) * s) * Scale(facing >= 0 ? sx : -sx, s);
    Scene scene(set, world, key);

    // 攻撃の進み（予備動作で charge 0 → 1、振り切りで strike 0 → 1）
    float charge = 0.0f, strike = 0.0f;
    if (attacking) {
        const float p = math::Clamp(phase, 0.0f, 1.0f);
        if (p < 0.36f) {
            charge = p / 0.36f;
        } else {
            charge = 1.0f;
            strike = (p - 0.36f) / 0.64f;
        }
    }
    const float k = Ease(charge);
    const float ks = Ease(math::MinF(1.0f, strike * 2.0f));
    const float bright = dead ? MixF(1.0f, 0.62f, deadT) : 1.0f;

    // 光背
    if (!dead) scene.AddGlow("halo_glow", At(kHaloC, 0.0f), L.glow, attacking ? 150 : 100);
    int g = 1;
    scene.Add("halo", At(kHaloC, phase * kTwoPi / 18.0f * (dead ? 0.2f : 1.0f)), g++, bright);

    // 腕（上の二本・下の二本は体の後ろ）
    Vec2 upperHand[2], lowerHand[2];
    float upperA[2] = { 0.0f, 0.0f }, lowerA[2] = { 0.0f, 0.0f };
    for (int i = 0; i < 2; ++i) {
        const float sd = (i == 0) ? -1.0f : 1.0f;   // -1 が後ろ側、+1 が向いている側
        const Vec2 upperRoot(kUpperRoot.x * sd, kUpperRoot.y);
        const Vec2 lowerRoot(kLowerRoot.x * sd, kLowerRoot.y);
        Vec2 uh(83.0f * sd, -144.0f + std::sin(phase * kTwoPi + sd) * 1.6f);
        Vec2 lh(96.0f * sd, -64.0f);
        switch (variant) {
        case kStatueMotionVolley:
            uh = Mix(Mix(uh, V(62.0f * sd, -166.0f), k), V(120.0f + 8.0f * sd, -106.0f), ks);
            break;
        case kStatueMotionThunder:
            uh = Mix(uh, V(29.0f * sd, -192.0f), k);
            lh = Mix(lh, V(104.0f * sd, -96.0f), k * 0.6f);
            break;
        case kStatueMotionHalo:
            lh = Mix(Mix(lh, V(127.0f * sd, -77.0f), k), V(133.0f * sd, -42.0f), ks);
            break;
        case kStatueMotionDive:
            uh = Mix(uh, V(52.0f * sd, 6.0f), k);
            lh = Mix(lh, V(81.0f * sd, -3.0f), k);
            break;
        default:
            break;
        }
        if (dead) {
            uh = Mix(uh, V(60.0f * sd, -40.0f), deadT);
            lh = Mix(lh, V(70.0f * sd, -10.0f), deadT);
        }
        const float b = bright * ((sd > 0.0f) ? 1.0f : 0.84f);
        auto arm = [&](const Vec2& root, const Vec2& target, float len, const char* up, const char* lo, Vec2& handOut,
                       float& angOut) {
            const Vec2 hand = ClampReach(root, target, len * 2.0f - 0.5f);
            const Vec2 elbow = Joint(root, hand, len, len, sd);
            scene.Add(up, At(root, AngleOfDown(elbow - root)), g, b);
            scene.Add(lo, At(elbow, AngleOfDown(hand - elbow)), g, b);
            angOut = AngleOfDown(hand - elbow);
            scene.Add("hand", At(hand, angOut), g, b);
            ++g;
            handOut = hand;
            scene.Bone(up, root, elbow);
        };
        arm(upperRoot, uh, kUpperLen, "arm_u", "arm_l", upperHand[i], upperA[i]);
        arm(lowerRoot, lh, kLowerLen, "arm_u2", "arm_l2", lowerHand[i], lowerA[i]);
        // 持ち物
        scene.Add("vajra", At(upperHand[i] + DirOf(upperA[i]) * 7.0f, 0.0f), g++, b);
        scene.Add("ring", At(lowerHand[i] + DirOf(lowerA[i]) * 9.0f, phase * kTwoPi * 0.5f), g++, b);
    }

    // 蓮の台座（奥の列）と、その下から漏れる光
    if (!dead) {
        const float pulse = 0.75f + 0.25f * std::sin(phase * kTwoPi * 2.0f);
        scene.AddGlow("under", At(V(0.0f, 2.0f), 0.0f) * Scale(pulse * 1.2f, pulse), L.glow, 170);
    }
    for (int i = 0; i < 6; ++i) {
        const float x = (static_cast<float>(i) - 2.5f) * 19.5f;
        const float sway = std::sin(phase * kTwoPi + static_cast<float>(i)) * 0.03f;
        scene.Add("petal", At(V(x, kBaseY - 2.0f), (x / 60.0f) * 0.35f + sway) * Scale(0.95f, 0.92f), g, bright * 0.72f);
    }
    ++g;

    // 胴
    scene.Add("torso", At(kChest, 0.0f), g++, bright);
    scene.Bone("spine", kChest, kNeck);

    // 蓮の台座（手前の列：腰の下端を覆う）
    for (int i = 0; i < 5; ++i) {
        const float x = (static_cast<float>(i) - 2.0f) * 22.0f;
        const float sway = std::sin(phase * kTwoPi + static_cast<float>(i) * 1.7f) * 0.03f;
        scene.Add("petal", At(V(x, kBaseY), (x / 60.0f) * 0.25f + sway) * Scale(1.08f, 1.04f), g, bright);
    }
    ++g;

    // 頭
    const float headTilt = dead ? 0.25f * deadT : std::sin(phase * kTwoPi * 0.5f) * 0.02f;
    const Xf headXf = At(kNeck + V(4.0f, 0.0f), headTilt);
    scene.Add((attacking && !dead) ? "head_open" : "head", headXf, g++, bright);
    scene.Face(headXf.Apply(V(0.0f, -24.0f)), 21.0f);

    // 腕組みの二本（胸の前で交差させる）
    for (int i = 0; i < 2; ++i) {
        const float sd = (i == 0) ? -1.0f : 1.0f;
        const Vec2 root(kFoldRoot.x * sd, kFoldRoot.y);
        const Vec2 elbow(44.0f * sd, -61.0f);
        const Vec2 hand(-19.5f * sd, -69.0f);
        scene.Add("arm_u2", At(root, AngleOfDown(elbow - root)), g, bright);
        scene.Add("arm_l2", At(elbow, AngleOfDown(hand - elbow)) * Scale(1.0f, (hand - elbow).Length() / kLowerLen), g, bright);
        scene.Add("hand", At(hand, AngleOfDown(hand - elbow)), g, bright);
        ++g;
    }

    // 攻撃の溜めで持ち物が光る
    if (attacking && !dead) {
        const bool upperActive = (variant == kStatueMotionVolley || variant == kStatueMotionThunder || variant == kStatueMotionDive);
        const bool lowerActive = (variant == kStatueMotionHalo || variant == kStatueMotionDive);
        const float r = 1.0f + 1.4f * k;
        for (int i = 0; i < 2; ++i) {
            if (upperActive) scene.AddGlow("hand_glow", At(upperHand[i], 0.0f) * Scale(r, r), L.glow, 200);
            if (lowerActive) scene.AddGlow("hand_glow", At(lowerHand[i], 0.0f) * Scale(r, r), L.glow, 200);
        }
    }

    scene.Draw(alpha, flash, art.shade);
}

} // namespace rig
} // namespace ecl

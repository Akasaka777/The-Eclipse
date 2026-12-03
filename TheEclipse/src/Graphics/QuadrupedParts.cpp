//==============================================================================
// QuadrupedParts.cpp : 四足の獣と竜の部品の絵
//   胴（前・後ろ）・首・頭・下顎・口の中・耳（角）・たてがみ・脚（上腕・前腕・太もも・すね・かかと・足先）・
//   尾の節・竜の翼（腕と指）。座標は部品ごと（関節の支点が原点・右向き・リグ単位）。
//   手足と尾と首は支点から下（+y）へ伸びる形で塗り、骨の向きへ回して使う。
//==============================================================================
#include "Graphics/QuadrupedModel.h"

#include "Graphics/RigKit.h"

#include <cmath>
#include <cstdio>

namespace ecl {
namespace rig {
namespace quad {

using namespace kit;

namespace {

constexpr float kBackward = 2.95f;   // 毛並み・鱗の流れ（頭から尾へ）

// 大きな部品は丸みの幅を広く取って立体に見せる
Mat MR(const ColorRGB& c, Tex t, unsigned int seed, float grain, float round)
{
    Mat m(c, t, seed, grain);
    m.round = round;
    m.light = 0.42f;
    m.shadow = 0.55f;
    return m;
}

Tex HideTex(const Look& L)
{
    switch (L.kind) {
    case Kind::Wolf:     return Tex::Fur;
    case Kind::Devourer: return Tex::Leather;
    default:             return Tex::Scale;
    }
}

// 手足の太さ
struct Radii { float ra, rb, bulge, at; };

// 手足の一般形：支点から下へ len、太さ ra → rb
Part PaintLimb(const Look& L, float d, float len, const Radii& r, unsigned int seed,
               const std::function<void(PartPainter&, const Mask&)>& extra = nullptr)
{
    const float wmax = std::max(r.ra, r.rb) + r.bulge + 8.0f;
    PartPainter p(d, -wmax, -r.ra - 8.0f, wmax, len + r.rb + 8.0f);
    const Vec2 a(0.0f, 0.0f), b(0.0f, len);
    const Mask shape = p.Shape(paint::Limb(a, b, r.ra, r.rb, r.bulge, r.at));
    const Mask shade = p.LimbShade(a, b, r.ra, r.rb, shape, true, true);
    p.Fill(shape, M(L.hide, HideTex(L), L.seed + seed), &shade);
    if (extra) extra(p, shape);
    return p.Finish();
}

// 毛の房を縁に足す（a → b の手足の両側）
void FurFringe(PartPainter& p, Mask& shape, const Vec2& a, const Vec2& b, float ra, float rb, int count, float len,
               unsigned int seed, bool left = true, bool right = true)
{
    const Vec2 dir = (b - a).Normalized();
    const Vec2 side(-dir.y, dir.x);
    for (int i = 0; i < count; ++i) {
        const float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(count);
        const float r = MixF(ra, rb, t);
        const Vec2 c = Mix(a, b, t);
        const float l = len * (0.7f + 0.6f * paint::Noise(static_cast<float>(i) * 2.3f, 1.7f, seed));
        for (int s = -1; s <= 1; s += 2) {
            if ((s < 0 && !left) || (s > 0 && !right)) continue;
            const float sf = static_cast<float>(s);
            const Vec2 base = c + side * (r * 0.75f * sf);
            const Vec2 tip = c + side * ((r + l * 0.6f) * sf) + dir * (l * 1.3f);
            shape.Add(p.Shape(SP({ base - dir * (l * 0.5f), base + side * (l * 0.35f * sf) + dir * (l * 0.3f), tip,
                                   base + dir * (l * 0.7f) }, 4)));
        }
    }
}

// 背のトゲ（a から根元の幅 w、高さ h の向き up へ）
Path Spike(const Vec2& base, const Vec2& up, float w, float h, float bend)
{
    const Vec2 u = up.Normalized();
    const Vec2 s(-u.y, u.x);
    return SP({ base - s * w, base + u * (h * 0.5f) + s * (bend * h * 0.15f - w * 0.35f), base + u * h + s * (bend * h * 0.3f),
                base + u * (h * 0.45f) + s * (w * 0.35f + bend * h * 0.1f), base + s * w }, 4);
}

//------------------------------------------------------------------------------
// 胴（前：肩と胸。支点は背骨の中ほど）
//------------------------------------------------------------------------------
Part PaintTorsoFront(const Look& L, float d)
{
    PartPainter p(d, -32.0f, -66.0f, 72.0f, 52.0f);
    const unsigned int sd = L.seed + 11u;
    switch (L.kind) {
    case Kind::Wolf: {
        Mask shape = p.Shape(SP({ V(-24.0f, -24.0f), V(-6.0f, -30.0f), V(14.0f, -35.0f), V(30.0f, -34.0f), V(44.0f, -29.0f),
                                  V(56.0f, -17.0f), V(63.0f, -2.0f), V(62.0f, 14.0f), V(54.0f, 30.0f), V(38.0f, 40.0f),
                                  V(18.0f, 37.0f), V(2.0f, 28.0f), V(-24.0f, 22.0f) }));
        // 胸の飾り毛
        FurFringe(p, shape, V(54.0f, 18.0f), V(30.0f, 40.0f), 6.0f, 5.0f, 5, 4.0f, sd, false, true);
        p.Fill(shape, MR(L.hide, Tex::Fur, sd, kBackward, 11.0f));
        BlendIn(p, shape, p.Shape(SP({ V(-30.0f, 20.0f), V(10.0f, 24.0f), V(40.0f, 16.0f), V(64.0f, -4.0f), V(74.0f, 60.0f),
                                       V(-30.0f, 60.0f) })), L.belly, 0.55f, 4.0f);
        BlendIn(p, shape, p.Shape(SP({ V(-30.0f, -40.0f), V(40.0f, -44.0f), V(46.0f, -26.0f), V(10.0f, -24.0f), V(-30.0f, -18.0f) })),
                L.dark, 0.45f, 4.0f);
        for (int i = 0; i < 6; ++i) {
            const float x = -12.0f + 10.0f * static_cast<float>(i);
            p.Stroke(SO({ V(x + 3.0f, -22.0f + i % 2 * 3.0f), V(x - 1.0f, -14.0f + i % 2 * 3.0f) }), 0.5f, L.dark, 0.45f);
        }
        p.Shade(p.Line(SO({ V(20.0f, -8.0f), V(26.0f, 8.0f), V(24.0f, 24.0f) }), 2.0f), 0.18f, 2);
        break;
    }
    case Kind::Lizard: {
        const Mask body = p.Shape(SP({ V(-24.0f, -19.0f), V(0.0f, -23.0f), V(24.0f, -23.0f), V(42.0f, -18.0f), V(55.0f, -8.0f),
                                       V(58.0f, 6.0f), V(50.0f, 18.0f), V(30.0f, 24.0f), V(8.0f, 24.0f), V(-24.0f, 21.0f) }));
        // 背のトゲ（体の後ろに塗る）
        for (int i = 0; i < 5; ++i) {
            const float x = -14.0f + 13.0f * static_cast<float>(i);
            const float top = -23.0f + (x > 24.0f ? (x - 24.0f) * 0.28f : 0.0f);
            const Path sp = Spike(V(x, top + 3.0f), V(-0.25f, -1.0f), 3.4f, 9.0f - static_cast<float>(i % 2) * 2.0f, -1.0f);
            p.Fill(p.Shape(sp), M(L.horn, Tex::Bone, sd + static_cast<unsigned int>(i)));
            Edge(p, sp, 0.4f, 0.8f);
        }
        p.Fill(body, MR(L.hide, Tex::Scale, sd, kBackward, 8.0f));
        BlendIn(p, body, p.Shape(SP({ V(-30.0f, 12.0f), V(20.0f, 16.0f), V(50.0f, 8.0f), V(64.0f, 40.0f), V(-30.0f, 40.0f) })),
                L.belly, 0.6f, 3.0f);
        // 溶岩のひび
        GlowLine(p, SO({ V(-18.0f, -12.0f), V(-6.0f, -6.0f), V(2.0f, -12.0f), V(12.0f, -4.0f) }), 0.9f, L.glow, &body);
        GlowLine(p, SO({ V(20.0f, -16.0f), V(28.0f, -8.0f), V(26.0f, 2.0f), V(36.0f, 8.0f) }), 0.8f, L.glow, &body);
        GlowLine(p, SO({ V(-10.0f, 10.0f), V(4.0f, 14.0f), V(18.0f, 10.0f) }), 0.6f, L.glow, &body);
        Edge(p, SO({ V(-22.0f, 14.0f), V(10.0f, 18.0f), V(44.0f, 12.0f) }, 4), 0.4f, 0.4f, false);
        break;
    }
    case Kind::Devourer: {
        const Mask body = p.Shape(SP({ V(-24.0f, -28.0f), V(-4.0f, -38.0f), V(20.0f, -45.0f), V(40.0f, -39.0f), V(54.0f, -25.0f),
                                       V(62.0f, -6.0f), V(62.0f, 14.0f), V(54.0f, 30.0f), V(36.0f, 42.0f), V(14.0f, 40.0f),
                                       V(-4.0f, 32.0f), V(-24.0f, 28.0f) }));
        // 背の大きな骨のトゲ
        const Vec2 bases[] = { V(-8.0f, -34.0f), V(12.0f, -42.0f), V(32.0f, -40.0f) };
        for (int i = 0; i < 3; ++i) {
            const Path sp = Spike(bases[i], V(-0.45f, -1.0f), 5.0f, 20.0f + static_cast<float>(i == 1) * 6.0f, -1.2f);
            p.Fill(p.Shape(sp), M(L.horn, Tex::Bone, sd + 3u + static_cast<unsigned int>(i), -2.0f));
            Edge(p, sp, 0.5f, 0.85f);
        }
        p.Fill(body, MR(L.hide, Tex::Leather, sd, kDown, 12.0f));
        // 背の骨の板（重なった甲羅）
        for (int i = 0; i < 3; ++i) {
            const float x = -14.0f + 20.0f * static_cast<float>(i);
            const float y = -36.0f - static_cast<float>(i == 1) * 6.0f + static_cast<float>(i == 2) * 2.0f;
            Mask plate = p.Shape(SP({ V(x - 12.0f, y + 8.0f), V(x - 6.0f, y - 2.0f), V(x + 8.0f, y - 5.0f), V(x + 16.0f, y + 2.0f),
                                      V(x + 12.0f, y + 12.0f), V(x - 2.0f, y + 14.0f) }));
            plate.Keep(paint::Dilate(body, 1.5f * d));
            p.Fill(plate, M(L.horn.Scaled(0.92f), Tex::Bone, sd + 7u + static_cast<unsigned int>(i), 0.3f));
            Edge(p, SP({ V(x - 12.0f, y + 8.0f), V(x - 6.0f, y - 2.0f), V(x + 8.0f, y - 5.0f), V(x + 16.0f, y + 2.0f),
                         V(x + 12.0f, y + 12.0f), V(x - 2.0f, y + 14.0f) }), 0.5f, 0.8f);
        }
        BlendIn(p, body, p.Shape(SP({ V(-30.0f, 22.0f), V(20.0f, 28.0f), V(60.0f, 8.0f), V(70.0f, 60.0f), V(-30.0f, 60.0f) })),
                L.belly, 0.4f, 4.0f);
        // 脈打つ光の筋
        GlowLine(p, SO({ V(-16.0f, -14.0f), V(0.0f, -6.0f), V(8.0f, 6.0f), V(26.0f, 10.0f) }), 0.7f, L.glow, &body);
        GlowLine(p, SO({ V(30.0f, -20.0f), V(40.0f, -8.0f), V(50.0f, 2.0f) }), 0.6f, L.glow, &body);
        p.Shade(p.Line(SO({ V(22.0f, -10.0f), V(28.0f, 10.0f), V(24.0f, 28.0f) }), 2.4f), 0.2f, 2);
        break;
    }
    case Kind::Dragon: {
        const Mask body = p.Shape(SP({ V(-24.0f, -22.0f), V(-4.0f, -27.0f), V(16.0f, -30.0f), V(32.0f, -27.0f), V(44.0f, -19.0f),
                                       V(52.0f, -6.0f), V(52.0f, 10.0f), V(44.0f, 24.0f), V(28.0f, 32.0f), V(10.0f, 31.0f),
                                       V(-6.0f, 27.0f), V(-24.0f, 24.0f) }));
        for (int i = 0; i < 4; ++i) {
            const float x = -14.0f + 13.0f * static_cast<float>(i);
            const float top = -26.0f - std::sin((x + 24.0f) / 70.0f * 3.1f) * 4.0f;
            const Path sp = Spike(V(x, top + 3.0f), V(-0.35f, -1.0f), 3.0f, 9.0f, -1.0f);
            p.Fill(p.Shape(sp), M(L.horn.Scaled(0.85f), Tex::Bone, sd + static_cast<unsigned int>(i)));
            Edge(p, sp, 0.4f, 0.8f);
        }
        p.Fill(body, MR(L.hide, Tex::Scale, sd, kBackward, 10.0f));
        // 腹の鱗板
        Mask belly = p.Shape(SP({ V(-30.0f, 18.0f), V(0.0f, 22.0f), V(30.0f, 22.0f), V(48.0f, 10.0f), V(56.0f, 6.0f), V(56.0f, 40.0f),
                                  V(-30.0f, 40.0f) }));
        belly.Keep(body);
        p.Fill(belly, M(L.belly, Tex::Bone, sd + 9u, 0.0f));
        for (int i = 0; i < 6; ++i) {
            const float x = -18.0f + 11.0f * static_cast<float>(i);
            Edge(p, SO({ V(x, 18.0f + static_cast<float>(i) * 0.6f), V(x + 2.0f, 26.0f), V(x + 1.0f, 33.0f) }, 3), 0.45f, 0.6f,
                 false);
        }
        p.Shade(p.Line(SO({ V(18.0f, -12.0f), V(24.0f, 6.0f), V(20.0f, 20.0f) }), 2.0f), 0.2f, 2);
        break;
    }
    }
    return p.Finish();
}

//------------------------------------------------------------------------------
// 胴（後ろ：腰と尻。支点は背骨の中ほど）
//------------------------------------------------------------------------------
Part PaintTorsoRear(const Look& L, float d)
{
    PartPainter p(d, -70.0f, -48.0f, 30.0f, 48.0f);
    const unsigned int sd = L.seed + 21u;
    switch (L.kind) {
    case Kind::Wolf: {
        const Mask shape = p.Shape(SP({ V(26.0f, -27.0f), V(6.0f, -29.0f), V(-16.0f, -28.0f), V(-36.0f, -27.0f), V(-51.0f, -21.0f),
                                        V(-59.0f, -10.0f), V(-60.0f, 4.0f), V(-55.0f, 15.0f), V(-44.0f, 22.0f), V(-30.0f, 21.0f),
                                        V(-16.0f, 17.0f), V(2.0f, 19.0f), V(26.0f, 22.0f) }));
        p.Fill(shape, MR(L.hide, Tex::Fur, sd, kBackward, 11.0f));
        BlendIn(p, shape, p.Shape(SP({ V(-40.0f, 30.0f), V(-10.0f, 20.0f), V(30.0f, 18.0f), V(30.0f, 50.0f), V(-40.0f, 50.0f) })),
                L.belly, 0.5f, 4.0f);
        BlendIn(p, shape, p.Shape(SP({ V(30.0f, -40.0f), V(-50.0f, -40.0f), V(-50.0f, -22.0f), V(30.0f, -20.0f) })), L.dark, 0.45f,
                4.0f);
        for (int i = 0; i < 5; ++i) {
            const float x = -44.0f + 11.0f * static_cast<float>(i);
            p.Stroke(SO({ V(x + 3.0f, -22.0f + i % 2 * 2.0f), V(x - 1.0f, -14.0f + i % 2 * 2.0f) }), 0.5f, L.dark, 0.45f);
        }
        break;
    }
    case Kind::Lizard: {
        const Mask body = p.Shape(SP({ V(24.0f, -22.0f), V(0.0f, -23.0f), V(-24.0f, -21.0f), V(-44.0f, -15.0f), V(-60.0f, -6.0f),
                                       V(-62.0f, 6.0f), V(-50.0f, 16.0f), V(-28.0f, 22.0f), V(24.0f, 21.0f) }));
        for (int i = 0; i < 4; ++i) {
            const float x = -46.0f + 13.0f * static_cast<float>(i);
            const float top = -22.0f + std::max(0.0f, (-24.0f - x) * 0.3f);
            const Path sp = Spike(V(x, top + 3.0f), V(-0.25f, -1.0f), 3.2f, 8.0f - static_cast<float>(i % 2) * 2.0f, -1.0f);
            p.Fill(p.Shape(sp), M(L.horn, Tex::Bone, sd + static_cast<unsigned int>(i)));
            Edge(p, sp, 0.4f, 0.8f);
        }
        p.Fill(body, MR(L.hide, Tex::Scale, sd, kBackward, 8.0f));
        BlendIn(p, body, p.Shape(SP({ V(-60.0f, 10.0f), V(0.0f, 14.0f), V(30.0f, 12.0f), V(30.0f, 40.0f), V(-60.0f, 40.0f) })),
                L.belly, 0.6f, 3.0f);
        GlowLine(p, SO({ V(10.0f, -14.0f), V(-2.0f, -6.0f), V(-14.0f, -10.0f), V(-26.0f, -2.0f) }), 0.9f, L.glow, &body);
        GlowLine(p, SO({ V(-34.0f, -10.0f), V(-44.0f, -2.0f), V(-52.0f, 4.0f) }), 0.7f, L.glow, &body);
        break;
    }
    case Kind::Devourer: {
        const Mask body = p.Shape(SP({ V(24.0f, -30.0f), V(2.0f, -32.0f), V(-20.0f, -30.0f), V(-38.0f, -24.0f), V(-52.0f, -14.0f),
                                       V(-58.0f, 2.0f), V(-52.0f, 20.0f), V(-36.0f, 30.0f), V(-18.0f, 28.0f), V(24.0f, 28.0f) }));
        for (int i = 0; i < 3; ++i) {
            const float x = -36.0f + 13.0f * static_cast<float>(i);
            const Path sp = Spike(V(x, -28.0f + std::max(0.0f, (-24.0f - x) * 0.3f)), V(-0.5f, -1.0f), 3.6f, 12.0f, -1.0f);
            p.Fill(p.Shape(sp), M(L.horn, Tex::Bone, sd + static_cast<unsigned int>(i), -2.0f));
            Edge(p, sp, 0.45f, 0.85f);
        }
        p.Fill(body, MR(L.hide, Tex::Leather, sd, kDown, 12.0f));
        BlendIn(p, body, p.Shape(SP({ V(-50.0f, 22.0f), V(0.0f, 20.0f), V(30.0f, 18.0f), V(30.0f, 50.0f), V(-50.0f, 50.0f) })),
                L.belly, 0.35f, 4.0f);
        GlowLine(p, SO({ V(14.0f, -18.0f), V(-4.0f, -10.0f), V(-20.0f, -14.0f), V(-36.0f, -4.0f) }), 0.7f, L.glow, &body);
        break;
    }
    case Kind::Dragon: {
        const Mask body = p.Shape(SP({ V(24.0f, -23.0f), V(0.0f, -25.0f), V(-22.0f, -23.0f), V(-40.0f, -17.0f), V(-52.0f, -6.0f),
                                       V(-52.0f, 10.0f), V(-40.0f, 22.0f), V(-20.0f, 26.0f), V(24.0f, 24.0f) }));
        for (int i = 0; i < 3; ++i) {
            const float x = -40.0f + 13.0f * static_cast<float>(i);
            const Path sp = Spike(V(x, -21.0f + std::max(0.0f, (-26.0f - x) * 0.3f)), V(-0.35f, -1.0f), 2.8f, 8.0f, -1.0f);
            p.Fill(p.Shape(sp), M(L.horn.Scaled(0.85f), Tex::Bone, sd + static_cast<unsigned int>(i)));
            Edge(p, sp, 0.4f, 0.8f);
        }
        p.Fill(body, MR(L.hide, Tex::Scale, sd, kBackward, 10.0f));
        Mask belly = p.Shape(SP({ V(-46.0f, 14.0f), V(-10.0f, 18.0f), V(30.0f, 18.0f), V(30.0f, 40.0f), V(-46.0f, 40.0f) }));
        belly.Keep(body);
        p.Fill(belly, M(L.belly, Tex::Bone, sd + 9u, 0.0f));
        for (int i = 0; i < 5; ++i) {
            const float x = -38.0f + 11.0f * static_cast<float>(i);
            Edge(p, SO({ V(x, 16.0f), V(x + 2.0f, 22.0f), V(x + 1.0f, 28.0f) }, 3), 0.45f, 0.6f, false);
        }
        break;
    }
    }
    return p.Finish();
}

//------------------------------------------------------------------------------
// 首（付け根が支点、下へ伸ばした形。-x の側が喉になる）
//------------------------------------------------------------------------------
Part PaintNeck(const Look& L, float d)
{
    const Build& b = L.b;
    const float wmax = std::max(b.neckR0, b.neckR1) + 8.0f;
    PartPainter p(d, -wmax, -b.neckR0 - 8.0f, wmax, b.neckLen + b.neckR1 + 8.0f);
    const Vec2 a(0.0f, 0.0f), e(0.0f, b.neckLen);
    Mask shape = p.Shape(paint::Limb(a, e, b.neckR0, b.neckR1, 0.0f, 0.5f));
    const Mask shade = p.LimbShade(a, e, b.neckR0, b.neckR1, shape, true, true);
    if (L.kind == Kind::Wolf) FurFringe(p, shape, a, e, b.neckR0, b.neckR1, 4, 3.0f, L.seed + 31u, true, false);
    p.Fill(shape, M(L.hide, HideTex(L), L.seed + 31u, kDown), &shade);
    const Mask throat = p.Box(-wmax, -wmax, -b.neckR0 * 0.3f, b.neckLen + wmax);
    switch (L.kind) {
    case Kind::Dragon: {
        Mask plates = shape;
        plates.Keep(throat);
        p.Fill(plates, M(L.belly, Tex::Bone, L.seed + 32u, 0.0f));
        for (float y = 2.0f; y < b.neckLen; y += 5.0f) {
            Edge(p, SO({ V(-b.neckR0 - 1.0f, y), V(-b.neckR0 * 0.5f, y + 1.2f), V(-b.neckR0 * 0.3f, y + 0.6f) }, 3), 0.4f, 0.6f, false);
        }
        break;
    }
    case Kind::Lizard:
    case Kind::Devourer:
        BlendIn(p, shape, throat, L.belly, 0.45f, 2.0f);
        GlowLine(p, SO({ V(2.0f, 2.0f), V(4.0f, b.neckLen * 0.5f), V(1.0f, b.neckLen) }), 0.6f, L.glow, &shape);
        break;
    default:
        BlendIn(p, shape, throat, L.belly, 0.5f, 3.0f);
        break;
    }
    return p.Finish();
}

//------------------------------------------------------------------------------
// 頭（首の先が支点。右が鼻先）
//------------------------------------------------------------------------------
void PaintSlitEye(PartPainter& p, const Vec2& c, float rx, float ry, const ColorRGB& iris, float tilt)
{
    p.Flat(p.Oval(c.x, c.y, rx + 0.5f, ry + 0.45f, tilt), kInkColor);
    p.Flat(p.Oval(c.x, c.y, rx, ry, tilt), iris);
    p.Flat(p.Oval(c.x + rx * 0.1f, c.y, std::max(0.35f, rx * 0.16f), ry * 0.9f, tilt), ColorRGB(20, 12, 16));
    p.Shine(p.Oval(c.x - rx * 0.35f, c.y - ry * 0.35f, rx * 0.22f, ry * 0.2f), 0.85f);
}

void Fangs(PartPainter& p, float x0, float x1, float y, int count, float len, bool up)
{
    for (int i = 0; i < count; ++i) {
        const float t = (count == 1) ? 0.5f : static_cast<float>(i) / static_cast<float>(count - 1);
        const float x = MixF(x0, x1, t);
        const float l = len * ((i % 2 == 0) ? 1.0f : 0.65f);
        const float w = 0.7f + len * 0.12f;
        const Path f = PL({ V(x - w, y), V(x + w, y), V(x + w * 0.1f, y + (up ? -l : l)) });
        p.Flat(p.Shape(f), ColorRGB(244, 238, 222));
        Edge(p, f, 0.25f, 0.6f);
    }
}

Part PaintHead(const Look& L, float d)
{
    PartPainter p(d, -30.0f, -42.0f, 54.0f, 22.0f);
    const unsigned int sd = L.seed + 41u;
    switch (L.kind) {
    case Kind::Wolf: {
        Mask skull = p.Shape(SP({ V(-13.0f, -1.0f), V(-10.0f, -11.0f), V(-1.0f, -16.0f), V(10.0f, -15.0f), V(18.0f, -11.0f),
                                  V(24.0f, -7.0f), V(32.0f, -4.5f), V(38.0f, -2.5f), V(41.0f, 1.0f), V(39.0f, 5.0f), V(30.0f, 7.5f),
                                  V(18.0f, 9.0f), V(6.0f, 11.0f), V(-4.0f, 11.0f), V(-11.0f, 6.0f) }));
        FurFringe(p, skull, V(-12.0f, 2.0f), V(-2.0f, 12.0f), 4.0f, 4.0f, 4, 3.5f, sd, false, true);
        p.Fill(skull, MR(L.hide, Tex::Fur, sd, kBackward, 6.0f));
        BlendIn(p, skull, p.Shape(SP({ V(16.0f, 1.0f), V(44.0f, -2.0f), V(44.0f, 14.0f), V(4.0f, 14.0f) })), L.belly, 0.6f, 2.0f);
        BlendIn(p, skull, p.Shape(SP({ V(-12.0f, -18.0f), V(14.0f, -18.0f), V(16.0f, -10.0f), V(-6.0f, -8.0f) })), L.dark, 0.4f, 2.0f);
        // 鼻・口・眉
        const Path nose = SP({ V(36.5f, -1.8f), V(40.6f, -0.6f), V(41.4f, 2.4f), V(38.6f, 3.6f), V(36.0f, 1.8f) }, 4);
        p.Flat(p.Shape(nose), ColorRGB(28, 22, 28));
        p.Shine(p.Oval(38.6f, -0.4f, 1.0f, 0.5f), 0.5f);
        p.Stroke(SO({ V(39.0f, 5.2f), V(30.0f, 7.2f), V(19.0f, 8.4f), V(11.0f, 8.8f) }), 0.6f, kInkColor, 0.9f);
        Fangs(p, 22.0f, 32.0f, 7.6f, 2, 3.2f, false);
        p.Shade(p.Line(SO({ V(19.0f, -10.0f), V(24.0f, -6.0f), V(30.0f, -4.4f) }), 1.6f), 0.25f);
        p.Shade(p.Line(SO({ V(10.0f, -10.4f), V(16.0f, -11.0f), V(21.0f, -9.0f) }), 1.4f), 0.4f);
        PaintSlitEye(p, V(16.0f, -6.6f), 2.6f, 1.5f, L.eye, -0.18f);
        for (int i = 0; i < 3; ++i) {
            p.Stroke(SO({ V(-4.0f + 4.0f * static_cast<float>(i), -12.0f), V(-6.0f + 4.0f * static_cast<float>(i), -6.0f) }), 0.45f,
                     L.dark, 0.5f);
        }
        break;
    }
    case Kind::Lizard: {
        // 頭の後ろの角飾り
        const Path horns[] = { Spike(V(-6.0f, -8.0f), V(-1.0f, -0.6f), 2.4f, 15.0f, 0.5f),
                               Spike(V(-8.0f, -2.0f), V(-1.0f, -0.2f), 2.2f, 13.0f, 0.4f),
                               Spike(V(-6.0f, 4.0f), V(-1.0f, 0.3f), 2.0f, 11.0f, 0.3f) };
        for (const Path& h : horns) {
            p.Fill(p.Shape(h), M(L.horn, Tex::Bone, sd + 1u, kBackward));
            Edge(p, h, 0.4f, 0.85f);
        }
        const Mask skull = p.Shape(SP({ V(-12.0f, -4.0f), V(-8.0f, -10.0f), V(2.0f, -12.5f), V(14.0f, -12.0f), V(26.0f, -8.5f),
                                        V(35.0f, -4.0f), V(39.0f, 0.5f), V(36.0f, 4.5f), V(24.0f, 6.0f), V(10.0f, 7.0f), V(-2.0f, 8.0f),
                                        V(-10.0f, 5.0f) }));
        p.Fill(skull, MR(L.hide.Scaled(1.1f), Tex::Scale, sd, kBackward, 5.0f));
        GlowLine(p, SO({ V(2.0f, -12.0f), V(6.0f, -7.0f), V(3.0f, -2.0f), V(7.0f, 3.0f) }), 0.7f, L.glow, &skull);
        GlowLine(p, SO({ V(20.0f, -10.0f), V(23.0f, -5.0f), V(30.0f, -3.0f) }), 0.6f, L.glow, &skull);
        p.Shade(p.Line(SO({ V(8.0f, -9.6f), V(13.0f, -10.4f), V(17.0f, -8.6f) }), 1.6f), 0.45f);
        PaintSlitEye(p, V(12.6f, -5.4f), 2.6f, 1.9f, L.eye, -0.1f);
        p.Flat(p.Oval(34.0f, -2.4f, 1.0f, 0.6f, -0.3f), ColorRGB(30, 18, 18));
        p.Stroke(SO({ V(37.5f, 3.6f), V(26.0f, 5.4f), V(12.0f, 6.4f), V(0.0f, 7.0f) }), 0.6f, kInkColor, 0.9f);
        Fangs(p, 14.0f, 32.0f, 5.6f, 4, 2.2f, false);
        break;
    }
    case Kind::Devourer: {
        const Mask skull = p.Shape(SP({ V(-15.0f, -3.0f), V(-12.0f, -15.0f), V(0.0f, -22.0f), V(14.0f, -22.0f), V(28.0f, -16.0f),
                                        V(40.0f, -8.0f), V(47.0f, -1.0f), V(46.0f, 5.0f), V(36.0f, 8.0f), V(22.0f, 10.0f), V(8.0f, 12.0f),
                                        V(-6.0f, 12.0f), V(-14.0f, 6.0f) }));
        p.Fill(skull, MR(L.hide, Tex::Leather, sd, kDown, 7.0f));
        // 頭を覆う骨の板
        const Path plateP = SP({ V(-10.0f, -14.0f), V(2.0f, -21.0f), V(16.0f, -21.0f), V(30.0f, -15.0f), V(41.0f, -7.0f),
                                 V(34.0f, -5.0f), V(20.0f, -9.5f), V(6.0f, -9.0f), V(-6.0f, -6.0f) });
        Mask plate = p.Shape(plateP);
        plate.Keep(paint::Dilate(skull, 0.8f * d));
        p.Fill(plate, M(L.horn, Tex::Bone, sd + 2u, 0.2f));
        Edge(p, plateP, 0.5f, 0.85f);
        for (int i = 0; i < 3; ++i) {
            const float x = 8.0f + 10.0f * static_cast<float>(i);
            Edge(p, SO({ V(x, -20.0f + static_cast<float>(i) * 2.0f), V(x + 3.0f, -12.0f + static_cast<float>(i) * 1.6f) }), 0.4f,
                 0.6f, false);
        }
        // 三つ並んだ光る目
        const Vec2 eyes[] = { V(10.0f, -4.6f), V(18.4f, -6.2f), V(26.0f, -5.2f) };
        for (int i = 0; i < 3; ++i) {
            const float s = (i == 1) ? 1.0f : 0.8f;
            p.Flat(p.Oval(eyes[i].x, eyes[i].y, 2.8f * s, 1.4f * s, -0.25f), ColorRGB(18, 8, 16));
            p.Flat(p.Oval(eyes[i].x, eyes[i].y, 2.1f * s, 0.9f * s, -0.25f), L.eye);
            p.Shine(p.Oval(eyes[i].x, eyes[i].y, 0.9f * s, 0.4f * s, -0.25f), 0.9f);
        }
        p.Stroke(SO({ V(45.0f, 4.6f), V(32.0f, 7.4f), V(18.0f, 9.0f), V(4.0f, 10.4f) }), 0.7f, kInkColor, 0.9f);
        Fangs(p, 8.0f, 42.0f, 8.4f, 8, 4.4f, false);
        break;
    }
    case Kind::Dragon: {
        const Path cheek1 = Spike(V(-8.0f, 3.0f), V(-1.0f, 0.4f), 2.0f, 10.0f, 0.4f);
        const Path cheek2 = Spike(V(-4.0f, 6.0f), V(-1.0f, 0.8f), 1.8f, 8.0f, 0.4f);
        for (const Path& c : { cheek1, cheek2 }) {
            p.Fill(p.Shape(c), M(L.horn.Scaled(0.9f), Tex::Bone, sd + 3u, kBackward));
            Edge(p, c, 0.4f, 0.85f);
        }
        const Mask skull = p.Shape(SP({ V(-11.0f, -3.0f), V(-8.0f, -10.0f), V(2.0f, -13.0f), V(12.0f, -11.5f), V(22.0f, -8.0f),
                                        V(32.0f, -5.0f), V(38.0f, -2.0f), V(39.0f, 2.0f), V(35.0f, 5.0f), V(22.0f, 6.0f), V(8.0f, 7.0f),
                                        V(-4.0f, 8.0f), V(-10.0f, 4.0f) }));
        p.Fill(skull, MR(L.hide.Scaled(1.06f), Tex::Scale, sd, kBackward, 5.0f));
        // 眉の隆起と鼻筋
        const Path brow = SP({ V(4.0f, -11.4f), V(14.0f, -11.0f), V(20.0f, -8.0f), V(14.0f, -7.4f), V(6.0f, -8.4f) }, 4);
        p.Fill(p.Shape(brow), M(L.hide.Scaled(0.8f), Tex::Scale, sd + 5u, kBackward));
        Edge(p, brow, 0.4f, 0.7f);
        Edge(p, SO({ V(20.0f, -7.4f), V(30.0f, -4.4f), V(36.0f, -2.0f) }), 0.4f, 0.5f, false);
        PaintSlitEye(p, V(12.0f, -5.6f), 2.6f, 1.6f, L.eye, -0.2f);
        p.Flat(p.Oval(35.0f, -1.6f, 1.1f, 0.6f, -0.4f), ColorRGB(24, 12, 12));
        p.Stroke(SO({ V(37.0f, 4.4f), V(26.0f, 5.4f), V(12.0f, 6.2f), V(0.0f, 7.0f) }), 0.6f, kInkColor, 0.9f);
        Fangs(p, 16.0f, 34.0f, 5.4f, 4, 2.6f, false);
        break;
    }
    }
    return p.Finish();
}

// 下顎（顎の支点が原点。右が先）
Part PaintJaw(const Look& L, float d)
{
    PartPainter p(d, -12.0f, -8.0f, 50.0f, 16.0f);
    const unsigned int sd = L.seed + 51u;
    Path shapeP;
    float teethFrom = 10.0f, teethTo = 26.0f;
    int teeth = 3;
    switch (L.kind) {
    case Kind::Wolf:
        shapeP = SP({ V(-6.0f, -2.0f), V(4.0f, -0.5f), V(16.0f, 0.2f), V(27.0f, 0.6f), V(31.0f, 2.4f), V(29.0f, 5.0f), V(18.0f, 6.5f),
                      V(6.0f, 7.0f), V(-4.0f, 5.0f) });
        teethFrom = 14.0f;
        teethTo = 26.0f;
        break;
    case Kind::Lizard:
        shapeP = SP({ V(-5.0f, -1.5f), V(10.0f, 0.0f), V(28.0f, 0.8f), V(33.0f, 2.4f), V(30.0f, 4.6f), V(16.0f, 6.6f), V(2.0f, 6.4f),
                      V(-5.0f, 3.4f) });
        teethFrom = 12.0f;
        teethTo = 30.0f;
        teeth = 4;
        break;
    case Kind::Devourer:
        shapeP = SP({ V(-8.0f, -2.0f), V(8.0f, 0.0f), V(26.0f, 1.0f), V(40.0f, 1.5f), V(43.0f, 4.0f), V(38.0f, 8.0f), V(22.0f, 10.0f),
                      V(6.0f, 10.0f), V(-6.0f, 6.0f) });
        teethFrom = 6.0f;
        teethTo = 40.0f;
        teeth = 7;
        break;
    case Kind::Dragon:
        shapeP = SP({ V(-5.0f, -1.5f), V(12.0f, 0.0f), V(28.0f, 0.6f), V(34.0f, 2.2f), V(31.0f, 4.6f), V(16.0f, 6.4f), V(2.0f, 6.6f),
                      V(-6.0f, 3.6f) });
        teethFrom = 14.0f;
        teethTo = 31.0f;
        teeth = 4;
        break;
    }
    Fangs(p, teethFrom, teethTo, 0.8f, teeth, L.kind == Kind::Devourer ? 4.0f : 2.6f, true);
    const Mask shape = p.Shape(shapeP);
    p.Fill(shape, M(L.hide, HideTex(L), sd, 0.0f));
    BlendIn(p, shape, p.Box(-12.0f, 3.0f, 50.0f, 16.0f), L.belly, 0.5f, 1.5f);
    if (L.kind == Kind::Devourer) {
        const Path chin = Spike(V(10.0f, 8.0f), V(-0.3f, 1.0f), 2.4f, 7.0f, 0.5f);
        p.Fill(p.Shape(chin), M(L.horn, Tex::Bone, sd + 1u));
        Edge(p, chin, 0.4f, 0.8f);
    }
    if (L.kind == Kind::Lizard) GlowLine(p, SO({ V(2.0f, 4.0f), V(14.0f, 4.6f), V(24.0f, 3.4f) }), 0.5f, L.glow, &shape);
    return p.Finish();
}

// 口の中（顎の支点が原点。開き具合に合わせて縦に伸ばして使う）
Part PaintMouth(const Look& L, float d)
{
    const float half = L.b.jawOpen * 0.5f + 0.05f;
    const float r = (L.kind == Kind::Devourer) ? 36.0f : 26.0f;
    PartPainter p(d, -4.0f, -r * 0.5f, r + 2.0f, r * 0.5f, 0.6f);
    const Path fan = SP({ V(-2.0f, 0.0f), V(r * std::cos(half) * 0.9f, -r * std::sin(half)), V(r, 0.0f),
                          V(r * std::cos(half) * 0.9f, r * std::sin(half)) }, 4);
    const Mask m = p.Shape(fan);
    switch (L.kind) {
    case Kind::Devourer:
    case Kind::Dragon:
        // 奥で光る（喉の奥の炎・虚無の光）
        p.Flat(m, L.mouth);
        p.canvas.Radial(m, p.Px(V(4.0f, 2.0f)), r * 0.7f * p.k, paint::C(L.glow), paint::C(L.mouth, 0.0f));
        break;
    default: {
        p.Flat(m, L.mouth);
        Mask tongue = p.Shape(SP({ V(4.0f, 2.0f), V(18.0f, 5.0f), V(28.0f, 7.0f), V(18.0f, 9.0f), V(4.0f, 7.0f) }, 4));
        tongue.Keep(m);
        p.Flat(tongue, ColorRGB(196, 86, 96));
        break;
    }
    }
    return p.Finish(false);
}

// 耳・角（付け根が支点、上へ伸びる）
Part PaintEar(const Look& L, float d)
{
    PartPainter p(d, -24.0f, -36.0f, 14.0f, 6.0f);
    const unsigned int sd = L.seed + 61u;
    switch (L.kind) {
    case Kind::Wolf: {
        const Path ear = SP({ V(-5.0f, 0.5f), V(-4.4f, -8.0f), V(-1.6f, -16.0f), V(0.4f, -19.5f), V(3.0f, -12.0f), V(5.0f, -4.0f),
                              V(5.0f, 0.5f) }, 5);
        const Mask m = p.Shape(ear);
        p.Fill(m, M(L.hide, Tex::Fur, sd, -kDown));
        Mask inner = p.Shape(SP({ V(-2.6f, -1.0f), V(-1.6f, -10.0f), V(0.2f, -15.0f), V(2.0f, -8.0f), V(2.6f, -1.0f) }, 4));
        BlendIn(p, m, inner, ColorRGB::Lerp(L.dark, ColorRGB(170, 120, 120), 0.4f), 0.7f, 1.0f);
        break;
    }
    case Kind::Devourer: {
        const Path horn = SP({ V(-3.6f, 0.0f), V(-6.0f, -10.0f), V(-4.0f, -20.0f), V(2.0f, -28.0f), V(9.0f, -31.0f), V(4.4f, -24.0f),
                               V(2.0f, -14.0f), V(3.6f, 0.0f) }, 5);
        p.Fill(p.Shape(horn), M(L.horn, Tex::Bone, sd, -2.2f));
        for (int i = 1; i < 5; ++i) {
            const float y = -5.0f * static_cast<float>(i);
            Edge(p, SO({ V(-5.2f + static_cast<float>(i) * 0.6f, y), V(2.4f + static_cast<float>(i) * 0.4f, y - 1.6f) }), 0.35f, 0.5f,
                 false);
        }
        break;
    }
    default: {
        // 竜・トカゲの角（後ろへ反る）
        const Path horn = SP({ V(-2.6f, 0.0f), V(-4.0f, -8.0f), V(-9.0f, -18.0f), V(-17.0f, -26.0f), V(-7.0f, -15.0f), V(0.0f, -7.0f),
                               V(2.6f, 0.0f) }, 5);
        p.Fill(p.Shape(horn), M(L.horn, Tex::Bone, sd, -2.4f));
        for (int i = 1; i < 4; ++i) {
            const float t = static_cast<float>(i) / 4.0f;
            const Vec2 c = Mix(V(0.0f, 0.0f), V(-12.0f, -21.0f), t);
            Edge(p, SO({ c + V(-2.8f * (1.0f - t), 0.8f), c + V(2.6f * (1.0f - t), -1.0f) }), 0.3f, 0.5f, false);
        }
        break;
    }
    }
    return p.Finish();
}

// たてがみ・骨の襟（首の付け根が支点）
Part PaintMane(const Look& L, float d)
{
    PartPainter p(d, -32.0f, -40.0f, 30.0f, 30.0f);
    const unsigned int sd = L.seed + 71u;
    if (L.kind == Kind::Devourer) {
        for (int i = 0; i < 5; ++i) {
            const float a = -2.7f + 0.33f * static_cast<float>(i);
            const Vec2 dir(std::cos(a), std::sin(a));
            const Path sp = Spike(dir * 6.0f, dir, 3.2f, 16.0f + static_cast<float>(i % 2) * 6.0f, -0.8f);
            p.Fill(p.Shape(sp), M(L.horn.Scaled(0.95f), Tex::Bone, sd + static_cast<unsigned int>(i), a));
            Edge(p, sp, 0.45f, 0.85f);
        }
        const Path collar = SP({ V(-10.0f, -12.0f), V(0.0f, -18.0f), V(10.0f, -14.0f), V(14.0f, -2.0f), V(8.0f, 10.0f), V(-4.0f, 12.0f),
                                 V(-12.0f, 2.0f) });
        p.Fill(p.Shape(collar), M(L.horn.Scaled(0.85f), Tex::Bone, sd + 9u, 0.4f));
        for (int i = 0; i < 3; ++i) {
            Edge(p, SO({ V(-8.0f + 6.0f * static_cast<float>(i), -14.0f), V(-6.0f + 6.0f * static_cast<float>(i), 8.0f) }), 0.35f,
                 0.5f, false);
        }
        return p.Finish();
    }
    // 狼：首から胸を包む毛の房（後ろと下に房、前は滑らか）
    Mask ruff = p.Shape(Tufts(V(2.0f, -6.0f), 13.0f, 18.0f, 1.05f, 5.4f, 16, 5.0f, sd, 0.5f));
    p.Fill(ruff, M(L.hide.Scaled(0.95f), Tex::Fur, sd, 2.4f));
    BlendIn(p, ruff, p.Shape(SP({ V(4.0f, 0.0f), V(20.0f, -6.0f), V(26.0f, 24.0f), V(-10.0f, 26.0f) })), L.belly, 0.5f, 3.0f);
    BlendIn(p, ruff, p.Shape(SP({ V(-24.0f, -30.0f), V(4.0f, -34.0f), V(0.0f, -14.0f), V(-20.0f, -4.0f) })), L.dark, 0.35f, 3.0f);
    for (int i = 0; i < 7; ++i) {
        const float a = 1.4f + 0.55f * static_cast<float>(i);
        const Vec2 c = V(2.0f + std::cos(a) * 9.0f, -6.0f + std::sin(a) * 13.0f);
        const Vec2 e = V(2.0f + std::cos(a + 0.2f) * 15.0f, -6.0f + std::sin(a + 0.2f) * 20.0f);
        p.Stroke(SO({ c, e }), 0.5f, L.dark, 0.45f);
    }
    return p.Finish();
}

//------------------------------------------------------------------------------
// 脚
//------------------------------------------------------------------------------
Radii UpperR(Kind k)
{
    switch (k) {
    case Kind::Wolf:     return { 9.0f, 5.4f, 1.2f, 0.3f };
    case Kind::Lizard:   return { 9.0f, 6.0f, 1.0f, 0.3f };
    case Kind::Devourer: return { 14.0f, 9.0f, 2.0f, 0.3f };
    default:             return { 9.5f, 6.5f, 1.2f, 0.3f };
    }
}
Radii ForeR(Kind k)
{
    switch (k) {
    case Kind::Wolf:     return { 4.8f, 3.5f, 0.4f, 0.3f };
    case Kind::Lizard:   return { 6.0f, 4.8f, 0.6f, 0.3f };
    case Kind::Devourer: return { 10.5f, 8.0f, 1.0f, 0.3f };
    default:             return { 6.5f, 5.2f, 0.6f, 0.3f };
    }
}
Radii ThighR(Kind k)
{
    switch (k) {
    case Kind::Wolf:     return { 12.0f, 5.6f, 2.0f, 0.35f };
    case Kind::Lizard:   return { 11.0f, 6.5f, 1.5f, 0.35f };
    case Kind::Devourer: return { 15.0f, 9.0f, 2.5f, 0.35f };
    default:             return { 13.0f, 7.5f, 2.0f, 0.35f };
    }
}
Radii ShinR(Kind k)
{
    switch (k) {
    case Kind::Wolf:     return { 5.6f, 3.6f, 0.6f, 0.3f };
    case Kind::Lizard:   return { 6.4f, 4.6f, 0.6f, 0.3f };
    case Kind::Devourer: return { 9.0f, 6.5f, 1.0f, 0.3f };
    default:             return { 7.5f, 5.4f, 0.8f, 0.3f };
    }
}
Radii HockR(Kind k)
{
    switch (k) {
    case Kind::Wolf:     return { 3.6f, 3.4f, 0.0f, 0.5f };
    case Kind::Lizard:   return { 4.6f, 4.4f, 0.0f, 0.5f };
    case Kind::Devourer: return { 6.5f, 6.0f, 0.0f, 0.5f };
    default:             return { 5.4f, 5.0f, 0.0f, 0.5f };
    }
}

Part PaintUpper(const Look& L, float d)
{
    return PaintLimb(L, d, L.b.upper, UpperR(L.kind), 81u, [&](PartPainter& p, const Mask& shape) {
        if (L.kind == Kind::Lizard) GlowLine(p, SO({ V(-2.0f, 4.0f), V(1.0f, 14.0f), V(-1.0f, 24.0f) }), 0.6f, L.glow, &shape);
        if (L.kind == Kind::Devourer) GlowLine(p, SO({ V(3.0f, 2.0f), V(4.0f, 16.0f), V(1.0f, 30.0f) }), 0.5f, L.glow, &shape);
        p.Shade(p.Line(SO({ V(-3.0f, 6.0f), V(-4.0f, 18.0f) }), 2.0f), 0.15f);
    });
}

Part PaintFore(const Look& L, float d)
{
    return PaintLimb(L, d, L.b.fore, ForeR(L.kind), 91u, [&](PartPainter& p, const Mask& shape) {
        const float len = L.b.fore;
        if (L.kind == Kind::Wolf) BlendIn(p, shape, p.Box(-12.0f, len * 0.55f, 12.0f, len + 10.0f), L.belly, 0.35f, 3.0f);
        if (L.kind == Kind::Devourer) {
            // 肘の骨のとげ
            const Path spur = Spike(V(-6.0f, 2.0f), V(-1.0f, -0.6f), 2.4f, 9.0f, 0.4f);
            p.Fill(p.Shape(spur), M(L.horn, Tex::Bone, L.seed + 92u));
            Edge(p, spur, 0.4f, 0.8f);
        }
        if (L.kind == Kind::Dragon) {
            for (float y = 6.0f; y < len - 4.0f; y += 7.0f) {
                Edge(p, SO({ V(-5.0f, y), V(0.0f, y + 1.5f), V(5.0f, y) }, 3), 0.35f, 0.4f, false);
            }
        }
        if (L.kind == Kind::Lizard) GlowLine(p, SO({ V(1.0f, 4.0f), V(-1.0f, len * 0.6f) }), 0.5f, L.glow, &shape);
    });
}

Part PaintThigh(const Look& L, float d)
{
    return PaintLimb(L, d, L.b.thigh, ThighR(L.kind), 101u, [&](PartPainter& p, const Mask& shape) {
        if (L.kind == Kind::Wolf) {
            for (int i = 0; i < 4; ++i) {
                p.Stroke(SO({ V(-6.0f + 3.6f * static_cast<float>(i), 2.0f), V(-8.0f + 3.6f * static_cast<float>(i), 12.0f) }), 0.45f,
                         L.dark, 0.4f);
            }
        }
        if (L.kind == Kind::Lizard) GlowLine(p, SO({ V(-4.0f, -2.0f), V(0.0f, 10.0f), V(-2.0f, 22.0f) }), 0.7f, L.glow, &shape);
        if (L.kind == Kind::Devourer) GlowLine(p, SO({ V(4.0f, -4.0f), V(2.0f, 12.0f), V(4.0f, 26.0f) }), 0.5f, L.glow, &shape);
        p.Shade(p.Line(SO({ V(6.0f, 4.0f), V(4.0f, 20.0f) }), 2.4f), 0.15f);
    });
}

Part PaintShin(const Look& L, float d)
{
    return PaintLimb(L, d, L.b.shin, ShinR(L.kind), 111u, [&](PartPainter& p, const Mask& shape) {
        if (L.kind == Kind::Lizard) GlowLine(p, SO({ V(-1.0f, 4.0f), V(1.0f, L.b.shin * 0.7f) }), 0.5f, L.glow, &shape);
        if (L.kind == Kind::Dragon) {
            for (float y = 6.0f; y < L.b.shin - 4.0f; y += 7.0f) {
                Edge(p, SO({ V(-5.0f, y), V(0.0f, y + 1.5f), V(5.0f, y) }, 3), 0.35f, 0.4f, false);
            }
        }
    });
}

Part PaintHock(const Look& L, float d)
{
    return PaintLimb(L, d, L.b.hock, HockR(L.kind), 121u, [&](PartPainter& p, const Mask& shape) {
        if (L.kind == Kind::Wolf) BlendIn(p, shape, p.Box(-10.0f, -10.0f, 10.0f, L.b.hock + 10.0f), L.belly, 0.25f, 2.0f);
        if (L.kind == Kind::Devourer) {
            const Path spur = Spike(V(-4.0f, 0.0f), V(-1.0f, -0.4f), 2.2f, 7.0f, 0.4f);
            p.Fill(p.Shape(spur), M(L.horn, Tex::Bone, L.seed + 122u));
            Edge(p, spur, 0.4f, 0.8f);
        }
    });
}

// 足先（手首・足首が支点。右がつま先、y = wrist が地面）
Part PaintPaw(const Look& L, float d)
{
    const float g = L.b.wrist;
    const float s = (L.kind == Kind::Devourer) ? 1.3f : 1.0f;
    PartPainter p(d, -14.0f * s, -10.0f, 24.0f * s, g + 4.0f);
    const unsigned int sd = L.seed + 131u;
    auto claw = [&](const Vec2& root, const Vec2& tip, float w) {
        const Path c = SP({ root + V(0.0f, -w), Mix(root, tip, 0.5f) + V(0.0f, -w * 0.9f), tip, Mix(root, tip, 0.55f) + V(0.0f, w * 0.3f),
                            root + V(0.0f, w * 0.6f) }, 4);
        p.Fill(p.Shape(c), M(L.claw, Tex::Bone, sd + 1u, 0.0f));
        Edge(p, c, 0.35f, 0.85f);
    };
    switch (L.kind) {
    case Kind::Wolf: {
        const Mask m = p.Shape(SP({ V(-5.0f, -4.0f), V(2.0f, -5.0f), V(8.0f, -2.0f), V(13.0f, 2.0f), V(14.0f, g - 0.8f), V(12.0f, g),
                                    V(-5.0f, g), V(-6.5f, 2.0f) }));
        p.Fill(m, M(L.hide, Tex::Fur, sd));
        BlendIn(p, m, p.Box(-10.0f, -10.0f, 20.0f, 20.0f), L.belly, 0.3f, 2.0f);
        Edge(p, SO({ V(7.0f, 1.0f), V(8.0f, g - 0.5f) }), 0.4f, 0.6f, false);
        Edge(p, SO({ V(10.4f, 0.6f), V(11.6f, g - 0.5f) }), 0.4f, 0.6f, false);
        claw(V(12.6f, g - 1.6f), V(16.0f, g), 0.9f);
        claw(V(9.6f, g - 1.4f), V(12.6f, g), 0.8f);
        break;
    }
    case Kind::Lizard: {
        const Mask m = p.Shape(SP({ V(-5.0f, -3.0f), V(3.0f, -3.6f), V(8.0f, 0.0f), V(14.0f, g - 1.6f), V(16.0f, g), V(-5.0f, g),
                                    V(-6.0f, 1.0f) }));
        p.Fill(m, M(L.hide, Tex::Scale, sd, 0.0f));
        Edge(p, SO({ V(4.0f, 0.4f), V(9.0f, g - 0.4f) }), 0.35f, 0.6f, false);
        claw(V(14.6f, g - 1.4f), V(19.0f, g), 0.9f);
        claw(V(8.6f, g - 1.2f), V(12.6f, g), 0.8f);
        claw(V(-4.0f, g - 1.2f), V(-8.0f, g), 0.7f);
        break;
    }
    case Kind::Devourer: {
        const Mask m = p.Shape(SP({ V(-7.0f, -5.0f), V(3.0f, -6.0f), V(11.0f, -2.0f), V(17.0f, 2.0f), V(18.0f, g - 0.8f), V(15.0f, g),
                                    V(-7.0f, g), V(-8.5f, 1.0f) }));
        p.Fill(m, M(L.hide, Tex::Leather, sd));
        claw(V(16.0f, g - 2.6f), V(24.0f, g), 1.4f);
        claw(V(11.0f, g - 2.4f), V(18.0f, g), 1.3f);
        claw(V(6.0f, g - 2.0f), V(11.6f, g), 1.1f);
        break;
    }
    case Kind::Dragon: {
        const Mask m = p.Shape(SP({ V(-5.0f, -4.0f), V(4.0f, -4.0f), V(9.0f, 1.0f), V(11.0f, g - 1.0f), V(-5.0f, g), V(-6.0f, 2.0f) }));
        p.Fill(m, M(L.hide, Tex::Scale, sd, 0.0f));
        claw(V(9.6f, g - 2.0f), V(16.0f, g), 1.1f);
        claw(V(5.0f, g - 1.6f), V(10.6f, g), 1.0f);
        claw(V(-4.0f, g - 1.6f), V(-9.0f, g), 0.9f);
        break;
    }
    }
    return p.Finish();
}

//------------------------------------------------------------------------------
// 尾の節（付け根が支点、下へ。-x の側が背）
//------------------------------------------------------------------------------
Part PaintTail(const Look& L, float d, int seg)
{
    const Build& b = L.b;
    const int last = b.tailSegs - 1;
    const float len = b.tailLen;
    float ra = 6.0f, rb = 4.0f;
    switch (L.kind) {
    case Kind::Wolf: {
        const float r[] = { 5.5f, 8.0f, 7.5f, 1.6f };
        ra = r[seg];
        rb = r[seg + 1];
        break;
    }
    case Kind::Lizard: {
        const float r[] = { 10.0f, 8.0f, 5.5f, 1.2f };
        ra = r[seg];
        rb = r[seg + 1];
        break;
    }
    case Kind::Devourer: {
        const float r[] = { 9.0f, 7.5f, 5.5f, 2.0f };
        ra = r[seg];
        rb = r[seg + 1];
        break;
    }
    case Kind::Dragon: {
        const float r[] = { 8.0f, 6.6f, 5.2f, 3.8f, 1.6f };
        ra = r[seg];
        rb = r[seg + 1];
        break;
    }
    }
    PartPainter p(d, -18.0f, -12.0f, 18.0f, len + 18.0f);
    const unsigned int sd = L.seed + 141u + static_cast<unsigned int>(seg) * 7u;
    const Vec2 a(0.0f, 0.0f), e(0.0f, len);
    Mask shape = p.Shape(paint::Limb(a, e, ra, rb, L.kind == Kind::Wolf ? 1.5f : 0.0f, 0.5f));
    const Mask shade = p.LimbShade(a, e, ra, rb, shape, seg > 0, seg < last);
    if (L.kind == Kind::Wolf) {
        FurFringe(p, shape, a, e, ra, rb, 4, 3.0f + static_cast<float>(seg), sd);
        if (seg == last) shape.Add(p.Shape(PL({ V(-1.6f, len - 1.0f), V(1.6f, len - 1.0f), V(0.4f, len + 6.0f) })));
    }
    // 背のトゲ・先の飾り（体の色より先に塗って、形の後ろに置く）
    if (L.kind != Kind::Wolf) {
        const int spikes = (L.kind == Kind::Lizard) ? 2 : 2;
        for (int i = 0; i < spikes; ++i) {
            const float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(spikes);
            const float r = MixF(ra, rb, t);
            const float h = (L.kind == Kind::Devourer ? 9.0f : 6.0f) * (1.0f - 0.18f * static_cast<float>(seg));
            const Path sp = Spike(V(-r * 0.7f, len * t), V(-1.0f, 0.5f), std::max(1.2f, r * 0.4f), h, 0.6f);
            p.Fill(p.Shape(sp), M(L.kind == Kind::Lizard ? L.horn : L.horn.Scaled(0.88f), Tex::Bone, sd + 1u + static_cast<unsigned int>(i)));
            Edge(p, sp, 0.35f, 0.8f);
        }
    }
    if (L.kind == Kind::Dragon && seg == last) {
        const Path spade = SP({ V(0.0f, len - 3.0f), V(6.0f, len + 4.0f), V(0.0f, len + 14.0f), V(-6.0f, len + 4.0f) }, 3);
        p.Fill(p.Shape(spade), M(L.horn.Scaled(0.85f), Tex::Bone, sd + 5u));
        Edge(p, spade, 0.4f, 0.85f);
    }
    p.Fill(shape, M(L.hide, HideTex(L), sd, kDown), &shade);
    switch (L.kind) {
    case Kind::Wolf:
        if (seg == last) BlendIn(p, shape, p.Box(-18.0f, len * 0.45f, 18.0f, len + 18.0f), L.belly, 0.75f, 2.0f);
        else BlendIn(p, shape, p.Box(-18.0f, -12.0f, -ra * 0.2f, len + 18.0f), L.dark, 0.35f, 2.0f);
        break;
    case Kind::Lizard:
        BlendIn(p, shape, p.Box(ra * 0.2f, -12.0f, 18.0f, len + 18.0f), L.belly, 0.5f, 2.0f);
        GlowLine(p, SO({ V(-1.0f, 0.0f), V(1.0f, len * 0.5f), V(0.0f, len) }), 0.7f - 0.15f * static_cast<float>(seg), L.glow, &shape);
        if (seg == last) BlendIn(p, shape, p.Box(-18.0f, len * 0.6f, 18.0f, len + 18.0f), L.glow, 0.6f, 2.0f);
        break;
    case Kind::Devourer:
        GlowLine(p, SO({ V(1.0f, 0.0f), V(2.0f, len) }), 0.5f, L.glow, &shape);
        break;
    case Kind::Dragon:
        BlendIn(p, shape, p.Box(ra * 0.25f, -12.0f, 18.0f, len + 18.0f), L.belly, 0.55f, 1.5f);
        break;
    }
    return p.Finish();
}

//------------------------------------------------------------------------------
// 竜の翼（上へ伸ばした形。内側は肩、外側は手首が支点）
//------------------------------------------------------------------------------
Part PaintWingInner(const Look& L, float d)
{
    PartPainter p(d, -36.0f, -42.0f, 8.0f, 16.0f);
    const unsigned int sd = L.seed + 161u;
    const Path membrane = SP({ V(0.0f, -2.0f), V(-1.0f, -33.0f), V(-12.0f, -27.0f), V(-22.0f, -17.0f), V(-30.0f, -5.0f),
                               V(-30.0f, 1.0f), V(-18.0f, 3.5f), V(-6.0f, 4.0f), V(1.0f, 2.0f) }, 5);
    const Mask mem = p.Shape(membrane);
    p.Fill(mem, M(L.membrane, Tex::Membrane, sd, 2.4f));
    BlendIn(p, mem, p.Shape(SP({ V(-40.0f, -10.0f), V(-14.0f, -8.0f), V(-6.0f, 20.0f), V(-40.0f, 20.0f) })), L.membrane.Scaled(0.7f),
            0.4f, 4.0f);
    const Mask arm = p.Shape(paint::Limb(V(0.0f, 0.0f), V(0.0f, -34.0f), 3.8f, 2.8f, 0.5f, 0.4f));
    p.Fill(arm, M(L.hide.Scaled(0.85f), Tex::Scale, sd + 1u, -kDown));
    Edge(p, SO({ V(-1.0f, -32.0f), V(-12.0f, -26.0f), V(-22.0f, -16.0f), V(-30.0f, -3.0f) }), 0.35f, 0.4f, false);
    return p.Finish();
}

Part PaintWingOuter(const Look& L, float d)
{
    PartPainter p(d, -46.0f, -42.0f, 10.0f, 18.0f);
    const unsigned int sd = L.seed + 171u;
    const Vec2 tips[] = { V(-4.0f, -36.0f), V(-27.0f, -27.0f), V(-40.0f, -9.0f), V(-37.0f, 11.0f) };
    const Path membrane = SP({ V(1.0f, 0.0f), tips[0], V(-12.0f, -24.0f), tips[1], V(-27.0f, -13.0f), tips[2], V(-30.0f, 0.0f), tips[3],
                               V(-18.0f, 6.0f), V(-6.0f, 8.0f) }, 4);
    const Mask mem = p.Shape(membrane);
    p.Fill(mem, M(L.membrane, Tex::Membrane, sd, 2.6f));
    BlendIn(p, mem, p.Shape(SP({ V(-50.0f, -14.0f), V(-20.0f, -6.0f), V(-10.0f, 20.0f), V(-50.0f, 20.0f) })), L.membrane.Scaled(0.7f),
            0.4f, 4.0f);
    for (int i = 0; i < 4; ++i) {
        const float r0 = (i == 0) ? 2.6f : 1.8f;
        const Mask f = p.Shape(paint::Limb(V(0.0f, 0.0f), tips[i], r0, 0.8f));
        p.Fill(f, M(L.hide.Scaled(0.85f), Tex::Bone, sd + 1u + static_cast<unsigned int>(i), 0.0f));
    }
    // 手首の爪
    const Path thumb = SP({ V(-1.0f, -2.0f), V(5.0f, -7.0f), V(8.0f, -6.0f), V(3.0f, 0.0f) }, 3);
    p.Fill(p.Shape(thumb), M(L.claw, Tex::Bone, sd + 9u));
    Edge(p, thumb, 0.35f, 0.85f);
    return p.Finish();
}

} // namespace

//------------------------------------------------------------------------------
// 見た目
//------------------------------------------------------------------------------
std::string KeyOf(const Look& L, float density)
{
    std::string key = "quad";
    key += static_cast<char>('0' + static_cast<int>(L.kind));
    char buf[24];
    for (const ColorRGB* c : { &L.hide, &L.belly, &L.eye, &L.glow, &L.horn, &L.membrane }) {
        std::snprintf(buf, sizeof(buf), "%02x%02x%02x", c->r & 0xff, c->g & 0xff, c->b & 0xff);
        key += buf;
    }
    std::snprintf(buf, sizeof(buf), "@%d", static_cast<int>(density * 2.0f + 0.5f));
    key += buf;
    return key;
}

PartSet BuildParts(const Look& L, float d)
{
    PartSet set;
    auto put = [&](const char* name, Part part) { set.parts[name] = part; };
    put("torso_f", PaintTorsoFront(L, d));
    put("torso_r", PaintTorsoRear(L, d));
    put("neck", PaintNeck(L, d));
    put("head", PaintHead(L, d));
    put("jaw", PaintJaw(L, d));
    put("mouth", PaintMouth(L, d));
    if (L.kind != Kind::Lizard) put("ear", PaintEar(L, d));
    if (L.kind == Kind::Wolf || L.kind == Kind::Devourer) put("mane", PaintMane(L, d));
    put("upper", PaintUpper(L, d));
    put("fore", PaintFore(L, d));
    put("thigh", PaintThigh(L, d));
    put("shin", PaintShin(L, d));
    put("hock", PaintHock(L, d));
    put("paw", PaintPaw(L, d));
    static const char* const kTail[] = { "tail0", "tail1", "tail2", "tail3" };
    for (int i = 0; i < L.b.tailSegs && i < 4; ++i) put(kTail[i], PaintTail(L, d, i));
    if (L.kind == Kind::Dragon) {
        put("wing_in", PaintWingInner(L, d));
        put("wing_out", PaintWingOuter(L, d));
    }
    return set;
}

} // namespace quad
} // namespace rig
} // namespace ecl

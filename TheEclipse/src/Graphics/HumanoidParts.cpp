//==============================================================================
// HumanoidParts.cpp : 人型の部品の絵（脚・腕・手・胴・腰・コートの裾・頭・顔・髪・兜・マント・肩当て・盾）
//   座標は部品ごと（関節の支点が原点・右向き・リグ単位）。手足は支点から下（+y）へ伸びる。
//==============================================================================
#include "Graphics/HumanoidModel.h"

#include "Common/MathUtil.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace ecl {
namespace rig {
namespace hum {

namespace {

using paint::Mask;
using paint::Path;

constexpr float kDown = 1.5708f;
constexpr float kBack = 3.14159f;

Path SP(std::initializer_list<Vec2> pts, int steps = 6) { return paint::Smooth(std::vector<Vec2>(pts), true, steps); }
Path SO(std::initializer_list<Vec2> pts, int steps = 6) { return paint::Smooth(std::vector<Vec2>(pts), false, steps); }
Path PL(std::initializer_list<Vec2> pts) { return Path(pts); }
Vec2 V(float x, float y) { return Vec2(x, y); }

Mat M(const ColorRGB& c, Tex t, unsigned int seed, float grain = kDown)
{
    return Mat(c, t, seed, grain);
}

bool Armored(const Look& L) { return L.kind == Kind::Knight || L.kind == Kind::Sovereign; }

// 縁の線（墨色・少し細く）
void Edge(PartPainter& p, const Path& path, float width = 0.55f, float opacity = 0.85f, bool closed = true)
{
    p.Stroke(path, width, kInkColor, opacity, closed);
}

// 板金の稜線（明るい筋と、その影）
void Ridge(PartPainter& p, const Path& path, float width = 0.6f)
{
    Path shadow;
    for (const Vec2& v : path) shadow.push_back(V(v.x + width * 0.8f, v.y + width * 0.4f));
    p.Stroke(shadow, width, kInkColor, 0.35f);
    p.canvas.Tint(p.Line(path, width), [](float, float) { return paint::Col{ 1.0f, 1.0f, 1.0f, 0.45f }; });
}

// 鋲（小さな金具）
void Rivet(PartPainter& p, float x, float y, const ColorRGB& metal, float r = 0.55f)
{
    p.Flat(p.Oval(x + 0.15f, y + 0.2f, r, r), kInkColor, 0.6f);
    p.Flat(p.Oval(x, y, r, r), metal.Scaled(1.15f));
    p.Shine(p.Oval(x - r * 0.3f, y - r * 0.3f, r * 0.4f, r * 0.4f), 0.7f);
}

//------------------------------------------------------------------------------
// 脚
//------------------------------------------------------------------------------
Part PaintThigh(const Look& L, float d)
{
    PartPainter p(d, -10.0f, -10.0f, 10.0f, 46.0f);
    const bool imp = L.kind == Kind::Imp;
    const float ra = imp ? 6.0f : 7.4f;
    const float rb = imp ? 4.4f : 5.3f;
    const Vec2 a(0.0f, 0.0f), b(0.0f, kThigh);
    const Mask shape = p.Shape(paint::Limb(a, b, ra, rb, 1.0f, 0.35f));
    const Mask shade = p.LimbShade(a, b, ra, rb, shape, true, true);

    switch (L.kind) {
    case Kind::Hero:
        p.Fill(shape, M(L.pants, Tex::Cloth, L.seed + 11u), &shade);
        p.Stroke(SO({ V(2.6f, 6.0f), V(2.2f, 20.0f), V(1.8f, 34.0f) }), 0.45f, L.pants.Scaled(0.55f), 0.6f);
        p.Shade(p.Line(SO({ V(-3.0f, 26.0f), V(0.0f, 30.0f), V(3.6f, 29.0f) }), 1.2f), 0.18f);
        break;
    case Kind::Kobold:
        p.Fill(shape, M(L.fur, Tex::Fur, L.seed + 11u), &shade);
        break;
    case Kind::Imp:
        p.Fill(shape, M(L.skin, Tex::Skin, L.seed + 11u), &shade);
        p.Shade(p.Line(SO({ V(-2.4f, 8.0f), V(-1.2f, 20.0f), V(0.8f, 30.0f) }), 1.0f), 0.15f);
        break;
    default: {
        // 鎖かたびらの上に腿当て
        p.Fill(shape, M(L.armor.Scaled(0.75f), Tex::Chain, L.seed + 11u), &shade);
        const Path plate = paint::Limb(V(1.2f, 2.0f), V(0.8f, 30.0f), 6.6f, 5.0f);
        Mask pm = p.Shape(plate);
        pm.Keep(paint::Dilate(shape, 0.4f * d));
        p.Fill(pm, M(L.armor, Tex::Metal, L.seed + 12u));
        p.Stroke(SO({ V(-5.6f, 17.0f), V(1.0f, 18.6f), V(6.6f, 17.0f) }), 0.5f, kInkColor, 0.6f);
        Ridge(p, SO({ V(2.6f, 3.0f), V(2.4f, 16.0f) }));
        p.Stroke(SO({ V(-5.4f, 31.0f), V(1.0f, 33.4f), V(5.6f, 31.6f) }), 0.6f, L.trim, 0.8f);
        break;
    }
    }
    return p.Finish();
}

Part PaintShin(const Look& L, float d)
{
    PartPainter p(d, -9.0f, -9.0f, 9.0f, 42.0f);
    const bool imp = L.kind == Kind::Imp;
    const float ra = imp ? 4.4f : 5.4f;
    const float rb = imp ? 3.0f : 3.8f;
    const Vec2 a(0.0f, 0.0f), b(0.0f, kShin - 1.0f);
    const Mask shape = p.Shape(paint::Limb(a, b, ra, rb, imp ? 0.8f : 1.5f, 0.3f));
    const Mask shade = p.LimbShade(a, b, ra, rb, shape, true, true);
    const bool greaves = (L.gear & kGearFoot) != 0u;

    if (L.kind == Kind::Hero) {
        p.Fill(shape, M(L.pants, Tex::Cloth, L.seed + 21u), &shade);
        // ブーツ（膝の下まで）
        Mask boot = p.Shape(PL({ V(-10.0f, 9.6f), V(10.0f, 7.6f), V(10.0f, 46.0f), V(-10.0f, 46.0f) }));
        boot.Keep(shape);
        Mask bootShade = shade;
        p.Fill(boot, M(L.boots, Tex::Leather, L.seed + 22u), &bootShade);
        // 折り返し
        Mask cuff = p.Shape(paint::Limb(V(0.0f, 4.0f), V(0.0f, 12.0f), 6.2f, 5.8f));
        cuff.Keep(p.Shape(PL({ V(-10.0f, 7.4f), V(10.0f, 5.4f), V(10.0f, 9.8f), V(-10.0f, 11.8f) })));
        p.Fill(cuff, M(L.boots.Scaled(1.18f), Tex::Leather, L.seed + 23u));
        Edge(p, SO({ V(-6.2f, 11.6f), V(0.0f, 10.6f), V(6.0f, 9.6f) }), 0.5f, 0.8f, false);
        // ベルト
        for (float y : { 20.0f, 28.0f }) {
            p.Stroke(SO({ V(-5.0f, y + 0.8f), V(0.0f, y), V(4.8f, y - 0.6f) }), 1.2f, L.leather.Scaled(0.7f));
            p.Flat(p.Box(1.6f, y - 1.6f, 3.6f, y + 0.6f), L.armor);
            Edge(p, PL({ V(1.6f, y - 1.6f), V(3.6f, y - 1.6f), V(3.6f, y + 0.6f), V(1.6f, y + 0.6f) }), 0.3f, 0.7f);
        }
        if (greaves) {
            Mask g = p.Shape(paint::Limb(V(1.6f, 9.0f), V(1.0f, 33.0f), 4.8f, 3.4f));
            g.Keep(paint::Dilate(shape, 0.3f * d));
            p.Fill(g, M(L.armor, Tex::Metal, L.seed + 24u));
            Ridge(p, SO({ V(2.6f, 10.0f), V(2.2f, 31.0f) }));
            Edge(p, SO({ V(-3.0f, 9.4f), V(6.2f, 8.6f) }), 0.45f, 0.8f, false);
        }
    } else if (L.kind == Kind::Kobold) {
        p.Fill(shape, M(L.fur, Tex::Fur, L.seed + 21u), &shade);
        // 足に巻いた布
        for (int i = 0; i < 4; ++i) {
            const float y = 16.0f + 5.0f * static_cast<float>(i);
            p.Stroke(SO({ V(-5.0f, y + 1.6f), V(0.0f, y), V(4.6f, y - 1.4f) }), 1.6f, L.leather.Scaled(1.1f));
            p.Stroke(SO({ V(-5.0f, y + 2.4f), V(0.0f, y + 0.8f), V(4.6f, y - 0.6f) }), 0.3f, kInkColor, 0.5f);
        }
    } else if (imp) {
        p.Fill(shape, M(L.skin, Tex::Skin, L.seed + 21u), &shade);
    } else {
        p.Fill(shape, M(L.armor, Tex::Metal, L.seed + 21u), &shade);
        Ridge(p, SO({ V(2.4f, 8.0f), V(2.0f, 32.0f) }));
        p.Stroke(SO({ V(-4.6f, 24.0f), V(0.0f, 23.0f), V(4.4f, 22.4f) }), 0.45f, kInkColor, 0.5f);
    }
    // 膝当て
    if ((L.kind == Kind::Hero && greaves) || Armored(L)) {
        Mask knee = p.Oval(1.6f, 0.6f, 5.2f, 5.8f);
        knee.Add(p.Oval(-3.4f, 1.4f, 2.6f, 3.8f));
        p.Fill(knee, M(L.armor.Scaled(1.05f), Tex::Metal, L.seed + 25u));
        Edge(p, paint::Ellipse(V(1.6f, 0.6f), 5.2f, 5.8f), 0.4f, 0.6f);
        Ridge(p, SO({ V(1.2f, -3.6f), V(2.0f, 0.6f), V(1.4f, 5.0f) }), 0.5f);
        if (Armored(L)) p.Flat(p.Oval(2.0f, 0.6f, 1.2f, 1.4f), L.trim);
    }
    return p.Finish();
}

Part PaintFoot(const Look& L, float d)
{
    PartPainter p(d, -8.0f, -7.0f, 15.0f, 8.0f);
    Path outline = SP({ V(-3.6f, -4.2f), V(1.8f, -4.4f), V(3.6f, -1.6f), V(7.2f, 0.2f), V(10.6f, 1.6f),
                        V(11.8f, 3.6f), V(10.8f, 5.2f), V(3.0f, 5.4f), V(-4.6f, 5.2f), V(-5.4f, 2.0f),
                        V(-4.8f, -1.6f) });
    Mask shape = p.Shape(outline);
    shape.Add(p.Oval(0.0f, 0.0f, 3.8f, 3.8f));
    Mask shade = shape;
    shade.Add(p.Box(-3.9f, -16.0f, 3.9f, 0.0f));

    const bool sabaton = Armored(L) || (L.kind == Kind::Hero && (L.gear & kGearFoot) != 0u);
    if (L.kind == Kind::Kobold || L.kind == Kind::Imp) {
        // 獣の足：指と爪
        Path paw = SP({ V(-3.4f, -4.0f), V(2.0f, -3.6f), V(5.0f, 0.0f), V(9.6f, 2.2f), V(10.8f, 4.6f), V(3.0f, 5.4f),
                        V(-4.2f, 5.0f), V(-4.6f, 0.0f) });
        shape = p.Shape(paw);
        shape.Add(p.Oval(0.0f, 0.0f, 3.6f, 3.6f));
        p.Fill(shape, L.kind == Kind::Kobold ? M(L.fur, Tex::Fur, L.seed + 31u) : M(L.skin, Tex::Skin, L.seed + 31u),
               &shade);
        for (float x : { 6.0f, 9.0f }) {
            p.Stroke(SO({ V(x - 1.4f, 1.0f), V(x - 1.0f, 4.6f) }), 0.35f, kInkColor, 0.6f);
        }
        const ColorRGB claw(232, 226, 210);
        for (float x : { 8.4f, 11.0f }) {
            const Mask c = p.Shape(PL({ V(x - 1.2f, 3.0f), V(x + 2.6f, 5.0f), V(x - 0.6f, 5.4f) }));
            p.Fill(c, M(claw, Tex::Bone, L.seed + 32u, 0.0f));
        }
        return p.Finish();
    }

    p.Fill(shape, sabaton ? M(L.armor, Tex::Metal, L.seed + 31u, 0.0f) : M(L.boots, Tex::Leather, L.seed + 31u, 0.0f),
           &shade);
    // 靴底
    Mask sole = p.Box(-6.0f, 4.0f, 13.0f, 6.0f);
    sole.Keep(shape);
    p.Flat(sole, (sabaton ? L.armor : L.boots).Scaled(0.42f));
    if (sabaton) {
        for (float x : { 3.6f, 6.4f, 9.0f }) {
            p.Stroke(SO({ V(x - 1.6f, -2.6f + (x - 3.6f) * 0.35f), V(x, 1.0f + (x - 3.6f) * 0.2f), V(x - 0.4f, 4.0f) }),
                     0.45f, kInkColor, 0.6f);
        }
        Ridge(p, SO({ V(4.0f, -1.0f), V(8.0f, 1.0f), V(10.6f, 2.4f) }), 0.45f);
    } else {
        // 紐とつま先の照り
        p.Stroke(SO({ V(1.6f, -3.2f), V(4.0f, -0.8f), V(6.6f, 0.6f) }), 0.5f, L.boots.Scaled(0.5f), 0.9f);
        for (float t : { 0.2f, 0.5f, 0.8f }) {
            const float x = 1.6f + 5.0f * t, y = -3.2f + 3.8f * t;
            p.Stroke(SO({ V(x - 0.8f, y - 0.8f), V(x + 0.8f, y + 0.8f) }), 0.35f, L.leather.Scaled(1.4f), 0.8f);
        }
        p.Shine(p.Oval(8.6f, 1.8f, 1.6f, 0.7f, 0.4f), 0.25f);
    }
    return p.Finish();
}

//------------------------------------------------------------------------------
// 腕と手
//------------------------------------------------------------------------------
Part PaintUpperArm(const Look& L, float d)
{
    PartPainter p(d, -8.0f, -8.0f, 8.0f, 32.0f);
    const bool imp = L.kind == Kind::Imp;
    const float ra = imp ? 4.2f : 5.0f;
    const float rb = imp ? 3.2f : 3.9f;
    const Vec2 a(0.0f, 0.0f), b(0.0f, kUpperArm);
    const Mask shape = p.Shape(paint::Limb(a, b, ra, rb, 0.9f, 0.3f));
    const Mask shade = p.LimbShade(a, b, ra, rb, shape, false, true);
    switch (L.kind) {
    case Kind::Hero:
        p.Fill(shape, M(L.coat, L.coatTex, L.seed + 41u), &shade);
        p.Stroke(SO({ V(-3.0f, 4.0f), V(-2.6f, 14.0f), V(-2.0f, 24.0f) }), 0.4f, L.coat.Scaled(0.55f), 0.5f);
        if (L.brocade) p.Stroke(SO({ V(-4.6f, 2.0f), V(0.0f, 4.0f), V(4.6f, 2.0f) }), 0.5f, L.trim, 0.9f);
        break;
    case Kind::Kobold:
        p.Fill(shape, M(L.fur, Tex::Fur, L.seed + 41u), &shade);
        break;
    case Kind::Imp:
        p.Fill(shape, M(L.skin, Tex::Skin, L.seed + 41u), &shade);
        break;
    default:
        p.Fill(shape, M(L.armor, Tex::Metal, L.seed + 41u), &shade);
        for (float y : { 8.0f, 15.0f }) p.Stroke(SO({ V(-4.6f, y + 0.6f), V(0.0f, y + 1.6f), V(4.4f, y + 0.4f) }), 0.45f, kInkColor, 0.55f);
        Ridge(p, SO({ V(-2.0f, 2.0f), V(-1.8f, 22.0f) }), 0.45f);
        break;
    }
    return p.Finish();
}

Part PaintForearm(const Look& L, float d)
{
    PartPainter p(d, -7.0f, -7.0f, 7.0f, 28.0f);
    const bool imp = L.kind == Kind::Imp;
    const float ra = imp ? 3.4f : 4.0f;
    const float rb = imp ? 2.4f : 3.0f;
    const Vec2 a(0.0f, 0.0f), b(0.0f, kForearm - 1.0f);
    const Mask shape = p.Shape(paint::Limb(a, b, ra, rb, 1.0f, 0.25f));
    const Mask shade = p.LimbShade(a, b, ra, rb, shape, true, false);
    const bool gauntlet = (L.gear & kGearHand) != 0u;

    if (L.kind == Kind::Hero) {
        p.Fill(shape, M(L.coat, L.coatTex, L.seed + 51u), &shade);
        // 前腕の防具（籠手は金属、なければ革の腕当て）
        Mask guard = p.Shape(paint::Limb(V(0.0f, 10.0f), V(0.0f, kForearm - 1.0f), 4.3f, 3.4f));
        guard.Keep(p.Box(-8.0f, 9.0f, 8.0f, 30.0f));
        if (gauntlet) {
            p.Fill(guard, M(L.armor, Tex::Metal, L.seed + 52u));
            Ridge(p, SO({ V(-1.6f, 11.0f), V(-1.2f, 21.0f) }), 0.45f);
            p.Stroke(SO({ V(-4.2f, 15.0f), V(0.0f, 15.8f), V(4.0f, 15.0f) }), 0.4f, kInkColor, 0.55f);
        } else {
            p.Fill(guard, M(L.leather, Tex::Leather, L.seed + 52u));
            for (float y : { 13.0f, 18.5f }) {
                p.Stroke(SO({ V(-4.0f, y + 0.5f), V(0.0f, y), V(3.8f, y - 0.4f) }), 0.8f, L.leather.Scaled(0.6f));
            }
        }
        Edge(p, SO({ V(-4.4f, 10.4f), V(0.0f, 9.8f), V(4.4f, 9.4f) }), 0.45f, 0.8f, false);
        p.Stroke(SO({ V(-4.2f, 9.0f), V(0.0f, 8.4f), V(4.2f, 8.0f) }), 0.6f, L.trim, 0.9f);
    } else if (L.kind == Kind::Kobold) {
        p.Fill(shape, M(L.fur, Tex::Fur, L.seed + 51u), &shade);
        Mask wrap = p.Box(-8.0f, 12.0f, 8.0f, 30.0f);
        wrap.Keep(shape);
        p.Fill(wrap, M(L.leather, Tex::Leather, L.seed + 52u));
        Edge(p, SO({ V(-4.0f, 12.2f), V(4.0f, 11.8f) }), 0.4f, 0.8f, false);
    } else if (imp) {
        p.Fill(shape, M(L.skin, Tex::Skin, L.seed + 51u), &shade);
    } else {
        p.Fill(shape, M(L.armor, Tex::Metal, L.seed + 51u), &shade);
        Ridge(p, SO({ V(-1.6f, 4.0f), V(-1.2f, 20.0f) }), 0.45f);
        p.Stroke(SO({ V(-4.0f, 9.0f), V(0.0f, 10.0f), V(4.0f, 9.0f) }), 0.45f, kInkColor, 0.55f);
    }
    return p.Finish();
}

// 握った手（握りが原点。握りは x 軸に沿う）
Part PaintFist(const Look& L, float d)
{
    PartPainter p(d, -7.0f, -7.0f, 7.0f, 7.0f);
    Mask shape = p.Shape(SP({ V(-4.4f, -3.0f), V(-1.2f, -4.1f), V(2.2f, -4.0f), V(4.6f, -2.6f), V(5.0f, 0.6f),
                              V(4.0f, 3.4f), V(0.6f, 4.2f), V(-3.4f, 3.8f), V(-5.0f, 1.2f) }));
    shape.Add(p.Oval(2.6f, -3.6f, 2.4f, 1.5f, -0.3f));
    Mat mat = M(L.leather.Scaled(0.85f), Tex::Leather, L.seed + 61u, 0.0f);
    if (L.kind == Kind::Kobold) mat = M(L.fur, Tex::Fur, L.seed + 61u, 0.0f);
    else if (L.kind == Kind::Imp) mat = M(L.skin, Tex::Skin, L.seed + 61u, 0.0f);
    else if (Armored(L) || (L.gear & kGearHand) != 0u) mat = M(L.armor, Tex::Metal, L.seed + 61u, 0.0f);
    p.Fill(shape, mat);
    for (float x : { -2.4f, 0.0f, 2.4f }) {
        p.Stroke(SO({ V(x, -1.2f), V(x - 0.2f, 1.4f), V(x - 0.1f, 3.9f) }), 0.4f, kInkColor, 0.55f);
    }
    // 指の付け根の照り
    for (float x : { -3.6f, -1.2f, 1.2f }) p.Shine(p.Oval(x + 0.6f, -2.4f, 0.8f, 0.5f), 0.25f);
    // 親指
    Edge(p, paint::Ellipse(V(2.6f, -3.6f), 2.4f, 1.5f, -0.3f), 0.35f, 0.6f);
    if (L.kind == Kind::Kobold || L.kind == Kind::Imp) {
        const ColorRGB claw(236, 228, 214);
        for (float x : { -2.2f, 0.2f, 2.6f }) p.Fill(p.Shape(PL({ V(x - 0.8f, 3.4f), V(x + 0.8f, 3.4f), V(x + 0.2f, 6.0f) })),
                                                    M(claw, Tex::Bone, L.seed + 62u));
    }
    return p.Finish();
}

// 開いた手（手首が原点、指先は +y）
Part PaintHand(const Look& L, float d)
{
    PartPainter p(d, -6.0f, -4.0f, 7.0f, 12.0f);
    Mask shape = p.Shape(SP({ V(-3.0f, -0.6f), V(3.0f, -0.6f), V(3.6f, 4.2f), V(3.0f, 8.0f), V(0.6f, 9.6f),
                              V(-2.2f, 9.0f), V(-3.4f, 5.6f) }));
    shape.Add(p.Shape(paint::Limb(V(2.8f, 2.2f), V(4.6f, 6.4f), 1.3f, 1.0f)));
    Mat mat = M(L.leather.Scaled(0.85f), Tex::Leather, L.seed + 71u);
    if (L.kind == Kind::Kobold) mat = M(L.fur, Tex::Fur, L.seed + 71u);
    else if (L.kind == Kind::Imp) mat = M(L.skin, Tex::Skin, L.seed + 71u);
    else if (Armored(L) || (L.gear & kGearHand) != 0u) mat = M(L.armor, Tex::Metal, L.seed + 71u);
    p.Fill(shape, mat);
    for (float x : { -1.4f, 0.4f, 2.0f }) p.Stroke(SO({ V(x, 5.0f), V(x + 0.1f, 9.0f) }), 0.35f, kInkColor, 0.5f);
    if (L.kind == Kind::Kobold || L.kind == Kind::Imp) {
        const ColorRGB claw(236, 228, 214);
        for (float x : { -1.8f, 0.2f, 2.0f }) p.Fill(p.Shape(PL({ V(x - 0.7f, 8.6f), V(x + 0.7f, 8.6f), V(x, 11.0f) })),
                                                    M(claw, Tex::Bone, L.seed + 72u));
    }
    return p.Finish();
}

//------------------------------------------------------------------------------
// 胴（腰が原点。上へ伸びる。首まで含む）
//------------------------------------------------------------------------------
Part PaintChest(const Look& L, float d)
{
    PartPainter p(d, -17.0f, -54.0f, 18.0f, 6.0f);
    const Path torsoPath = SP({ V(-10.5f, 3.0f), V(-11.2f, -8.0f), V(-12.6f, -20.0f), V(-14.4f, -31.0f),
                                V(-14.0f, -37.0f), V(-10.5f, -41.0f), V(-4.0f, -43.2f), V(2.0f, -43.4f),
                                V(8.0f, -42.2f), V(12.5f, -39.5f), V(14.6f, -34.0f), V(15.4f, -27.0f),
                                V(13.6f, -19.0f), V(11.5f, -10.0f), V(10.6f, 3.0f) }, 8);
    const Mask torso = p.Shape(torsoPath);

    // 首
    if (!Armored(L)) {
        const Mask neck = p.Shape(paint::Limb(V(2.2f, -38.0f), V(3.0f, -49.5f), 3.9f, 3.6f));
        const ColorRGB neckColor = (L.kind == Kind::Kobold) ? L.fur : L.skin;
        p.Fill(neck, M(neckColor, L.kind == Kind::Kobold ? Tex::Fur : Tex::Skin, L.seed + 81u));
        p.Shade(p.Oval(3.6f, -47.0f, 4.4f, 2.4f), 0.35f);
    }

    switch (L.kind) {
    case Kind::Hero: {
        p.Fill(torso, M(L.coat, L.coatTex, L.seed + 82u));
        // 襟元のシャツ
        const Mask vee = p.Shape(PL({ V(3.0f, -42.6f), V(9.0f, -42.0f), V(7.6f, -30.5f) }));
        p.Fill(vee, M(L.inner, Tex::Cloth, L.seed + 83u));
        p.Shade(p.Box(2.0f, -44.0f, 10.0f, -40.0f), 0.25f);
        // 立ち襟
        const Path collar = SP({ V(-5.2f, -41.0f), V(-4.8f, -46.6f), V(0.4f, -45.4f), V(5.2f, -44.6f),
                                 V(7.4f, -41.6f), V(3.0f, -40.6f) });
        p.Fill(p.Shape(collar), M(L.coat.Scaled(0.85f), L.coatTex, L.seed + 84u));
        Edge(p, collar, 0.4f, 0.7f);
        p.Stroke(SO({ V(-4.8f, -46.2f), V(0.4f, -45.0f), V(5.2f, -44.2f) }), 0.6f, L.trim);
        // 前の合わせと縁取り
        p.Stroke(SO({ V(3.0f, -42.6f), V(7.6f, -30.5f) }), 0.9f, L.trim);
        p.Stroke(SO({ V(9.0f, -42.0f), V(7.6f, -30.5f) }), 0.9f, L.trim);
        p.Stroke(SO({ V(7.6f, -30.5f), V(8.0f, -14.0f), V(8.4f, 3.0f) }), 0.5f, kInkColor, 0.6f);
        p.Stroke(SO({ V(8.8f, -30.0f), V(9.3f, -14.0f), V(9.7f, 3.0f) }), 0.5f, L.trim, 0.85f);
        for (float y : { -26.0f, -19.0f, -12.0f }) Rivet(p, 10.6f + (y + 26.0f) * 0.02f, y, L.armor, 0.8f);
        // 縫い目としわ
        p.Stroke(SO({ V(-12.6f, -35.0f), V(-8.0f, -41.0f) }), 0.4f, kInkColor, 0.35f);
        p.Shade(p.Line(SO({ V(-6.0f, -6.0f), V(-2.0f, -13.0f), V(1.0f, -20.0f) }), 1.4f), 0.16f);
        p.Shade(p.Line(SO({ V(3.0f, -4.0f), V(5.0f, -12.0f) }), 1.2f), 0.14f);
        if (L.brocade) {
            // 金糸の刺繍（胸と肩口の唐草）
            p.Stroke(SO({ V(-9.0f, -37.0f), V(-6.0f, -34.6f), V(-7.6f, -31.6f), V(-4.6f, -29.6f), V(-6.0f, -26.4f) }),
                     0.45f, L.trim, 0.9f);
            p.Stroke(SO({ V(12.6f, -35.0f), V(11.0f, -32.0f), V(12.8f, -29.0f), V(11.4f, -25.6f) }), 0.45f, L.trim, 0.9f);
            for (float y : { -36.0f, -30.0f }) p.Flat(p.Oval(-6.4f, y + 2.6f, 0.6f, 0.6f), L.trim);
        }
        if ((L.gear & kGearBody) != 0u) {
            // 胸当て
            const Path plate = SP({ V(-9.5f, -35.0f), V(-2.0f, -38.6f), V(6.0f, -38.8f), V(13.2f, -36.4f),
                                    V(15.2f, -29.0f), V(13.6f, -20.0f), V(9.6f, -14.4f), V(2.0f, -13.0f),
                                    V(-6.6f, -15.2f), V(-10.4f, -24.0f) });
            Mask pm = p.Shape(plate);
            pm.Keep(paint::Dilate(torso, 0.6f * d));
            p.Fill(pm, M(L.armor, Tex::Metal, L.seed + 85u));
            Ridge(p, SO({ V(7.0f, -38.0f), V(8.0f, -26.0f), V(7.2f, -14.2f) }), 0.7f);
            p.Shade(p.Shape(PL({ V(8.2f, -38.0f), V(15.0f, -36.0f), V(15.6f, -28.0f), V(13.6f, -19.0f), V(8.6f, -14.6f),
                                 V(9.2f, -26.0f) })), 0.18f);
            Edge(p, plate, 0.45f, 0.8f);
            p.Stroke(SO({ V(-9.0f, -34.4f), V(-2.0f, -37.8f), V(6.0f, -38.0f), V(12.8f, -35.8f) }), 0.6f, L.trim, 0.9f);
            for (float x : { -6.0f, 0.0f, 12.0f }) Rivet(p, x, -35.4f + std::fabs(x - 4.0f) * 0.05f, L.armor);
        }
        break;
    }
    case Kind::Kobold: {
        p.Fill(torso, M(L.fur, Tex::Fur, L.seed + 82u));
        // 革の胴当てと斜めの帯
        const Path vest = SP({ V(-12.0f, -32.0f), V(-4.0f, -38.0f), V(8.0f, -38.0f), V(14.6f, -32.0f),
                               V(14.0f, -20.0f), V(11.0f, -6.0f), V(-10.6f, -6.0f), V(-12.4f, -20.0f) });
        Mask vm = p.Shape(vest);
        vm.Keep(torso);
        p.Fill(vm, M(L.leather, Tex::Leather, L.seed + 83u));
        Edge(p, vest, 0.45f, 0.8f);
        p.Stroke(SO({ V(-12.0f, -36.0f), V(0.0f, -24.0f), V(12.0f, -10.0f) }), 2.4f, L.leather.Scaled(0.65f));
        Rivet(p, 1.0f, -23.0f, L.armor, 0.9f);
        for (float y : { -30.0f, -22.0f, -14.0f }) p.Stroke(SO({ V(-8.0f, y), V(10.0f, y - 1.0f) }), 0.4f, kInkColor, 0.4f);
        break;
    }
    case Kind::Imp: {
        p.Fill(torso, M(L.skin, Tex::Skin, L.seed + 82u));
        // 筋肉の陰
        p.Shade(p.Line(SO({ V(-6.0f, -30.0f), V(3.0f, -27.0f), V(12.0f, -31.0f) }), 1.6f), 0.28f);
        p.Shade(p.Line(SO({ V(7.6f, -26.0f), V(8.0f, -8.0f) }), 1.0f), 0.22f);
        for (float y : { -21.0f, -15.0f, -9.0f }) p.Shade(p.Line(SO({ V(3.0f, y), V(12.0f, y - 0.6f) }), 0.8f), 0.18f);
        p.Shade(p.Line(SO({ V(-11.0f, -30.0f), V(-9.0f, -18.0f) }), 1.6f), 0.2f);
        break;
    }
    default: {
        // 全身鎧の胴（喉当て付き）
        p.Fill(torso, M(L.armor, Tex::Metal, L.seed + 82u));
        Ridge(p, SO({ V(7.0f, -41.0f), V(8.4f, -26.0f), V(7.6f, -6.0f) }), 0.8f);
        p.Shade(p.Shape(PL({ V(8.4f, -41.0f), V(15.0f, -36.0f), V(15.8f, -27.0f), V(13.8f, -18.0f), V(11.6f, -6.0f),
                             V(8.6f, -6.0f), V(9.4f, -26.0f) })), 0.2f);
        for (float y : { -14.0f, -8.0f, -2.0f }) {
            p.Stroke(SO({ V(-11.0f, y + 0.6f), V(0.0f, y + 1.2f), V(11.0f, y - 0.6f) }), 0.5f, kInkColor, 0.6f);
            p.Stroke(SO({ V(-11.0f, y - 0.2f), V(0.0f, y + 0.4f), V(11.0f, y - 1.4f) }), 0.35f, L.trim, 0.55f);
        }
        const Path gorget = SP({ V(-6.6f, -40.0f), V(-5.6f, -47.0f), V(3.0f, -48.6f), V(9.4f, -45.6f), V(9.6f, -40.0f),
                                 V(2.0f, -38.0f) });
        p.Fill(p.Shape(gorget), M(L.armor.Scaled(0.9f), Tex::Metal, L.seed + 83u));
        Edge(p, gorget, 0.4f, 0.8f);
        // 胸の紋章
        const Path crest = PL({ V(8.4f, -36.0f), V(11.6f, -30.0f), V(8.6f, -23.0f), V(5.6f, -30.0f) });
        p.Fill(p.Shape(crest), M(L.trim, Tex::Metal, L.seed + 84u));
        Edge(p, crest, 0.35f, 0.8f);
        break;
    }
    }
    return p.Finish();
}

// 腰（ベルト・腰当て。腰が原点）
Part PaintPelvis(const Look& L, float d)
{
    PartPainter p(d, -14.0f, -6.0f, 14.0f, 15.0f);
    const Path hipsPath = SP({ V(-10.8f, -3.6f), V(10.8f, -3.6f), V(11.8f, 5.0f), V(8.4f, 12.6f), V(-8.0f, 12.6f),
                               V(-11.6f, 5.0f) });
    const Mask hips = p.Shape(hipsPath);
    const Mask band = p.Shape(PL({ V(-14.0f, -3.8f), V(14.0f, -4.2f), V(14.0f, 3.0f), V(-14.0f, 3.6f) }));
    Mask belt = hips;
    belt.Keep(band);

    switch (L.kind) {
    case Kind::Hero:
    case Kind::Kobold: {
        p.Fill(hips, L.kind == Kind::Hero ? M(L.pants, Tex::Cloth, L.seed + 91u) : M(L.fur, Tex::Fur, L.seed + 91u));
        p.Fill(belt, M(L.leather, Tex::Leather, L.seed + 92u, 0.0f));
        Edge(p, SO({ V(-11.0f, 3.4f), V(0.0f, 3.2f), V(11.6f, 2.8f) }), 0.4f, 0.7f, false);
        Edge(p, SO({ V(-11.0f, -3.4f), V(0.0f, -3.6f), V(11.0f, -3.8f) }), 0.4f, 0.7f, false);
        for (float x : { -6.0f, -3.0f, 0.0f }) p.Flat(p.Oval(x, -0.2f, 0.4f, 0.4f), kInkColor, 0.6f);
        // バックル
        const Path buckle = PL({ V(6.4f, -2.8f), V(10.0f, -2.9f), V(10.0f, 2.2f), V(6.4f, 2.3f) });
        p.Fill(p.Shape(buckle), M(L.armor, Tex::Metal, L.seed + 93u));
        Edge(p, buckle, 0.4f, 0.9f);
        p.Flat(p.Box(7.4f, -1.6f, 9.0f, 1.0f), L.leather.Scaled(0.7f));
        p.Stroke(SO({ V(8.2f, -1.8f), V(8.2f, 1.2f) }), 0.35f, L.armor.Scaled(1.2f));
        // 腰の小物入れ
        const Path pouch = SP({ V(-12.4f, 0.4f), V(-7.6f, -0.4f), V(-7.2f, 6.6f), V(-12.0f, 7.2f) });
        p.Fill(p.Shape(pouch), M(L.leather.Scaled(1.2f), Tex::Leather, L.seed + 94u));
        Edge(p, pouch, 0.4f, 0.9f);
        p.Stroke(SO({ V(-12.2f, 3.0f), V(-9.8f, 3.6f), V(-7.4f, 2.8f) }), 0.4f, kInkColor, 0.7f);
        break;
    }
    case Kind::Imp: {
        p.Fill(hips, M(L.skin, Tex::Skin, L.seed + 91u));
        // 縄の帯
        p.Stroke(SO({ V(-11.0f, 0.4f), V(0.0f, 0.0f), V(11.4f, -0.4f) }), 1.6f, L.leather.Scaled(1.2f));
        for (float x = -10.0f; x < 11.0f; x += 1.6f) {
            p.Stroke(SO({ V(x - 0.4f, -0.6f), V(x + 0.5f, 1.0f) }), 0.3f, kInkColor, 0.5f);
        }
        break;
    }
    default: {
        p.Fill(hips, M(L.armor.Scaled(0.75f), Tex::Chain, L.seed + 91u));
        Mask faulds = hips;
        faulds.Keep(p.Box(-14.0f, -4.4f, 14.0f, 8.0f));
        p.Fill(faulds, M(L.armor, Tex::Metal, L.seed + 92u, 0.0f));
        for (float y : { -0.6f, 3.6f, 7.8f }) {
            p.Stroke(SO({ V(-11.6f, y), V(0.0f, y + 0.4f), V(11.8f, y - 0.2f) }), 0.45f, kInkColor, 0.7f);
            p.Stroke(SO({ V(-11.4f, y - 0.6f), V(0.0f, y - 0.2f), V(11.6f, y - 0.8f) }), 0.3f, L.trim, 0.6f);
        }
        break;
    }
    }
    return p.Finish();
}

// コートの裾（which: 0 = 後ろ、1 = 手前の前身頃、2 = 奥の前身頃）。腰の取り付け位置が原点
Part PaintSkirt(const Look& L, float d, int which)
{
    if (L.kind == Kind::Imp && which != 1) return Part();
    const float x0 = (which == 2) ? -6.0f : -12.0f;
    const float x1 = (which == 2) ? 9.0f : 10.0f;
    const float y1 = (which == 0) ? 46.0f : 34.0f;
    PartPainter p(d, x0, -2.0f, x1, y1);

    Path outline;
    if (L.kind == Kind::Imp) {
        outline = SP({ V(-4.4f, 0.0f), V(5.0f, 0.0f), V(4.6f, 10.0f), V(0.4f, 15.0f), V(-3.6f, 10.0f) });
    } else if (which == 0) {
        const float len = Armored(L) ? 1.3f : 1.0f;
        outline = SP({ V(-6.4f, 0.0f), V(6.0f, 0.0f), V(6.6f, 13.0f * len), V(3.6f, 29.0f * len),
                       V(-3.8f, 33.8f * len), V(-9.6f, 31.0f * len), V(-8.8f, 13.0f * len) });
    } else if (which == 1) {
        outline = SP({ V(-7.6f, 0.0f), V(6.6f, 0.0f), V(7.4f, 12.0f), V(6.0f, 27.0f), V(0.0f, 29.6f), V(-7.4f, 26.2f),
                       V(-8.4f, 12.0f) });
    } else {
        outline = SP({ V(-3.2f, 0.0f), V(5.0f, 0.0f), V(6.6f, 13.0f), V(6.2f, 25.0f), V(2.0f, 27.2f), V(-3.2f, 24.4f),
                       V(-3.8f, 12.0f) });
    }
    Mask shape = p.Shape(outline);

    if (L.kind == Kind::Kobold) {
        // ぼろぼろの革の腰布（裾がぎざぎざ）
        Mask cut = p.Empty();
        for (int i = 0; i < 6; ++i) {
            const float x = x0 + 2.0f + 3.4f * static_cast<float>(i);
            cut.Add(p.Shape(PL({ V(x, y1), V(x + 1.6f, 20.0f + static_cast<float>((i * 7) % 5)), V(x + 3.2f, y1) })));
        }
        shape.Cut(cut);
        p.Fill(shape, M(L.leather.Scaled(0.95f), Tex::Leather, L.seed + 101u + static_cast<unsigned int>(which)));
        p.Stroke(SO({ V(x0 + 2.0f, 6.0f), V(0.0f, 7.0f), V(x1 - 2.0f, 6.0f) }), 0.4f, kInkColor, 0.4f);
        return p.Finish();
    }

    const bool tabard = Armored(L) && which != 0;
    ColorRGB color = L.coat;
    Tex tex = L.coatTex;
    if (L.kind == Kind::Imp) { color = L.trim.Scaled(0.55f); tex = Tex::Cloth; }
    else if (Armored(L)) { color = tabard ? L.coat : L.armor.Scaled(0.75f); tex = tabard ? Tex::Cloth : Tex::Chain; }
    if (which == 0 && !Armored(L)) color = color.Scaled(0.8f);   // 後ろ身頃は陰になる
    p.Fill(shape, M(color, tex, L.seed + 101u + static_cast<unsigned int>(which)));

    // しわ
    p.Shade(p.Line(SO({ V(0.0f, 4.0f), V(-1.0f, 14.0f), V(-2.0f, 24.0f) }), 1.2f), 0.14f);
    // 裾の縁取り
    if (L.kind == Kind::Hero || tabard || L.kind == Kind::Imp) {
        // 縁の帯：外側から 1 単位ぶん（腰の側には付けない）
        Mask outside = p.Box(x0 - 3.0f, -3.0f, x1 + 3.0f, y1 + 3.0f);
        outside.Cut(shape);
        Mask hem = shape;
        hem.Keep(paint::Dilate(outside, 1.0f * d));
        hem.Cut(p.Box(x0 - 3.0f, -3.0f, x1 + 3.0f, 1.2f));
        // 縁取りは裾と前の合わせ目だけ（横や後ろの縫い目には付けない）
        Mask keep = p.Box(x0 - 3.0f, (which == 0) ? 24.0f : 20.0f, x1 + 3.0f, y1 + 3.0f);
        if (which == 1) keep.Add(p.Box(3.0f, -3.0f, x1 + 3.0f, y1 + 3.0f));
        if (which == 2) keep.Add(p.Box(x0 - 3.0f, -3.0f, 0.0f, y1 + 3.0f));
        if (L.kind == Kind::Imp || tabard) keep = p.Box(x0 - 3.0f, -3.0f, x1 + 3.0f, y1 + 3.0f);
        hem.Keep(keep);
        p.Flat(hem, L.trim, 0.9f);
        if (L.brocade && which != 0) {
            // 裾の内側に刺繍の帯
            Mask band2 = shape;
            band2.Keep(paint::Dilate(outside, 2.6f * d));
            band2.Cut(hem);
            band2.Cut(p.Box(x0 - 3.0f, -3.0f, x1 + 3.0f, 6.0f));
            p.canvas.Modulate(band2, [&](float x, float y) {
                const Vec2 u = p.Unit(x, y);
                return std::sin(u.x * 2.2f + u.y * 1.4f) > 0.3f ? 0.6f : -0.1f;
            }, 0.5f);
            const paint::Col t = paint::C(L.trim);
            p.canvas.Tint(band2, [&](float, float) { return paint::Col{ t.r, t.g, t.b, 0.35f }; });
        }
    }
    if (Armored(L) && tabard && which == 1) {
        // 前垂れの紋章
        const Path crest = PL({ V(0.0f, 8.0f), V(3.0f, 13.0f), V(0.0f, 19.0f), V(-3.0f, 13.0f) });
        p.Fill(p.Shape(crest), M(L.trim, Tex::Metal, L.seed + 104u));
        Edge(p, crest, 0.35f, 0.8f);
    }
    return p.Finish();
}

//------------------------------------------------------------------------------
// 頭（首の付け根が原点）
//------------------------------------------------------------------------------
Path HeroHeadPath()
{
    return SP({ V(-12.4f, -16.5f), V(-11.2f, -25.0f), V(-6.0f, -30.5f), V(1.5f, -32.2f), V(8.2f, -29.6f),
                V(11.8f, -23.5f), V(12.9f, -17.0f), V(13.0f, -12.8f), V(13.5f, -11.4f), V(12.6f, -10.4f),
                V(11.2f, -7.2f), V(7.6f, -2.6f), V(4.0f, -2.2f), V(-0.5f, -4.6f), V(-4.2f, -8.2f), V(-9.6f, -9.8f),
                V(-12.0f, -12.5f) }, 8);
}

Part PaintHead(const Look& L, float d)
{
    const float hs = L.headScale;
    PartPainter p(d, -24.0f * hs, -50.0f * hs, 26.0f * hs, 6.0f);

    switch (L.kind) {
    case Kind::Hero: {
        const Mask head = p.Shape(HeroHeadPath());
        p.Fill(head, M(L.skin, Tex::Skin, L.seed + 111u));
        // 耳
        const Path ear = SP({ V(-1.8f, -17.5f), V(-5.8f, -17.0f), V(-6.6f, -13.0f), V(-5.2f, -9.0f), V(-2.6f, -9.4f),
                              V(-1.6f, -13.0f) });
        p.Fill(p.Shape(ear), M(L.skin.Scaled(0.96f), Tex::Skin, L.seed + 112u));
        Edge(p, ear, 0.35f, 0.6f);
        p.Stroke(SO({ V(-3.0f, -15.6f), V(-4.6f, -13.4f), V(-3.6f, -11.0f) }), 0.4f, L.skin.Scaled(0.6f), 0.8f);
        // 頬の赤み
        p.canvas.Tint(paint::Blur(p.Oval(4.0f, -8.8f, 2.4f, 1.2f), static_cast<int>(1.2f * d)),
                      [](float, float) { return paint::Col{ 0.95f, 0.45f, 0.45f, 0.35f }; });
        p.canvas.Tint(paint::Blur(p.Oval(11.0f, -8.8f, 1.2f, 1.0f), static_cast<int>(1.0f * d)),
                      [](float, float) { return paint::Col{ 0.95f, 0.45f, 0.45f, 0.30f }; });
        // あごの下の陰
        p.Shade(p.Shape(SO({ V(-0.5f, -4.6f), V(4.0f, -2.2f), V(7.6f, -2.6f), V(4.0f, -4.6f) })), 0.2f);
        break;
    }
    case Kind::Kobold: {
        const Path head = SP({ V(-11.4f, -17.0f), V(-10.0f, -26.0f), V(-3.0f, -31.0f), V(5.0f, -30.0f), V(9.6f, -25.0f),
                               V(12.0f, -19.0f), V(17.0f, -16.4f), V(21.4f, -13.2f), V(21.8f, -10.4f), V(19.6f, -8.8f),
                               V(14.0f, -7.6f), V(18.0f, -6.2f), V(16.6f, -4.4f), V(10.4f, -3.4f), V(3.0f, -2.6f),
                               V(-4.8f, -6.6f), V(-9.6f, -10.6f) });
        // 耳（奥の耳は頭の後ろ）
        const Path farEar = SP({ V(3.0f, -28.0f), V(4.4f, -40.0f), V(9.4f, -27.0f) });
        p.Fill(p.Shape(farEar), M(L.fur.Scaled(0.8f), Tex::Fur, L.seed + 113u, -kDown));
        Edge(p, farEar, 0.4f, 0.8f);
        const Mask headMask = p.Shape(head);
        p.Fill(headMask, M(L.fur, Tex::Fur, L.seed + 111u, kBack));
        // 鼻面の明るい毛
        Mask muzzle = p.Shape(SP({ V(10.0f, -12.0f), V(20.0f, -10.4f), V(18.0f, -6.4f), V(10.0f, -4.0f), V(4.0f, -4.0f) }));
        muzzle.Keep(headMask);
        p.Fill(muzzle, M(L.accent, Tex::Fur, L.seed + 114u, kBack));
        const Path ear = SP({ V(-4.0f, -26.0f), V(-10.6f, -41.0f), V(0.0f, -29.4f) });
        p.Fill(p.Shape(ear), M(L.fur, Tex::Fur, L.seed + 115u, -kDown));
        p.Fill(p.Shape(SP({ V(-4.2f, -28.0f), V(-8.6f, -37.6f), V(-1.6f, -29.6f) })), M(ColorRGB(150, 96, 96), Tex::Skin, L.seed + 116u));
        Edge(p, ear, 0.45f, 0.85f);
        // 鼻・目・口・牙
        p.Fill(p.Oval(21.0f, -11.8f, 1.8f, 1.5f), M(ColorRGB(30, 24, 26), Tex::Plain, L.seed + 117u));
        p.Shine(p.Oval(20.6f, -12.4f, 0.6f, 0.4f), 0.6f);
        p.Shade(p.Line(SO({ V(7.0f, -21.6f), V(11.6f, -21.0f), V(14.0f, -19.0f) }), 1.6f), 0.3f);
        for (const Vec2 c : { V(9.4f, -18.4f), V(14.2f, -18.0f) }) {
            const float sx = (c.x > 12.0f) ? 0.6f : 1.0f;
            p.Flat(p.Oval(c.x, c.y, 1.6f * sx, 1.1f, -0.15f), ColorRGB(20, 16, 20));
            p.Flat(p.Oval(c.x + 0.2f, c.y, 1.1f * sx, 0.8f, -0.15f), L.glow);
            p.Flat(p.Oval(c.x + 0.3f, c.y, 0.3f * sx, 0.7f), ColorRGB(20, 16, 20));
        }
        p.Stroke(SO({ V(21.0f, -9.6f), V(16.0f, -8.6f), V(12.4f, -8.0f) }), 0.5f, kInkColor, 0.9f);
        for (float x : { 14.0f, 16.4f, 18.6f }) {
            p.Flat(p.Shape(PL({ V(x - 0.7f, -8.6f - (x - 14.0f) * 0.15f), V(x + 0.7f, -8.8f - (x - 14.0f) * 0.15f),
                                V(x, -7.0f - (x - 14.0f) * 0.15f) })), ColorRGB(240, 236, 222));
        }
        break;
    }
    case Kind::Imp: {
        auto S = [hs](float x, float y) { return V(x * hs, y * hs); };
        // 角（奥の角は頭の後ろ）
        const Path farHorn = SP({ S(5.0f, -28.0f), S(8.4f, -36.0f), S(5.6f, -44.0f), S(9.4f, -36.0f), S(8.2f, -27.6f) });
        p.Fill(p.Shape(farHorn), M(L.accent.Scaled(0.7f), Tex::Bone, L.seed + 121u));
        Edge(p, farHorn, 0.4f, 0.8f);
        const Path head = SP({ S(-11.6f, -16.0f), S(-10.4f, -25.0f), S(-5.0f, -30.0f), S(2.0f, -31.4f), S(8.6f, -29.0f),
                               S(12.0f, -22.6f), S(13.0f, -16.0f), S(13.4f, -11.0f), S(10.8f, -5.6f), S(6.4f, -1.4f),
                               S(1.0f, -3.6f), S(-4.4f, -7.6f), S(-9.6f, -10.0f) });
        p.Fill(p.Shape(head), M(L.skin, Tex::Skin, L.seed + 122u));
        const Path ear = SP({ S(-1.6f, -18.0f), S(-15.6f, -25.0f), S(-9.0f, -17.0f), S(-3.6f, -10.6f) });
        p.Fill(p.Shape(ear), M(L.skin.Scaled(0.92f), Tex::Skin, L.seed + 123u));
        Edge(p, ear, 0.4f, 0.8f);
        const Path horn = SP({ S(-3.4f, -28.0f), S(-6.8f, -37.0f), S(-12.8f, -44.6f), S(-8.0f, -36.4f), S(0.6f, -29.6f) });
        p.Fill(p.Shape(horn), M(L.accent, Tex::Bone, L.seed + 124u));
        Edge(p, horn, 0.45f, 0.85f);
        // 光る目と牙の並んだ笑み
        p.Shade(p.Line(SO({ S(2.0f, -19.2f), S(6.6f, -17.2f), S(9.6f, -18.4f) }), 1.4f * hs), 0.35f);
        for (const Vec2 c : { S(5.0f, -14.6f), S(10.8f, -14.8f) }) {
            const float sx = (c.x > 8.0f * hs) ? 0.6f : 1.0f;
            p.Flat(p.Oval(c.x, c.y, 2.2f * sx * hs, 1.2f * hs, 0.2f), ColorRGB(24, 10, 20));
            p.Flat(p.Oval(c.x, c.y, 1.6f * sx * hs, 0.8f * hs, 0.2f), L.glow);
            p.Shine(p.Oval(c.x, c.y, 0.6f * sx * hs, 0.4f * hs), 0.8f);
        }
        const Path mouth = SO({ S(5.0f, -7.4f), S(8.6f, -6.4f), S(12.0f, -8.4f) });
        p.Stroke(mouth, 0.6f * hs, kInkColor, 0.9f);
        for (float x : { 6.4f, 10.0f }) {
            p.Flat(p.Shape(PL({ S(x - 0.6f, -7.2f + (x - 6.4f) * 0.05f), S(x + 0.6f, -7.0f), S(x, -5.2f) })),
                   ColorRGB(246, 240, 228));
        }
        break;
    }
    default: {
        // 兜（面頬・覗き穴・ブレス穴）
        const Path helm = SP({ V(-13.6f, -14.0f), V(-13.2f, -24.0f), V(-7.5f, -32.6f), V(1.0f, -34.4f), V(8.6f, -31.6f),
                               V(13.4f, -25.0f), V(14.4f, -16.5f), V(14.2f, -8.8f), V(11.6f, -3.0f), V(4.5f, -0.6f),
                               V(-3.0f, -2.2f), V(-9.5f, -5.6f), V(-13.2f, -9.6f) }, 8);
        const Mask hm = p.Shape(helm);
        p.Fill(hm, M(L.armor, Tex::Metal, L.seed + 131u));
        // 面頬（顔の前の板）
        const Path visor = SP({ V(2.6f, -24.6f), V(9.6f, -25.6f), V(14.0f, -20.0f), V(14.2f, -9.0f), V(11.6f, -3.6f),
                                V(5.0f, -2.6f), V(2.0f, -10.0f) });
        Mask vm = p.Shape(visor);
        vm.Keep(hm);
        p.Fill(vm, M(L.armor.Scaled(0.88f), Tex::Metal, L.seed + 132u));
        Edge(p, visor, 0.4f, 0.7f);
        Ridge(p, SO({ V(1.6f, -33.6f), V(8.6f, -27.0f), V(10.4f, -16.0f), V(9.6f, -4.0f) }), 0.6f);
        // 覗き穴（中で目が光る）
        const Path slit = PL({ V(3.4f, -17.0f), V(14.2f, -17.6f), V(14.2f, -15.4f), V(3.6f, -15.2f) });
        p.Flat(p.Shape(slit), ColorRGB(10, 8, 14));
        p.Flat(p.Shape(PL({ V(5.4f, -16.6f), V(8.8f, -16.8f), V(8.8f, -15.8f), V(5.4f, -15.6f) })), L.glow);
        p.Flat(p.Shape(PL({ V(11.4f, -16.9f), V(13.2f, -17.0f), V(13.2f, -16.0f), V(11.4f, -15.9f) })), L.glow);
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 2; ++j) {
                p.Flat(p.Oval(5.4f + 1.8f * static_cast<float>(i), -9.6f + 1.8f * static_cast<float>(j), 0.4f, 0.4f),
                       kInkColor, 0.85f);
            }
        }
        for (float x : { -9.0f, -4.0f }) Rivet(p, x, -11.0f, L.armor);
        p.Stroke(SO({ V(-13.2f, -12.0f), V(-6.0f, -6.0f), V(2.0f, -3.4f) }), 0.6f, L.trim, 0.8f);
        if (L.kind == Kind::Sovereign) {
            // 金の冠：兜の上に棘。中央に赤い宝石
            Mask crown = p.Empty();
            const float baseY = -30.0f;
            for (int i = 0; i < 5; ++i) {
                const float x = -8.0f + 4.4f * static_cast<float>(i);
                const float tall = (i == 3) ? 11.0f : ((i % 2 == 1) ? 8.0f : 6.0f);
                crown.Add(p.Shape(PL({ V(x - 1.8f, baseY + 1.6f - static_cast<float>(i) * 0.4f),
                                       V(x + 0.4f, baseY - tall - static_cast<float>(i) * 0.4f),
                                       V(x + 2.2f, baseY + 1.6f - static_cast<float>(i) * 0.4f) })));
            }
            crown.Add(p.Shape(paint::Limb(V(-10.0f, -28.6f), V(10.4f, -31.6f), 1.6f, 1.6f)));
            p.Fill(crown, M(L.trim, Tex::Metal, L.seed + 133u));
            p.Fill(p.Oval(5.4f, -33.0f, 1.4f, 1.6f), M(ColorRGB(255, 64, 96), Tex::Plain, L.seed + 134u));
            p.Shine(p.Oval(5.0f, -33.6f, 0.5f, 0.5f), 0.8f);
        }
        break;
    }
    }
    return p.Finish();
}

//------------------------------------------------------------------------------
// 顔（目・眉・鼻・口。頭と同じ支点に重ねる。縁取りなし）
//------------------------------------------------------------------------------
// 目の形（手前の目：外側の目尻が -x）。sx が負なら左右反転（奥の目）
void PaintEye(PartPainter& p, const Look& L, const Vec2& c, float sx, int expr)
{
    auto T = [&](float x, float y) { return V(c.x + x * sx, c.y + y); };
    const float ax = std::fabs(sx);
    const ColorRGB lash(30, 20, 22);
    if (expr == kFaceBlink) {
        p.Stroke(SO({ T(-2.8f, 0.4f), T(0.0f, 1.5f), T(2.6f, 0.5f) }), 0.8f, lash);
        p.Stroke(SO({ T(-2.8f, 0.4f), T(-3.6f, 0.0f) }), 0.5f, lash);
        return;
    }
    if (expr == kFaceHurt) {
        p.Stroke(PL({ T(-2.4f, -2.2f), T(2.0f, -0.2f), T(-2.0f, 1.8f) }), 0.75f, lash);
        return;
    }
    const bool fierce = (expr == kFaceFierce);
    const Path white = fierce
        ? SP({ T(-2.8f, 0.3f), T(-1.8f, -1.5f), T(0.8f, -2.1f), T(2.6f, -1.2f), T(2.5f, 1.4f), T(0.2f, 2.6f), T(-2.0f, 2.0f) })
        : SP({ T(-2.8f, 0.1f), T(-1.8f, -2.7f), T(0.8f, -3.3f), T(2.6f, -1.7f), T(2.5f, 1.4f), T(0.2f, 2.7f), T(-2.0f, 2.0f) });
    const Mask sclera = p.Shape(white);
    p.Flat(sclera, ColorRGB(250, 248, 246));
    p.Shade(p.Box(c.x - 4.0f, c.y - 4.0f, c.x + 4.0f, c.y - 1.4f), 0.15f, 1);
    Mask iris = p.Oval(c.x + 0.5f * sx, c.y - 0.1f, 1.95f * ax, 2.75f);
    iris.Keep(sclera);
    p.Gradient(iris, V(c.x, c.y - 2.6f), L.eye.Scaled(0.42f), V(c.x, c.y + 2.6f), L.eye.Scaled(1.25f));
    Mask pupil = p.Oval(c.x + 0.6f * sx, c.y - 0.3f, 0.9f * ax, 1.35f);
    pupil.Keep(sclera);
    p.Flat(pupil, ColorRGB(16, 12, 18));
    p.Flat(p.Oval(c.x - 0.2f * sx, c.y - 1.3f, 0.62f * ax, 0.75f), ColorRGB(255, 255, 255));
    p.Flat(p.Oval(c.x + 1.2f * sx, c.y + 1.0f, 0.35f * ax, 0.4f), ColorRGB(255, 255, 255), 0.85f);
    // まつげ
    if (fierce) {
        p.Stroke(SO({ T(-3.1f, 0.4f), T(-1.8f, -1.6f), T(0.8f, -2.4f), T(3.0f, -1.4f) }), 1.0f, lash);
    } else {
        p.Stroke(SO({ T(-3.1f, 0.3f), T(-2.0f, -2.6f), T(0.6f, -3.6f), T(3.0f, -2.0f) }), 1.0f, lash);
    }
    p.Stroke(SO({ T(-3.1f, 0.3f), T(-3.9f, 0.8f) }), 0.6f, lash);
    p.Stroke(SO({ T(-1.8f, 2.2f), T(0.2f, 2.9f), T(2.2f, 1.6f) }), 0.35f, lash, 0.55f);
}

Part PaintFace(const Look& L, float d, int expr)
{
    PartPainter p(d, -4.0f, -24.0f, 16.0f, -2.0f);
    const Vec2 nearEye(4.6f, -12.6f), farEye(10.6f, -12.8f);
    PaintEye(p, L, nearEye, 1.0f, expr);
    PaintEye(p, L, farEye, -0.58f, expr);
    // 眉
    const ColorRGB brow = L.hair.Scaled(0.7f);
    auto Brow = [&](const Vec2& c, float sx, float y0, float y1, float y2) {
        p.Stroke(SO({ V(c.x - 2.6f * sx, c.y + y0), V(c.x, c.y + y1), V(c.x + 2.6f * sx, c.y + y2) }), 0.7f, brow);
    };
    if (expr == kFaceFierce) { Brow(nearEye, 1.0f, -6.2f, -5.8f, -4.6f); Brow(farEye, -0.58f, -6.0f, -5.6f, -4.6f); }
    else if (expr == kFaceHurt) { Brow(nearEye, 1.0f, -5.0f, -5.6f, -6.4f); Brow(farEye, -0.58f, -5.0f, -5.6f, -6.2f); }
    else { Brow(nearEye, 1.0f, -5.0f, -6.2f, -5.6f); Brow(farEye, -0.58f, -5.0f, -6.0f, -5.6f); }
    // 鼻
    p.Stroke(SO({ V(12.2f, -11.2f), V(12.9f, -10.0f), V(12.0f, -9.4f) }), 0.45f, L.skin.Scaled(0.62f), 0.6f);
    // 口
    const ColorRGB lip(150, 70, 70);
    if (expr == kFaceHurt) {
        const Path m = SP({ V(8.8f, -6.8f), V(11.2f, -7.0f), V(11.0f, -5.0f), V(9.4f, -5.2f) });
        p.Flat(p.Shape(m), ColorRGB(90, 30, 36));
        p.Stroke(SO({ V(9.0f, -6.6f), V(11.0f, -6.8f) }), 0.4f, ColorRGB(240, 236, 230));
    } else if (expr == kFaceFierce) {
        p.Stroke(SO({ V(8.6f, -6.0f), V(10.2f, -6.2f), V(11.6f, -6.0f) }), 0.6f, lip);
    } else {
        p.Stroke(SO({ V(8.6f, -6.2f), V(10.2f, -5.9f), V(11.6f, -6.3f) }), 0.5f, lip, 0.8f);
    }
    return p.Finish(false);
}

//------------------------------------------------------------------------------
// 髪
//------------------------------------------------------------------------------
// 後ろ髪（kHairRoot が原点。頭の座標から引いて使う）
Part PaintHairBack(const Look& L, float d)
{
    auto H = [](float x, float y) { return V(x - kHairRoot.x, y - kHairRoot.y); };
    PartPainter p(d, -16.0f, -12.0f, 10.0f, 46.0f);
    Mask shape = p.Shape(SP({ H(-2.0f, -33.0f), H(-9.5f, -31.5f), H(-14.6f, -25.0f), H(-16.0f, -17.0f),
                              H(-15.0f, -10.0f), H(-11.0f, -8.0f), H(-5.0f, -14.0f) }));
    if (L.hairStyle == 0) {
        for (const Path& spike : { PL({ H(-15.4f, -14.0f), H(-18.4f, -6.6f), H(-12.6f, -10.6f) }),
                                   PL({ H(-12.4f, -11.0f), H(-13.4f, -3.4f), H(-9.0f, -9.4f) }),
                                   PL({ H(-9.6f, -11.0f), H(-8.6f, -4.6f), H(-6.4f, -10.6f) }),
                                   PL({ H(-15.6f, -22.0f), H(-20.2f, -17.6f), H(-15.8f, -16.4f) }),
                                   PL({ H(-13.0f, -28.0f), H(-18.6f, -27.0f), H(-15.0f, -23.0f) }) }) {
            shape.Add(p.Shape(spike));
        }
    } else if (L.hairStyle == 2) {
        shape.Add(p.Shape(SP({ H(-2.0f, -33.0f), H(-10.0f, -31.5f), H(-15.2f, -24.0f), H(-16.6f, -14.0f),
                               H(-17.0f, -2.0f), H(-16.0f, 10.0f), H(-13.6f, 17.0f), H(-11.0f, 13.0f), H(-8.4f, 18.4f),
                               H(-5.6f, 12.8f), H(-3.0f, 15.6f), H(-2.0f, 6.0f), H(-4.0f, -10.0f) })));
    }
    p.Fill(shape, M(L.hair.Scaled(0.85f), Tex::Hair, L.seed + 141u));
    for (int i = 0; i < 5; ++i) {
        const float x = -14.0f + 2.4f * static_cast<float>(i);
        p.Stroke(SO({ H(x + 3.0f, -28.0f), H(x, -16.0f), H(x - 0.6f, L.hairStyle == 2 ? 10.0f : -9.0f) }), 0.35f,
                 L.hair.Scaled(0.45f), 0.5f);
    }
    return p.Finish();
}

// ひとつ結び（kPonyRoot が原点。下へ垂れる）
Part PaintPonytail(const Look& L, float d)
{
    PartPainter p(d, -10.0f, -5.0f, 6.0f, 42.0f);
    const Path tail = SP({ V(0.0f, -3.2f), V(3.4f, -1.0f), V(4.6f, 8.0f), V(3.6f, 18.0f), V(1.0f, 27.0f), V(-2.0f, 34.0f),
                           V(-3.6f, 39.0f), V(-5.4f, 32.0f), V(-6.4f, 22.0f), V(-5.6f, 11.0f), V(-3.6f, 1.0f) });
    p.Fill(p.Shape(tail), M(L.hair, Tex::Hair, L.seed + 151u));
    for (float x : { -1.6f, 0.4f }) p.Stroke(SO({ V(x + 1.0f, 2.0f), V(x, 16.0f), V(x - 4.0f, 32.0f) }), 0.35f, L.hair.Scaled(0.5f), 0.6f);
    const Mask tie = p.Oval(0.0f, 0.6f, 3.6f, 2.0f, 0.1f);
    p.Fill(tie, M(L.trim, Tex::Cloth, L.seed + 152u));
    Edge(p, paint::Ellipse(V(0.0f, 0.6f), 3.6f, 2.0f, 0.1f), 0.35f, 0.8f);
    return p.Finish();
}

// 前髪と頭頂の髪（頭と同じ支点）
Part PaintHairFront(const Look& L, float d)
{
    PartPainter p(d, -16.0f, -37.0f, 17.0f, -4.0f);
    Mask shape = p.Shape(SP({ V(-13.8f, -14.0f), V(-13.8f, -22.0f), V(-9.4f, -30.4f), V(-2.0f, -34.4f), V(6.0f, -33.6f),
                              V(11.8f, -29.6f), V(14.6f, -23.4f), V(14.8f, -18.6f), V(10.0f, -19.6f), V(4.0f, -20.8f),
                              V(-1.0f, -19.8f), V(-6.0f, -18.4f), V(-9.6f, -16.4f) }));
    // 前髪の房（とがった毛先）
    for (const Path& lock : { PL({ V(12.6f, -21.4f), V(15.2f, -20.0f), V(13.6f, -14.4f) }),
                              PL({ V(8.8f, -21.4f), V(13.0f, -20.8f), V(11.0f, -15.0f) }),
                              PL({ V(5.2f, -21.8f), V(9.6f, -21.4f), V(7.6f, -14.2f) }),
                              PL({ V(1.4f, -21.2f), V(6.0f, -21.8f), V(3.8f, -15.8f) }),
                              PL({ V(-1.6f, -20.6f), V(2.6f, -21.2f), V(0.6f, -16.2f) }) }) {
        shape.Add(p.Shape(lock));
    }
    // もみあげ（手前の耳の前）
    shape.Add(p.Shape(SP({ V(-1.6f, -20.4f), V(1.2f, -19.8f), V(0.4f, -11.6f), V(-0.4f, -6.4f), V(-2.6f, -11.2f),
                           V(-3.4f, -17.6f) }, 4)));
    // 耳の後ろからうなじ
    shape.Add(p.Shape(PL({ V(-13.8f, -16.0f), V(-6.2f, -18.8f), V(-7.0f, -13.0f), V(-8.0f, -8.4f), V(-10.2f, -10.6f),
                           V(-11.6f, -7.4f), V(-12.8f, -11.4f) })));
    p.Fill(shape, M(L.hair, Tex::Hair, L.seed + 161u));
    // 毛の流れ
    for (const Path& s : { SO({ V(-2.0f, -32.0f), V(4.0f, -26.0f), V(7.6f, -15.0f) }),
                           SO({ V(-6.0f, -30.0f), V(1.0f, -24.0f), V(3.8f, -16.4f) }),
                           SO({ V(4.0f, -32.6f), V(10.0f, -26.0f), V(11.2f, -16.0f) }),
                           SO({ V(-9.0f, -27.0f), V(-6.0f, -21.0f), V(-0.4f, -8.0f) }),
                           SO({ V(-12.0f, -22.0f), V(-10.6f, -14.0f) }) }) {
        p.Stroke(s, 0.35f, L.hair.Scaled(0.45f), 0.55f);
    }
    // 天使の輪
    const Mask ring = paint::Blur(p.Line(SO({ V(-11.0f, -24.0f), V(-4.0f, -29.4f), V(4.0f, -30.2f), V(10.6f, -26.6f) }), 1.6f),
                                  std::max(1, static_cast<int>(0.4f * d)));
    p.canvas.Tint(ring, [](float, float) { return paint::Col{ 1.0f, 1.0f, 1.0f, 0.38f }; });
    return p.Finish();
}

// 額当て（頭と同じ支点）
Part PaintCirclet(const Look& L, float d)
{
    PartPainter p(d, -16.0f, -32.0f, 17.0f, -18.0f);
    Mask band = p.Line(SO({ V(-13.4f, -21.2f), V(-6.0f, -24.4f), V(2.0f, -25.6f), V(9.0f, -25.0f), V(14.6f, -22.4f) }), 1.5f);
    band.Add(p.Shape(PL({ V(-4.0f, -24.2f), V(-10.6f, -29.4f), V(-7.6f, -23.8f) })));
    p.Fill(band, M(L.armor, Tex::Metal, L.seed + 171u, 0.0f));
    p.Fill(p.Oval(9.2f, -25.2f, 1.4f, 1.7f), M(L.trim, Tex::Plain, L.seed + 172u));
    p.Shine(p.Oval(8.8f, -25.8f, 0.5f, 0.5f), 0.8f);
    return p.Finish();
}

// 兜の羽根飾り（kPlumeRoot が原点。後ろへなびく）
Part PaintPlume(const Look& L, float d)
{
    PartPainter p(d, -33.0f, -8.0f, 2.0f, 10.0f);
    const Path plume = SP({ V(0.0f, -1.6f), V(-6.0f, -5.4f), V(-15.0f, -5.6f), V(-24.0f, -1.4f), V(-31.0f, 5.0f),
                            V(-27.6f, 7.6f), V(-20.0f, 4.8f), V(-12.0f, 3.2f), V(-4.0f, 2.4f) });
    p.Fill(p.Shape(plume), M(L.cape.Scaled(1.3f), Tex::Fur, L.seed + 181u, kBack));
    for (int i = 0; i < 5; ++i) {
        const float x = -5.0f - 5.0f * static_cast<float>(i);
        p.Stroke(SO({ V(x + 2.0f, -2.0f), V(x - 1.0f, 1.0f), V(x - 3.0f, 4.0f) }), 0.35f, kInkColor, 0.4f);
    }
    return p.Finish();
}

// マント（upper：肩の後ろが原点 / lower：上のマントの下端が原点）
Part PaintCape(const Look& L, float d, bool lower)
{
    PartPainter p(d, -16.0f, -4.0f, 15.0f, lower ? 48.0f : 44.0f);
    const Path outline = lower
        ? SP({ V(-11.8f, -3.0f), V(11.8f, -3.0f), V(13.0f, 18.0f), V(11.4f, 40.0f), V(6.0f, 37.6f), V(2.0f, 43.0f),
               V(-3.0f, 39.0f), V(-8.0f, 44.6f), V(-12.4f, 40.4f), V(-14.4f, 20.0f) })
        : SP({ V(-3.0f, -2.4f), V(7.0f, -1.6f), V(11.4f, 18.0f), V(11.8f, 42.0f), V(-11.8f, 42.0f), V(-13.6f, 18.0f),
               V(-9.0f, 0.0f) });
    const Mask shape = p.Shape(outline);
    Mask shade = shape;
    shade.Add(p.Box(-12.0f, lower ? -20.0f : 30.0f, 12.0f, lower ? 4.0f : 60.0f));
    p.Fill(shape, M(L.cape, Tex::Cloth, L.seed + (lower ? 192u : 191u)), &shade);
    // ひだ
    for (float x : { -7.0f, -1.0f, 5.0f }) {
        p.Shade(p.Line(SO({ V(x * 0.6f, lower ? -3.0f : 6.0f), V(x, lower ? 20.0f : 26.0f), V(x * 1.1f, lower ? 38.0f : 44.0f) }), 1.6f), 0.22f);
        p.Shine(p.Line(SO({ V(x * 0.6f + 1.6f, lower ? -3.0f : 6.0f), V(x + 1.6f, lower ? 20.0f : 26.0f) }), 0.8f), 0.06f);
    }
    if (lower) {
        // 裾の縁取り（裏地の色）
        Mask hem = shape;
        hem.Cut(p.Box(-20.0f, -10.0f, 20.0f, 35.0f));
        p.Flat(hem, L.lining, 0.85f);
    }
    return p.Finish();
}

// 肩当て（肩が原点）
Part PaintPauldron(const Look& L, float d)
{
    const float s = Armored(L) ? 1.3f : 1.0f;
    PartPainter p(d, -10.0f * s, -12.0f * s, 10.0f * s, 12.0f * s);
    auto S = [s](float x, float y) { return V(x * s, y * s); };
    const Path dome = SP({ S(-7.2f, 1.0f), S(-6.4f, -4.2f), S(-1.5f, -6.6f), S(4.4f, -5.8f), S(7.4f, -1.6f), S(7.0f, 4.4f),
                           S(3.6f, 7.6f), S(-3.0f, 8.4f), S(-6.8f, 6.0f) });
    Mask m = p.Shape(dome);
    if (L.kind == Kind::Sovereign) {
        m.Add(p.Shape(PL({ S(-3.0f, -5.6f), S(-6.0f, -11.6f), S(0.6f, -6.6f) })));
        m.Add(p.Shape(PL({ S(2.0f, -6.2f), S(3.4f, -12.0f), S(5.6f, -5.0f) })));
    }
    p.Fill(m, M(L.armor, Tex::Metal, L.seed + 201u, 0.0f));
    p.Stroke(SO({ S(-6.6f, 2.8f), S(0.0f, 4.6f), S(6.8f, 2.6f) }), 0.5f, kInkColor, 0.6f);
    p.Stroke(SO({ S(-6.2f, 5.6f), S(0.0f, 7.6f), S(6.4f, 5.4f) }), 0.5f, kInkColor, 0.6f);
    p.Stroke(SO({ S(-6.8f, 6.2f), S(-3.0f, 8.6f), S(3.6f, 7.8f), S(7.0f, 4.6f) }), 0.6f, L.trim, 0.9f);
    Ridge(p, SO({ S(-4.0f, -3.6f), S(0.0f, -5.4f), S(4.0f, -4.6f) }), 0.6f);
    Rivet(p, -4.6f * s, 0.6f * s, L.armor);
    Rivet(p, 4.8f * s, 0.2f * s, L.armor);
    return p.Finish();
}

// 盾（取っ手が原点。表をこちらに向ける）
Part PaintShield(const Look& L, float d)
{
    PartPainter p(d, -11.0f, -17.0f, 12.0f, 20.0f);
    const Path kite = SP({ V(-7.4f, -13.4f), V(0.0f, -15.0f), V(8.4f, -13.2f), V(9.6f, -2.0f), V(6.4f, 9.0f), V(0.6f, 17.4f),
                           V(-5.4f, 10.0f), V(-8.8f, -1.4f) });
    const Mask shape = p.Shape(kite);
    p.Fill(shape, M(L.armor, Tex::Metal, L.seed + 211u));
    Mask face = shape;
    face.Cut(paint::Dilate(p.Line(kite, 0.2f, true), 1.6f * d));
    const ColorRGB field = (L.kind == Kind::Hero) ? L.coat.Scaled(1.15f) : L.coat;
    p.Fill(face, M(field, Tex::Leather, L.seed + 212u));
    // 紋章：翼のある剣
    const Path blade = PL({ V(0.4f, -11.0f), V(1.6f, -9.0f), V(1.4f, 9.0f), V(0.6f, 12.0f), V(-0.4f, 9.0f), V(-0.6f, -9.0f) });
    const Path wingL = SP({ V(-0.6f, -4.0f), V(-6.0f, -8.0f), V(-6.4f, -4.0f), V(-3.0f, -1.0f) });
    const Path wingR = SP({ V(1.6f, -4.0f), V(7.0f, -8.4f), V(7.2f, -4.0f), V(3.6f, -1.0f) });
    Mask emblem = p.Shape(blade);
    emblem.Add(p.Shape(wingL));
    emblem.Add(p.Shape(wingR));
    p.Fill(emblem, M(L.trim, Tex::Metal, L.seed + 213u));
    Edge(p, blade, 0.3f, 0.8f);
    Edge(p, wingL, 0.3f, 0.8f);
    Edge(p, wingR, 0.3f, 0.8f);
    Edge(p, kite, 0.4f, 0.6f);
    for (const Vec2 c : { V(-5.6f, -11.0f), V(6.4f, -11.0f), V(7.6f, -2.0f), V(-6.8f, -2.0f), V(0.4f, 14.0f) }) {
        Rivet(p, c.x, c.y, L.armor);
    }
    p.Shine(p.Shape(PL({ V(-6.6f, -12.4f), V(-2.0f, -13.6f), V(-6.0f, -6.0f) })), 0.18f);
    return p.Finish();
}

//------------------------------------------------------------------------------
// インプの翼と尾、コボルドの尾、終焉の王の刃の翼と光輪
//------------------------------------------------------------------------------
Part PaintBatWing(const Look& L, float d)
{
    PartPainter p(d, -28.0f, -21.0f, 3.0f, 11.0f);
    const Path wing = SP({ V(0.0f, 0.0f), V(-8.0f, -10.5f), V(-22.6f, -18.4f), V(-20.0f, -11.0f), V(-26.4f, -6.2f),
                           V(-21.6f, -1.6f), V(-22.4f, 4.6f), V(-15.6f, 4.0f), V(-12.4f, 8.6f), V(-6.0f, 3.0f) }, 4);
    p.Fill(p.Shape(wing), M(L.coat.Scaled(0.9f), Tex::Membrane, L.seed + 221u, 2.4f));
    for (const Vec2 tip : { V(-22.6f, -18.4f), V(-26.4f, -6.2f), V(-22.4f, 4.6f), V(-12.4f, 8.6f) }) {
        p.Stroke(SO({ V(-8.0f, -10.5f), V((tip.x - 8.0f) * 0.5f, (tip.y - 10.5f) * 0.5f), tip }), 0.8f, L.accent.Scaled(0.8f));
    }
    p.Stroke(SO({ V(0.0f, 0.0f), V(-8.0f, -10.5f) }), 1.2f, L.accent.Scaled(0.8f));
    return p.Finish();
}

Part PaintTail(const Look& L, float d, int segment)
{
    PartPainter p(d, -7.0f, -6.0f, 7.0f, 25.0f);
    if (L.kind == Kind::Kobold) {
        const Path seg = (segment == 0) ? paint::Limb(V(0.0f, 0.0f), V(0.0f, kTailSeg), 3.2f, 4.6f, 0.8f, 0.6f)
                                        : paint::Limb(V(0.0f, 0.0f), V(0.0f, 15.0f), 4.6f, 1.2f, 1.0f, 0.3f);
        const Mask m = p.Shape(seg);
        const Mask shade = p.LimbShade(V(0.0f, 0.0f), V(0.0f, segment == 0 ? kTailSeg : 15.0f), segment == 0 ? 3.2f : 4.6f,
                                       segment == 0 ? 4.6f : 1.2f, m, segment != 0, segment == 0);
        p.Fill(m, M(L.fur, Tex::Fur, L.seed + 231u + static_cast<unsigned int>(segment)), &shade);
        if (segment == 1) {
            Mask tip = m;
            tip.Keep(p.Box(-8.0f, 9.0f, 8.0f, 20.0f));
            p.Fill(tip, M(L.accent, Tex::Fur, L.seed + 233u));
        }
    } else {
        const Path seg = (segment == 0) ? paint::Limb(V(0.0f, 0.0f), V(0.0f, kTailSeg), 1.8f, 1.3f)
                                        : paint::Limb(V(0.0f, 0.0f), V(0.0f, 13.0f), 1.3f, 1.0f);
        Mask m = p.Shape(seg);
        const Mask shade = p.LimbShade(V(0.0f, 0.0f), V(0.0f, segment == 0 ? kTailSeg : 13.0f), segment == 0 ? 1.8f : 1.3f,
                                       segment == 0 ? 1.3f : 1.0f, m, segment != 0, segment == 0);
        p.Fill(m, M(L.skin, Tex::Skin, L.seed + 231u + static_cast<unsigned int>(segment)), &shade);
        if (segment == 1) {
            const Path spade = SP({ V(0.0f, 11.0f), V(3.8f, 15.0f), V(0.0f, 21.6f), V(-3.8f, 15.0f) }, 3);
            p.Fill(p.Shape(spade), M(L.glow.Scaled(0.8f), Tex::Bone, L.seed + 233u));
            Edge(p, spade, 0.3f, 0.6f);
        }
    }
    return p.Finish();
}

// 刃の翼（根元が原点、上へ伸びる）
Part PaintBladeWing(const Look& L, float d, bool glow)
{
    PartPainter p(d, -7.0f, -66.0f, 7.0f, 3.0f);
    const Path blade = SP({ V(-2.6f, 0.0f), V(-5.2f, -22.0f), V(-3.0f, -44.0f), V(0.0f, -63.0f), V(3.2f, -42.0f),
                            V(4.4f, -24.0f), V(2.6f, 0.0f) }, 4);
    const Mask m = p.Shape(blade);
    if (glow) {
        p.Flat(paint::Blur(m, std::max(1, static_cast<int>(2.0f * d))), L.glow, 1.0f);
        return p.Finish(false);
    }
    const ColorRGB voidColor = ColorRGB::Lerp(L.coat.Scaled(1.7f), L.glow, 0.08f);
    p.Fill(m, M(voidColor, Tex::Metal, L.seed + 241u, -kDown));
    const Path core = SP({ V(-0.8f, -4.0f), V(-2.4f, -22.0f), V(0.0f, -52.0f), V(2.0f, -24.0f), V(0.8f, -4.0f) }, 4);
    p.Fill(p.Shape(core), M(ColorRGB::Lerp(L.coat.Scaled(2.2f), L.glow, 0.45f), Tex::Ember, L.seed + 242u, -kDown));
    p.Stroke(SO({ V(3.2f, -42.0f), V(0.0f, -62.0f) }), 0.6f, L.glow);
    p.Stroke(SO({ V(4.4f, -24.0f), V(3.2f, -42.0f) }), 0.5f, L.glow, 0.8f);
    return p.Finish();
}

// 欠けた光輪（中心が原点）
Part PaintHalo(const Look& L, float d)
{
    PartPainter p(d, -40.0f, -40.0f, 40.0f, 40.0f, 0.8f);
    Mask ring = p.Empty();
    const int segments = 18;
    for (int i = 0; i < segments; ++i) {
        if (i % 6 == 5) continue;   // ところどころ欠けている
        const float a0 = 6.2832f * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 = a0 + 6.2832f / static_cast<float>(segments) * 0.82f;
        Path arc;
        for (int k = 0; k <= 6; ++k) {
            const float a = a0 + (a1 - a0) * static_cast<float>(k) / 6.0f;
            arc.push_back(V(std::cos(a) * 30.0f, std::sin(a) * 30.0f));
        }
        ring.Add(p.Line(arc, 2.4f));
        if (i % 2 == 0) {
            const float am = (a0 + a1) * 0.5f;
            const Vec2 n(std::cos(am), std::sin(am));
            const Vec2 t(-n.y, n.x);
            ring.Add(p.Shape(PL({ n * 31.0f + t * 1.8f, n * 31.0f - t * 1.8f, n * 38.0f })));
        }
    }
    p.Fill(ring, M(L.glow, Tex::Metal, L.seed + 251u, 0.0f));
    return p.Finish();
}

} // namespace

//------------------------------------------------------------------------------
// 部品一式
//------------------------------------------------------------------------------
PartSet BuildParts(const Look& L, float d)
{
    PartSet set;
    auto put = [&](const char* name, Part part) { set.parts[name] = part; };
    put("thigh", PaintThigh(L, d));
    put("shin", PaintShin(L, d));
    put("foot", PaintFoot(L, d));
    put("upperarm", PaintUpperArm(L, d));
    put("forearm", PaintForearm(L, d));
    put("fist", PaintFist(L, d));
    put("hand", PaintHand(L, d));
    put("chest", PaintChest(L, d));
    put("pelvis", PaintPelvis(L, d));
    put("skirt_back", PaintSkirt(L, d, 0));
    put("skirt_near", PaintSkirt(L, d, 1));
    put("skirt_far", PaintSkirt(L, d, 2));
    put("head", PaintHead(L, d));
    if (L.kind == Kind::Hero) {
        put("face", PaintFace(L, d, kFaceNormal));
        put("face_blink", PaintFace(L, d, kFaceBlink));
        put("face_hurt", PaintFace(L, d, kFaceHurt));
        put("face_fierce", PaintFace(L, d, kFaceFierce));
        put("hair_back", PaintHairBack(L, d));
        put("hair_front", PaintHairFront(L, d));
        if (L.hairStyle == 1) put("ponytail", PaintPonytail(L, d));
        if ((L.gear & kGearHead) != 0u) put("circlet", PaintCirclet(L, d));
    }
    if ((L.gear & kGearArm) != 0u || L.kind == Kind::Knight || L.kind == Kind::Sovereign) put("pauldron", PaintPauldron(L, d));
    if (L.kind == Kind::Knight || L.kind == Kind::Sovereign) {
        put("cape_upper", PaintCape(L, d, false));
        put("cape_lower", PaintCape(L, d, true));
        if (L.kind == Kind::Knight) put("plume", PaintPlume(L, d));
    }
    if (L.kind == Kind::Sovereign) {
        put("blade_wing", PaintBladeWing(L, d, false));
        put("blade_glow", PaintBladeWing(L, d, true));
        put("halo", PaintHalo(L, d));
    }
    if (L.kind == Kind::Imp) put("wing", PaintBatWing(L, d));
    if (L.kind == Kind::Imp || L.kind == Kind::Kobold) {
        put("tail1", PaintTail(L, d, 0));
        put("tail2", PaintTail(L, d, 1));
    }
    if (L.shield) put("shield", PaintShield(L, d));
    if (L.weapon) {
        put("weapon", PaintWeapon(L.weaponType, L.weaponLen, L.weaponMetal, L.weaponTrim, d, L.seed + 301u));
    }
    return set;
}

} // namespace hum
} // namespace rig
} // namespace ecl

//==============================================================================
// WeaponParts.cpp : 武器の部品の絵（片手剣・片手棍・短剣・細剣・槍）
//   握りの中心が原点で、刃先は +x。手（拳）の絵をこの上に重ねて握らせる。
//==============================================================================
#include "Graphics/HumanoidModel.h"

#include <cmath>
#include <initializer_list>

namespace ecl {
namespace rig {
namespace hum {

namespace {

using paint::Mask;
using paint::Path;

Path SP(std::initializer_list<Vec2> pts, int steps = 6) { return paint::Smooth(std::vector<Vec2>(pts), true, steps); }
Path SO(std::initializer_list<Vec2> pts, int steps = 6) { return paint::Smooth(std::vector<Vec2>(pts), false, steps); }
Path PL(std::initializer_list<Vec2> pts) { return Path(pts); }
Vec2 V(float x, float y) { return Vec2(x, y); }

const ColorRGB kGripLeather(96, 64, 44);
const ColorRGB kShaftWood(124, 86, 54);

void Edge(PartPainter& p, const Path& path, float width = 0.4f, float opacity = 0.8f)
{
    p.Stroke(path, width, kInkColor, opacity, true);
}

// 革を巻いた握り（from → to）
void Grip(PartPainter& p, float from, float to, float r, unsigned int seed)
{
    const Mask g = p.Shape(paint::Limb(V(from, 0.0f), V(to, 0.0f), r, r));
    p.Fill(g, Mat(kGripLeather, Tex::Leather, seed, 0.0f));
    for (float x = from + 0.8f; x < to - 0.4f; x += 1.6f) {
        p.Stroke(SO({ V(x - 0.5f, -r), V(x + 0.5f, r) }), 0.35f, kInkColor, 0.6f);
    }
}

// 柄頭（丸い金具と小さな宝石）
void Pommel(PartPainter& p, float x, float r, const ColorRGB& metal, const ColorRGB& gem, unsigned int seed)
{
    p.Fill(p.Oval(x, 0.0f, r, r), Mat(metal, Tex::Metal, seed, 0.0f));
    p.Fill(p.Oval(x, 0.0f, r * 0.42f, r * 0.42f), Mat(gem, Tex::Plain, seed + 1u));
    p.Shine(p.Oval(x - r * 0.15f, -r * 0.18f, r * 0.15f, r * 0.15f), 0.8f);
}

// 刀身（stations : (x, 半幅) の並び。最後は切っ先）。上半分を明るく、下半分を暗く
void Blade(PartPainter& p, const std::vector<Vec2>& st, const ColorRGB& metal, unsigned int seed)
{
    Path outline;
    for (const Vec2& s : st) outline.push_back(V(s.x, -s.y));
    for (size_t i = st.size(); i-- > 0;) {
        if (st[i].y > 0.0f) outline.push_back(V(st[i].x, st[i].y));
    }
    const Mask m = p.Shape(outline);
    Mat mat(metal, Tex::Metal, seed, 0.0f);
    mat.round = 1.4f;
    p.Fill(m, mat);
    Mask lower = m;
    lower.Keep(p.Box(st.front().x - 2.0f, 0.1f, st.back().x + 2.0f, 10.0f));
    p.Shade(lower, 0.22f, 1);
    // 刃の照り
    Path edge;
    for (size_t i = 0; i + 1 < st.size(); ++i) edge.push_back(V(st[i].x + 0.8f, -st[i].y + 0.5f));
    edge.push_back(V(st.back().x - 1.0f, -0.2f));
    p.canvas.Tint(p.Line(edge, 0.5f), [](float, float) { return paint::Col{ 1.0f, 1.0f, 1.0f, 0.6f }; });
    Edge(p, outline, 0.35f, 0.7f);
}

} // namespace

float WeaponLength(WeaponType type)
{
    return kBaseHeight * 0.46f * WeaponReachScale(type);
}

Part PaintWeapon(WeaponType type, float L, const ColorRGB& metal, const ColorRGB& trim, float d, unsigned int seed)
{
    switch (type) {
    case WeaponType::OneHandMace: {
        PartPainter p(d, -11.0f, -11.0f, L + 3.0f, 11.0f);
        const Mask shaft = p.Shape(paint::Limb(V(-8.0f, 0.0f), V(L * 0.72f, 0.0f), 1.6f, 1.6f));
        p.Fill(shaft, Mat(metal.Scaled(0.75f), Tex::Metal, seed, 0.0f));
        for (float x : { L * 0.30f, L * 0.50f }) {
            p.Fill(p.Shape(paint::Limb(V(x - 0.8f, 0.0f), V(x + 0.8f, 0.0f), 2.0f, 2.0f)), Mat(trim.Scaled(0.85f), Tex::Metal, seed + 2u, 0.0f));
        }
        Grip(p, -6.0f, 5.0f, 1.7f, seed + 3u);
        Pommel(p, -8.6f, 2.0f, metal, trim, seed + 4u);
        // 出縁（フランジ）の頭：横から見た形。芯の上下と手前に板状の出縁が並ぶ
        const Vec2 c(L * 0.80f, 0.0f);
        const Path core = SP({ V(c.x - 6.0f, -2.6f), V(c.x - 2.0f, -4.6f), V(c.x + 4.0f, -4.4f), V(c.x + 7.0f, -2.0f),
                               V(c.x + 7.0f, 2.0f), V(c.x + 4.0f, 4.4f), V(c.x - 2.0f, 4.6f), V(c.x - 6.0f, 2.6f) });
        Mask head = p.Shape(core);
        const Path flangeTop = SP({ V(c.x - 5.0f, -3.0f), V(c.x - 2.6f, -8.6f), V(c.x + 3.6f, -9.4f), V(c.x + 6.4f, -3.0f) }, 4);
        const Path flangeBottom = SP({ V(c.x - 5.0f, 3.0f), V(c.x - 2.6f, 8.6f), V(c.x + 3.6f, 9.4f), V(c.x + 6.4f, 3.0f) }, 4);
        Mask flanges = p.Shape(flangeTop);
        flanges.Add(p.Shape(flangeBottom));
        p.Fill(flanges, Mat(metal.Scaled(0.85f), Tex::Metal, seed + 5u, 0.0f));
        Edge(p, flangeTop, 0.35f, 0.8f);
        Edge(p, flangeBottom, 0.35f, 0.8f);
        p.Fill(head, Mat(metal, Tex::Metal, seed + 8u, 0.0f));
        Edge(p, core, 0.4f, 0.8f);
        // 手前を向いた出縁（稜線）
        for (float y : { -2.2f, 0.0f, 2.2f }) {
            p.Stroke(SO({ V(c.x - 5.0f, y * 1.1f), V(c.x + 1.0f, y * 1.4f), V(c.x + 6.4f, y * 0.9f) }), 0.45f, kInkColor, 0.5f);
            p.canvas.Tint(p.Line(SO({ V(c.x - 4.6f, y * 1.1f - 0.5f), V(c.x + 6.0f, y * 0.9f - 0.5f) }), 0.35f),
                          [](float, float) { return paint::Col{ 1.0f, 1.0f, 1.0f, 0.45f }; });
        }
        p.Fill(p.Shape(paint::Limb(V(c.x - 7.4f, 0.0f), V(c.x - 5.6f, 0.0f), 2.4f, 2.4f)), Mat(trim.Scaled(0.85f), Tex::Metal, seed + 6u, 0.0f));
        const Path spike = PL({ V(c.x + 6.6f, -1.8f), V(L + 3.0f, 0.0f), V(c.x + 6.6f, 1.8f) });
        p.Fill(p.Shape(spike), Mat(metal, Tex::Metal, seed + 7u, 0.0f));
        return p.Finish();
    }
    case WeaponType::Dagger: {
        const float len = L * 0.55f;
        PartPainter p(d, -9.0f, -7.0f, len + 2.0f, 7.0f);
        Grip(p, -5.0f, 3.2f, 1.3f, seed);
        Pommel(p, -6.2f, 1.7f, metal, trim, seed + 1u);
        const Path guard = SP({ V(3.0f, -1.4f), V(3.6f, -5.6f), V(5.2f, -5.8f), V(5.0f, -1.4f), V(5.0f, 1.4f), V(5.2f, 5.8f),
                                V(3.6f, 5.6f), V(3.0f, 1.4f) });
        p.Fill(p.Shape(guard), Mat(metal.Scaled(0.9f), Tex::Metal, seed + 2u, 1.57f));
        Edge(p, guard);
        Blade(p, { V(5.0f, 2.4f), V(len * 0.72f, 2.0f), V(len, 0.0f) }, metal, seed + 3u);
        p.Stroke(SO({ V(6.0f, 0.0f), V(len * 0.6f, 0.0f) }), 0.6f, metal.Scaled(0.55f), 0.7f);
        return p.Finish();
    }
    case WeaponType::Rapier: {
        const float len = L * 1.12f;
        PartPainter p(d, -11.0f, -8.0f, len + 2.0f, 12.0f);
        // 握り（針金巻き）
        const Mask grip = p.Shape(paint::Limb(V(-7.0f, 0.0f), V(3.6f, 0.0f), 1.2f, 1.2f));
        p.Fill(grip, Mat(metal.Scaled(0.7f), Tex::Metal, seed, 0.0f));
        for (float x = -6.4f; x < 3.4f; x += 0.9f) p.Stroke(SO({ V(x - 0.3f, -1.2f), V(x + 0.3f, 1.2f) }), 0.3f, kInkColor, 0.5f);
        Pommel(p, -8.4f, 1.9f, metal, trim, seed + 1u);
        // 護拳（ナックルボウ）と鍔
        p.Fill(p.Line(SO({ V(5.0f, -4.6f), V(0.0f, -6.4f), V(-5.6f, -4.4f), V(-8.2f, -1.0f) }), 0.9f), Mat(metal, Tex::Metal, seed + 2u, 0.0f));
        p.Fill(p.Line(SO({ V(5.6f, 4.0f), V(8.0f, 7.6f), V(6.4f, 10.0f) }), 0.9f), Mat(metal, Tex::Metal, seed + 3u, 0.0f));
        const Mask cup = p.Oval(5.4f, 0.0f, 2.2f, 5.0f);
        p.Fill(cup, Mat(metal, Tex::Metal, seed + 4u, 1.57f));
        Edge(p, paint::Ellipse(V(5.4f, 0.0f), 2.2f, 5.0f));
        p.Fill(p.Oval(5.6f, 0.0f, 0.8f, 1.0f), Mat(trim, Tex::Plain, seed + 5u));
        Blade(p, { V(7.0f, 1.1f), V(len * 0.9f, 0.6f), V(len, 0.0f) }, metal, seed + 6u);
        return p.Finish();
    }
    case WeaponType::Spear: {
        const float len = L * 1.30f;
        const float butt = -L * 0.22f;
        PartPainter p(d, butt - 3.0f, -6.0f, len + 2.0f, 10.0f);
        const Mask shaft = p.Shape(paint::Limb(V(butt, 0.0f), V(len * 0.80f, 0.0f), 1.4f, 1.3f));
        p.Fill(shaft, Mat(kShaftWood, Tex::Wood, seed, 0.0f));
        Grip(p, -5.0f, 5.0f, 1.6f, seed + 1u);
        p.Fill(p.Oval(butt, 0.0f, 1.9f, 1.9f), Mat(metal, Tex::Metal, seed + 2u, 0.0f));
        // 口金
        const Mask socket = p.Shape(paint::Limb(V(len * 0.75f, 0.0f), V(len * 0.82f, 0.0f), 2.0f, 1.7f));
        p.Fill(socket, Mat(metal, Tex::Metal, seed + 3u, 0.0f));
        p.Stroke(SO({ V(len * 0.765f, -2.0f), V(len * 0.765f, 2.0f) }), 0.6f, trim);
        // 房飾り
        const Path tassel = SP({ V(len * 0.77f, 1.4f), V(len * 0.755f, 8.0f), V(len * 0.785f, 7.2f), V(len * 0.80f, 1.6f) }, 3);
        p.Fill(p.Shape(tassel), Mat(trim, Tex::Cloth, seed + 4u));
        // 穂先（木の葉形）
        const Path head = SP({ V(len * 0.80f, -1.8f), V(len * 0.86f, -4.4f), V(len * 0.94f, -2.6f), V(len, 0.0f),
                               V(len * 0.94f, 2.6f), V(len * 0.86f, 4.4f), V(len * 0.80f, 1.8f) }, 5);
        Mat hm(metal, Tex::Metal, seed + 5u, 0.0f);
        hm.round = 1.6f;
        p.Fill(p.Shape(head), hm);
        Mask lower = p.Shape(head);
        lower.Keep(p.Box(len * 0.7f, 0.1f, len + 2.0f, 6.0f));
        p.Shade(lower, 0.2f, 1);
        p.Stroke(SO({ V(len * 0.81f, 0.0f), V(len * 0.97f, 0.0f) }), 0.4f, kInkColor, 0.5f);
        Edge(p, head, 0.35f, 0.8f);
        return p.Finish();
    }
    case WeaponType::OneHandSword:
    default: {
        PartPainter p(d, -12.0f, -11.0f, L + 2.0f, 11.0f);
        Grip(p, -7.2f, 4.2f, 1.4f, seed);
        Pommel(p, -9.0f, 2.3f, metal, trim, seed + 1u);
        const Path guard = SP({ V(4.0f, -1.8f), V(5.0f, -9.2f), V(7.2f, -10.0f), V(7.0f, -2.0f), V(7.2f, 2.0f), V(7.2f, 10.0f),
                                V(5.0f, 9.2f), V(4.0f, 1.8f) }, 5);
        p.Fill(p.Shape(guard), Mat(metal.Scaled(0.88f), Tex::Metal, seed + 2u, 1.57f));
        Edge(p, guard);
        Blade(p, { V(7.0f, 2.9f), V(L * 0.80f, 2.4f), V(L, 0.0f) }, metal, seed + 3u);
        // 樋（刀身の中央の溝）
        p.Stroke(SO({ V(9.0f, 0.0f), V(L * 0.62f, 0.0f) }), 1.0f, metal.Scaled(0.6f), 0.7f);
        p.canvas.Tint(p.Line(SO({ V(9.0f, -0.7f), V(L * 0.62f, -0.6f) }), 0.35f),
                      [](float, float) { return paint::Col{ 1.0f, 1.0f, 1.0f, 0.45f }; });
        p.Fill(p.Oval(5.8f, 0.0f, 1.2f, 1.5f), Mat(trim, Tex::Plain, seed + 4u));
        p.Shine(p.Oval(5.5f, -0.5f, 0.4f, 0.4f), 0.8f);
        return p.Finish();
    }
    }
}

} // namespace hum
} // namespace rig
} // namespace ecl

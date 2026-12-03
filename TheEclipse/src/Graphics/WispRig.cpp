//==============================================================================
// WispRig.cpp : 浮遊する霊の 2D パーツアニメーション
//   ダーク・ウィスプ：炎の体に仮面のような顔、宙に浮く炎の爪の手が 2 つ。頭の炎の舌がゆらめく。
//   ネメシス・インフェルノ：角のある骨の仮面、肩から伸びる炎の腕と黒い爪、大きな炎のたてがみ。
//
//   部品：光の暈・炎の舌（何枚も重ねて別々に揺らす）・体・顔（ふだん / 怒り）・腕（上・下）・爪・火の粉。
//==============================================================================
#include "Graphics/RigModels.h"

#include "Common/MathUtil.h"
#include "Graphics/DrawUtil.h"
#include "Graphics/RigCommon.h"
#include "Graphics/RigKit.h"

#include <cmath>
#include <cstdio>
#include <utility>

namespace ecl {
namespace rig {

namespace {

using namespace kit;

constexpr float kTwoPi = 6.2831853f;
const Vec2 kCenter(0.0f, -92.0f);          // 体の中心（足元から）
const Vec2 kShoulderNear(-16.0f, 6.0f);    // 体から（炎の霊の腕の付け根。仮面の下から出す）
const Vec2 kShoulderFar(18.0f, -2.0f);
constexpr float kArmUpper = 22.0f, kArmFore = 22.0f;

struct WLook
{
    bool     flame = false;
    ColorRGB body, mid, core, glow, mask, claw, rim;
    float    rimAmt = 0.8f;   // 輪郭の内側を rim に寄せる強さ
    unsigned int seed = 41u;
};

WLook MakeWLook(const ActorArt& art)
{
    WLook L;
    L.flame = (art.look == kLookFlame);
    L.glow = art.trim;
    if (L.flame) {
        // 炎の霊：先は暗い赤、根元は橙、芯は白っぽい黄。縁は暗く締める
        L.body = art.main.Scaled(1.1f);
        L.mid = ColorRGB::Lerp(art.main, art.trim, 0.75f);
        L.core = ColorRGB::Lerp(art.accent, ColorRGB(255, 250, 230), 0.4f);
        L.rim = art.main.Scaled(0.7f);
        L.rimAmt = 0.55f;
    } else {
        // 闇の霊：暗い紫の炎。縁が淡く光り、芯は明るい
        L.body = art.main.Scaled(0.9f);
        L.mid = ColorRGB::Lerp(art.main, art.trim, 0.45f);
        L.core = ColorRGB::Lerp(art.trim, ColorRGB(255, 250, 255), 0.45f);
        L.rim = ColorRGB::Lerp(art.trim, art.accent, 0.5f);
        L.rimAmt = 0.85f;
    }
    L.mask = L.flame ? ColorRGB::Lerp(art.accent, ColorRGB(230, 220, 200), 0.5f) : art.main.Scaled(0.45f);
    L.claw = L.flame ? ColorRGB(40, 22, 20) : ColorRGB::Lerp(art.main, art.accent, 0.3f);
    return L;
}

std::string WKey(const WLook& L, float d)
{
    std::string key = L.flame ? "wispF" : "wispD";
    AppendKey(key, L.body);
    AppendKey(key, L.glow);
    AppendKey(key, L.mask);
    return key + DensityKey(d);
}

// 炎の塗り：根元（base）は明るく、先（tip）ほど体の色。縦に流れるゆらぎと、輪郭の内側の縁の色、
//   芯（core を中心に半径 coreR）はさらに明るくする
//   edgeShape を渡すと、縁の色はその形の輪郭で決める（体に埋まる根元に縁を付けないため）
void FlameFill(PartPainter& p, const Mask& shape, const WLook& L, const Vec2& base, const Vec2& tip, const Vec2& core,
               float coreR, unsigned int seed, const Mask* edgeShape = nullptr)
{
    p.Gradient(shape, base, L.mid, tip, L.body);
    const float k = p.k;
    p.canvas.Modulate(shape, [&](float x, float y) {
        return paint::Fbm(x / (2.5f * k), y / (9.0f * k), seed, 3) * 2.0f - 1.0f;
    }, 0.14f);
    const Mask soft = paint::Blur(edgeShape ? *edgeShape : shape, std::max(1, static_cast<int>(2.5f * k)));
    const paint::Col rim = paint::C(L.rim);
    const float amt = L.rimAmt;
    p.canvas.Tint(shape, [&](float x, float y) {
        const float c = soft.At(static_cast<int>(x), static_cast<int>(y));
        return paint::Col{ rim.r, rim.g, rim.b, std::min(amt, std::max(0.0f, 1.0f - c) * 1.8f) };
    });
    if (coreR > 0.0f) p.canvas.Radial(shape, p.Px(core), coreR * k, paint::C(L.core, 0.9f), paint::C(L.core, 0.0f));
}

// 炎の舌（根元が原点、上へ）
Part PaintTongue(const WLook& L, float d)
{
    PartPainter p(d, -10.0f, -42.0f, 10.0f, 7.0f, 0.9f);
    const Path t = SP({ V(-7.5f, 4.0f), V(-7.0f, -6.0f), V(-4.5f, -15.0f), V(-3.5f, -25.0f), V(1.5f, -39.0f), V(2.0f, -28.0f),
                        V(5.5f, -17.0f), V(7.5f, -6.0f), V(7.5f, 4.0f), V(0.0f, 6.0f) }, 5);
    const Mask tm = p.Shape(t);
    Mask edge = tm;
    edge.Add(p.Box(-8.0f, 0.0f, 8.0f, 7.0f));
    FlameFill(p, tm, L, V(0.0f, 2.0f), V(0.0f, -36.0f), V(0.0f, 0.0f), 0.0f, L.seed + 1u, &edge);
    return p.Finish(true, L.body.Scaled(0.35f));
}

// 体（中心が原点）
Part PaintBody(const WLook& L, float d)
{
    PartPainter p(d, -36.0f, -40.0f, 34.0f, 54.0f, 1.0f);
    Path body;
    if (L.flame) {
        body = SP({ V(-24.0f, -10.0f), V(-20.0f, -26.0f), V(-6.0f, -34.0f), V(14.0f, -32.0f), V(27.0f, -20.0f), V(29.0f, -2.0f),
                    V(21.0f, 14.0f), V(8.0f, 24.0f), V(-4.0f, 34.0f), V(-20.0f, 48.0f), V(-14.0f, 28.0f), V(-24.0f, 10.0f) });
    } else {
        body = SP({ V(-20.0f, -6.0f), V(-16.0f, -20.0f), V(-2.0f, -28.0f), V(14.0f, -24.0f), V(22.0f, -10.0f), V(20.0f, 6.0f),
                    V(10.0f, 18.0f), V(-2.0f, 27.0f), V(-14.0f, 36.0f), V(-28.0f, 44.0f), V(-20.0f, 26.0f), V(-22.0f, 10.0f) });
    }
    const Mask m = p.Shape(body);
    // 尾の先ほど暗く、胸の芯が明るい
    FlameFill(p, m, L, V(4.0f, -6.0f), V(-18.0f, 44.0f), V(2.0f, 6.0f), L.flame ? 22.0f : 16.0f, L.seed + 2u);
    // 体の中を立ちのぼる筋
    for (int i = 0; i < 4; ++i) {
        const float x = -12.0f + 8.0f * static_cast<float>(i);
        Mask streak = p.Line(SO({ V(x - 2.0f, 24.0f), V(x + 3.0f, 8.0f), V(x - 1.0f, -10.0f), V(x + 2.0f, -22.0f) }), 1.4f);
        streak.Keep(m);
        p.canvas.Tint(paint::Blur(streak, std::max(1, static_cast<int>(1.2f * p.k))),
                      [&](float, float) { const paint::Col c = paint::C(L.core); return paint::Col{ c.r, c.g, c.b, 0.22f }; });
    }
    return p.Finish(true, L.body.Scaled(0.3f));
}

// 顔（体の中心が原点。仮面の上に光る目と口）
Part PaintFace(const WLook& L, float d, bool angry)
{
    PartPainter p(d, -16.0f, -42.0f, 30.0f, 22.0f, 0.8f);
    if (L.flame) {
        // 角のある骨の仮面
        const Path hornN = SP({ V(-6.0f, -18.0f), V(-12.0f, -30.0f), V(-10.0f, -40.0f), V(-4.0f, -30.0f), V(0.0f, -20.0f) }, 4);
        const Path hornF = SP({ V(10.0f, -20.0f), V(14.0f, -32.0f), V(20.0f, -40.0f), V(18.0f, -28.0f), V(15.0f, -18.0f) }, 4);
        for (const Path& h : { hornF, hornN }) {
            p.Fill(p.Shape(h), M(L.mask.Scaled(0.9f), Tex::Bone, L.seed + 5u, -2.0f));
            Edge(p, h, 0.5f, 0.9f);
        }
        const Path mask = SP({ V(-8.0f, -18.0f), V(4.0f, -24.0f), V(18.0f, -20.0f), V(24.0f, -8.0f), V(22.0f, 4.0f), V(14.0f, 14.0f),
                               V(4.0f, 16.0f), V(-4.0f, 8.0f), V(-10.0f, -4.0f) });
        const Mask mm = p.Shape(mask);
        Mat bone(L.mask, Tex::Bone, L.seed + 6u, 0.4f);
        bone.round = 4.0f;
        p.Fill(mm, bone);
        Edge(p, mask, 0.55f, 0.95f);
        // 下から炎に照らされ、上の縁は暗い
        BlendIn(p, mm, p.Box(-12.0f, 4.0f, 28.0f, 18.0f), L.glow, 0.35f, 5.0f);
        BlendIn(p, mm, p.Box(-12.0f, -26.0f, 28.0f, -16.0f), L.mask.Scaled(0.6f), 0.4f, 4.0f);
        // 眉の張り出しと、その下の陰
        p.Shade(p.Shape(SP({ V(-2.0f, -12.5f), V(10.0f, -14.5f), V(22.0f, -12.0f), V(22.0f, -9.5f), V(10.0f, -11.0f), V(-2.0f, -9.5f) }, 3)),
                0.35f, 1);
        Edge(p, SO({ V(-3.0f, -13.0f), V(4.0f, -15.0f), V(10.0f, -13.6f) }), 0.45f, 0.7f, false);
        Edge(p, SO({ V(10.0f, -13.6f), V(16.0f, -15.0f), V(22.0f, -12.4f) }), 0.45f, 0.7f, false);
        // ひび
        p.Stroke(SO({ V(19.0f, -19.0f), V(17.5f, -15.0f), V(19.0f, -12.5f) }), 0.35f, L.mask.Scaled(0.45f), 0.8f);
        p.Stroke(SO({ V(-6.0f, 2.0f), V(-3.0f, 4.0f), V(-2.0f, 8.0f) }), 0.35f, L.mask.Scaled(0.45f), 0.8f);
        // 目の穴（つり上がった形）と、奥で燃える瞳
        for (const Vec2 c : { V(5.0f, -7.0f), V(17.0f, -7.0f) }) {
            const float sx = (c.x > 10.0f) ? 0.75f : 1.0f;
            const Path hole = SP({ c + V(-4.2f * sx, angry ? -0.6f : -1.4f), c + V(-0.4f * sx, angry ? -2.0f : -2.8f),
                                   c + V(4.0f * sx, angry ? -4.0f : -2.6f), c + V(3.2f * sx, 1.4f), c + V(-0.4f * sx, 2.8f),
                                   c + V(-3.6f * sx, 1.6f) }, 4);
            const Mask hm = p.Shape(hole);
            p.Flat(hm, ColorRGB(22, 8, 6));
            p.canvas.Radial(hm, p.Px(c + V(0.0f, 0.4f)), 3.6f * p.k, paint::C(L.glow, 0.9f), paint::C(L.glow, 0.0f));
            p.Flat(p.Oval(c.x + 0.2f * sx, c.y + 0.2f, 1.2f * sx, 1.5f), L.core);
            Edge(p, hole, 0.4f, 0.8f);
        }
        // 牙の並んだ口
        const Path mouth = PL({ V(2.0f, 6.0f), V(18.0f, 4.0f), V(16.0f, angry ? 13.0f : 10.0f), V(4.0f, angry ? 13.0f : 10.0f) });
        p.Flat(p.Shape(mouth), ColorRGB(30, 10, 6));
        p.canvas.Radial(p.Shape(mouth), p.Px(V(10.0f, 9.0f)), 6.0f * p.k, paint::C(L.glow), paint::C(L.glow, 0.0f));
        for (int i = 0; i < 4; ++i) {
            const float x = 4.0f + 4.0f * static_cast<float>(i);
            p.Flat(p.Shape(PL({ V(x - 1.2f, 5.6f), V(x + 1.2f, 5.4f), V(x, 8.6f) })), L.mask);
        }
        Edge(p, SO({ V(10.0f, -20.0f), V(10.0f, -12.0f) }), 0.4f, 0.6f, false);
        return p.Finish(false);
    }
    // 闇の霊：影の仮面（目と口の形だけ）
    const Path shadow = SP({ V(-2.0f, -16.0f), V(10.0f, -20.0f), V(22.0f, -14.0f), V(24.0f, 0.0f), V(16.0f, 10.0f), V(4.0f, 10.0f),
                             V(-4.0f, 0.0f) });
    p.Flat(paint::Blur(p.Shape(shadow), std::max(1, static_cast<int>(2.0f * p.k))), L.mask, 0.75f);
    for (const Vec2 c : { V(6.0f, -6.0f), V(17.0f, -7.0f) }) {
        const float sx = (c.x > 10.0f) ? 0.75f : 1.0f;
        const Path eye = SP({ c + V(-4.4f * sx, angry ? -0.6f : -1.2f), c + V(-0.6f * sx, angry ? -2.4f : -3.0f),
                              c + V(4.4f * sx, angry ? -3.6f : -1.8f), c + V(1.6f * sx, 2.0f), c + V(-2.4f * sx, 1.6f) }, 4);
        p.Flat(paint::Blur(paint::Dilate(p.Shape(eye), 1.2f * p.k), std::max(1, static_cast<int>(1.6f * p.k))), L.glow, 0.7f);
        p.Flat(p.Shape(eye), ColorRGB::Lerp(L.core, ColorRGB(255, 255, 255), 0.6f));
        p.Flat(p.Oval(c.x + 0.6f * sx, c.y - 0.4f, 1.1f * sx, 1.3f), ColorRGB(255, 255, 255));
    }
    const Path mouth = angry ? PL({ V(4.0f, 4.0f), V(9.0f, 2.0f), V(14.0f, 4.0f), V(18.0f, 2.4f), V(15.0f, 8.0f), V(7.0f, 8.6f) })
                             : SP({ V(7.0f, 4.0f), V(14.0f, 3.4f), V(12.0f, 6.4f), V(8.0f, 6.6f) }, 3);
    p.Flat(p.Shape(mouth), ColorRGB(16, 8, 24));
    return p.Finish(false);
}

// 炎の爪（手首が原点、指先は +x）
Part PaintClaw(const WLook& L, float d)
{
    const float s = L.flame ? 1.15f : 1.0f;
    PartPainter p(d, -10.0f * s, -12.0f * s, 22.0f * s, 12.0f * s, 0.9f);
    const Path palm = SP({ V(-6.0f * s, -3.4f * s), V(0.0f, -5.4f * s), V(5.4f * s, -4.4f * s), V(7.0f * s, 1.2f * s),
                           V(3.0f * s, 5.4f * s), V(-4.4f * s, 4.0f * s) }, 4);
    // 3 本の爪
    const Vec2 roots[] = { V(4.5f, -4.5f), V(6.5f, -0.5f), V(4.0f, 3.5f) };
    const Vec2 tips[] = { V(15.0f, -4.0f), V(16.5f, 3.5f), V(12.0f, 9.0f) };
    for (int i = 0; i < 3; ++i) {
        const Vec2 r = roots[i] * s, t = tips[i] * s;
        const Vec2 n = (t - r).Normalized();
        const Vec2 sd(-n.y, n.x);
        // 甲側（-sd）がふくらみ、先が下へ曲がる鉤爪
        const Path c = SP({ r - sd * (2.0f * s), Mix(r, t, 0.5f) - sd * (2.2f * s), t + sd * (0.8f * s), Mix(r, t, 0.62f) + sd * (0.2f * s),
                            r + sd * (1.6f * s) }, 4);
        const Mask cm = p.Shape(c);
        p.Fill(cm, M(L.claw, Tex::Bone, L.seed + 11u + static_cast<unsigned int>(i), std::atan2(n.y, n.x)));
        p.Stroke(SO({ Mix(r, t, 0.15f) - sd * (1.2f * s), Mix(r, t, 0.5f) - sd * (1.4f * s), Mix(r, t, 0.8f) - sd * (0.4f * s) }), 0.35f * s,
                 ColorRGB::Lerp(L.claw, ColorRGB(255, 255, 255), 0.35f), 0.7f);
    }
    FlameFill(p, p.Shape(palm), L, V(6.0f * s, 0.0f), V(-6.0f * s, 0.0f), V(0.0f, 0.0f), 0.0f, L.seed + 14u);
    return p.Finish(true, L.body.Scaled(0.3f));
}

// 炎の腕（ネメシス）
Part PaintArm(const WLook& L, float d, float len, float ra, float rb, unsigned int seed)
{
    const float wmax = std::max(ra, rb) + 5.0f;
    PartPainter p(d, -wmax, -ra - 5.0f, wmax, len + rb + 5.0f, 0.9f);
    Mask shape = p.Shape(paint::Limb(V(0.0f, 0.0f), V(0.0f, len), ra, rb, 1.0f, 0.4f));
    // 腕から立ち上る炎の筋
    for (int i = 0; i < 3; ++i) {
        const float y = len * (0.2f + 0.3f * static_cast<float>(i));
        shape.Add(p.Shape(SP({ V(-ra * 0.8f, y - 3.0f), V(-ra - 4.0f, y - 6.0f), V(-ra * 0.6f, y + 2.0f) }, 3)));
    }
    FlameFill(p, shape, L, V(0.0f, len), V(0.0f, 0.0f), V(0.0f, 0.0f), 0.0f, L.seed + seed);
    return p.Finish(true, L.body.Scaled(0.3f));
}

// 光の暈・火の粉
Part PaintAura(const WLook& L, float d)
{
    PartPainter p(d, -50.0f, -50.0f, 50.0f, 50.0f, 0.5f);
    p.Flat(paint::Blur(p.Oval(0.0f, 0.0f, 30.0f, 34.0f), std::max(1, static_cast<int>(12.0f * d))), L.glow);
    return p.Finish(false);
}

Part PaintEmber(const WLook& L, float d)
{
    // 細い火花（縦長のひし形）
    PartPainter p(d, -3.0f, -5.0f, 3.0f, 5.0f, 0.6f);
    const Mask m = p.Shape(PL({ V(0.0f, -4.0f), V(1.1f, 0.0f), V(0.0f, 3.0f), V(-1.1f, 0.0f) }));
    p.Gradient(m, V(0.0f, 2.0f), L.core, V(0.0f, -4.0f), L.glow);
    return p.Finish(false);
}

PartSet BuildWisp(const WLook& L, float d)
{
    PartSet set;
    set.parts["aura"] = PaintAura(L, d);
    set.parts["tongue"] = PaintTongue(L, d);
    set.parts["body"] = PaintBody(L, d);
    set.parts["face"] = PaintFace(L, d, false);
    set.parts["face_angry"] = PaintFace(L, d, true);
    set.parts["claw"] = PaintClaw(L, d);
    set.parts["ember"] = PaintEmber(L, d);
    if (L.flame) {
        set.parts["arm_upper"] = PaintArm(L, d, kArmUpper, 6.2f, 4.8f, 21u);
        set.parts["arm_fore"] = PaintArm(L, d, kArmFore, 4.8f, 4.4f, 22u);
    }
    return set;
}

// 炎の舌の並び（体から。角度は上向きが 0、- で後ろ）
struct TongueDef { Vec2 root; float angle; float scale; float speed; };
const TongueDef kTongues[] = {
    { V(-13.0f, -12.0f), -0.95f, 0.72f, 1.3f }, { V(-7.0f, -19.0f), -0.6f, 0.92f, 1.1f }, { V(1.0f, -22.0f), -0.3f, 1.0f, 1.5f },
    { V(10.0f, -19.0f), -0.05f, 0.8f, 1.2f }, { V(-16.0f, 2.0f), -1.35f, 0.66f, 1.7f }, { V(-18.0f, 16.0f), -1.75f, 0.56f, 1.4f },
    { V(15.0f, -11.0f), 0.25f, 0.56f, 1.6f },
};

} // namespace

void DrawWispRig(const Rect& rect, int facing, PoseKind pose, float phase, const ActorArt& art, int alpha, float flash)
{
    const WLook L = MakeWLook(art);
    const float s = rect.Height() / kBaseHeight;
    if (s <= 0.0f) return;
    const float density = DensityFor(s);
    const std::string key = WKey(L, density);
    const PartSet& set = *CachedSet(key, [&]() { return BuildWisp(L, density); });

    const float w = std::sin(phase * kTwoPi);
    const float tclock = phase * kTwoPi;
    // 姿勢（手の位置は体の中心から）。炎の霊は肩から腕が伸びるので、腕が仮面に掛からない位置にする
    const bool F = L.flame;
    const Vec2 restN = F ? V(8.0f, 36.0f) : V(26.0f, 12.0f);
    const Vec2 restF = F ? V(38.0f, 20.0f) : V(18.0f, 4.0f);
    Vec2 body = kCenter + V(0.0f, w * 5.0f);
    float tilt = 0.0f;
    float flare = 1.0f;          // 炎の大きさ
    float trail = 0.0f;          // 炎を後ろへなびかせる量
    Vec2 handN = restN, handF = restF;
    float clawA = F ? 0.9f : 0.2f;
    bool angry = false;
    float squashX = 1.0f, squashY = 1.0f;
    float fade = 1.0f;
    switch (pose) {
    case PoseKind::Walk:
    case PoseKind::Run:
        tilt = 0.18f;
        trail = 0.35f;
        handN = F ? V(-4.0f, 34.0f) : V(4.0f, 20.0f);
        handF = F ? V(20.0f, 30.0f) : V(-4.0f, 14.0f);
        clawA = 0.9f;
        break;
    case PoseKind::Attack:
    case PoseKind::Skill: {
        angry = true;
        const float p = math::Clamp(phase, 0.0f, 1.0f);
        body = kCenter;
        const Vec2 windN = F ? V(-34.0f, -8.0f) : V(-22.0f, -18.0f);
        const Vec2 windF = F ? V(-6.0f, -26.0f) : V(-10.0f, -22.0f);
        const Vec2 hitN = F ? V(58.0f, 30.0f) : V(56.0f, 18.0f);
        const Vec2 hitF = F ? V(52.0f, 10.0f) : V(44.0f, 8.0f);
        if (pose == PoseKind::Skill) {
            // 両手を掲げて炎を呼ぶ
            const float k = Ease(p / 0.36f);
            handN = Mix(restN, F ? V(-36.0f, -30.0f) : V(4.0f, -36.0f), k);
            handF = Mix(restF, F ? V(34.0f, -38.0f) : V(26.0f, -30.0f), k);
            clawA = MixF(clawA, -1.4f, k);
            flare = 1.0f + 0.5f * k;
            if (p > 0.36f) flare = MixF(1.5f, 1.1f, Ease((p - 0.36f) / 0.64f));
        } else if (p < 0.36f) {
            const float k = Ease(p / 0.36f);
            body += V(-8.0f * k, -4.0f * k);
            tilt = -0.15f * k;
            handN = Mix(restN, windN, k);
            handF = Mix(restF, windF, k);
            clawA = MixF(clawA, -0.8f, k);
            flare = 1.0f + 0.2f * k;
        } else {
            const float sp = (p - 0.36f) / 0.64f;
            const float hit = Ease(sp / 0.3f);
            const float ret = Ease((sp - 0.5f) / 0.5f);
            body += V(MixF(MixF(-8.0f, 18.0f, hit), 0.0f, ret), MixF(-4.0f, 0.0f, hit));
            tilt = MixF(MixF(-0.15f, 0.25f, hit), 0.0f, ret);
            handN = Mix(Mix(windN, hitN, hit), restN, ret);
            handF = Mix(Mix(windF, hitF, hit), restF, ret);
            clawA = MixF(MixF(-0.8f, 0.9f, hit), F ? 0.9f : 0.2f, ret);
            trail = 0.3f * hit * (1.0f - ret);
            flare = MixF(1.3f, 1.0f, ret);
        }
        break;
    }
    case PoseKind::Hurt:
        squashX = 1.12f;
        squashY = 0.9f;
        body += V(-6.0f, 0.0f);
        handN = F ? V(-20.0f, 34.0f) : V(-6.0f, 26.0f);
        handF = F ? V(44.0f, 2.0f) : V(34.0f, -6.0f);
        clawA = 1.4f;
        flare = 0.8f;
        break;
    case PoseKind::Guard:
        angry = true;
        handN = F ? V(28.0f, 22.0f) : V(30.0f, -2.0f);
        handF = F ? V(34.0f, 6.0f) : V(28.0f, 10.0f);
        clawA = -1.2f;
        flare = 1.2f;
        break;
    case PoseKind::Dead: {
        const float t = math::Clamp(phase, 0.0f, 1.0f);
        body += V(0.0f, -24.0f * t);
        squashX = squashY = 1.0f - 0.6f * t;
        flare = 1.0f - 0.8f * t;
        fade = 1.0f - 0.7f * t;
        handN = restN + V(20.0f * t, 10.0f * t);
        handF = restF + V(-30.0f * t, 14.0f * t);
        break;
    }
    default:
        break;
    }
    // 炎の霊はたてがみの炎を大きく
    const float maneScale = F ? 1.3f : 1.0f;

    const Xf world = Translate(rect.CenterX(), rect.bottom) * Scale(facing >= 0 ? s : -s, s);
    Scene scene(set, world, key);
    const Xf bodyXf = At(body, tilt) * Scale(squashX, squashY);
    const int a = math::ClampInt(static_cast<int>(static_cast<float>(alpha) * fade), 0, 255);
    int g = 1;

    // 暈
    scene.AddGlow("aura", bodyXf * Scale(1.0f + 0.2f * flare, 1.0f + 0.2f * flare), L.glow, angry ? 120 : 80);

    // 奥の腕・爪
    const float farShade = 0.7f;
    auto addArm = [&](const Vec2& shoulderLocal, const Vec2& hand, float bright, float clawRot) {
        if (L.flame) {
            const Vec2 sh = bodyXf.Apply(shoulderLocal);
            const Vec2 hw = ClampReach(sh, body + hand, kArmUpper + kArmFore - 0.5f);
            const Vec2 el = Joint(sh, hw, kArmUpper, kArmFore, -1.0f);
            scene.Add("arm_upper", At(sh, AngleOfDown(el - sh)), g, bright);
            scene.Add("arm_fore", At(el, AngleOfDown(hw - el)), g, bright);
            scene.Add("claw", At(hw, std::atan2(hw.y - el.y, hw.x - el.x) + (clawRot - 0.9f) * 0.25f), g, bright);
            scene.Bone("arm", sh, el);
        } else {
            const Vec2 c = body + hand + V(0.0f, std::sin(tclock + hand.x) * 2.0f);
            scene.AddGlow("aura", At(c, 0.0f) * Scale(0.25f, 0.25f), L.glow, 90);
            scene.Add("claw", At(c, clawRot), g, bright);
        }
        ++g;
    };
    addArm(kShoulderFar, handF, farShade, clawA - 0.2f);

    // 炎の舌と体は同じ組にして、重なりに縁取りを出さない（奥の舌 → 体 → 手前の舌）
    auto tongues = [&](bool front) {
        for (int i = 0; i < 7; ++i) {
            const TongueDef& t = kTongues[i];
            const bool isFront = (i % 2 == 1);
            if (isFront != front) continue;
            const float flick = std::sin(tclock * t.speed * 2.0f + static_cast<float>(i) * 1.3f);
            const float ang = t.angle - trail * (1.0f + 0.3f * static_cast<float>(i % 3)) + flick * 0.12f;
            const float sc = t.scale * flare * maneScale * (0.9f + 0.12f * flick);
            scene.Add("tongue", bodyXf * At(t.root, ang) * Scale(sc * 0.9f, sc), g, front ? 1.0f : 0.82f);
        }
    };
    tongues(false);
    scene.Add("body", bodyXf, g);
    tongues(true);
    ++g;
    scene.Add(angry ? "face_angry" : "face", bodyXf, g++);
    scene.Face(bodyXf.Apply(L.flame ? V(7.0f, -4.0f) : V(10.0f, -4.0f)), L.flame ? 20.0f : 16.0f);

    // 手前の腕・爪
    addArm(kShoulderNear, handN, 1.0f, clawA);

    // 周りを回る火の粉
    for (int i = 0; i < 5; ++i) {
        const float ang = tclock + static_cast<float>(i) * (kTwoPi / 5.0f);
        const Vec2 c = body + V(std::cos(ang) * 46.0f, std::sin(ang) * 20.0f - 6.0f);
        const float rise = std::fmod(phase * 2.0f + static_cast<float>(i) * 0.37f, 1.0f);
        const float sc = 1.0f - 0.5f * rise;
        scene.AddGlow("ember", At(c + V(0.0f, -rise * 10.0f), 0.0f) * Scale(2.6f * sc, 2.0f * sc), L.glow, 140);
        scene.Add("ember", At(c + V(0.0f, -rise * 10.0f), 0.0f) * Scale(sc, sc), g++);
    }
    scene.Bone("body", body + V(0.0f, -20.0f), body + V(0.0f, 20.0f));

    scene.Draw(a, flash, art.shade);
    if (angry) {
        const Vec2 c = world.Apply(bodyXf.Apply(V(10.0f, -7.0f)));
        draw::Glow(c.x, c.y, 16.0f * s, L.glow, 150, 3);
    }
}

} // namespace rig
} // namespace ecl

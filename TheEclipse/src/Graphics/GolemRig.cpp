//==============================================================================
// GolemRig.cpp : 岩の巨人の 2D パーツアニメーション
//   ストーン・センチネル / ゴーレム・ガルド（苔むした岩・青く光る紋様と胸の核）、
//   ヴォイド・コロッサス（黒曜石の体・紫に光るひび・肩の結晶と周りを回る結晶のかけら）。
//
//   部品：腰・胴（肩の張った岩）・頭（肩に埋まる）・肩の岩・上腕・前腕・拳・太もも・すね・足・
//         胸の核の光・結晶のかけら。体は斜め前向き（手前の肩が後ろ側、奥の肩が前側に見える）。
//   倒れると、部品がばらばらに崩れて地面に落ちる。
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

// 骨の寸法（右向き・足元が原点）
constexpr float kWaistY = -60.0f;
const Vec2 kHipNear(-12.0f, 6.0f);         // 腰から
const Vec2 kHipFar(12.0f, 4.0f);
const Vec2 kShoulderNear(-31.0f, -46.0f);  // 胴（腰が原点）から
const Vec2 kShoulderFar(31.0f, -48.0f);
const Vec2 kNeck(5.0f, -52.0f);
const Vec2 kCore(2.0f, -30.0f);
constexpr float kUpper = 30.0f, kFore = 30.0f;
constexpr float kThigh = 24.0f, kShin = 24.0f, kAnkle = 8.0f;

struct GLook
{
    bool     voidKind = false;
    ColorRGB rock, light, dark, moss, glow, crystal;
    unsigned int seed = 31u;
};

GLook MakeGLook(const ActorArt& art)
{
    GLook L;
    L.voidKind = (art.look == kLookVoid);
    if (L.voidKind) {
        L.rock = art.main.Scaled(1.2f);
        L.light = ColorRGB::Lerp(art.main, art.accent, 0.35f);
        L.dark = art.main.Scaled(0.55f);
        L.crystal = ColorRGB::Lerp(art.trim, art.accent, 0.3f);
    } else {
        L.rock = art.main;
        L.light = ColorRGB::Lerp(art.main, art.accent, 0.4f);
        L.dark = art.main.Scaled(0.6f);
        L.crystal = ColorRGB::Lerp(art.trim, ColorRGB(255, 255, 255), 0.35f);
    }
    L.moss = ColorRGB(84, 120, 70);
    L.glow = art.trim;
    return L;
}

std::string GKey(const GLook& L, float d)
{
    std::string key = L.voidKind ? "golemV" : "golemS";
    AppendKey(key, L.rock);
    AppendKey(key, L.light);
    AppendKey(key, L.glow);
    return key + DensityKey(d);
}

// 面取りした岩：多角形 pts を岩肌で塗り、上の面を明るく、右下の面を暗くする
void RockFill(PartPainter& p, const Mask& shape, const GLook& L, unsigned int seed, float round = 6.0f)
{
    Mat m(L.rock, Tex::Rock, seed, kDown);
    m.round = round;
    m.light = 0.45f;
    m.shadow = 0.6f;
    p.Fill(shape, m);
    if (L.voidKind) {
        // 黒曜石の照り返し
        p.canvas.Volume(shape, std::max(1.0f, 1.2f * p.k), 0.5f, 0.0f);
    }
}

// 面の境（稜線）：明るい筋と暗い筋
void Facet(PartPainter& p, const Path& line, const Mask& clip)
{
    Mask hi = p.Line(line, 0.7f);
    hi.Keep(clip);
    p.canvas.Tint(hi, [](float, float) { return paint::Col{ 1.0f, 1.0f, 1.0f, 0.28f }; });
    Path lo;
    for (const Vec2& v : line) lo.push_back(v + V(0.6f, 0.6f));
    Mask sh = p.Line(lo, 0.7f);
    sh.Keep(clip);
    p.canvas.Modulate(sh, [](float, float) { return -1.0f; }, 0.35f);
}

void Moss(PartPainter& p, const Mask& shape, const GLook& L, const Vec2& c, float rx, float ry, unsigned int seed)
{
    if (L.voidKind) return;
    Mask m = p.Shape(Tufts(c, rx, ry, 0.0f, kTwoPiF, 9, 1.2f, seed));
    m.Keep(shape);
    p.Fill(m, M(L.moss, Tex::Fur, seed, -kDown));
}

// 結晶（先の尖った柱）
void Crystal(PartPainter& p, const Vec2& base, const Vec2& dir, float w, float h, const GLook& L, unsigned int seed)
{
    const Vec2 u = dir.Normalized();
    const Vec2 s(-u.y, u.x);
    const Path c = PL({ base - s * w, base - s * w + u * (h * 0.7f), base + u * h, base + s * w + u * (h * 0.7f), base + s * w });
    p.Fill(p.Shape(c), M(L.crystal, Tex::Metal, seed, std::atan2(u.y, u.x)));
    p.Stroke(PL({ base + u * (h * 0.1f), base + u * h }), 0.4f, ColorRGB(255, 255, 255), 0.5f);
    Edge(p, c, 0.4f, 0.85f);
}

Part PaintPelvis(const GLook& L, float d)
{
    PartPainter p(d, -26.0f, -16.0f, 26.0f, 18.0f);
    const Path pts = PL({ V(-22.0f, -8.0f), V(-14.0f, -13.0f), V(14.0f, -13.0f), V(22.0f, -8.0f), V(20.0f, 8.0f), V(10.0f, 14.0f),
                          V(-10.0f, 14.0f), V(-20.0f, 8.0f) });
    const Mask shape = p.Shape(pts);
    RockFill(p, shape, L, L.seed + 1u);
    Facet(p, PL({ V(-20.0f, -4.0f), V(20.0f, -4.0f) }), shape);
    Edge(p, SO({ V(-6.0f, -2.0f), V(-2.0f, 6.0f), V(-4.0f, 12.0f) }), 0.45f, 0.7f, false);
    return p.Finish();
}

Part PaintTorso(const GLook& L, float d)
{
    PartPainter p(d, -48.0f, -76.0f, 48.0f, 8.0f);
    const unsigned int sd = L.seed + 11u;
    const Path pts = PL({ V(-26.0f, -2.0f), V(-38.0f, -18.0f), V(-45.0f, -40.0f), V(-36.0f, -57.0f), V(-14.0f, -64.0f),
                          V(14.0f, -65.0f), V(36.0f, -58.0f), V(45.0f, -42.0f), V(39.0f, -20.0f), V(26.0f, -2.0f), V(0.0f, 4.0f) });
    if (L.voidKind) {
        // 背中から突き出た結晶（体の後ろ）
        Crystal(p, V(-24.0f, -58.0f), V(-0.5f, -1.0f), 3.6f, 16.0f, L, sd + 1u);
        Crystal(p, V(-8.0f, -62.0f), V(-0.15f, -1.0f), 4.2f, 20.0f, L, sd + 2u);
        Crystal(p, V(10.0f, -62.0f), V(0.25f, -1.0f), 3.4f, 13.0f, L, sd + 3u);
    }
    const Mask shape = p.Shape(pts);
    RockFill(p, shape, L, sd, 10.0f);
    // 面：肩の上の面は明るく、前（右）の側面は暗く
    BlendIn(p, shape, p.Shape(PL({ V(-36.0f, -57.0f), V(-14.0f, -64.0f), V(14.0f, -65.0f), V(36.0f, -58.0f), V(30.0f, -48.0f),
                                   V(-30.0f, -48.0f) })), L.light, 0.35f, 1.0f);
    BlendIn(p, shape, p.Shape(PL({ V(36.0f, -58.0f), V(46.0f, -42.0f), V(40.0f, -20.0f), V(27.0f, -2.0f), V(18.0f, -8.0f),
                                   V(28.0f, -46.0f) })), L.dark, 0.45f, 1.0f);
    Facet(p, PL({ V(-30.0f, -48.0f), V(30.0f, -48.0f), V(36.0f, -58.0f) }), shape);
    Facet(p, PL({ V(28.0f, -46.0f), V(18.0f, -8.0f) }), shape);
    Facet(p, PL({ V(-30.0f, -48.0f), V(-24.0f, -12.0f) }), shape);
    // ひび
    Edge(p, SO({ V(-18.0f, -40.0f), V(-12.0f, -30.0f), V(-16.0f, -18.0f), V(-12.0f, -8.0f) }), 0.5f, 0.75f, false);
    Edge(p, SO({ V(22.0f, -34.0f), V(26.0f, -24.0f) }), 0.45f, 0.7f, false);
    Moss(p, shape, L, V(-18.0f, -60.0f), 10.0f, 3.0f, sd + 5u);
    Moss(p, shape, L, V(16.0f, -62.0f), 8.0f, 2.6f, sd + 6u);
    // 胸の核と、そこから伸びる光の紋様
    const Mask socket = p.Shape(PL({ V(2.0f, -42.0f), V(12.0f, -30.0f), V(2.0f, -18.0f), V(-8.0f, -30.0f) }));
    p.Fill(socket, M(L.dark.Scaled(0.7f), Tex::Rock, sd + 7u));
    Edge(p, PL({ V(2.0f, -42.0f), V(12.0f, -30.0f), V(2.0f, -18.0f), V(-8.0f, -30.0f) }), 0.5f, 0.9f);
    GlowLine(p, PL({ V(-6.0f, -36.0f), V(-18.0f, -44.0f), V(-28.0f, -44.0f) }), 0.8f, L.glow, &shape);
    GlowLine(p, PL({ V(10.0f, -36.0f), V(20.0f, -44.0f), V(28.0f, -42.0f) }), 0.8f, L.glow, &shape);
    GlowLine(p, PL({ V(2.0f, -18.0f), V(2.0f, -8.0f), V(-4.0f, -2.0f) }), 0.8f, L.glow, &shape);
    if (L.voidKind) {
        GlowLine(p, SO({ V(-36.0f, -30.0f), V(-28.0f, -22.0f), V(-30.0f, -10.0f) }), 0.6f, L.glow, &shape);
        GlowLine(p, SO({ V(34.0f, -28.0f), V(30.0f, -16.0f) }), 0.6f, L.glow, &shape);
    }
    const Mask gem = p.Shape(PL({ V(2.0f, -38.0f), V(8.6f, -30.0f), V(2.0f, -22.0f), V(-4.6f, -30.0f) }));
    p.Fill(gem, M(L.crystal, Tex::Metal, sd + 8u, 0.8f));
    p.Shine(p.Shape(PL({ V(1.0f, -35.0f), V(3.6f, -31.0f), V(0.0f, -29.0f) })), 0.8f);
    return p.Finish();
}

Part PaintHead(const GLook& L, float d)
{
    PartPainter p(d, -18.0f, -30.0f, 22.0f, 8.0f);
    const unsigned int sd = L.seed + 21u;
    const Path pts = PL({ V(-12.0f, -2.0f), V(-14.0f, -14.0f), V(-8.0f, -22.0f), V(6.0f, -25.0f), V(16.0f, -19.0f), V(19.0f, -8.0f),
                          V(15.0f, 2.0f), V(-6.0f, 5.0f) });
    if (L.voidKind) Crystal(p, V(-2.0f, -22.0f), V(-0.3f, -1.0f), 2.6f, 8.0f, L, sd + 1u);
    const Mask shape = p.Shape(pts);
    RockFill(p, shape, L, sd, 5.0f);
    BlendIn(p, shape, p.Box(-20.0f, -30.0f, 22.0f, -16.0f), L.light, 0.3f, 1.0f);
    // 眉の出っ張りと光る目
    const Path brow = PL({ V(-14.0f, -14.0f), V(19.0f, -12.0f), V(19.0f, -8.6f), V(-12.0f, -9.6f) });
    Mask bm = p.Shape(brow);
    bm.Keep(paint::Dilate(shape, 0.6f * d));
    p.Fill(bm, M(L.dark, Tex::Rock, sd + 2u));
    Facet(p, PL({ V(-14.0f, -14.0f), V(19.0f, -12.0f) }), shape);
    if (L.voidKind) {
        p.Flat(p.Oval(9.0f, -5.6f, 4.0f, 2.2f), ColorRGB(10, 6, 14));
        GlowLine(p, PL({ V(6.0f, -5.6f), V(12.0f, -5.6f) }), 1.6f, L.glow);
    } else {
        GlowLine(p, PL({ V(3.0f, -6.0f), V(8.0f, -5.4f) }), 1.0f, L.glow);
        GlowLine(p, PL({ V(12.0f, -5.6f), V(15.6f, -5.2f) }), 0.9f, L.glow);
    }
    Edge(p, PL({ V(4.0f, 0.0f), V(14.0f, -1.0f) }), 0.5f, 0.8f, false);
    Moss(p, shape, L, V(-2.0f, -23.0f), 7.0f, 2.2f, sd + 3u);
    return p.Finish();
}

Part PaintShoulder(const GLook& L, float d)
{
    PartPainter p(d, -18.0f, -26.0f, 18.0f, 14.0f);
    const unsigned int sd = L.seed + 31u;
    const Path pts = PL({ V(-15.0f, -5.0f), V(-10.0f, -15.0f), V(4.0f, -17.0f), V(15.0f, -10.0f), V(15.0f, 2.0f), V(7.0f, 10.0f),
                          V(-8.0f, 10.0f), V(-15.0f, 4.0f) });
    if (L.voidKind) {
        Crystal(p, V(-4.0f, -14.0f), V(-0.4f, -1.0f), 2.8f, 11.0f, L, sd + 1u);
        Crystal(p, V(6.0f, -14.0f), V(0.3f, -1.0f), 2.2f, 8.0f, L, sd + 2u);
    }
    const Mask shape = p.Shape(pts);
    RockFill(p, shape, L, sd, 5.0f);
    BlendIn(p, shape, p.Box(-18.0f, -20.0f, 18.0f, -8.0f), L.light, 0.35f, 1.0f);
    Facet(p, PL({ V(-14.0f, -6.0f), V(14.0f, -8.0f) }), shape);
    Moss(p, shape, L, V(-2.0f, -15.0f), 7.0f, 2.4f, sd + 3u);
    return p.Finish();
}

Part PaintLimb(const GLook& L, float d, float len, float ra, float rb, unsigned int seed, bool rune)
{
    const float wmax = std::max(ra, rb) + 6.0f;
    PartPainter p(d, -wmax, -ra - 6.0f, wmax, len + rb + 6.0f);
    const Vec2 a(0.0f, 0.0f), b(0.0f, len);
    const Mask shape = p.Shape(paint::Limb(a, b, ra, rb, 1.0f, 0.5f));
    const Mask shade = p.LimbShade(a, b, ra, rb, shape, true, true);
    Mat m(L.rock, Tex::Rock, L.seed + seed, kDown);
    m.round = 5.0f;
    p.Fill(shape, m, &shade);
    Facet(p, PL({ V(-ra * 0.5f, len * 0.15f), V(-ra * 0.35f, len * 0.85f) }), shape);
    Edge(p, SO({ V(ra * 0.3f, len * 0.3f), V(ra * 0.1f, len * 0.5f), V(ra * 0.35f, len * 0.7f) }), 0.45f, 0.6f, false);
    if (rune) GlowLine(p, PL({ V(ra * 0.15f, len * 0.2f), V(ra * 0.15f, len * 0.75f) }), 0.6f, L.glow, &shape);
    return p.Finish();
}

Part PaintFist(const GLook& L, float d)
{
    PartPainter p(d, -16.0f, -14.0f, 18.0f, 22.0f);
    const unsigned int sd = L.seed + 41u;
    const Path pts = PL({ V(-11.0f, -4.0f), V(-8.0f, -11.0f), V(8.0f, -11.0f), V(13.0f, -4.0f), V(14.0f, 10.0f), V(9.0f, 19.0f),
                          V(-8.0f, 19.0f), V(-12.0f, 10.0f) });
    const Mask shape = p.Shape(pts);
    RockFill(p, shape, L, sd, 5.0f);
    BlendIn(p, shape, p.Box(-16.0f, -14.0f, 0.0f, 22.0f), L.light, 0.25f, 1.5f);
    for (int i = 0; i < 3; ++i) {
        const float y = 2.0f + 5.4f * static_cast<float>(i);
        Edge(p, SO({ V(-2.0f, y), V(6.0f, y + 0.4f), V(13.4f, y - 0.6f) }), 0.5f, 0.85f, false);
    }
    Facet(p, PL({ V(-10.0f, -3.0f), V(12.0f, -3.0f) }), shape);
    if (L.voidKind) GlowLine(p, PL({ V(-8.0f, 4.0f), V(-6.0f, 14.0f) }), 0.6f, L.glow, &shape);
    return p.Finish();
}

Part PaintFoot(const GLook& L, float d)
{
    PartPainter p(d, -16.0f, -12.0f, 20.0f, kAnkle + 2.0f);
    const Path pts = PL({ V(-12.0f, -4.0f), V(-9.0f, -9.0f), V(9.0f, -9.0f), V(16.0f, -2.0f), V(17.0f, kAnkle), V(-13.0f, kAnkle) });
    const Mask shape = p.Shape(pts);
    RockFill(p, shape, L, L.seed + 51u, 4.0f);
    Facet(p, PL({ V(-11.0f, -3.0f), V(15.0f, -2.0f) }), shape);
    Edge(p, PL({ V(8.0f, 1.0f), V(9.0f, kAnkle) }), 0.45f, 0.7f, false);
    return p.Finish();
}

// 胸の核の光（加算で重ねる）
Part PaintCoreGlow(const GLook& L, float d)
{
    PartPainter p(d, -20.0f, -20.0f, 20.0f, 20.0f, 0.5f);
    const Mask m = paint::Blur(p.Oval(0.0f, 0.0f, 8.0f, 10.0f), std::max(1, static_cast<int>(5.0f * d)));
    p.Flat(m, L.glow);
    return p.Finish(false);
}

// 結晶のかけら（中心が原点）
Part PaintShard(const GLook& L, float d)
{
    PartPainter p(d, -6.0f, -12.0f, 6.0f, 12.0f);
    const Path c = PL({ V(0.0f, -11.0f), V(4.0f, -2.0f), V(2.4f, 9.0f), V(0.0f, 11.0f), V(-3.4f, 6.0f), V(-4.0f, -3.0f) });
    p.Fill(p.Shape(c), M(L.crystal, Tex::Metal, L.seed + 61u, -kDown));
    p.Stroke(PL({ V(0.0f, -10.0f), V(0.6f, 9.0f) }), 0.5f, ColorRGB(255, 255, 255), 0.55f);
    return p.Finish();
}

PartSet BuildGolem(const GLook& L, float d)
{
    PartSet set;
    set.parts["pelvis"] = PaintPelvis(L, d);
    set.parts["torso"] = PaintTorso(L, d);
    set.parts["head"] = PaintHead(L, d);
    set.parts["shoulder"] = PaintShoulder(L, d);
    set.parts["upperarm"] = PaintLimb(L, d, kUpper, 11.0f, 9.5f, 71u, false);
    set.parts["forearm"] = PaintLimb(L, d, kFore, 10.0f, 12.0f, 81u, true);
    set.parts["fist"] = PaintFist(L, d);
    set.parts["thigh"] = PaintLimb(L, d, kThigh, 13.0f, 11.5f, 91u, false);
    set.parts["shin"] = PaintLimb(L, d, kShin, 12.0f, 14.0f, 101u, L.voidKind);
    set.parts["foot"] = PaintFoot(L, d);
    set.parts["core_glow"] = PaintCoreGlow(L, d);
    if (L.voidKind) set.parts["shard"] = PaintShard(L, d);
    return set;
}

//------------------------------------------------------------------------------
// 動き
//------------------------------------------------------------------------------
struct GPose
{
    Vec2  body;              // 腰のずれ
    float torso = 0.0f;      // 胴の傾き（+ で前のめり）
    float head = 0.0f;
    Vec2  handN, handF;      // 拳の目標（肩から）
    float footN = -10.0f, footF = 12.0f, liftN = 0.0f, liftF = 0.0f;
    float glow = 0.6f;       // 核の明るさ
    bool  angry = false;
};

GPose MakeGPose(PoseKind pose, float phase)
{
    GPose P;
    const float w = std::sin(phase * kTwoPi);
    P.handN = V(4.0f, 54.0f);
    P.handF = V(2.0f, 52.0f);
    switch (pose) {
    case PoseKind::Idle:
        P.body.y = w * 1.0f;
        P.handN.x += w * 1.0f;
        P.glow = 0.55f + 0.15f * w;
        break;
    case PoseKind::Walk:
    case PoseKind::Run: {
        const float stride = (pose == PoseKind::Run) ? 15.0f : 11.0f;
        P.footN = -6.0f + stride * w;
        P.footF = 8.0f - stride * w;
        P.liftN = std::max(0.0f, std::cos(phase * kTwoPi)) * 8.0f;
        P.liftF = std::max(0.0f, -std::cos(phase * kTwoPi)) * 8.0f;
        P.body.y = -std::fabs(std::cos(phase * kTwoPi)) * 2.5f + 2.0f;
        P.torso = 0.05f + 0.03f * w;
        P.handN = V(4.0f - 12.0f * w, 50.0f);
        P.handF = V(4.0f + 12.0f * w, 50.0f);
        break;
    }
    case PoseKind::Attack:
    case PoseKind::Skill: {
        const bool both = (pose == PoseKind::Skill);
        const float p = math::Clamp(phase, 0.0f, 1.0f);
        P.angry = true;
        if (p < 0.36f) {
            // 拳を頭の上まで振りかぶる
            const float k = Ease(p / 0.36f);
            P.torso = -0.14f * k;
            P.body = V(-4.0f * k, 3.0f * k);
            P.handN = Mix(V(4.0f, 54.0f), V(-6.0f, -40.0f), k);
            P.handF = both ? Mix(V(2.0f, 52.0f), V(-12.0f, -38.0f), k) : Mix(V(2.0f, 52.0f), V(18.0f, 30.0f), k);
            P.glow = 0.6f + 0.4f * k;
        } else {
            // 前の地面へ叩きつける
            const float s = (p - 0.36f) / 0.64f;
            const float hit = Ease(s / 0.28f);
            const float ret = Ease((s - 0.55f) / 0.45f);
            P.torso = MixF(MixF(-0.14f, 0.3f, hit), 0.0f, ret);
            P.body = V(MixF(MixF(-4.0f, 12.0f, hit), 0.0f, ret), MixF(MixF(3.0f, 8.0f, hit), 0.0f, ret));
            P.handN = Mix(Mix(V(-6.0f, -40.0f), V(70.0f, 62.0f), hit), V(4.0f, 54.0f), ret);
            P.handF = both ? Mix(Mix(V(-12.0f, -38.0f), V(50.0f, 64.0f), hit), V(2.0f, 52.0f), ret)
                           : Mix(V(18.0f, 30.0f), V(2.0f, 52.0f), ret);
            P.footN = MixF(-10.0f, 4.0f, hit * (1.0f - ret));
            P.glow = MixF(1.0f, 0.6f, ret);
        }
        break;
    }
    case PoseKind::Hurt:
        P.torso = -0.16f;
        P.body = V(-4.0f, 1.0f);
        P.head = -0.15f;
        P.handN = V(-14.0f, 44.0f);
        P.handF = V(20.0f, 40.0f);
        P.glow = 1.0f;
        break;
    case PoseKind::Guard:
        // 両腕を胸の前で組んで守る
        P.torso = 0.06f;
        P.body = V(0.0f, 4.0f);
        P.handN = V(52.0f, 16.0f);
        P.handF = V(14.0f, 22.0f);
        P.glow = 0.9f;
        P.angry = true;
        break;
    case PoseKind::Jump:
        P.handN = V(-10.0f, -20.0f);
        P.handF = V(10.0f, -24.0f);
        P.liftN = 14.0f;
        P.liftF = 8.0f;
        break;
    case PoseKind::Fall:
        P.handN = V(-20.0f, 30.0f);
        P.handF = V(24.0f, 28.0f);
        P.liftN = 4.0f;
        P.liftF = 6.0f;
        break;
    default:
        break;
    }
    return P;
}

unsigned int Hash(unsigned int x)
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

} // namespace

void DrawGolemRig(const Rect& rect, int facing, PoseKind pose, float phase, const ActorArt& art, int alpha, float flash)
{
    const GLook L = MakeGLook(art);
    const float s = rect.Height() / kBaseHeight;
    if (s <= 0.0f) return;
    const float aspect = rect.Width() / rect.Height();
    const float sx = s * math::Clamp(aspect / 0.64f, 0.85f, 1.2f);
    const float density = DensityFor(std::max(s, sx));
    const std::string key = GKey(L, density);
    const PartSet& set = *CachedSet(key, [&]() { return BuildGolem(L, density); });

    const bool dead = (pose == PoseKind::Dead);
    const GPose P = MakeGPose(dead ? PoseKind::Idle : pose, dead ? 0.0f : phase);
    const Xf world = Translate(rect.CenterX(), rect.bottom) * Scale(facing >= 0 ? sx : -sx, s);
    Scene scene(set, world, key);

    // 骨
    const Vec2 waist = V(P.body.x, kWaistY + P.body.y);
    const Xf pelvis = At(waist, P.torso * 0.3f);
    const Xf torso = At(waist, P.torso);
    const Vec2 shoulderN = torso.Apply(kShoulderNear);
    const Vec2 shoulderF = torso.Apply(kShoulderFar);
    const Xf head = At(torso.Apply(kNeck), P.torso * 0.6f + P.head);
    auto solveArm = [&](const Vec2& sh, const Vec2& handOff) {
        Vec2 hand = ClampReach(sh, sh + handOff, kUpper + kFore - 0.5f);
        const Vec2 elbow = Joint(sh, hand, kUpper, kFore, -1.0f);
        return std::make_pair(elbow, hand);
    };
    const auto armN = solveArm(shoulderN, P.handN);
    const auto armF = solveArm(shoulderF, P.handF);
    struct Leg { Vec2 hip, knee, ankle; };
    auto solveLeg = [&](const Vec2& hipLocal, float footX, float lift) {
        Leg leg;
        leg.hip = pelvis.Apply(hipLocal);
        leg.ankle = ClampReach(leg.hip, V(footX, -kAnkle - lift), kThigh + kShin - 0.5f);
        leg.knee = Joint(leg.hip, leg.ankle, kThigh, kShin, 1.0f);
        return leg;
    };
    const Leg legN = solveLeg(kHipNear, P.footN, P.liftN);
    const Leg legF = solveLeg(kHipFar, P.footF, P.liftF);
    auto limb = [](const Vec2& from, const Vec2& to) { return At(from, AngleOfDown(to - from)); };

    // 倒れたとき：部品ごとに少しずつ遅れて地面へ崩れ落ちる
    const float t = dead ? math::Clamp(phase, 0.0f, 1.0f) : 0.0f;
    int piece = 0;
    auto crumble = [&](const Xf& xf) {
        if (!dead) return xf;
        const unsigned int h = Hash(static_cast<unsigned int>(piece++) * 2654435761u + 17u);
        const float r0 = static_cast<float>(h & 0xffu) / 255.0f - 0.5f;
        const float r1 = static_cast<float>((h >> 8) & 0xffu) / 255.0f - 0.5f;
        const float e = Ease((t - 0.04f * static_cast<float>(piece % 8)) / 0.55f);
        const Vec2 piv = xf.Apply(V(0.0f, 0.0f));
        const float rest = -6.0f - std::fabs(r1) * 10.0f;
        const Vec2 off(r0 * 40.0f * e, (rest - piv.y) * e * e);
        return Translate(piv.x + off.x, piv.y + off.y) * Rotate(r1 * 2.2f * e) * Translate(-piv.x, -piv.y) * xf;
    };

    const float farShade = 0.72f;
    int g = 1;
    // 結晶のかけら（奥の半分）
    auto shards = [&](bool front) {
        if (!set.Has("shard") || dead) return;
        for (int i = 0; i < 5; ++i) {
            const float a = phase * kTwoPi * 0.5f + static_cast<float>(i) * (kTwoPi / 5.0f);
            const bool isFront = std::sin(a) > 0.0f;
            if (isFront != front) continue;
            const Vec2 c = torso.Apply(V(std::cos(a) * 52.0f, -44.0f + std::sin(a) * 10.0f - static_cast<float>(i % 2) * 14.0f));
            scene.AddGlow("shard", At(c, a * 0.5f) * Scale(1.4f, 1.4f), L.glow, 70);
            scene.Add("shard", At(c, a * 0.5f), g++, isFront ? 1.0f : 0.7f);
        }
    };
    shards(false);

    // 奥の腕と脚
    scene.Add("upperarm", crumble(limb(shoulderF, armF.first)), g, farShade);
    scene.Add("forearm", crumble(limb(armF.first, armF.second)), g, farShade);
    scene.Add("fist", crumble(At(armF.second, AngleOfDown(armF.second - armF.first))), g, farShade);
    ++g;
    scene.Add("shoulder", crumble(At(shoulderF, P.torso)), g++, farShade);
    scene.Add("thigh", crumble(limb(legF.hip, legF.knee)), g, farShade);
    scene.Add("shin", crumble(limb(legF.knee, legF.ankle)), g, farShade);
    scene.Add("foot", crumble(At(legF.ankle, 0.0f)), g, farShade);
    ++g;
    // 手前の脚
    scene.Add("thigh", crumble(limb(legN.hip, legN.knee)), g);
    scene.Add("shin", crumble(limb(legN.knee, legN.ankle)), g);
    scene.Add("foot", crumble(At(legN.ankle, 0.0f)), g);
    ++g;
    scene.Bone("leg_near_thigh", legN.hip, legN.knee);
    scene.Bone("leg_near_shin", legN.knee, legN.ankle);
    // 腰・胴・頭
    scene.Add("pelvis", crumble(pelvis), g);
    scene.Add("torso", crumble(torso), g);
    ++g;
    scene.Add("head", crumble(head), g++);
    scene.Face(head.Apply(V(2.5f, -10.0f)), 15.0f);
    if (!dead) {
        const int glowA = math::ClampInt(static_cast<int>(200.0f * P.glow), 0, 255);
        scene.AddGlow("core_glow", torso * At(kCore, 0.0f) * Scale(1.0f + P.glow * 0.4f, 1.0f + P.glow * 0.4f), L.glow, glowA);
    }
    // 手前の腕
    scene.Add("upperarm", crumble(limb(shoulderN, armN.first)), g);
    scene.Add("forearm", crumble(limb(armN.first, armN.second)), g);
    scene.Add("fist", crumble(At(armN.second, AngleOfDown(armN.second - armN.first))), g);
    ++g;
    scene.Bone("arm_near_upper", shoulderN, armN.first);
    scene.Bone("arm_near_fore", armN.first, armN.second);
    scene.Add("shoulder", crumble(At(shoulderN, P.torso)), g++);
    shards(true);

    scene.Draw(alpha, flash, art.shade);

    if (P.angry && !dead) {
        const Vec2 eye = world.Apply(head.Apply(V(9.0f, -5.6f)));
        draw::Glow(eye.x, eye.y, 8.0f * s, L.glow, 160, 3);
    }
    if (dead && t < 0.9f) {
        const Vec2 c = world.Apply(V(0.0f, -10.0f));
        draw::Glow(c.x, c.y, 20.0f * s * (1.0f - t), L.glow, static_cast<int>(120.0f * (1.0f - t)), 3);
    }
}

} // namespace rig
} // namespace ecl

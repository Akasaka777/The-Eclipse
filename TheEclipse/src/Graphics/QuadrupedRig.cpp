//==============================================================================
// QuadrupedRig.cpp : 四足の獣と竜の 2D パーツアニメーション
//   背骨の中ほどで胴の前後を分けてしならせ、4 本の脚は足先の位置から関節の角度を解く
//   （前脚は肘が後ろ、後脚は膝が前・かかとが後ろへ曲がる）。首・頭・顎・耳・尾・翼は
//   それぞれの関節の支点で回す。
//
//   奥から：奥の翼 → 奥の脚 2 本 → 尾 → 胴と首 → 手前の後脚 → 手前の前脚 → たてがみ → 手前の翼 →
//          奥の耳 → 口の中・下顎・頭 → 手前の耳
//==============================================================================
#include "Graphics/QuadrupedModel.h"

#include "Common/MathUtil.h"
#include "Graphics/DrawUtil.h"
#include "Graphics/RigCommon.h"
#include "Graphics/RigKit.h"

#include <cmath>

namespace ecl {
namespace rig {

namespace quad {

Build MakeBuild(Kind kind)
{
    Build b;
    switch (kind) {
    case Kind::Wolf:
        b.mid = Vec2(0.0f, -92.0f);
        b.shoulder = Vec2(34.0f, 16.0f);
        b.hip = Vec2(-36.0f, 6.0f);
        b.neckBase = Vec2(44.0f, -20.0f);
        b.tailRoot = Vec2(-58.0f, -16.0f);
        b.upper = 34.0f; b.fore = 40.0f; b.wrist = 6.0f;
        b.thigh = 34.0f; b.shin = 34.0f; b.hock = 22.0f;
        b.neckLen = 28.0f; b.neckRest = -2.36f; b.neckR0 = 15.0f; b.neckR1 = 12.0f;
        b.jawHinge = Vec2(6.0f, 8.0f); b.earNear = Vec2(-2.0f, -13.0f); b.earFar = Vec2(5.0f, -14.5f);
        b.eye = Vec2(16.0f, -6.6f); b.mouth = Vec2(36.0f, 6.0f); b.jawOpen = 0.6f;
        b.tailSegs = 3; b.tailLen = 16.0f; b.tailRest = 0.95f; b.tailCurve = 0.3f;
        b.farOffset = 7.0f; b.belly = 38.0f; b.aspect = 0.87f; b.headScale = 1.18f;
        break;
    case Kind::Lizard:
        b.mid = Vec2(0.0f, -70.0f);
        b.shoulder = Vec2(36.0f, 10.0f);
        b.hip = Vec2(-34.0f, 8.0f);
        b.neckBase = Vec2(48.0f, -8.0f);
        b.tailRoot = Vec2(-58.0f, -2.0f);
        b.upper = 30.0f; b.fore = 30.0f; b.wrist = 5.0f;
        b.thigh = 30.0f; b.shin = 26.0f; b.hock = 12.0f;
        b.neckLen = 18.0f; b.neckRest = -2.13f; b.neckR0 = 13.0f; b.neckR1 = 11.0f;
        b.jawHinge = Vec2(2.0f, 6.0f); b.earNear = Vec2(-8.0f, -8.0f); b.earFar = Vec2(-4.0f, -9.0f);
        b.eye = Vec2(12.6f, -5.4f); b.mouth = Vec2(34.0f, 4.0f); b.jawOpen = 0.55f;
        b.tailSegs = 3; b.tailLen = 24.0f; b.tailRest = 1.32f; b.tailCurve = 0.05f;
        b.farOffset = 8.0f; b.belly = 24.0f; b.aspect = 0.83f;
        break;
    case Kind::Devourer:
        b.mid = Vec2(0.0f, -96.0f);
        b.shoulder = Vec2(36.0f, 14.0f);
        b.hip = Vec2(-34.0f, 8.0f);
        b.neckBase = Vec2(48.0f, -16.0f);
        b.tailRoot = Vec2(-54.0f, -10.0f);
        b.upper = 38.0f; b.fore = 42.0f; b.wrist = 6.0f;
        b.thigh = 34.0f; b.shin = 34.0f; b.hock = 22.0f;
        b.neckLen = 22.0f; b.neckRest = -2.21f; b.neckR0 = 17.0f; b.neckR1 = 14.0f;
        b.jawHinge = Vec2(4.0f, 8.0f); b.earNear = Vec2(2.0f, -17.0f); b.earFar = Vec2(13.0f, -16.5f);
        b.eye = Vec2(18.4f, -6.2f); b.mouth = Vec2(40.0f, 8.0f); b.jawOpen = 0.75f;
        b.tailSegs = 3; b.tailLen = 18.0f; b.tailRest = 0.9f; b.tailCurve = 0.35f;
        b.farOffset = 8.0f; b.belly = 36.0f; b.aspect = 0.87f;
        break;
    case Kind::Dragon:
        b.mid = Vec2(0.0f, -72.0f);
        b.shoulder = Vec2(30.0f, 12.0f);
        b.hip = Vec2(-30.0f, 8.0f);
        b.neckBase = Vec2(42.0f, -14.0f);
        b.tailRoot = Vec2(-50.0f, -4.0f);
        b.wingRoot = Vec2(8.0f, -24.0f);
        b.upper = 28.0f; b.fore = 30.0f; b.wrist = 6.0f;
        b.thigh = 28.0f; b.shin = 26.0f; b.hock = 18.0f;
        b.neckSegs = 3; b.neckLen = 15.0f; b.neckRest = -2.2f; b.neckCurve = 0.65f; b.neckR0 = 10.5f; b.neckR1 = 9.0f;
        b.jawHinge = Vec2(2.0f, 6.0f); b.earNear = Vec2(-5.0f, -9.0f); b.earFar = Vec2(-1.0f, -10.5f);
        b.eye = Vec2(12.0f, -5.6f); b.mouth = Vec2(34.0f, 4.0f); b.jawOpen = 0.6f;
        b.tailSegs = 4; b.tailLen = 17.0f; b.tailRest = 1.2f; b.tailCurve = 0.12f;
        b.farOffset = 6.0f; b.belly = 30.0f; b.aspect = 0.62f;
        break;
    }
    return b;
}

Look MakeLook(const ActorArt& art, Kind kind)
{
    Look L;
    L.kind = kind;
    L.b = MakeBuild(kind);
    L.seed = 7u + static_cast<unsigned int>(kind) * 13u;
    const ColorRGB& main = art.main;
    const ColorRGB& accent = art.accent;
    switch (kind) {
    case Kind::Wolf:
        L.hide = main.Scaled(1.12f);
        L.dark = main.Scaled(0.6f);
        L.belly = ColorRGB::Lerp(main, accent, 0.55f);
        L.claw = ColorRGB(74, 66, 62);
        L.eye = art.trim;
        L.glow = art.trim;
        L.horn = accent;
        L.mouth = ColorRGB(92, 24, 34);
        break;
    case Kind::Lizard:
        L.hide = main.Scaled(1.3f);
        L.dark = main.Scaled(0.7f);
        L.belly = ColorRGB::Lerp(main, accent, 0.4f).Scaled(0.9f);
        L.claw = ColorRGB(64, 52, 50);
        L.eye = ColorRGB::Lerp(art.trim, ColorRGB(255, 228, 120), 0.55f);
        L.glow = accent;
        L.horn = ColorRGB::Lerp(main.Scaled(1.6f), ColorRGB(96, 84, 80), 0.5f);
        L.mouth = ColorRGB(120, 36, 20);
        break;
    case Kind::Devourer:
        L.hide = main.Scaled(1.15f);
        L.dark = main.Scaled(0.6f);
        L.belly = ColorRGB::Lerp(main, accent, 0.3f);
        L.claw = ColorRGB::Lerp(accent, ColorRGB(40, 30, 40), 0.35f);
        L.eye = art.trim;
        L.glow = art.trim;
        L.horn = ColorRGB::Lerp(accent, main, 0.3f);
        L.mouth = ColorRGB(30, 10, 30);
        break;
    case Kind::Dragon:
        L.hide = main;
        L.dark = main.Scaled(0.6f);
        L.belly = ColorRGB::Lerp(accent, main, 0.35f);
        L.horn = ColorRGB::Lerp(accent, ColorRGB(240, 230, 210), 0.5f);
        L.claw = L.horn.Scaled(0.85f);
        L.membrane = ColorRGB::Lerp(main.Scaled(0.75f), art.trim, 0.25f);
        L.eye = ColorRGB::Lerp(accent, art.trim, 0.35f);
        L.glow = art.trim;
        L.mouth = ColorRGB(60, 14, 10);
        break;
    }
    return L;
}

} // namespace quad

namespace {

using namespace quad;
using namespace kit;

constexpr float kTwoPi = 6.2831853f;
constexpr float kFarShade = 0.7f;   // 奥の脚・翼の明るさ

// 脚の番号：0 前・手前 / 1 前・奥 / 2 後ろ・手前 / 3 後ろ・奥
struct QPose
{
    Vec2  body;            // 背骨の中ほどのずれ
    float pitch = 0.0f;    // 体の傾き（+ で前のめり）
    float flex = 0.0f;     // 背骨のしなり（+ で胴の前が下がる）
    float neck = 0.0f;     // 首（+ で頭が下がる）
    float head = 0.0f;     // 頭（+ で鼻先が下がる）
    float jaw = 0.0f;      // 口の開き（0〜1）
    float ears = 0.0f;     // 耳を伏せる（0〜1）
    float tail = 0.0f;     // 尾（- で上がる）
    float tailWave = 0.08f;
    float tailSpeed = 1.0f;
    float wing = -0.55f;   // 翼の腕の角度（上向きが 0、- で後ろへ）
    float wingFold = -0.5f;
    Vec2  foot[4];
    float lift[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    bool  angry = false;
    bool  breath = false;  // 口から光（炎）
};

QPose MakeQPose(const Look& L, PoseKind pose, float phase)
{
    const Build& b = L.b;
    QPose P;
    const Vec2 shoulderR = b.mid + b.shoulder;
    const Vec2 hipR = b.mid + b.hip;
    const Vec2 restF(shoulderR.x + 2.0f, 0.0f);
    const Vec2 restR(hipR.x + 4.0f, 0.0f);
    const Vec2 rest[4] = { restF, restF + Vec2(b.farOffset, 0.0f), restR, restR + Vec2(b.farOffset, 0.0f) };
    for (int i = 0; i < 4; ++i) P.foot[i] = rest[i];
    const float w = std::sin(phase * kTwoPi);
    const float scale = b.upper / 34.0f;   // 歩幅は脚の長さに合わせる

    // 歩き・走り：足は前で着き、体の下を後ろへ送ってから、上げて前へ戻す
    auto gait = [&](const float offsets[4], float stride, float liftAmt) {
        for (int i = 0; i < 4; ++i) {
            const float u = phase + offsets[i];
            const float a = (u - std::floor(u)) * kTwoPi;
            P.foot[i].x = rest[i].x + stride * scale * std::cos(a);
            P.lift[i] = liftAmt * scale * std::max(0.0f, -std::sin(a));
        }
    };

    switch (pose) {
    case PoseKind::Idle:
        P.body.y = w * 0.8f;
        P.neck = std::sin(phase * kTwoPi + 0.6f) * 0.03f;
        P.wing = -0.55f + w * 0.06f;
        break;
    case PoseKind::Walk: {
        const float off[4] = { 0.0f, 0.5f, 0.5f, 0.0f };
        gait(off, 11.0f, 7.0f);
        P.body.y = -std::fabs(std::sin(phase * kTwoPi * 2.0f)) * 1.2f;
        P.neck = std::sin(phase * kTwoPi * 2.0f) * 0.04f;
        P.tailWave = 0.14f;
        P.tailSpeed = 2.0f;
        P.wing = -0.6f + w * 0.1f;
        break;
    }
    case PoseKind::Run: {
        const float off[4] = { 0.5f, 0.6f, 0.0f, 0.1f };
        gait(off, 20.0f, 13.0f);
        P.flex = 0.09f * w;
        P.body.y = -3.0f * std::sin(phase * kTwoPi + 0.8f) - 1.5f;
        P.pitch = 0.04f * std::sin(phase * kTwoPi + 1.2f);
        P.neck = -0.06f + 0.07f * std::sin(phase * kTwoPi + 2.0f);
        P.tail = -0.25f;
        P.tailWave = 0.12f;
        P.tailSpeed = 1.0f;
        P.ears = 0.4f;
        P.wing = -0.9f + 0.7f * w;
        P.wingFold = -0.3f - 0.35f * w;
        break;
    }
    case PoseKind::Attack:
    case PoseKind::Skill: {
        const bool skill = (pose == PoseKind::Skill);
        const float p = math::Clamp(phase, 0.0f, 1.0f);
        P.angry = true;
        P.ears = 1.0f;
        P.tail = -0.3f;
        if (p < 0.36f) {
            // 身を低くして溜める
            const float k = Ease(p / 0.36f);
            P.body = Vec2(-8.0f * k, 6.0f * k);
            P.neck = (skill ? -0.35f : 0.3f) * k;
            P.head = (skill ? -0.25f : 0.1f) * k;
            P.jaw = (skill ? 0.5f : 0.25f) * k;
            P.wing = MixF(-0.55f, -0.05f, k);
            P.wingFold = MixF(-0.5f, -0.1f, k);
            for (int i = 0; i < 2; ++i) P.foot[i].x -= 3.0f * k;
        } else {
            // 前へ飛び込んで噛みつき、戻る（技は口を開いたまま吠える・吐く）
            const float s = (p - 0.36f) / 0.64f;
            const float thrust = Ease(s / 0.3f);
            const float ret = Ease((s - 0.45f) / 0.55f);
            const float lunge = thrust * (1.0f - ret);
            P.body = Vec2(MixF(MixF(-8.0f, 24.0f, thrust), 0.0f, ret), MixF(MixF(6.0f, -2.0f, thrust), 0.0f, ret));
            if (skill) {
                P.neck = MixF(MixF(-0.35f, 0.1f, thrust), 0.0f, ret);
                P.head = MixF(MixF(-0.25f, 0.05f, thrust), 0.0f, ret);
                P.jaw = MixF(1.0f, 0.0f, ret);
                P.breath = s < 0.7f;
            } else {
                P.neck = MixF(MixF(0.3f, -0.05f, thrust), 0.0f, ret);
                P.head = MixF(0.1f, 0.0f, thrust);
                if (s < 0.22f) P.jaw = MixF(0.25f, 1.0f, Ease(s / 0.22f));
                else if (s < 0.34f) P.jaw = MixF(1.0f, 0.05f, Ease((s - 0.22f) / 0.12f));
                else P.jaw = 0.05f * (1.0f - ret);
                P.breath = (L.kind == Kind::Dragon || L.kind == Kind::Devourer) && s < 0.3f;
            }
            P.wing = MixF(MixF(-0.05f, -1.4f, thrust), -0.55f, ret);
            P.wingFold = MixF(MixF(-0.1f, -0.4f, thrust), -0.5f, ret);
            const float step = std::sin(math::kPi * math::Clamp(s / 0.4f, 0.0f, 1.0f));
            for (int i = 0; i < 2; ++i) {
                P.foot[i].x += 20.0f * scale * lunge;
                P.lift[i] = 8.0f * scale * step * (1.0f - ret);
            }
            for (int i = 2; i < 4; ++i) P.foot[i].x += 6.0f * scale * lunge;
        }
        break;
    }
    case PoseKind::Hurt:
        P.body = Vec2(-5.0f, 1.0f);
        P.pitch = -0.08f;
        P.neck = -0.25f;
        P.head = -0.15f;
        P.jaw = 0.45f;
        P.ears = 1.0f;
        P.tail = 0.35f;
        P.wing = -1.2f;
        P.wingFold = -0.2f;
        for (int i = 0; i < 2; ++i) P.foot[i].x -= 3.0f;
        break;
    case PoseKind::Guard:
        P.body = Vec2(-2.0f, 8.0f + w * 0.6f);
        P.neck = 0.25f;
        P.head = 0.08f;
        P.jaw = 0.3f;
        P.ears = 1.0f;
        P.tail = -0.1f;
        P.angry = true;
        P.wing = -0.15f;
        P.wingFold = -0.05f;
        for (int i = 0; i < 2; ++i) P.foot[i].x += 4.0f;
        break;
    case PoseKind::Jump:
        P.pitch = -0.15f;
        P.tail = -0.2f;
        P.wing = -0.1f;
        P.wingFold = -0.2f;
        for (int i = 0; i < 2; ++i) { P.foot[i].x += 4.0f; P.lift[i] = 24.0f * scale; }
        for (int i = 2; i < 4; ++i) { P.foot[i].x -= 10.0f; P.lift[i] = 14.0f * scale; }
        break;
    case PoseKind::Fall:
        P.pitch = 0.08f;
        P.tail = -0.35f;
        P.wing = -1.3f;
        P.wingFold = -0.4f;
        for (int i = 0; i < 2; ++i) { P.foot[i].x += 10.0f; P.lift[i] = 4.0f; }
        for (int i = 2; i < 4; ++i) { P.foot[i].x -= 6.0f; P.lift[i] = 8.0f; }
        break;
    case PoseKind::Dead: {
        // 腹を地につけて倒れ、脚を前後に投げ出す
        const float t = Ease(phase * 1.25f);
        P.body.y = (-b.belly - 2.0f - b.mid.y) * t;
        P.pitch = 0.05f * t;
        P.neck = 0.8f * t;
        P.head = 0.3f * t;
        P.jaw = 0.25f * t;
        P.ears = t;
        P.tail = (1.45f - b.tailRest) * t;
        P.tailWave = 0.0f;
        P.wing = MixF(-0.55f, -1.75f, t);
        P.wingFold = MixF(-0.5f, -0.15f, t);
        const float lowY = b.mid.y + P.body.y;
        const float fx = shoulderR.x + (b.upper + b.fore) * 0.72f;
        const float rx = hipR.x - (b.thigh + b.shin) * 0.75f;
        for (int i = 0; i < 4; ++i) {
            const bool frontLeg = (i < 2);
            const float x = frontLeg ? fx + static_cast<float>(i) * 6.0f : rx + static_cast<float>(i - 2) * 6.0f;
            P.foot[i] = Mix(rest[i], Vec2(x, 0.0f), t);
            P.lift[i] = MixF(0.0f, std::max(0.0f, -lowY - b.belly - (frontLeg ? 6.0f : 2.0f)), t) * 0.3f;
        }
        break;
    }
    default:
        break;
    }
    return P;
}

void DrawQuadruped(const Rect& rect, int facing, PoseKind pose, float phase, const ActorArt& art, int alpha, float flash,
                   Kind kind)
{
    const Look L = MakeLook(art, kind);
    const Build& b = L.b;
    const float s = rect.Height() / kBaseHeight;
    if (s <= 0.0f) return;
    // 当たり判定の縦横比に合わせて、横だけ少し伸び縮みさせる
    const float aspect = rect.Width() / rect.Height();
    const float sx = s * math::Clamp(aspect / b.aspect, 0.85f, 1.25f);
    const float density = DensityFor(std::max(s, sx));
    const std::string key = quad::KeyOf(L, density);
    const PartSet& set = *CachedSet(key, [&]() { return quad::BuildParts(L, density); });

    const QPose P = MakeQPose(L, pose, phase);
    const Xf world = Translate(rect.CenterX(), rect.bottom) * Scale(facing >= 0 ? sx : -sx, s);
    Scene scene(set, world, key);

    //--------------------------------------------------------------------------
    // 骨
    //--------------------------------------------------------------------------
    const Xf body = At(b.mid + P.body, P.pitch);
    const Xf front = body * Rotate(P.flex);
    const Xf rear = body * Rotate(-P.flex);
    const Vec2 farShift(b.farOffset * 0.6f, -2.0f);
    const Vec2 shoulder[2] = { front.Apply(b.shoulder), front.Apply(b.shoulder + farShift) };
    const Vec2 hip[2] = { rear.Apply(b.hip), rear.Apply(b.hip + farShift) };

    struct FrontLeg { Vec2 root, elbow, wrist; float pawA; };
    struct RearLeg { Vec2 root, knee, ankle, paw; float pawA; };
    auto solveFront = [&](int i) {
        FrontLeg leg;
        leg.root = shoulder[i];
        Vec2 wrist = P.foot[i] + Vec2(0.0f, -b.wrist - P.lift[i]);
        wrist = ClampReach(leg.root, wrist, b.upper + b.fore - 0.5f);
        leg.wrist = wrist;
        leg.elbow = Joint(leg.root, wrist, b.upper, b.fore, -1.0f);
        leg.pawA = (P.lift[i] > 1.0f) ? math::MinF(0.6f, P.lift[i] * 0.05f) : 0.0f;
        return leg;
    };
    auto solveRear = [&](int i) {
        RearLeg leg;
        leg.root = hip[i - 2];
        const float hockA = -0.3f - math::MinF(0.4f, P.lift[i] * 0.03f);
        const Vec2 paw = P.foot[i] + Vec2(0.0f, -b.wrist - P.lift[i]);
        Vec2 ankle = paw - DirOf(hockA) * b.hock;
        ankle = ClampReach(leg.root, ankle, b.thigh + b.shin - 0.5f);
        leg.ankle = ankle;
        leg.paw = ankle + DirOf(hockA) * b.hock;
        leg.knee = Joint(leg.root, ankle, b.thigh, b.shin, 1.0f);
        leg.pawA = (P.lift[i] > 1.0f) ? math::MinF(0.6f, P.lift[i] * 0.05f) : 0.0f;
        return leg;
    };
    auto limb = [](const Vec2& from, const Vec2& to) { return At(from, AngleOfDown(to - from)); };

    int g = 1;
    // own = true なら脚だけの組（縁取りで胴と分ける）、false なら直前の組（胴）に混ぜる
    auto addFront = [&](const FrontLeg& leg, float bright, const char* tag, bool own) {
        if (own) ++g;
        scene.Add("upper", limb(leg.root, leg.elbow), g, bright);
        scene.Add("fore", limb(leg.elbow, leg.wrist), g, bright);
        scene.Add("paw", At(leg.wrist, leg.pawA), g, bright);
        scene.Bone((std::string(tag) + "_upper").c_str(), leg.root, leg.elbow);
        scene.Bone((std::string(tag) + "_fore").c_str(), leg.elbow, leg.wrist);
    };
    auto addRear = [&](const RearLeg& leg, float bright, const char* tag, bool own) {
        if (own) ++g;
        scene.Add("thigh", limb(leg.root, leg.knee), g, bright);
        scene.Add("shin", limb(leg.knee, leg.ankle), g, bright);
        scene.Add("hock", limb(leg.ankle, leg.paw), g, bright);
        scene.Add("paw", At(leg.paw, leg.pawA), g, bright);
        scene.Bone((std::string(tag) + "_thigh").c_str(), leg.root, leg.knee);
        scene.Bone((std::string(tag) + "_shin").c_str(), leg.knee, leg.ankle);
        scene.Bone((std::string(tag) + "_hock").c_str(), leg.ankle, leg.paw);
    };
    auto addWing = [&](const Vec2& root, float a1, float a2, float bright) {
        ++g;
        const Xf inner = At(root, a1);
        scene.Add("wing_in", inner, g, bright);
        scene.Add("wing_out", inner * At(Vec2(0.0f, -34.0f), a2 - a1), g, bright);
    };

    // 奥の翼
    const bool winged = set.Has("wing_in");
    const Vec2 wingRoot = winged ? front.Apply(b.wingRoot) : Vec2();
    if (winged) addWing(wingRoot + Vec2(5.0f, -3.0f), P.wing + 0.12f, P.wing + 0.12f + P.wingFold, kFarShade * 0.9f);

    // 奥の脚
    addFront(solveFront(1), kFarShade, "leg_ff", true);
    addRear(solveRear(3), kFarShade, "leg_rf", true);

    // 尾
    {
        ++g;
        Vec2 root = rear.Apply(b.tailRoot);
        float a = b.tailRest + P.pitch - P.flex + P.tail;
        static const char* const kTail[] = { "tail0", "tail1", "tail2", "tail3" };
        for (int i = 0; i < b.tailSegs && i < 4; ++i) {
            if (i > 0) a += b.tailCurve;
            const float wave = P.tailWave * std::sin(phase * kTwoPi * P.tailSpeed - static_cast<float>(i) * 0.9f)
                             * (0.6f + 0.4f * static_cast<float>(i));
            a += wave;
            scene.Add(kTail[i], At(root, a), g);
            root = root + DirOf(a) * b.tailLen;
        }
    }

    // 胴と首（同じ組にして、継ぎ目に線を出さない）
    ++g;
    scene.Add("torso_r", rear, g);
    scene.Add("torso_f", front, g);
    Vec2 neckP = front.Apply(b.neckBase);
    const float neckA0 = b.neckRest + P.pitch + P.flex;
    const float curve[3] = { 0.0f, -b.neckCurve, -b.neckCurve * 0.45f };
    for (int i = 0; i < b.neckSegs && i < 3; ++i) {
        const float a = neckA0 + P.neck * (1.0f + 0.3f * static_cast<float>(i)) + curve[i]
                      + std::sin(phase * kTwoPi + static_cast<float>(i)) * 0.02f;
        const float taper = 1.0f - 0.08f * static_cast<float>(i);
        scene.Add("neck", At(neckP, a) * Scale(taper, 1.0f), g);
        const Vec2 next = neckP + DirOf(a) * b.neckLen;
        scene.Bone("neck", neckP, next);
        neckP = next;
    }
    scene.Bone("spine", rear.Apply(Vec2(-30.0f, 0.0f)), front.Apply(Vec2(30.0f, 0.0f)));

    // 手前の脚：胴と同じ組（付け根は胴に溶け込み、胴から下だけが縁取られる）
    addRear(solveRear(2), 1.0f, "leg_rn", false);
    addFront(solveFront(0), 1.0f, "leg_fn", false);

    // たてがみ・骨の襟
    if (set.Has("mane")) scene.Add("mane", At(front.Apply(b.neckBase), P.pitch + P.flex + P.neck * 0.35f), ++g);

    // 手前の翼
    if (winged) addWing(wingRoot, P.wing, P.wing + P.wingFold, 1.0f);

    // 頭
    const float headA = P.pitch + P.head + P.neck * 0.25f;
    const Xf head = At(neckP, headA) * Scale(b.headScale, b.headScale);
    scene.Face(head.Apply(Vec2(b.mouth.x * 0.35f, -3.0f)), b.mouth.x * 0.45f * b.headScale);
    const bool ears = set.Has("ear");
    const float earA = (L.kind == Kind::Wolf) ? -0.12f - P.ears * 0.9f : 0.0f;
    if (ears) scene.Add("ear", head * At(b.earFar, earA - 0.12f), ++g, 0.75f);
    const float jawA = P.jaw * b.jawOpen;
    ++g;
    if (P.jaw > 0.04f) scene.Add("mouth", head * At(b.jawHinge, jawA * 0.5f) * Scale(1.0f, P.jaw), g);
    scene.Add("jaw", head * At(b.jawHinge, jawA), g);
    scene.Add("head", head, g);
    if (ears) scene.Add("ear", head * At(b.earNear, earA), ++g);

    scene.Draw(alpha, flash, art.shade);

    // 怒ると目が光る・口から炎（光）がこぼれる
    const float px = rect.Height() / kBaseHeight;
    if (P.angry && pose != PoseKind::Dead) {
        const Vec2 eye = world.Apply(head.Apply(b.eye));
        draw::Glow(eye.x, eye.y, 7.0f * px, L.glow, 150, 3);
    }
    if (P.breath) {
        const Vec2 mouth = world.Apply(head.Apply(b.mouth));
        draw::Glow(mouth.x, mouth.y, (12.0f + 10.0f * P.jaw) * px, L.glow, 190, 4);
    }
}

} // namespace

void DrawBeastRig(const Rect& rect, int facing, PoseKind pose, float phase, const ActorArt& art, int alpha, float flash)
{
    Kind kind = Kind::Wolf;
    if (art.look == kLookLizard) kind = Kind::Lizard;
    else if (art.look == kLookDevourer) kind = Kind::Devourer;
    DrawQuadruped(rect, facing, pose, phase, art, alpha, flash, kind);
}

void DrawDragonRig(const Rect& rect, int facing, PoseKind pose, float phase, const ActorArt& art, int alpha, float flash)
{
    DrawQuadruped(rect, facing, pose, phase, art, alpha, flash, Kind::Dragon);
}

} // namespace rig
} // namespace ecl

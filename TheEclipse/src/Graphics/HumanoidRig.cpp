//==============================================================================
// HumanoidRig.cpp : 人型の 2D パーツアニメーション（姿勢と描く順番）
//   骨の位置を決め（膝と肘は 2 本の骨の IK）、部品を関節の支点で回して奥から順に重ねる。
//
//   描く順番（奥 → 手前）
//     マント / 翼 → 後ろ髪 → 尾 → 奥の腕（盾・左手の武器）→ 奥の脚 → コートの後ろ身頃 → 奥の前身頃
//     → 手前の脚 →（後ろへ振った武器）→ 胴 → 腰 → 手前の前身頃 → 頭・顔・前髪・額当て
//     →（構えた盾）→ 手前の腕 → 肩当て → 武器 → 武器を握る拳
//   ・盾はふだん体の奥（胴に半分隠れる）、ガード中は体の前へ出す。
//   ・武器を背中側へ振りかぶったときは、刀身が胴と頭の後ろを通る。
//==============================================================================
#include "Graphics/HumanoidModel.h"

#include "Common/MathUtil.h"
#include "Game/WeaponMotion.h"
#include "Graphics/DrawUtil.h"
#include "Graphics/RigCommon.h"
#include "Graphics/Skins.h"

#include <cmath>

namespace ecl {
namespace rig {
namespace hum {

namespace {
constexpr float kTwoPi = 6.28318530718f;
} // namespace

Look MakeLook(const ActorArt& art)
{
    Look L;
    L.weapon = art.hasWeapon;
    L.shield = art.hasShield;
    L.offhand = art.hasWeapon && art.hasOffHandWeapon;
    L.weaponType = art.weapon;
    L.weaponLen = WeaponLength(art.weapon);
    L.weaponMetal = art.accent;
    L.weaponTrim = art.trim;
    L.trim = art.trim;
    L.glow = art.trim;
    L.accent = art.accent;
    L.coat = art.main;
    L.leather = ColorRGB(96, 66, 46);
    L.boots = ColorRGB(70, 50, 38);
    L.skin = ColorRGB(240, 206, 182);
    L.hair = ColorRGB(60, 46, 40);
    L.eye = art.trim;
    L.inner = ColorRGB(230, 230, 224);
    L.pants = ColorRGB(52, 54, 66);
    L.armor = ColorRGB(190, 198, 212);
    L.cape = art.trim.Scaled(0.45f);
    L.lining = art.trim.Scaled(0.7f);
    L.fur = art.main;
    L.seed = static_cast<unsigned int>(art.main.r * 7 + art.main.g * 13 + art.main.b * 17 + art.trim.r * 3) + 1u;

    if (art.skin >= 0) {
        const SkinDef& s = SkinAt(art.skin);
        L.kind = Kind::Hero;
        L.hair = s.hair;
        L.skin = s.skin;
        L.eye = s.eye;
        L.coat = s.weaponTint ? art.main : s.coat;
        L.trim = s.trim;
        L.inner = s.inner;
        L.pants = s.pants;
        L.leather = s.leather;
        L.boots = s.leather.Scaled(0.8f);
        L.armor = s.metal;
        L.hairStyle = static_cast<int>(s.hairStyle);
        L.brocade = (s.fabric == CoatFabric::Brocade);
        switch (s.fabric) {
        case CoatFabric::Leather: L.coatTex = Tex::Leather; break;
        case CoatFabric::Scale:   L.coatTex = Tex::Scale; break;
        default:                  L.coatTex = Tex::Cloth; break;
        }
        L.gear = art.gear;
        L.seed = 7u + static_cast<unsigned int>(art.skin) * 31u;
        return L;
    }

    switch (art.style) {
    case ArtStyle::Imp:
        L.kind = Kind::Imp;
        L.skin = ColorRGB::Lerp(art.main, art.accent, 0.35f);
        L.coat = art.main;
        L.leather = ColorRGB(110, 84, 60);
        L.headScale = 1.3f;
        break;
    case ArtStyle::Knight:
        L.kind = Kind::Knight;
        L.armor = ColorRGB::Lerp(art.accent.Scaled(0.8f), art.main, 0.25f);
        L.gear = kGearAll;
        break;
    case ArtStyle::Sovereign:
        L.kind = Kind::Sovereign;
        L.armor = ColorRGB::Lerp(art.main.Scaled(1.9f), art.accent, 0.22f);
        L.cape = ColorRGB(96, 20, 46);
        L.lining = art.trim.Scaled(0.55f);
        L.gear = kGearAll;
        break;
    default:
        // 人型の敵はコボルド（犬頭の兵士）
        L.kind = Kind::Kobold;
        L.fur = art.main;
        L.leather = ColorRGB::Lerp(art.main.Scaled(0.7f), ColorRGB(90, 64, 44), 0.5f);
        L.armor = ColorRGB::Lerp(art.accent.Scaled(0.7f), ColorRGB(120, 120, 130), 0.5f);
        L.weaponMetal = art.accent.Scaled(0.85f);
        break;
    }
    return L;
}

std::string KeyOf(const Look& L, float density)
{
    std::string key = "hum";
    key += static_cast<char>('0' + static_cast<int>(L.kind));
    for (const ColorRGB& c : { L.skin, L.hair, L.eye, L.coat, L.trim, L.inner, L.pants, L.leather, L.boots, L.armor,
                               L.cape, L.lining, L.fur, L.glow, L.accent, L.weaponMetal, L.weaponTrim }) {
        AppendKey(key, c);
    }
    key += static_cast<char>('a' + static_cast<int>(L.coatTex));
    key += L.brocade ? 'b' : '-';
    key += static_cast<char>('0' + L.hairStyle);
    key += static_cast<char>('A' + static_cast<int>(L.gear & 31u));
    key += L.weapon ? 'w' : '-';
    key += L.shield ? 's' : '-';
    key += L.offhand ? 'o' : '-';
    key += static_cast<char>('0' + static_cast<int>(L.weaponType));
    key += DensityKey(density);
    return key;
}

} // namespace hum

namespace {

using namespace hum;

//------------------------------------------------------------------------------
// 姿勢のパラメータ（リグ単位・右向き）
//------------------------------------------------------------------------------
struct Pose
{
    float lean = 0.0f;     // 上体の前傾（肩が前へ出る量）
    float crouch = 0.0f;   // 沈み込み
    float footN = 6.0f;    // 手前の足首の x
    float footF = -7.0f;   // 奥の足首の x
    float liftN = 0.0f;    // 足を上げる量
    float liftF = 0.0f;
    float headTilt = 0.0f;
    float hair = 0.0f;     // 髪・裾のなびき（正で後ろへ）
    float cape = 0.06f;    // マントの角度（正で後ろへ）
    float armN = 0.12f;    // 空いた手の振り（正で前へ）
    float armF = 0.08f;
    int   face = kFaceNormal;
    bool  guard = false;
    float dead = -1.0f;    // 倒れる進み具合（0〜1。負なら倒れていない）
};

float RestingWeaponDeg(PoseKind pose, float phase, WeaponType weapon)
{
    // 長い槍は穂先を上に立てて持つ（下に向けると地面に刺さって見える）
    if (weapon == WeaponType::Spear) {
        switch (pose) {
        case PoseKind::Idle:  return -64.0f + std::sin(phase * kTwoPi) * 3.0f;
        case PoseKind::Walk:  return -60.0f + std::sin(phase * kTwoPi) * 6.0f;
        case PoseKind::Run:   return 14.0f + std::sin(phase * kTwoPi) * 6.0f;
        case PoseKind::Jump:  return -40.0f;
        case PoseKind::Fall:  return -30.0f;
        case PoseKind::Dash:  return 8.0f;
        case PoseKind::Guard: return -52.0f;
        case PoseKind::Hurt:  return -100.0f;
        case PoseKind::Dead:  return 80.0f;    // 倒れたら体に沿って寝かせる
        default:              return -64.0f;
        }
    }
    switch (pose) {
    case PoseKind::Idle:  return 70.0f + std::sin(phase * kTwoPi) * 4.0f;
    case PoseKind::Walk:  return 65.0f + std::sin(phase * kTwoPi) * 12.0f;
    case PoseKind::Run:   return 55.0f + std::sin(phase * kTwoPi) * 18.0f;
    case PoseKind::Jump:  return 35.0f;
    case PoseKind::Fall:  return 50.0f;
    case PoseKind::Dash:  return 95.0f;
    case PoseKind::Guard: return 80.0f;
    case PoseKind::Hurt:  return 110.0f;
    case PoseKind::Dead:  return 95.0f;
    default:              return 70.0f;
    }
}

// 槍を立てて持つときの手の位置（肩から）
Vec2 SpearRestHand(PoseKind pose, float phase)
{
    const float w = std::sin(phase * kTwoPi);
    switch (pose) {
    case PoseKind::Idle:  return Vec2(13.0f, 27.0f + w * 0.6f);
    case PoseKind::Walk:  return Vec2(12.0f + w * 2.0f, 27.0f);
    case PoseKind::Run:   return Vec2(6.0f + w * 3.0f, 31.0f);
    case PoseKind::Jump:  return Vec2(15.0f, 21.0f);
    case PoseKind::Fall:  return Vec2(16.0f, 19.0f);
    case PoseKind::Dash:  return Vec2(4.0f, 32.0f);
    case PoseKind::Guard: return Vec2(18.0f, 22.0f);
    case PoseKind::Hurt:  return Vec2(-3.0f, 28.0f);
    default:              return Vec2(10.0f, 29.0f);
    }
}

WeaponSwing SampleSwing(PoseKind pose, float phase, WeaponType weapon, int variant)
{
    WeaponSwing swing;
    if (pose == PoseKind::Attack || pose == PoseKind::Skill) {
        swing = (pose == PoseKind::Attack) ? SampleComboSwing(weapon, variant, phase)
                                           : SampleSkillSwing(weapon, variant, phase);
        // 槍は立てた構えから振り始めるので、出だしだけ構えの角度からつなぐ
        if (weapon == WeaponType::Spear && phase < 0.12f) {
            const float t = phase / 0.12f;
            swing.angleDeg = math::Lerp(RestingWeaponDeg(PoseKind::Idle, 0.0f, weapon), swing.angleDeg, t * t * (3.0f - 2.0f * t));
        }
        return swing;
    }
    swing.angleDeg = RestingWeaponDeg(pose, phase, weapon);
    return swing;
}

Pose MakePose(PoseKind pose, float phase, const WeaponSwing& swing)
{
    Pose P;
    const float s = std::sin(phase * kTwoPi);
    const float c = std::cos(phase * kTwoPi);
    switch (pose) {
    case PoseKind::Idle:
        P.crouch = 0.6f + s * 1.2f;
        P.hair = s * 0.04f;
        P.cape = 0.06f + s * 0.03f;
        P.armF = 0.06f + s * 0.03f;
        if (phase > 0.47f && phase < 0.53f) P.face = kFaceBlink;
        break;
    case PoseKind::Walk:
        P.lean = 3.0f;
        P.footN = 1.0f + s * 18.0f;
        P.footF = -1.0f - s * 18.0f;
        P.liftN = math::MaxF(0.0f, c) * 7.0f;
        P.liftF = math::MaxF(0.0f, -c) * 7.0f;
        P.crouch = std::fabs(s) * 2.2f;
        P.armF = s * 0.35f;
        P.armN = 0.1f - s * 0.3f;
        P.hair = 0.12f + s * 0.04f;
        P.cape = 0.18f + s * 0.04f;
        if (phase > 0.47f && phase < 0.52f) P.face = kFaceBlink;
        break;
    case PoseKind::Run:
        P.lean = 11.0f;
        P.footN = 2.0f + s * 28.0f;
        P.footF = -2.0f - s * 28.0f;
        P.liftN = math::MaxF(0.0f, c) * 15.0f;
        P.liftF = math::MaxF(0.0f, -c) * 15.0f;
        P.crouch = 4.0f + std::fabs(s) * 3.0f;
        P.armF = s * 0.65f;
        P.armN = 0.1f - s * 0.55f;
        P.hair = 0.35f + s * 0.06f;
        P.cape = 0.45f + s * 0.06f;
        break;
    case PoseKind::Jump:
        P.lean = 4.0f;
        P.crouch = -2.0f;
        P.footN = 8.0f;
        P.liftN = 14.0f;
        P.footF = -7.0f;
        P.liftF = 6.0f;
        P.hair = -0.12f;
        P.cape = 0.22f;
        P.armF = 0.5f;
        break;
    case PoseKind::Fall:
        P.lean = 2.0f;
        P.footN = 6.0f;
        P.liftN = 3.0f;
        P.footF = -9.0f;
        P.liftF = 1.0f;
        P.hair = -0.25f;
        P.cape = -0.25f;
        P.armF = -0.6f;
        P.armN = -0.4f;
        break;
    case PoseKind::Dash:
        P.lean = 26.0f;
        P.crouch = 10.0f;
        P.footN = 18.0f;
        P.footF = -26.0f;
        P.liftF = 4.0f;
        P.hair = 0.6f;
        P.cape = 0.8f;
        P.armF = -0.8f;
        P.face = kFaceFierce;
        break;
    case PoseKind::Guard:
        P.crouch = 9.0f;
        P.lean = -3.0f;
        P.footN = 12.0f;
        P.footF = -14.0f;
        P.guard = true;
        P.face = kFaceFierce;
        P.cape = 0.1f;
        break;
    case PoseKind::Hurt:
        P.lean = -18.0f;
        P.crouch = 6.0f;
        P.footN = 4.0f;
        P.footF = -10.0f;
        P.headTilt = -0.3f;
        P.face = kFaceHurt;
        P.armF = -0.7f;
        P.armN = -0.5f;
        P.hair = 0.25f;
        P.cape = -0.1f;
        break;
    case PoseKind::Dead:
        P.dead = math::Clamp(phase, 0.0f, 1.0f);
        P.lean = -8.0f;
        P.footN = 6.0f;
        P.footF = -4.0f;
        P.face = kFaceBlink;
        P.armF = -0.9f;
        P.armN = -0.9f;
        P.headTilt = -0.2f;
        break;
    case PoseKind::Attack:
    case PoseKind::Skill: {
        P.lean = kBaseHeight * swing.lean;
        P.crouch = kBaseHeight * swing.crouch;
        const float legSwing = kBaseHeight * swing.lean * 0.9f;
        P.footN = 6.0f + legSwing * 0.8f;
        P.footF = -7.0f - legSwing * 0.8f;
        P.face = kFaceFierce;
        P.hair = swing.lean * 1.5f;
        P.cape = 0.1f + swing.lean * 2.0f;
        P.armF = -0.3f;
        break;
    }
    default:
        break;
    }
    return P;
}

// 手の届く距離（肩から手首まで。腕を伸ばし切る少し手前）
constexpr float kReach = kUpperArm + kForearm - 1.5f;


} // namespace

void DrawHumanoidRig(const Rect& rect, int facing, PoseKind pose, float phase, const ActorArt& art, int alpha,
                     float flash, int variant)
{
    const Look L = MakeLook(art);
    const float s = rect.Height() / kBaseHeight;
    if (s <= 0.0f) return;
    const float density = DensityFor(s);
    const std::string key = KeyOf(L, density);
    const PartSet& set = *CachedSet(key, [&]() { return BuildParts(L, density); });

    const WeaponSwing swing = SampleSwing(pose, phase, L.weaponType, variant);
    const bool swinging = (pose == PoseKind::Attack || pose == PoseKind::Skill);
    const Pose P = MakePose(pose, phase, swing);
    const float wave = std::sin(phase * kTwoPi);

    // 倒れるとき：足元を軸に後ろへ倒し、背中の厚みのぶん持ち上げる
    Xf root;
    if (P.dead >= 0.0f) {
        const float t = P.dead * P.dead * (3.0f - 2.0f * P.dead);
        root = Translate(0.0f, -10.0f * t) * Rotate(-1.45f * t);
    }
    Scene scene(set, WorldXf(Vec2(rect.CenterX(), rect.bottom), s, facing) * root, key);

    //--------------------------------------------------------------------------
    // 骨
    //--------------------------------------------------------------------------
    const float chestA0 = std::atan2(P.lean * 0.55f, 42.0f);
    float lunge = 0.0f;
    const float twist = math::DegToRad(20.0f);
    const float weaponA = math::DegToRad(swing.angleDeg);
    const Vec2 handOffset(kBaseHeight * swing.reachOut, -kBaseHeight * swing.liftUp);
    auto chestOf = [&](float dx) {
        const Vec2 waist(P.lean * 0.45f + dx, kWaistY + P.crouch);
        return At(waist, chestA0);
    };
    // 握りの位置（肩から。武器モーションと同じ計算）
    Xf chest = chestOf(0.0f);
    Vec2 shoulderN = chest.Apply(kShoulderNear);
    Vec2 gripN = shoulderN + Vec2(std::cos(weaponA - twist), std::sin(weaponA - twist)) * 38.0f + handOffset;
    if (!L.weapon && !swinging) {
        gripN = shoulderN + Vec2(std::sin(P.armN), std::cos(P.armN)) * 42.0f;
    }
    // 槍は柄の中ほどを腰の高さで握り、穂先を上に立てる（構えの角度から手の位置を決めない）
    if (L.weapon && L.weaponType == WeaponType::Spear) {
        const Vec2 rest = shoulderN + SpearRestHand(swinging ? PoseKind::Idle : pose, phase);
        if (!swinging) {
            gripN = rest;
        } else if (phase < 0.12f) {
            const float t = phase / 0.12f;
            gripN = rest + (gripN - rest) * (t * t * (3.0f - 2.0f * t));
        }
    }
    // 届かない突きは体ごと前へ踏み込む
    const float excess = (gripN - shoulderN).Length() - kReach;
    if (excess > 0.0f) {
        lunge = math::MinF(excess * 0.6f, 22.0f);
        chest = chestOf(lunge);
        shoulderN = chest.Apply(kShoulderNear);
    }
    gripN = ClampReach(shoulderN, gripN, kReach);

    const Vec2 waist(P.lean * 0.45f + lunge, kWaistY + P.crouch);
    const float pelvisA = chestA0 * 0.3f;
    const Xf pelvis = At(waist, pelvisA);
    const Vec2 shoulderF = chest.Apply(kShoulderFar);
    const Vec2 neck = chest.Apply(kNeck);
    float headA = chestA0 * 0.4f + P.headTilt;
    if (pose == PoseKind::Idle) headA += wave * 0.02f;
    const Xf head = At(neck, headA);

    // 脚（膝は前へ曲がる）
    struct Leg { Vec2 hip, knee, ankle; float footA; };
    auto solveLeg = [&](const Vec2& hipLocal, float footX, float lift) {
        Leg leg;
        leg.hip = pelvis.Apply(hipLocal);
        leg.ankle = Vec2(footX, kAnkleY - lift);
        leg.ankle = ClampReach(leg.hip, leg.ankle, kThigh + kShin - 0.6f);
        leg.knee = Joint(leg.hip, leg.ankle, kThigh, kShin, 1.0f);
        leg.footA = (lift > 1.0f) ? math::MinF(0.35f, lift * 0.03f) : 0.0f;
        return leg;
    };
    const Leg legN = solveLeg(kHipNear, P.footN, P.liftN);
    const Leg legF = solveLeg(kHipFar, P.footF, P.liftF);

    // 奥の腕
    Vec2 gripF;
    float offA = 0.0f;
    if (L.offhand) {
        offA = weaponA + math::DegToRad(swing.offHandDeg);
        gripF = shoulderF + Vec2(std::cos(offA - twist), std::sin(offA - twist)) * 36.0f + handOffset * 0.8f;
    } else if (L.shield) {
        gripF = shoulderF + (P.guard ? Vec2(21.0f, 12.0f) : Vec2(7.0f + wave * 0.6f, 29.0f));
    } else {
        gripF = shoulderF + Vec2(std::sin(P.armF), std::cos(P.armF)) * 42.0f;
    }
    gripF = ClampReach(shoulderF, gripF, kReach);
    const Vec2 elbowN = Joint(shoulderN, gripN, kUpperArm, kForearm, -1.0f);
    const Vec2 elbowF = Joint(shoulderF, gripF, kUpperArm, kForearm, -1.0f);

    auto limb = [](const Vec2& from, const Vec2& to) { return At(from, AngleOfDown(to - from)); };
    const float farShade = 0.78f;   // 奥の側の明るさ（far は Windows のマクロなので使わない）
    const bool knightish = (L.kind == Kind::Knight || L.kind == Kind::Sovereign);
    const bool weaponBehind = L.weapon && std::cos(weaponA) < -0.3f;
    int g = 1;

    //--------------------------------------------------------------------------
    // 奥から順に積む
    //--------------------------------------------------------------------------
    // 終焉の王：光輪と刃の翼（体の後ろ）
    if (L.kind == Kind::Sovereign) {
        const Vec2 haloC = head.Apply(Vec2(-4.0f, -18.0f));
        scene.Add("halo", At(haloC, phase * kTwoPi * 0.25f) * Scale(1.05f, 1.05f), g++, 1.0f, 235);
        const bool striking = swinging;
        const float flap = wave * 4.0f + (striking ? 9.0f : 0.0f);
        const Vec2 rootW = chest.Apply(Vec2(-6.0f, -36.0f));
        struct Blade { float deg; float len; float width; bool distant; };
        const Blade blades[] = {
            { -16.0f - flap * 0.5f, 54.0f, 0.95f, true }, { -40.0f - flap * 0.7f, 48.0f, 0.85f, true },
            { -62.0f - flap, 40.0f, 0.75f, true },
            { 86.0f + flap, 61.0f, 1.05f, false }, { 54.0f + flap * 0.8f, 75.0f, 1.2f, false },
            { 24.0f + flap * 0.5f, 86.0f, 1.35f, false },
        };
        for (const Blade& b : blades) {
            const Xf xf = At(rootW, -math::DegToRad(b.deg)) * Scale(b.width, b.len / 63.0f);
            scene.AddGlow("blade_glow", xf, L.glow, b.distant ? 60 : 110);
            scene.Add("blade_wing", xf, g++, b.distant ? 0.6f : 1.0f);
        }
    }
    // マント
    Xf capeUpper, capeLower;
    if (set.Has("cape_upper")) {
        capeUpper = At(chest.Apply(kCapeRoot), P.cape);
        capeLower = At(capeUpper.Apply(Vec2(0.0f, kCapeUpper)),
                       P.cape * 1.5f + std::sin(phase * kTwoPi + 1.3f) * 0.06f);
        scene.Add("cape_lower", capeLower, g);
        scene.Add("cape_upper", capeUpper, g);
        ++g;
    }
    // インプの翼
    if (set.Has("wing")) {
        const float flap = std::sin(phase * kTwoPi * 2.0f) * 0.3f + (swinging ? 0.25f : 0.0f);
        const Vec2 rootW = chest.Apply(kWingRoot);
        scene.Add("wing", At(rootW + Vec2(4.0f, -1.0f), -0.35f + flap), g++, farShade);
        scene.Add("wing", At(rootW, 0.05f + flap), g++);
    }
    // 後ろ髪・ひとつ結び・羽根飾り
    if (set.Has("hair_back")) {
        scene.Add("hair_back", At(head.Apply(kHairRoot), headA + P.hair * 0.5f + wave * 0.02f), g++);
    }
    if (set.Has("ponytail")) {
        scene.Add("ponytail", At(head.Apply(kPonyRoot), 0.05f + P.hair * 1.2f + std::sin(phase * kTwoPi + 0.7f) * 0.08f),
                  g++);
    }
    if (set.Has("plume")) {
        scene.Add("plume", At(head.Apply(kPlumeRoot), headA + P.hair * 0.6f + wave * 0.05f), g++);
    }
    // 尾
    if (set.Has("tail1")) {
        const bool imp = (L.kind == Kind::Imp);
        const float a1 = (imp ? 1.1f : 0.9f) + std::sin(phase * kTwoPi) * (imp ? 0.2f : 0.15f) + P.hair * 0.4f;
        const float a2 = a1 + (imp ? -0.7f : 0.3f) + std::sin(phase * kTwoPi + 1.0f) * (imp ? 0.35f : 0.25f);
        const Xf t1 = At(pelvis.Apply(kTailRoot), a1);
        const Xf t2 = At(t1.Apply(Vec2(0.0f, kTailSeg)), a2);
        scene.Add("tail1", t1, g);
        scene.Add("tail2", t2, g);
        ++g;
    }

    // 奥の腕と、持っている盾・左手の武器
    scene.Add("upperarm", limb(shoulderF, elbowF), g, farShade);
    scene.Add("forearm", limb(elbowF, gripF), g, farShade);
    ++g;
    scene.Bone("arm_far_upper", shoulderF, elbowF);
    scene.Bone("arm_far_fore", elbowF, gripF);
    if (L.offhand) {
        scene.Add("weapon", At(gripF, offA), g++, 0.82f);
        scene.Add("fist", At(gripF, offA), g++, farShade);
    } else if (L.shield) {
        scene.Add("fist", At(gripF, AngleOfDown(gripF - elbowF) - 1.5708f), g++, farShade);
        if (!P.guard) scene.Add("shield", At(gripF + Vec2(1.0f, 0.0f), wave * 0.02f), g++, 0.9f);
    } else {
        scene.Add("hand", limb(elbowF, gripF + (gripF - elbowF).Normalized() * 2.0f) * Translate(0.0f, kForearm - 1.0f), g++, farShade);
    }
    if (set.Has("pauldron") && !L.shield) scene.Add("pauldron", At(shoulderF, AngleOfDown(elbowF - shoulderF) * 0.4f), g++, farShade);

    // 奥の脚
    scene.Add("thigh", limb(legF.hip, legF.knee), g, farShade);
    scene.Add("shin", limb(legF.knee, legF.ankle), g, farShade);
    scene.Add("foot", At(legF.ankle, legF.footA), g, farShade);
    ++g;
    scene.Bone("leg_far_thigh", legF.hip, legF.knee);
    scene.Bone("leg_far_shin", legF.knee, legF.ankle);

    // コートの裾（後ろ身頃・奥の前身頃）
    const float thighN = AngleOfDown(legN.knee - legN.hip);
    const float thighF = AngleOfDown(legF.knee - legF.hip);
    scene.Add("skirt_back", At(pelvis.Apply(kSkirtBack), pelvisA + (thighN + thighF) * 0.25f + P.hair * 0.5f), g++);
    scene.Add("skirt_far", At(pelvis.Apply(kSkirtFar), pelvisA + thighF * 0.6f + P.hair * 0.2f), g++, 0.86f);

    // 手前の脚
    scene.Add("thigh", limb(legN.hip, legN.knee), g);
    scene.Add("shin", limb(legN.knee, legN.ankle), g);
    scene.Add("foot", At(legN.ankle, legN.footA), g);
    ++g;
    scene.Bone("leg_near_thigh", legN.hip, legN.knee);
    scene.Bone("leg_near_shin", legN.knee, legN.ankle);

    // 背中側へ振りかぶった武器は胴の後ろ
    const Xf weaponXf = At(gripN, weaponA);
    if (weaponBehind) scene.Add("weapon", weaponXf, g++);

    // 胴・腰・手前の前身頃
    scene.Add("chest", chest, g++);
    scene.Add("pelvis", pelvis, g++);
    scene.Add("skirt_near", At(pelvis.Apply(kSkirtNear), pelvisA + thighN * 0.6f + P.hair * 0.2f), g++);
    scene.Bone("spine", waist, neck);

    // 頭
    scene.Add("head", head, g++);
    scene.Face(head.Apply(Vec2(0.5f, -17.0f) * L.headScale), 15.0f * L.headScale);
    if (set.Has("face")) {
        const char* faces[] = { "face", "face_blink", "face_hurt", "face_fierce" };
        scene.Add(faces[math::ClampInt(P.face, 0, kFaceCount - 1)], head, g++);
    }
    if (set.Has("hair_front")) scene.Add("hair_front", head, g++);
    if (set.Has("circlet")) scene.Add("circlet", head, g++);

    // 構えた盾は体の前
    if (L.shield && P.guard) scene.Add("shield", At(gripF + Vec2(2.0f, 0.0f), -0.08f), g++);

    // 手前の腕・肩当て・武器・拳
    scene.Add("upperarm", limb(shoulderN, elbowN), g);
    scene.Add("forearm", limb(elbowN, gripN), g);
    ++g;
    scene.Bone("arm_near_upper", shoulderN, elbowN);
    scene.Bone("arm_near_fore", elbowN, gripN);
    if (set.Has("pauldron")) {
        const float s2 = knightish ? 1.0f : 1.0f;
        scene.Add("pauldron", At(shoulderN, AngleOfDown(elbowN - shoulderN) * 0.45f) * Scale(s2, s2), g++);
    }
    if (L.weapon) {
        // 振っている最中は少し前の形を光らせて軌跡にする
        if (swinging) {
            for (int i = 2; i >= 1; --i) {
                const float back = 0.035f * static_cast<float>(i);
                if (phase - back <= 0.0f) continue;
                const WeaponSwing past = SampleSwing(pose, phase - back, L.weaponType, variant);
                const float pa = math::DegToRad(past.angleDeg);
                Vec2 pg = shoulderN + Vec2(std::cos(pa - twist), std::sin(pa - twist)) * 38.0f
                        + Vec2(kBaseHeight * past.reachOut, -kBaseHeight * past.liftUp);
                pg = ClampReach(shoulderN, pg, kReach);
                scene.AddGlow("weapon", At(pg, pa), L.weaponTrim, 120 / (i + 1));
            }
        }
        if (!weaponBehind) scene.Add("weapon", weaponXf, g++);
        if (pose == PoseKind::Skill) scene.AddGlow("weapon", weaponXf, L.weaponTrim, 110);
        scene.Add("fist", weaponXf, g++);
    } else if (swinging) {
        scene.Add("fist", At(gripN, weaponA), g++);
    } else {
        scene.Add("hand", At(gripN, AngleOfDown(gripN - elbowN)), g++);
    }

    scene.Draw(alpha, flash, art.shade);

    // スキル発動中は切っ先を光らせる
    if (L.weapon && pose == PoseKind::Skill) {
        const Vec2 tip = scene.World().Apply(gripN + Vec2(std::cos(weaponA), std::sin(weaponA)) * L.weaponLen);
        draw::Glow(tip.x, tip.y, rect.Height() * 0.16f, L.weaponTrim, 150, 4);
    }
}

} // namespace rig
} // namespace ecl

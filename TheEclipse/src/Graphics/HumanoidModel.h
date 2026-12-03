//==============================================================================
// HumanoidModel.h : 人型の部品の見た目（内部用）
//   5.5 頭身（身長 160 単位・頭 29 単位）。右向きで、体を少しこちらへ向けた斜め前からの姿。
//   手前の腕（利き腕・武器）は胴の左側に、奥の腕（盾・二刀流の左手）は胴の右側に見える。
//
//   骨の寸法（右向き・足元が原点・上が負）
//     腰（胴と腰の境）  (0, -82)    股関節 手前 (-4.5, -78) / 奥 (5, -78)
//     膝 -40  足首 -5   肩 手前 (-9, -121) / 奥 (9, -122)   首の付け根 (3, -128)
//     上腕 26  前腕 24  太もも 38  すね 36
//==============================================================================
#pragma once

#include "Game/WeaponType.h"
#include "Graphics/CharacterArt.h"
#include "Graphics/CharacterRig.h"
#include "Graphics/PartPainter.h"

#include <string>

namespace ecl {
namespace rig {
namespace hum {

// 骨の寸法（リグ単位）
constexpr float kUpperArm = 26.0f;
constexpr float kForearm = 24.0f;
constexpr float kThigh = 38.0f;
constexpr float kShin = 36.0f;
constexpr float kWaistY = -82.0f;
constexpr float kAnkleY = -5.0f;
const Vec2 kHipNear(-4.5f, 4.0f);      // 腰からの位置
const Vec2 kHipFar(5.0f, 4.0f);
const Vec2 kShoulderNear(-9.0f, -39.0f);   // 胴（腰が原点）からの位置
const Vec2 kShoulderFar(9.0f, -40.0f);
const Vec2 kNeck(3.0f, -46.0f);
const Vec2 kCapeRoot(-8.0f, -40.0f);
const Vec2 kHairRoot(-6.0f, -24.0f);       // 頭（首の付け根が原点）からの位置
const Vec2 kPonyRoot(-11.0f, -23.0f);
const Vec2 kPlumeRoot(-3.0f, -32.0f);
const Vec2 kSkirtBack(-5.0f, 1.0f);        // 腰からの位置
const Vec2 kSkirtNear(-3.0f, 2.0f);
const Vec2 kSkirtFar(6.0f, 2.0f);
const Vec2 kTailRoot(-10.0f, 5.0f);
const Vec2 kWingRoot(-9.0f, -32.0f);       // 胴からの位置
constexpr float kCapeUpper = 40.0f;        // 上のマントの長さ（下のマントの支点）
constexpr float kTailSeg = 18.0f;

enum class Kind
{
    Hero,       // プレイヤー
    Kobold,     // コボルド（犬頭の兵士）
    Imp,        // インプ（角と翼の小鬼）
    Knight,     // 全身鎧の騎士
    Sovereign   // 終焉の王（騎士＋刃の翼・光輪・冠）
};

// 顔の表情
enum Expression
{
    kFaceNormal = 0,
    kFaceBlink = 1,
    kFaceHurt = 2,
    kFaceFierce = 3,
    kFaceCount = 4
};

struct Look
{
    Kind kind = Kind::Hero;
    ColorRGB skin, hair, eye, coat, trim, inner, pants, leather, boots, armor, cape, lining, fur, glow, accent;
    ColorRGB weaponMetal, weaponTrim;
    Tex      coatTex = Tex::Cloth;
    bool     brocade = false;
    int      hairStyle = 0;   // HairStyle
    unsigned int gear = 0u;
    bool     weapon = true;
    bool     shield = false;
    bool     offhand = false;
    WeaponType weaponType = WeaponType::OneHandSword;
    float    weaponLen = 73.6f;
    float    headScale = 1.0f;
    unsigned int seed = 1u;
};

Look MakeLook(const ActorArt& art);
std::string KeyOf(const Look& look, float density);
// 部品一式を塗る
PartSet BuildParts(const Look& look, float density);
// 武器の長さ（握りから先端まで。リグ単位）
float WeaponLength(WeaponType type);
// 武器の絵（握りが原点、刃先が +x）
Part PaintWeapon(WeaponType type, float length, const ColorRGB& metal, const ColorRGB& trim, float density,
                 unsigned int seed);

} // namespace hum
} // namespace rig
} // namespace ecl

//==============================================================================
// CharacterArt.h : キャラクター描画
//   スプライトがあればそれを描画し、無ければ 2D パーツアニメーション（部品の絵を関節で回して重ねる）で描く。
//   部品の絵は見た目ごとに一度だけ塗って使い回す（Graphics/CharacterRig.h）。
//==============================================================================
#pragma once

#include "Common/Types.h"
#include "Game/WeaponType.h"
#include "Graphics/Animation.h"

namespace ecl {

//------------------------------------------------------------------------------
// 見た目の種別
//------------------------------------------------------------------------------
enum class ArtStyle
{
    Humanoid,  // プレイヤー / 人型
    Knight,    // 鎧の騎士（マント付き）
    Beast,     // 四足獣
    Golem,     // 岩石系
    Imp,       // 小型
    Wisp,      // 浮遊体
    Dragon,    // 竜（翼・角・長い首と尾）
    Statue,    // 金属の仏像（上半身だけ・六本の腕。ヴァジュラ・ラグナシュラ）
    Sovereign  // 終焉の王（騎士の体に刃の翼・欠けた光輪・冠。アークゼノス・ザ・エンドオブワールド）
};

// 見える装備（ActorArt::gear のビット）
constexpr unsigned int kGearHead = 1u;    // 頭：額当て
constexpr unsigned int kGearBody = 2u;    // 体：胸当て
constexpr unsigned int kGearArm = 4u;     // 腕：肩当て
constexpr unsigned int kGearHand = 8u;    // 手：籠手
constexpr unsigned int kGearFoot = 16u;   // 足：すね当てと鉄靴
constexpr unsigned int kGearAll = 31u;

// 同じ見た目の種別の中の作り分け（ActorArt::look）
constexpr int kLookDefault = 0;
constexpr int kLookLizard = 1;    // 獣：トカゲ（鱗・長い尾）
constexpr int kLookDevourer = 2;  // 獣：角と棘の大獣（ワールドイーター）
constexpr int kLookFlame = 1;     // 浮遊体：炎の霊（ネメシス・インフェルノ）
constexpr int kLookVoid = 1;      // 岩石系：虚空の巨像（結晶が浮く）

// 仏像の攻撃の構え（DrawActor の motionVariant に入れる）
constexpr int kStatueMotionNone = 0;
constexpr int kStatueMotionVolley = 1;   // 上の腕を前へ突き出す（金剛杵の雨）
constexpr int kStatueMotionThunder = 2;  // 上の腕を高く掲げる（天雷）
constexpr int kStatueMotionHalo = 3;     // 下の腕を大きく開く（光輪）
constexpr int kStatueMotionDive = 4;     // 四本の腕を下へ叩きつける（降魔の掌）

//------------------------------------------------------------------------------
// 描画パラメータ
//------------------------------------------------------------------------------
struct ActorArt
{
    ArtStyle style = ArtStyle::Humanoid;
    ColorRGB main = ColorRGB(70, 90, 130);
    ColorRGB accent = ColorRGB(220, 230, 245);
    ColorRGB trim = ColorRGB(64, 206, 255);
    WeaponType weapon = WeaponType::OneHandSword;
    bool hasWeapon = true;
    bool hasShield = false;
    // 二刀流で左手にも武器を持つ
    bool hasOffHandWeapon = false;
    float scale = 1.0f;
    // 作り分け（kLook...）
    int look = kLookDefault;
    // プレイヤーのスキン（Graphics/Skins.h。-1 ならプレイヤーではない）
    int skin = -1;
    // 見える装備（kGear... の組み合わせ）
    unsigned int gear = 0u;
    // 明るさ（奥にいるほど暗くする。色そのものは変えないので部品の絵を塗り直さずに済む）
    float shade = 1.0f;
};

// 画面座標の矩形に収めてキャラクターを描画する
//   animator が有効なスプライトを持つ場合はそちらを優先
//   motionVariant : 通常攻撃の段数 / スキルの演出種別（武器モーションの選択に使う）
void DrawActor(const Rect& screenRect, int facing, PoseKind pose, float phase,
               const ActorArt& art, const Animator* animator = nullptr,
               int alpha = 255, float flash = 0.0f, int motionVariant = 0);

// 顔の中心（画面座標）と半径を測る（描画はしない。立ち姿で測る）。スプライトは対象外
bool MeasureActorHead(const Rect& screenRect, int facing, const ActorArt& art, Vec2& center, float& radius);

// 部品の絵を先に塗ってキャッシュに入れる（描画はしない）。halfWidth / height は手前（奥行きの倍率 1）での大きさで、
// 奥に下がったとき（farScale 倍）の大きさの絵も塗る。フロアの読み込み中に呼ぶと、戦闘中に初めて描くときの
// 引っかかり（塗る時間）が出ない。スプライトで描くキャラには要らない
void WarmActorArt(float halfWidth, float height, float farScale, const ActorArt& art);

// 足元の影
void DrawActorShadow(float centerX, float groundY, float width, int alpha = 90);

} // namespace ecl

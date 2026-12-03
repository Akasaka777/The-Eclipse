//==============================================================================
// PartPainter.h : キャラクターの部品を 1 枚ずつ塗る道具
//   部品ごとの座標（リグ単位。関節の支点が原点）で形を指定し、材質（布・革・金属・鎖・肌・髪・毛・鱗・岩・
//   青銅・炎・骨・皮膜）の模様と立体の陰影を付けて塗る。最後に色の画像と縁取り（墨）の画像を作る。
//==============================================================================
#pragma once

#include "Common/Types.h"
#include "Graphics/CharacterRig.h"
#include "Graphics/Painter.h"

#include <vector>

namespace ecl {
namespace rig {

// 縁取りの色
const ColorRGB kInkColor(16, 14, 22);

//------------------------------------------------------------------------------
// 材質（テクスチャ）
//------------------------------------------------------------------------------
enum class Tex
{
    Plain,     // 無地
    Cloth,     // 布（織り目）
    Leather,   // 革（しぼ）
    Metal,     // 板金（へアライン＋強い照り返し）
    Chain,     // 鎖かたびら（輪の並び）
    Skin,      // 肌
    Hair,      // 髪（毛の流れ＋天使の輪）
    Fur,       // 獣の毛
    Scale,     // 鱗
    Rock,      // 岩（ひび）
    Bronze,    // 青銅（照り返し＋緑青）
    Ember,     // 炎・霊気（明るい芯）
    Bone,      // 骨・角・爪
    Membrane,  // 翼の皮膜（筋）
    Wood       // 木（木目）
};

struct Mat
{
    ColorRGB     color = ColorRGB(128, 128, 128);
    Tex          tex = Tex::Plain;
    unsigned int seed = 1u;
    float        grain = 1.5708f;   // 模様の流れの向き（ラジアン。既定は下向き）
    float        light = 0.50f;     // 光の当たる側の明るさ
    float        shadow = 0.50f;    // 影の側の暗さ
    float        round = 0.0f;      // 丸みの幅（リグ単位。0 なら材質ごとの既定）

    Mat() = default;
    Mat(const ColorRGB& c, Tex t, unsigned int s = 1u, float g = 1.5708f) : color(c), tex(t), seed(s), grain(g) {}
};

//------------------------------------------------------------------------------
// 部品 1 枚の画布
//------------------------------------------------------------------------------
class PartPainter
{
public:
    // density : リグ単位 1 あたりの画素。min / max : 部品の範囲（リグ単位）
    PartPainter(float density, float minX, float minY, float maxX, float maxY, float inkWidth = 1.1f);

    float k = 1.0f;        // 画素 / 単位
    paint::Canvas canvas;

    Vec2 Px(const Vec2& u) const;
    paint::Path Px(const paint::Path& u) const;
    // 画素 → 単位
    Vec2 Unit(float px, float py) const;

    paint::Mask Shape(const paint::Path& u) const;
    paint::Mask Shape(const std::vector<paint::Path>& u) const;
    paint::Mask Line(const paint::Path& u, float width, bool closed = false) const;
    paint::Mask Empty() const;
    paint::Mask Box(float x0, float y0, float x1, float y1) const;
    paint::Mask Oval(float cx, float cy, float rx, float ry, float rotation = 0.0f) const;
    // 手足の陰影の形：shape に、関節の先（a 側 / b 側）へ同じ太さで伸ばした形を足す
    paint::Mask LimbShade(const Vec2& a, const Vec2& b, float ra, float rb, const paint::Mask& shape,
                          bool extendA, bool extendB) const;

    // 材質で塗る（shade は陰影を付ける形。関節の先まで伸ばした形を渡すと継ぎ目がなめらかになる）
    void Fill(const paint::Mask& m, const Mat& mat, const paint::Mask* shade = nullptr);
    // 単色・グラデーション（陰影なし）
    void Flat(const paint::Mask& m, const ColorRGB& c, float opacity = 1.0f);
    void Gradient(const paint::Mask& m, const Vec2& u0, const ColorRGB& c0, const Vec2& u1, const ColorRGB& c1,
                  float opacity = 1.0f);
    // 線（縫い目・板の境・しわ）
    void Stroke(const paint::Path& u, float width, const ColorRGB& c, float opacity = 1.0f, bool closed = false);
    // 光沢の点や筋（白く光らせる）
    void Shine(const paint::Mask& m, float opacity);
    // 柔らかい陰（ぼかした形で暗くする）
    void Shade(const paint::Mask& m, float amount, int blurUnits = 1);

    // 仕上げ：色の画像と縁取りの画像を作る（ink = false なら縁取りなし）
    Part Finish(bool ink = true, const ColorRGB& inkColor = kInkColor);

private:
    float minX_ = 0.0f;
    float minY_ = 0.0f;
    float inkWidth_ = 1.1f;
};

// 模様の値（-1〜1）：材質ごとの質感（単位座標）
float TexturePattern(Tex tex, float ux, float uy, unsigned int seed, float grain);

} // namespace rig
} // namespace ecl

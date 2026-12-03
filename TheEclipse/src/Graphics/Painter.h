//==============================================================================
// Painter.h : キャラクターの部品（頭・胴・腕・脚・武器…）の絵をメモリ上で塗る
//   なめらかな輪郭（曲線）・グラデーション・質感（布・革・鎖・板金・鱗・毛・髪・岩）・
//   立体の陰影・縁取りまで塗ってから、DxLib の画像（グラフィックハンドル）にする。
//   塗った画像は CharacterRig が関節の支点で回して重ねる（2D パーツアニメーション）。
//
//   座標は画像の画素（左上が原点、下が +y）。光は左上から当たる。
//==============================================================================
#pragma once

#include "Common/Types.h"

#include <functional>
#include <vector>

namespace ecl {
namespace paint {

//------------------------------------------------------------------------------
// 色（0〜1。a は不透明度）
//------------------------------------------------------------------------------
struct Col
{
    float r = 0.0f, g = 0.0f, b = 0.0f, a = 1.0f;
};

Col  C(const ColorRGB& c, float a = 1.0f);
Col  Mix(const Col& a, const Col& b, float t);
Col  Bright(const Col& c, float k);   // 明るさを掛ける（1 で元のまま）

//------------------------------------------------------------------------------
// 形（多角形の点の並び）
//------------------------------------------------------------------------------
using Path = std::vector<Vec2>;

// 制御点を通るなめらかな曲線（Catmull-Rom）
Path Smooth(const std::vector<Vec2>& points, bool closed = true, int steps = 8);
Path Ellipse(const Vec2& center, float rx, float ry, float rotation = 0.0f, int segments = 48);
// 手足の形：a から b へ半径 ra → rb で細くなり、両端は丸い（関節の支点を中心にした円になる）。
//   bulge で途中を太らせる（筋肉のふくらみ）。bulgeAt はふくらみの位置（0 = a、1 = b）
Path Limb(const Vec2& a, const Vec2& b, float ra, float rb, float bulge = 0.0f, float bulgeAt = 0.4f);

//------------------------------------------------------------------------------
// 覆い具合（0〜1 の画素ごとの値）
//------------------------------------------------------------------------------
class Mask
{
public:
    Mask() = default;
    Mask(int width, int height);

    int w = 0;
    int h = 0;
    std::vector<float> v;

    float At(int x, int y) const;
    bool  Empty() const;
    Mask& Add(const Mask& other);    // 合わせる
    Mask& Cut(const Mask& other);    // 切り取る
    Mask& Keep(const Mask& other);   // 重なるところだけ残す
};

Mask Fill(int w, int h, const Path& path);
Mask Fill(int w, int h, const std::vector<Path>& paths);
// 太さのある線（端と角は丸い）
Mask Stroke(int w, int h, const Path& points, float width, bool closed = false);
Mask Blur(const Mask& m, int radius);
Mask Dilate(const Mask& m, float radius);

//------------------------------------------------------------------------------
// 模様の素（決まった乱数なので毎回同じ絵になる）
//------------------------------------------------------------------------------
float Noise(float x, float y, unsigned int seed);                     // 0..1
float Fbm(float x, float y, unsigned int seed, int octaves = 4);      // 0..1

//------------------------------------------------------------------------------
// 画布
//------------------------------------------------------------------------------
class Canvas
{
public:
    Canvas(int width, int height);

    int w = 0;
    int h = 0;

    // 位置ごとの色で塗る（opacity は全体の濃さ）
    void Paint(const Mask& m, const std::function<Col(float, float)>& color, float opacity = 1.0f);
    void Fill(const Mask& m, const Col& c, float opacity = 1.0f);
    void Linear(const Mask& m, const Vec2& p0, const Col& c0, const Vec2& p1, const Col& c1, float opacity = 1.0f);
    void Radial(const Mask& m, const Vec2& center, float radius, const Col& inner, const Col& outer,
                float opacity = 1.0f);
    // 色を寄せる：color の色へ color.a の割合だけ寄せる（不透明度は変えない）
    void Tint(const Mask& m, const std::function<Col(float, float)>& color);
    // 質感：pattern（-1〜1）× strength だけ明るさを上下させる（mask の中だけ）
    void Modulate(const Mask& m, const std::function<float(float, float)>& pattern, float strength);
    // 立体の陰影：輪郭の内側を、光の側は明るく、反対側は暗くする（radius は丸みの幅）
    void Volume(const Mask& m, float radius, float light, float shadow);
    // 立体の陰影（形は shape で決める）。関節の先まで伸ばした形を shape に渡すと、
    //   関節の丸い端に陰が付かず、隣の部品と色がなめらかにつながる
    void Volume(const Mask& m, const Mask& shape, float radius, float light, float shadow);
    // 縁取り：いま塗ってあるもの全体の外側に width の線を引く
    void Outline(float width, const Col& ink);

    Mask Alpha() const;
    Col  At(int x, int y) const;   // 直線アルファの色
    // DxLib の画像にする（透明な画素の色は bleed にしてバイリニアの縁のにじみを抑える）
    int  ToGraph(const Col& bleed) const;

private:
    std::vector<Col> px_;   // 乗算済みアルファ
};

} // namespace paint
} // namespace ecl

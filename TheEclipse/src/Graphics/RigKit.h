//==============================================================================
// RigKit.h : 部品の絵を塗るときの小さな道具（内部用）
//   なめらかな曲線の作り方・材質の指定・縁の線・毛先や炎の房・色のぼかし寄せなど、
//   人型以外のリグ（四足獣・竜・岩の巨人・霊・仏像）で共通に使う。
//==============================================================================
#pragma once

#include "Common/MathUtil.h"
#include "Graphics/PartPainter.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <vector>

namespace ecl {
namespace rig {
namespace kit {

using paint::Mask;
using paint::Path;

constexpr float kDown = 1.5708f;      // 模様の流れ：下向き
constexpr float kTwoPiF = 6.2831853f;

inline Vec2 V(float x, float y) { return Vec2(x, y); }
// 制御点を通る閉じた曲線 / 開いた曲線 / 折れ線
inline Path SP(std::initializer_list<Vec2> pts, int steps = 6) { return paint::Smooth(std::vector<Vec2>(pts), true, steps); }
inline Path SO(std::initializer_list<Vec2> pts, int steps = 6) { return paint::Smooth(std::vector<Vec2>(pts), false, steps); }
inline Path PL(std::initializer_list<Vec2> pts) { return Path(pts); }
inline Mat M(const ColorRGB& c, Tex t, unsigned int seed, float grain = kDown) { return Mat(c, t, seed, grain); }

// 縁の線（墨色・細め）
inline void Edge(PartPainter& p, const Path& path, float width = 0.55f, float opacity = 0.85f, bool closed = true)
{
    p.Stroke(path, width, kInkColor, opacity, closed);
}

// 色をぼかして寄せる（腹の明るい毛・背中の濃い毛など。amount は寄せる割合）
inline void Blend(PartPainter& p, const Mask& region, const ColorRGB& color, float amount, float blurUnits = 2.0f)
{
    const Mask soft = paint::Blur(region, std::max(1, static_cast<int>(blurUnits * p.k)));
    const paint::Col c = paint::C(color);
    p.canvas.Tint(soft, [&](float, float) { return paint::Col{ c.r, c.g, c.b, amount }; });
}

// 形の中だけに色を寄せる（はみ出さない）
inline void BlendIn(PartPainter& p, const Mask& shape, const Mask& region, const ColorRGB& color, float amount,
                    float blurUnits = 2.0f)
{
    Mask soft = paint::Blur(region, std::max(1, static_cast<int>(blurUnits * p.k)));
    soft.Keep(shape);
    const paint::Col c = paint::C(color);
    p.canvas.Tint(soft, [&](float, float) { return paint::Col{ c.r, c.g, c.b, amount }; });
}

// 光る筋（溶岩のひび・魔力の紋様）：外側をぼかした光、中心を明るい芯で
inline void GlowLine(PartPainter& p, const Path& path, float width, const ColorRGB& color, const Mask* clip = nullptr)
{
    Mask outer = paint::Blur(p.Line(path, width * 2.2f), std::max(1, static_cast<int>(width * p.k)));
    Mask core = p.Line(path, width);
    Mask hot = p.Line(path, width * 0.4f);
    if (clip) {
        outer.Keep(*clip);
        core.Keep(*clip);
        hot.Keep(*clip);
    }
    const paint::Col c = paint::C(color);
    p.canvas.Tint(outer, [&](float, float) { return paint::Col{ c.r, c.g, c.b, 0.55f }; });
    p.canvas.Fill(core, c);
    p.canvas.Tint(hot, [](float, float) { return paint::Col{ 1.0f, 0.96f, 0.84f, 0.85f }; });
}

// 毛先・炎の舌・たてがみの房：中心 c、半径 rx / ry の楕円のうち from〜to（ラジアン。画面座標で
//   右が 0、下が +π/2）の範囲に count 個の尖った房を出す。sweep は房の先を曲げる量（ラジアン）
inline Path Tufts(const Vec2& c, float rx, float ry, float from, float to, int count, float spike,
                  unsigned int seed, float sweep = 0.0f)
{
    Path out;
    const int n = 220;
    const float width = (to - from) / static_cast<float>(std::max(1, count));
    for (int j = 0; j < n; ++j) {
        const float th = kTwoPiF * static_cast<float>(j) / static_cast<float>(n);
        float bump = 0.0f;
        for (int i = 0; i < count; ++i) {
            const float ai = from + width * (static_cast<float>(i) + 0.5f);
            float dth = std::remainder(th - ai, kTwoPiF);
            const float t = 1.0f - std::fabs(dth) / (width * 0.62f);
            if (t <= 0.0f) continue;
            const float len = spike * (0.7f + 0.6f * paint::Noise(static_cast<float>(i) * 3.1f, 0.5f, seed));
            bump = std::max(bump, len * t * t);
        }
        const float a = th + sweep * (spike > 0.0f ? bump / spike : 0.0f);
        out.push_back(Vec2(c.x + std::cos(a) * (rx + bump), c.y + std::sin(a) * (ry + bump)));
    }
    return out;
}

// 0..1 のなめらかな補間
inline float Ease(float t)
{
    t = math::Clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
inline Vec2 Mix(const Vec2& a, const Vec2& b, float t) { return a + (b - a) * t; }
inline float MixF(float a, float b, float t) { return a + (b - a) * t; }
// 下向き（回転 0）の手足の向き → 方向ベクトル
inline Vec2 DirOf(float angle) { return Vec2(-std::sin(angle), std::cos(angle)); }

} // namespace kit
} // namespace rig
} // namespace ecl

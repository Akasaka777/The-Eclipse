#include "Graphics/PartPainter.h"

#include <algorithm>
#include <cmath>

namespace ecl {
namespace rig {

namespace {

float Clamp1(float v) { return v < -1.0f ? -1.0f : (v > 1.0f ? 1.0f : v); }

// 材質ごとの模様の強さと丸みの幅（単位）
struct TexTraits
{
    float strength;
    float round;
};

TexTraits Traits(Tex tex)
{
    switch (tex) {
    case Tex::Cloth:    return { 0.10f, 3.0f };
    case Tex::Leather:  return { 0.13f, 2.6f };
    case Tex::Metal:    return { 0.10f, 2.8f };
    case Tex::Chain:    return { 0.34f, 3.0f };
    case Tex::Skin:     return { 0.04f, 3.4f };
    case Tex::Hair:     return { 0.22f, 3.0f };
    case Tex::Fur:      return { 0.26f, 3.4f };
    case Tex::Scale:    return { 0.30f, 3.6f };
    case Tex::Rock:     return { 0.30f, 5.0f };
    case Tex::Bronze:   return { 0.12f, 3.0f };
    case Tex::Ember:    return { 0.30f, 3.0f };
    case Tex::Bone:     return { 0.12f, 2.0f };
    case Tex::Membrane: return { 0.22f, 4.0f };
    case Tex::Wood:     return { 0.20f, 1.6f };
    default:            return { 0.0f, 3.0f };
    }
}

} // namespace

float TexturePattern(Tex tex, float ux, float uy, unsigned int seed, float grain)
{
    const float gx = std::cos(grain), gy = std::sin(grain);
    const float along = ux * gx + uy * gy;
    const float across = -ux * gy + uy * gx;
    switch (tex) {
    case Tex::Cloth: {
        const float weave = std::sin(ux * 7.0f) * std::sin(uy * 7.0f) * 0.35f;
        const float mottled = (paint::Fbm(ux * 0.25f, uy * 0.25f, seed) - 0.5f) * 1.2f;
        const float folds = (paint::Noise(along * 0.08f, across * 0.9f, seed + 7u) - 0.5f) * 0.9f;
        return Clamp1(weave + mottled + folds);
    }
    case Tex::Leather: {
        const float grainV = (paint::Fbm(ux * 0.7f, uy * 0.7f, seed) - 0.5f) * 1.4f;
        const float pores = (paint::Noise(ux * 2.2f, uy * 2.2f, seed + 3u) - 0.5f) * 0.4f;
        const float scuff = (paint::Fbm(ux * 0.12f, uy * 0.12f, seed + 9u) - 0.5f) * 1.0f;
        return Clamp1(grainV + pores + scuff);
    }
    case Tex::Metal: {
        const float brushed = (paint::Noise(along * 0.05f, across * 2.5f, seed) - 0.5f) * 1.0f;
        const float wear = (paint::Fbm(ux * 0.15f, uy * 0.15f, seed + 5u) - 0.5f) * 0.6f;
        return Clamp1(brushed + wear);
    }
    case Tex::Chain: {
        const float cell = 1.5f;
        const float row = std::floor(uy / (cell * 0.8f));
        const float shift = (static_cast<int>(row) % 2 == 0) ? 0.0f : cell * 0.5f;
        const float cx = std::fmod(ux + shift + 1000.0f * cell, cell) - cell * 0.5f;
        const float cy = std::fmod(uy + 1000.0f * cell * 0.8f, cell * 0.8f) - cell * 0.4f;
        const float d = std::sqrt(cx * cx + cy * cy * 1.4f);
        const float ring = std::fabs(d - cell * 0.36f);
        if (ring < cell * 0.11f) return 0.6f - (cy > 0.0f ? 0.5f : 0.0f);
        return -0.8f;
    }
    case Tex::Skin:
        return Clamp1((paint::Fbm(ux * 0.3f, uy * 0.3f, seed) - 0.5f) * 0.5f);
    case Tex::Hair: {
        const float strands = (paint::Noise(along * 0.10f, across * 1.6f, seed) - 0.5f) * 1.6f;
        const float locks = (paint::Noise(along * 0.04f, across * 0.6f, seed + 11u) - 0.5f) * 0.8f;
        return Clamp1(strands + locks);
    }
    case Tex::Fur: {
        const float strands = (paint::Noise(along * 0.45f, across * 1.9f, seed) - 0.5f) * 1.6f;
        const float clumps = (paint::Fbm(ux * 0.2f, uy * 0.2f, seed + 4u) - 0.5f) * 0.8f;
        return Clamp1(strands + clumps);
    }
    case Tex::Scale: {
        const float sw = 3.0f, sh = 2.4f;
        const float row = std::floor(along / sh);
        const float shift = (static_cast<int>(row) % 2 == 0) ? 0.0f : sw * 0.5f;
        const float cx = std::fmod(across + shift + 1000.0f * sw, sw) / sw - 0.5f;   // -0.5..0.5
        const float cy = std::fmod(along + 1000.0f * sh, sh) / sh;                   // 0..1（下ほど 1）
        // 鱗の下の縁（半円）が暗く、上が明るい
        const float edge = cy - (1.0f - 2.2f * cx * cx);
        if (edge > -0.12f) return -0.9f;
        return Clamp1(0.5f - cy * 0.9f);
    }
    case Tex::Rock: {
        const float body = (paint::Fbm(ux * 0.18f, uy * 0.18f, seed) - 0.5f) * 1.4f;
        const float crack = std::fabs(paint::Fbm(ux * 0.10f, uy * 0.10f, seed + 21u) - 0.5f);
        const float speck = (paint::Noise(ux * 2.5f, uy * 2.5f, seed + 2u) > 0.86f) ? 0.4f : 0.0f;
        if (crack < 0.018f) return -1.0f;
        return Clamp1(body + speck);
    }
    case Tex::Bronze: {
        const float brushed = (paint::Noise(along * 0.06f, across * 2.0f, seed) - 0.5f) * 0.8f;
        const float cast = (paint::Fbm(ux * 0.2f, uy * 0.2f, seed + 8u) - 0.5f) * 0.8f;
        return Clamp1(brushed + cast);
    }
    case Tex::Ember:
        return Clamp1((paint::Fbm(ux * 0.25f, uy * 0.25f, seed) - 0.5f) * 1.6f);
    case Tex::Bone: {
        const float ridge = std::sin(along * 1.4f) * 0.15f;
        return Clamp1((paint::Noise(along * 0.15f, across * 1.0f, seed) - 0.5f) * 0.6f + ridge);
    }
    case Tex::Membrane: {
        const float warp = paint::Fbm(ux * 0.08f, uy * 0.08f, seed) * 3.0f;
        const float vein = std::fabs(std::sin(across * 0.45f + warp));
        const float base = (paint::Fbm(ux * 0.3f, uy * 0.3f, seed + 6u) - 0.5f) * 0.6f;
        return Clamp1((vein < 0.07f ? -0.9f : 0.0f) + base);
    }
    case Tex::Wood: {
        const float warp = paint::Fbm(along * 0.1f, across * 0.3f, seed) * 6.0f;
        return Clamp1(std::sin(across * 2.0f + warp) * 0.5f);
    }
    default:
        return 0.0f;
    }
}

PartPainter::PartPainter(float density, float minX, float minY, float maxX, float maxY, float inkWidth)
    : k(density),
      canvas(std::max(2, static_cast<int>(std::ceil((maxX - minX + 2.0f * (inkWidth + 1.0f)) * density))),
             std::max(2, static_cast<int>(std::ceil((maxY - minY + 2.0f * (inkWidth + 1.0f)) * density)))),
      minX_(minX - (inkWidth + 1.0f)),
      minY_(minY - (inkWidth + 1.0f)),
      inkWidth_(inkWidth)
{
}

Vec2 PartPainter::Px(const Vec2& u) const
{
    return Vec2((u.x - minX_) * k, (u.y - minY_) * k);
}

paint::Path PartPainter::Px(const paint::Path& u) const
{
    paint::Path out;
    out.reserve(u.size());
    for (const Vec2& p : u) out.push_back(Px(p));
    return out;
}

Vec2 PartPainter::Unit(float px, float py) const
{
    return Vec2(px / k + minX_, py / k + minY_);
}

paint::Mask PartPainter::Shape(const paint::Path& u) const
{
    return paint::Fill(canvas.w, canvas.h, Px(u));
}

paint::Mask PartPainter::Shape(const std::vector<paint::Path>& u) const
{
    std::vector<paint::Path> px;
    px.reserve(u.size());
    for (const paint::Path& p : u) px.push_back(Px(p));
    return paint::Fill(canvas.w, canvas.h, px);
}

paint::Mask PartPainter::Line(const paint::Path& u, float width, bool closed) const
{
    return paint::Stroke(canvas.w, canvas.h, Px(u), width * k, closed);
}

paint::Mask PartPainter::Empty() const
{
    return paint::Mask(canvas.w, canvas.h);
}

paint::Mask PartPainter::Box(float x0, float y0, float x1, float y1) const
{
    return Shape(paint::Path{ Vec2(x0, y0), Vec2(x1, y0), Vec2(x1, y1), Vec2(x0, y1) });
}

paint::Mask PartPainter::Oval(float cx, float cy, float rx, float ry, float rotation) const
{
    return Shape(paint::Ellipse(Vec2(cx, cy), rx, ry, rotation));
}

paint::Mask PartPainter::LimbShade(const Vec2& a, const Vec2& b, float ra, float rb, const paint::Mask& shape,
                                   bool extendA, bool extendB) const
{
    paint::Mask m = shape;
    const Vec2 d = (b - a).Normalized();
    const float ext = 16.0f;
    if (extendA) m.Add(Shape(paint::Limb(a - d * ext, a + d * 2.0f, ra, ra)));
    if (extendB) m.Add(Shape(paint::Limb(b - d * 2.0f, b + d * ext, rb, rb)));
    return m;
}

void PartPainter::Fill(const paint::Mask& m, const Mat& mat, const paint::Mask* shade)
{
    // 範囲（上ほど明るい地のグラデーションに使う）
    int top = m.h, bottom = -1;
    for (int y = 0; y < m.h; ++y) {
        const float* row = &m.v[static_cast<size_t>(y) * m.w];
        for (int x = 0; x < m.w; ++x) {
            if (row[x] > 0.0f) {
                top = std::min(top, y);
                bottom = std::max(bottom, y);
                break;
            }
        }
    }
    if (bottom < 0) return;
    const paint::Col base = paint::C(mat.color);
    canvas.Linear(m, Vec2(0.0f, static_cast<float>(top)), paint::Bright(base, 1.08f),
                  Vec2(0.0f, static_cast<float>(bottom + 1)), paint::Bright(base, 0.90f));

    const TexTraits tr = Traits(mat.tex);
    if (tr.strength > 0.0f) {
        const float inv = 1.0f / k;
        const Tex tex = mat.tex;
        const unsigned int seed = mat.seed;
        const float grain = mat.grain;
        canvas.Modulate(m, [&](float x, float y) { return TexturePattern(tex, x * inv, y * inv, seed, grain); },
                        tr.strength);
    }

    const paint::Mask& form = shade ? *shade : m;
    const float round = (mat.round > 0.0f) ? mat.round : tr.round;
    canvas.Volume(m, form, round * k, mat.light, mat.shadow);

    switch (mat.tex) {
    case Tex::Metal:
        // 板金は縁に鋭い照り返し
        canvas.Volume(m, form, std::max(1.0f, 1.0f * k), 0.55f, 0.12f);
        break;
    case Tex::Bronze: {
        canvas.Volume(m, form, std::max(1.0f, 1.0f * k), 0.45f, 0.10f);
        // 緑青（くぼみに青緑の錆）
        const float inv = 1.0f / k;
        const unsigned int seed = mat.seed;
        canvas.Tint(m, [&](float x, float y) {
            const float n = paint::Fbm(x * inv * 0.22f, y * inv * 0.22f, seed + 40u);
            const float t = std::max(0.0f, (n - 0.60f) * 2.2f);
            return paint::Col{ 0.30f, 0.62f, 0.52f, std::min(0.55f, t) };
        });
        break;
    }
    case Tex::Hair: {
        // 天使の輪：上の方の明るい帯
        canvas.Volume(m, form, std::max(1.0f, 1.2f * k), 0.35f, 0.10f);
        break;
    }
    case Tex::Ember: {
        // 芯を明るく
        const paint::Mask core = paint::Blur(form, std::max(1, static_cast<int>(round * k)));
        canvas.Tint(m, [&](float x, float y) {
            const float c = core.At(static_cast<int>(x), static_cast<int>(y));
            return paint::Col{ 1.0f, 0.96f, 0.82f, std::max(0.0f, (c - 0.55f) * 1.6f) };
        });
        break;
    }
    default:
        break;
    }
}

void PartPainter::Flat(const paint::Mask& m, const ColorRGB& c, float opacity)
{
    canvas.Fill(m, paint::C(c), opacity);
}

void PartPainter::Gradient(const paint::Mask& m, const Vec2& u0, const ColorRGB& c0, const Vec2& u1,
                           const ColorRGB& c1, float opacity)
{
    canvas.Linear(m, Px(u0), paint::C(c0), Px(u1), paint::C(c1), opacity);
}

void PartPainter::Stroke(const paint::Path& u, float width, const ColorRGB& c, float opacity, bool closed)
{
    canvas.Fill(Line(u, width, closed), paint::C(c), opacity);
}

void PartPainter::Shine(const paint::Mask& m, float opacity)
{
    canvas.Tint(m, [&](float, float) { return paint::Col{ 1.0f, 1.0f, 1.0f, opacity }; });
}

void PartPainter::Shade(const paint::Mask& m, float amount, int blurUnits)
{
    const paint::Mask b = paint::Blur(m, std::max(1, static_cast<int>(static_cast<float>(blurUnits) * k)));
    canvas.Modulate(b, [](float, float) { return -1.0f; }, amount);
}

Part PartPainter::Finish(bool ink, const ColorRGB& inkColor)
{
    Part out;
    out.density = k;
    out.w = canvas.w;
    out.h = canvas.h;
    out.pivotX = -minX_ * k;
    out.pivotY = -minY_ * k;
    const paint::Col inkC = paint::C(inkColor);
    out.graph = canvas.ToGraph(inkC);
    if (ink) {
        const paint::Mask grown = paint::Dilate(canvas.Alpha(), inkWidth_ * k);
        paint::Canvas layer(canvas.w, canvas.h);
        layer.Fill(grown, inkC);
        out.ink = layer.ToGraph(inkC);
    }
    return out;
}

} // namespace rig
} // namespace ecl

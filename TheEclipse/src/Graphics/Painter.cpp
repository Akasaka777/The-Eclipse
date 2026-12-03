#include "Graphics/Painter.h"

#include "Core/DxInclude.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace ecl {
namespace paint {

namespace {
constexpr float kPi = 3.14159265358979f;

float Clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
} // namespace

//==============================================================================
// 色
//==============================================================================
Col C(const ColorRGB& c, float a)
{
    return Col{ c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, a };
}

Col Mix(const Col& a, const Col& b, float t)
{
    return Col{ a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t };
}

Col Bright(const Col& c, float k)
{
    return Col{ Clamp01(c.r * k), Clamp01(c.g * k), Clamp01(c.b * k), c.a };
}

//==============================================================================
// 形
//==============================================================================
Path Smooth(const std::vector<Vec2>& p, bool closed, int steps)
{
    Path out;
    const int n = static_cast<int>(p.size());
    if (n < 3) return p;
    auto at = [&](int i) -> const Vec2& {
        if (closed) return p[static_cast<size_t>((i % n + n) % n)];
        return p[static_cast<size_t>(std::max(0, std::min(n - 1, i)))];
    };
    const int segs = closed ? n : n - 1;
    for (int i = 0; i < segs; ++i) {
        const Vec2& p0 = at(i - 1);
        const Vec2& p1 = at(i);
        const Vec2& p2 = at(i + 1);
        const Vec2& p3 = at(i + 2);
        for (int s = 0; s < steps; ++s) {
            const float t = static_cast<float>(s) / static_cast<float>(steps);
            const float t2 = t * t, t3 = t2 * t;
            const float x = 0.5f * ((2.0f * p1.x) + (-p0.x + p2.x) * t + (2.0f * p0.x - 5.0f * p1.x + 4.0f * p2.x - p3.x) * t2
                                    + (-p0.x + 3.0f * p1.x - 3.0f * p2.x + p3.x) * t3);
            const float y = 0.5f * ((2.0f * p1.y) + (-p0.y + p2.y) * t + (2.0f * p0.y - 5.0f * p1.y + 4.0f * p2.y - p3.y) * t2
                                    + (-p0.y + 3.0f * p1.y - 3.0f * p2.y + p3.y) * t3);
            out.push_back(Vec2(x, y));
        }
    }
    if (!closed) out.push_back(p.back());
    return out;
}

Path Ellipse(const Vec2& c, float rx, float ry, float rotation, int segments)
{
    Path out;
    const float cr = std::cos(rotation), sr = std::sin(rotation);
    for (int i = 0; i < segments; ++i) {
        const float a = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(segments);
        const float x = std::cos(a) * rx, y = std::sin(a) * ry;
        out.push_back(Vec2(c.x + x * cr - y * sr, c.y + x * sr + y * cr));
    }
    return out;
}

Path Limb(const Vec2& a, const Vec2& b, float ra, float rb, float bulge, float bulgeAt)
{
    Path out;
    Vec2 d = b - a;
    const float len = d.Length();
    if (len < 1e-3f) return Ellipse(a, ra, ra);
    d = d * (1.0f / len);
    const Vec2 n(-d.y, d.x);   // 左側
    const int steps = 16;
    auto radius = [&](float t) {
        const float base = ra + (rb - ra) * t;
        // ふくらみはなめらかな山（bulgeAt で最大）
        const float k = (t < bulgeAt) ? std::sin(0.5f * kPi * t / std::max(0.01f, bulgeAt))
                                      : std::cos(0.5f * kPi * (t - bulgeAt) / std::max(0.01f, 1.0f - bulgeAt));
        return base + bulge * std::max(0.0f, k);
    };
    // 左側を a → b
    for (int i = 0; i <= steps; ++i) {
        const float t = static_cast<float>(i) / steps;
        out.push_back(a + d * (len * t) + n * radius(t));
    }
    // b の丸い端
    for (int i = 1; i < 12; ++i) {
        const float ang = kPi * static_cast<float>(i) / 12.0f;
        out.push_back(b + n * (rb * std::cos(ang)) + d * (rb * std::sin(ang)));
    }
    // 右側を b → a
    for (int i = steps; i >= 0; --i) {
        const float t = static_cast<float>(i) / steps;
        out.push_back(a + d * (len * t) - n * radius(t));
    }
    // a の丸い端
    for (int i = 1; i < 12; ++i) {
        const float ang = kPi * static_cast<float>(i) / 12.0f;
        out.push_back(a - n * (ra * std::cos(ang)) - d * (ra * std::sin(ang)));
    }
    return out;
}

//==============================================================================
// 覆い具合
//==============================================================================
Mask::Mask(int width, int height) : w(width), h(height), v(static_cast<size_t>(width) * height, 0.0f) {}

float Mask::At(int x, int y) const
{
    if (x < 0 || y < 0 || x >= w || y >= h) return 0.0f;
    return v[static_cast<size_t>(y) * w + x];
}

bool Mask::Empty() const
{
    for (float f : v) if (f > 0.0f) return false;
    return true;
}

Mask& Mask::Add(const Mask& o)
{
    for (size_t i = 0; i < v.size() && i < o.v.size(); ++i) v[i] = std::max(v[i], o.v[i]);
    return *this;
}

Mask& Mask::Cut(const Mask& o)
{
    for (size_t i = 0; i < v.size() && i < o.v.size(); ++i) v[i] = v[i] * (1.0f - o.v[i]);
    return *this;
}

Mask& Mask::Keep(const Mask& o)
{
    for (size_t i = 0; i < v.size() && i < o.v.size(); ++i) v[i] = std::min(v[i], o.v[i]);
    return *this;
}

namespace {
// 多角形をまとめて塗る（ノンゼロ規則・縦 4 段の走査線＋横は面積で厳密に）
void Rasterize(Mask& m, const std::vector<Path>& paths)
{
    struct Edge { float x0, y0, x1, y1; int dir; };
    std::vector<Edge> edges;
    float minY = 1e9f, maxY = -1e9f;
    for (const Path& p : paths) {
        const size_t n = p.size();
        if (n < 3) continue;
        for (size_t i = 0; i < n; ++i) {
            const Vec2& a = p[i];
            const Vec2& b = p[(i + 1) % n];
            if (a.y == b.y) continue;
            Edge e;
            if (a.y < b.y) { e = Edge{ a.x, a.y, b.x, b.y, 1 }; }
            else { e = Edge{ b.x, b.y, a.x, a.y, -1 }; }
            edges.push_back(e);
            minY = std::min(minY, e.y0);
            maxY = std::max(maxY, e.y1);
        }
    }
    if (edges.empty()) return;
    const int y0 = std::max(0, static_cast<int>(std::floor(minY)));
    const int y1 = std::min(m.h - 1, static_cast<int>(std::ceil(maxY)));
    std::vector<std::pair<float, int>> xs;
    std::vector<float> row(static_cast<size_t>(m.w), 0.0f);
    for (int y = y0; y <= y1; ++y) {
        std::fill(row.begin(), row.end(), 0.0f);
        bool any = false;
        for (int s = 0; s < 4; ++s) {
            const float sy = static_cast<float>(y) + (static_cast<float>(s) + 0.5f) / 4.0f;
            xs.clear();
            for (const Edge& e : edges) {
                if (sy < e.y0 || sy >= e.y1) continue;
                const float t = (sy - e.y0) / (e.y1 - e.y0);
                xs.push_back({ e.x0 + (e.x1 - e.x0) * t, e.dir });
            }
            if (xs.size() < 2) continue;
            std::sort(xs.begin(), xs.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
            int wind = 0;
            for (size_t i = 0; i + 1 < xs.size(); ++i) {
                wind += xs[i].second;
                if (wind == 0) continue;
                const float a = std::max(0.0f, xs[i].first);
                const float b = std::min(static_cast<float>(m.w), xs[i + 1].first);
                if (b <= a) continue;
                any = true;
                const int ia = static_cast<int>(std::floor(a));
                const int ib = std::min(m.w - 1, static_cast<int>(std::floor(b)));
                for (int x = ia; x <= ib; ++x) {
                    const float cov = std::min(static_cast<float>(x + 1), b) - std::max(static_cast<float>(x), a);
                    if (cov > 0.0f) row[static_cast<size_t>(x)] += cov * 0.25f;
                }
            }
        }
        if (!any) continue;
        float* dst = &m.v[static_cast<size_t>(y) * m.w];
        for (int x = 0; x < m.w; ++x) dst[x] = std::max(dst[x], std::min(1.0f, row[static_cast<size_t>(x)]));
    }
}
} // namespace

Mask Fill(int w, int h, const Path& path)
{
    Mask m(w, h);
    Rasterize(m, { path });
    return m;
}

Mask Fill(int w, int h, const std::vector<Path>& paths)
{
    Mask m(w, h);
    Rasterize(m, paths);
    return m;
}

Mask Stroke(int w, int h, const Path& pts, float width, bool closed)
{
    Mask m(w, h);
    const float r = width * 0.5f;
    const size_t n = pts.size();
    if (n == 0) return m;
    std::vector<Path> shapes;
    const size_t segs = closed ? n : n - 1;
    for (size_t i = 0; i < segs; ++i) {
        const Vec2& a = pts[i];
        const Vec2& b = pts[(i + 1) % n];
        Vec2 d = b - a;
        const float len = d.Length();
        if (len < 1e-4f) continue;
        d = d * (1.0f / len);
        const Vec2 nn(-d.y * r, d.x * r);
        shapes.push_back({ a + nn, b + nn, b - nn, a - nn });
    }
    for (const Vec2& p : pts) shapes.push_back(Ellipse(p, r, r, 0.0f, 16));
    // 重なりでノンゼロが正しく効くよう、図形ごとに塗って合わせる
    for (const Path& s : shapes) Rasterize(m, { s });
    return m;
}

Mask Blur(const Mask& src, int radius)
{
    if (radius <= 0) return src;
    Mask a = src, b(src.w, src.h);
    for (int pass = 0; pass < 2; ++pass) {
        // 横
        for (int y = 0; y < a.h; ++y) {
            float sum = 0.0f;
            int count = 0;
            for (int x = -radius; x <= radius; ++x) { sum += a.At(x, y); ++count; }
            for (int x = 0; x < a.w; ++x) {
                b.v[static_cast<size_t>(y) * a.w + x] = sum / count;
                sum += a.At(x + radius + 1, y) - a.At(x - radius, y);
            }
        }
        // 縦
        for (int x = 0; x < a.w; ++x) {
            float sum = 0.0f;
            int count = 0;
            for (int y = -radius; y <= radius; ++y) { sum += b.At(x, y); ++count; }
            for (int y = 0; y < a.h; ++y) {
                a.v[static_cast<size_t>(y) * a.w + x] = sum / count;
                sum += b.At(x, y + radius + 1) - b.At(x, y - radius);
            }
        }
    }
    return a;
}

Mask Dilate(const Mask& src, float radius)
{
    Mask out(src.w, src.h);
    const int r = static_cast<int>(std::ceil(radius));
    for (int y = 0; y < src.h; ++y) {
        for (int x = 0; x < src.w; ++x) {
            float best = 0.0f;
            for (int dy = -r; dy <= r && best < 1.0f; ++dy) {
                for (int dx = -r; dx <= r; ++dx) {
                    const float d = std::sqrt(static_cast<float>(dx * dx + dy * dy));
                    if (d > radius + 0.5f) continue;
                    // 円の縁はなめらかに
                    const float fall = Clamp01(radius + 0.5f - d);
                    best = std::max(best, src.At(x + dx, y + dy) * fall);
                }
            }
            out.v[static_cast<size_t>(y) * src.w + x] = best;
        }
    }
    return out;
}

//==============================================================================
// 模様
//==============================================================================
namespace {
float Hash(int x, int y, unsigned int seed)
{
    unsigned int h = static_cast<unsigned int>(x) * 374761393u + static_cast<unsigned int>(y) * 668265263u
                   + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return static_cast<float>(h & 0xFFFFFF) / static_cast<float>(0xFFFFFF);
}
float SmoothT(float t) { return t * t * (3.0f - 2.0f * t); }
} // namespace

float Noise(float x, float y, unsigned int seed)
{
    const int ix = static_cast<int>(std::floor(x)), iy = static_cast<int>(std::floor(y));
    const float fx = SmoothT(x - ix), fy = SmoothT(y - iy);
    const float a = Hash(ix, iy, seed), b = Hash(ix + 1, iy, seed);
    const float c = Hash(ix, iy + 1, seed), d = Hash(ix + 1, iy + 1, seed);
    return (a + (b - a) * fx) * (1.0f - fy) + (c + (d - c) * fx) * fy;
}

float Fbm(float x, float y, unsigned int seed, int octaves)
{
    float sum = 0.0f, amp = 0.5f, norm = 0.0f;
    for (int i = 0; i < octaves; ++i) {
        sum += Noise(x, y, seed + static_cast<unsigned int>(i) * 131u) * amp;
        norm += amp;
        x *= 2.03f;
        y *= 2.03f;
        amp *= 0.5f;
    }
    return sum / norm;
}

//==============================================================================
// 画布
//==============================================================================
Canvas::Canvas(int width, int height) : w(width), h(height), px_(static_cast<size_t>(width) * height, Col{ 0, 0, 0, 0 }) {}

void Canvas::Paint(const Mask& m, const std::function<Col(float, float)>& color, float opacity)
{
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const float cov = m.At(x, y) * opacity;
            if (cov <= 0.0f) continue;
            const Col c = color(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f);
            const float a = Clamp01(c.a * cov);
            Col& d = px_[static_cast<size_t>(y) * w + x];
            d.r = c.r * a + d.r * (1.0f - a);
            d.g = c.g * a + d.g * (1.0f - a);
            d.b = c.b * a + d.b * (1.0f - a);
            d.a = a + d.a * (1.0f - a);
        }
    }
}

void Canvas::Fill(const Mask& m, const Col& c, float opacity)
{
    Paint(m, [&](float, float) { return c; }, opacity);
}

void Canvas::Linear(const Mask& m, const Vec2& p0, const Col& c0, const Vec2& p1, const Col& c1, float opacity)
{
    const Vec2 d = p1 - p0;
    const float len2 = std::max(1e-4f, d.x * d.x + d.y * d.y);
    Paint(m, [&](float x, float y) {
        const float t = Clamp01(((x - p0.x) * d.x + (y - p0.y) * d.y) / len2);
        return Mix(c0, c1, t);
    }, opacity);
}

void Canvas::Radial(const Mask& m, const Vec2& c, float radius, const Col& inner, const Col& outer, float opacity)
{
    Paint(m, [&](float x, float y) {
        const float t = Clamp01(std::sqrt((x - c.x) * (x - c.x) + (y - c.y) * (y - c.y)) / std::max(1e-3f, radius));
        return Mix(inner, outer, t);
    }, opacity);
}

void Canvas::Tint(const Mask& m, const std::function<Col(float, float)>& color)
{
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const float cov = m.At(x, y);
            if (cov <= 0.0f) continue;
            Col& d = px_[static_cast<size_t>(y) * w + x];
            if (d.a <= 0.0f) continue;
            const Col c = color(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f);
            const float t = Clamp01(c.a * cov);
            if (t <= 0.0f) continue;
            d.r += (c.r * d.a - d.r) * t;
            d.g += (c.g * d.a - d.g) * t;
            d.b += (c.b * d.a - d.b) * t;
        }
    }
}

void Canvas::Modulate(const Mask& m, const std::function<float(float, float)>& pattern, float strength)
{
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const float cov = m.At(x, y);
            if (cov <= 0.0f) continue;
            Col& d = px_[static_cast<size_t>(y) * w + x];
            if (d.a <= 0.0f) continue;
            const float k = 1.0f + pattern(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f) * strength * cov;
            d.r = std::min(d.a, std::max(0.0f, d.r * k));
            d.g = std::min(d.a, std::max(0.0f, d.g * k));
            d.b = std::min(d.a, std::max(0.0f, d.b * k));
        }
    }
}

void Canvas::Volume(const Mask& m, float radius, float light, float shadow)
{
    Volume(m, m, radius, light, shadow);
}

void Canvas::Volume(const Mask& m, const Mask& shape, float radius, float light, float shadow)
{
    const int r = std::max(1, static_cast<int>(radius));
    const Mask b = Blur(shape, r);
    const float lx = -0.55f, ly = -0.83f;   // 光の来る向き（左上）
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const float cov = m.At(x, y);
            if (cov <= 0.0f) continue;
            Col& d = px_[static_cast<size_t>(y) * w + x];
            if (d.a <= 0.0f) continue;
            // ぼかした輪郭の傾き＝外向きの面の向き
            const float gx = (b.At(x + 1, y) - b.At(x - 1, y)) * 0.5f;
            const float gy = (b.At(x, y + 1) - b.At(x, y - 1)) * 0.5f;
            const float nx = -gx * 2.2f * r, ny = -gy * 2.2f * r;
            const float lit = std::max(-1.0f, std::min(1.0f, nx * lx + ny * ly));
            const float edge = 1.0f - b.At(x, y);   // 輪郭に近いほど 1
            float k = 1.0f;
            if (lit > 0.0f) {
                // 光の側は明るく（色を白へ寄せる）
                const float t = lit * light * cov;
                d.r += (d.a - d.r) * t * 0.55f;
                d.g += (d.a - d.g) * t * 0.55f;
                d.b += (d.a - d.b) * t * 0.55f;
            } else {
                k *= 1.0f + lit * shadow * cov;
            }
            k *= 1.0f - edge * 0.35f * shadow * cov;
            d.r *= k;
            d.g *= k;
            d.b *= k;
        }
    }
}

void Canvas::Outline(float width, const Col& ink)
{
    const Mask a = Alpha();
    const Mask grown = Dilate(a, width);
    for (size_t i = 0; i < px_.size(); ++i) {
        Col& d = px_[i];
        const float ia = grown.v[i] * ink.a;
        // 今の絵の下に墨を敷く
        d.r = d.r + ink.r * ia * (1.0f - d.a);
        d.g = d.g + ink.g * ia * (1.0f - d.a);
        d.b = d.b + ink.b * ia * (1.0f - d.a);
        d.a = d.a + ia * (1.0f - d.a);
    }
}

Mask Canvas::Alpha() const
{
    Mask m(w, h);
    for (size_t i = 0; i < px_.size(); ++i) m.v[i] = px_[i].a;
    return m;
}

Col Canvas::At(int x, int y) const
{
    if (x < 0 || y < 0 || x >= w || y >= h) return Col{ 0, 0, 0, 0 };
    const Col& p = px_[static_cast<size_t>(y) * w + x];
    if (p.a <= 0.0f) return Col{ 0, 0, 0, 0 };
    return Col{ p.r / p.a, p.g / p.a, p.b / p.a, p.a };
}

int Canvas::ToGraph(const Col& bleed) const
{
    const int soft = MakeARGB8ColorSoftImage(w, h);
    if (soft < 0) return -1;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const Col& p = px_[static_cast<size_t>(y) * w + x];
            Col c = bleed;
            if (p.a > 1e-4f) c = Col{ p.r / p.a, p.g / p.a, p.b / p.a, p.a };
            const int a = static_cast<int>(Clamp01(p.a) * 255.0f + 0.5f);
            DrawPixelSoftImage(soft, x, y, static_cast<int>(Clamp01(c.r) * 255.0f + 0.5f),
                               static_cast<int>(Clamp01(c.g) * 255.0f + 0.5f),
                               static_cast<int>(Clamp01(c.b) * 255.0f + 0.5f), a);
        }
    }
    const int graph = CreateGraphFromSoftImage(soft);
    DeleteSoftImage(soft);
    return graph;
}

} // namespace paint
} // namespace ecl

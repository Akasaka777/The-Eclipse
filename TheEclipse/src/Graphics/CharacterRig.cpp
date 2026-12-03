#include "Graphics/CharacterRig.h"

#include "Common/MathUtil.h"
#include "Core/DxInclude.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace ecl {
namespace rig {

namespace {
constexpr size_t kMaxSets = 48;   // しまっておく見た目の数（超えたら古いものから捨てる）
} // namespace

Xf Xf::operator*(const Xf& o) const
{
    Xf r;
    r.a = a * o.a + c * o.b;
    r.b = b * o.a + d * o.b;
    r.c = a * o.c + c * o.d;
    r.d = b * o.c + d * o.d;
    r.tx = a * o.tx + c * o.ty + tx;
    r.ty = b * o.tx + d * o.ty + ty;
    return r;
}

Xf Translate(float x, float y)
{
    Xf r;
    r.tx = x;
    r.ty = y;
    return r;
}

Xf Rotate(float radians)
{
    Xf r;
    const float cs = std::cos(radians), sn = std::sin(radians);
    r.a = cs;
    r.b = sn;
    r.c = -sn;
    r.d = cs;
    return r;
}

Xf Scale(float sx, float sy)
{
    Xf r;
    r.a = sx;
    r.d = sy;
    return r;
}

Xf At(const Vec2& pos, float angle)
{
    return Translate(pos.x, pos.y) * Rotate(angle);
}

float AngleOfDown(const Vec2& dir)
{
    // R(θ)·(0,1) = (-sinθ, cosθ) = dir
    return std::atan2(-dir.x, dir.y);
}

Vec2 Joint(const Vec2& root, const Vec2& end, float len1, float len2, float bendX)
{
    const Vec2 d = end - root;
    const float full = d.Length();
    if (full < 0.001f) return root + Vec2(bendX * len1, 0.0f);
    const float dist = std::min(full, len1 + len2 - 0.01f);
    const float a = (len1 * len1 - len2 * len2 + dist * dist) / (2.0f * dist);
    const float hgt = std::sqrt(std::max(0.0f, len1 * len1 - a * a));
    const Vec2 u = d * (1.0f / full);
    Vec2 n(-u.y, u.x);
    if (n.x * bendX < 0.0f) n = -n;
    return root + u * a + n * hgt;
}

Vec2 ClampReach(const Vec2& root, const Vec2& target, float reach)
{
    const Vec2 d = target - root;
    const float len = d.Length();
    if (len <= reach || len < 0.001f) return target;
    return root + d * (reach / len);
}

void BeginDraw()
{
    SetDrawMode(DX_DRAWMODE_BILINEAR);
}

void EndDraw()
{
    SetDrawMode(DX_DRAWMODE_NEAREST);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    SetDrawBright(255, 255, 255);
}

Vec2 PartCorner(const Part& part, const Xf& world, int corner)
{
    const float inv = 1.0f / part.density;
    const float x0 = -part.pivotX * inv, y0 = -part.pivotY * inv;
    const float x1 = (static_cast<float>(part.w) - part.pivotX) * inv;
    const float y1 = (static_cast<float>(part.h) - part.pivotY) * inv;
    switch (corner) {
    case 0: return world.Apply(Vec2(x0, y0));
    case 1: return world.Apply(Vec2(x1, y0));
    case 2: return world.Apply(Vec2(x1, y1));
    default: return world.Apply(Vec2(x0, y1));
    }
}

void DrawPart(const Part& part, const Xf& world, int alpha, float flash, float brightness)
{
    if (!part.Valid() || alpha <= 0) return;
    const Vec2 p0 = PartCorner(part, world, 0);
    const Vec2 p1 = PartCorner(part, world, 1);
    const Vec2 p2 = PartCorner(part, world, 2);
    const Vec2 p3 = PartCorner(part, world, 3);

    const int bright = math::ClampInt(static_cast<int>(255.0f * brightness), 0, 255);
    SetDrawBright(bright, bright, bright);
    if (alpha < 255) SetDrawBlendMode(DX_BLENDMODE_ALPHA, math::ClampInt(alpha, 0, 255));
    else SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    DrawModiGraphF(p0.x, p0.y, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y, part.graph, TRUE);

    // 被弾したときの白い光（同じ画像を加算で重ねる）
    if (flash > 0.01f) {
        SetDrawBright(255, 255, 255);
        SetDrawBlendMode(DX_BLENDMODE_ADD, math::ClampInt(static_cast<int>(flash * 255.0f * alpha / 255.0f), 0, 255));
        DrawModiGraphF(p0.x, p0.y, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y, part.graph, TRUE);
    }
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    SetDrawBright(255, 255, 255);
}

void DrawInk(const Part& part, const Xf& world, int alpha)
{
    if (part.ink < 0 || alpha <= 0) return;
    const Vec2 p0 = PartCorner(part, world, 0);
    const Vec2 p1 = PartCorner(part, world, 1);
    const Vec2 p2 = PartCorner(part, world, 2);
    const Vec2 p3 = PartCorner(part, world, 3);
    SetDrawBright(255, 255, 255);
    if (alpha < 255) SetDrawBlendMode(DX_BLENDMODE_ALPHA, math::ClampInt(alpha, 0, 255));
    else SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    DrawModiGraphF(p0.x, p0.y, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y, part.ink, TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

DrawItem& DrawList::Add(const Part& part, const Xf& xf, int group, float brightness)
{
    DrawItem item;
    item.part = &part;
    item.xf = xf;
    item.group = group;
    item.brightness = brightness;
    items_.push_back(item);
    return items_.back();
}

void DrawList::Draw(int alpha, float flash) const
{
    size_t i = 0;
    while (i < items_.size()) {
        // 同じ組が続く範囲
        size_t end = i + 1;
        if (items_[i].group != 0) {
            while (end < items_.size() && items_[end].group == items_[i].group) ++end;
        }
        // 墨を全部
        for (size_t k = i; k < end; ++k) {
            const DrawItem& it = items_[k];
            if (it.part == nullptr || it.additive) continue;
            DrawInk(*it.part, it.xf, alpha * it.alpha / 255);
        }
        // 色を全部
        for (size_t k = i; k < end; ++k) {
            const DrawItem& it = items_[k];
            if (it.part == nullptr || !it.part->Valid()) continue;
            const int a = alpha * it.alpha / 255;
            if (it.additive) {
                if (a <= 0) continue;
                const Vec2 p0 = PartCorner(*it.part, it.xf, 0);
                const Vec2 p1 = PartCorner(*it.part, it.xf, 1);
                const Vec2 p2 = PartCorner(*it.part, it.xf, 2);
                const Vec2 p3 = PartCorner(*it.part, it.xf, 3);
                SetDrawBright(it.tint.r, it.tint.g, it.tint.b);
                SetDrawBlendMode(DX_BLENDMODE_ADD, math::ClampInt(a, 0, 255));
                DrawModiGraphF(p0.x, p0.y, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y, it.part->graph, TRUE);
                SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
                SetDrawBright(255, 255, 255);
                continue;
            }
            DrawPart(*it.part, it.xf, a, flash, it.brightness);
        }
        i = end;
    }
}

const Part& PartSet::Get(const std::string& name) const
{
    static const Part kNone;
    const auto it = parts.find(name);
    return it == parts.end() ? kNone : it->second;
}

bool PartSet::Has(const std::string& name) const
{
    const auto it = parts.find(name);
    return it != parts.end() && it->second.Valid();
}

PartCache& PartCache::Instance()
{
    static PartCache instance;
    return instance;
}

const PartSet* PartCache::Find(const std::string& key)
{
    const auto it = sets_.find(key);
    return it == sets_.end() ? nullptr : &it->second;
}

const PartSet& PartCache::Store(const std::string& key, PartSet set)
{
    // 古いものから捨てる（画像も消す）
    while (sets_.size() >= kMaxSets && !order_.empty()) {
        const std::string old = order_.front();
        order_.erase(order_.begin());
        const auto it = sets_.find(old);
        if (it == sets_.end()) continue;
        for (auto& entry : it->second.parts) {
            if (entry.second.graph >= 0) DeleteGraph(entry.second.graph);
            if (entry.second.ink >= 0) DeleteGraph(entry.second.ink);
        }
        sets_.erase(it);
    }
    order_.push_back(key);
    return sets_[key] = std::move(set);
}

void PartCache::Clear()
{
    for (auto& s : sets_) {
        for (auto& entry : s.second.parts) {
            if (entry.second.graph >= 0) DeleteGraph(entry.second.graph);
            if (entry.second.ink >= 0) DeleteGraph(entry.second.ink);
        }
    }
    sets_.clear();
    order_.clear();
}

} // namespace rig
} // namespace ecl

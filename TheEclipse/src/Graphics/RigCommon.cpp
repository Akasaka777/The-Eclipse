#include "Graphics/RigCommon.h"

#include "Common/MathUtil.h"

#include <cmath>
#include <cstdio>

namespace ecl {
namespace rig {

namespace {
bool g_record = false;
RigRecord g_last;
// 顔の位置を測っている間は描かない
bool g_probe = false;
bool g_probeHit = false;
Vec2 g_probeCenter;
float g_probeRadius = 0.0f;
bool g_warm = false;   // 先に塗るだけ（描かない）
} // namespace

void BeginHeadProbe()
{
    g_probe = true;
    g_probeHit = false;
}

bool EndHeadProbe(Vec2& center, float& radius)
{
    g_probe = false;
    if (!g_probeHit) return false;
    center = g_probeCenter;
    radius = g_probeRadius;
    return true;
}

void BeginWarm()
{
    g_warm = true;
}

void EndWarm()
{
    g_warm = false;
}

float DensityFor(float pixelsPerUnit)
{
    // 表示より少し細かく塗る（縮小のほうが拡大よりきれいに見える）。0.5 刻みで丸めて種類を抑える
    const float want = pixelsPerUnit * 1.2f;
    const float stepped = std::ceil(want * 2.0f) / 2.0f;
    return math::Clamp(stepped, 1.0f, 3.0f);
}

const RigRecord& LastRecord()
{
    return g_last;
}

void EnableRecord(bool enable)
{
    g_record = enable;
}

Xf WorldXf(const Vec2& feet, float s, int facing)
{
    return Translate(feet.x, feet.y) * Scale(facing >= 0 ? s : -s, s);
}

const PartSet* CachedSet(const std::string& key, const std::function<PartSet()>& build)
{
    // 顔の位置を測るだけなら部品の絵は要らない（塗らずに空の一式を返す）
    if (g_probe) {
        static const PartSet empty;
        return &empty;
    }
    PartCache& cache = PartCache::Instance();
    if (const PartSet* found = cache.Find(key)) return found;
    return &cache.Store(key, build());
}

void AppendKey(std::string& key, const ColorRGB& c)
{
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02x%02x%02x", math::ClampInt(c.r, 0, 255), math::ClampInt(c.g, 0, 255),
                  math::ClampInt(c.b, 0, 255));
    key += buf;
}

std::string DensityKey(float density)
{
    char buf[16];
    std::snprintf(buf, sizeof(buf), "@%d", static_cast<int>(density * 2.0f + 0.5f));
    return buf;
}

Scene::Scene(const PartSet& set, const Xf& world, const std::string& key) : set_(set), world_(world)
{
    if (g_record) record_.key = key;
}

void Scene::Add(const char* name, const Xf& local, int group, float brightness, int alpha)
{
    const Part& part = set_.Get(name);
    if (!part.Valid()) return;
    DrawItem& item = list_.Add(part, world_ * local, group, brightness);
    item.alpha = alpha;
    if (g_record) {
        record_.order.push_back(name);
        record_.graphs.push_back(part.graph);
    }
}

void Scene::AddGlow(const char* name, const Xf& local, const ColorRGB& tint, int alpha)
{
    const Part& part = set_.Get(name);
    if (!part.Valid() || alpha <= 0) return;
    DrawItem& item = list_.Add(part, world_ * local, 0, 1.0f);
    item.alpha = alpha;
    item.additive = true;
    item.tint = tint;
    if (g_record) {
        record_.order.push_back(std::string(name) + "+");
        record_.graphs.push_back(part.graph);
    }
}

void Scene::Bone(const char* name, const Vec2& a, const Vec2& b)
{
    if (!g_record) return;
    record_.bones.push_back(RigRecord::Bone{ name, world_.Apply(a), world_.Apply(b) });
}

void Scene::Face(const Vec2& center, float radius)
{
    if (!g_probe) return;
    g_probeHit = true;
    g_probeCenter = world_.Apply(center);
    g_probeRadius = (world_.Apply(center + Vec2(0.0f, radius)) - g_probeCenter).Length();
}

void Scene::Draw(int alpha, float flash, float shade)
{
    if (g_probe || g_warm) return;
    if (shade < 0.999f) {
        // 奥にいるほど暗く（部品の明るさに掛ける）
        DrawList shaded;
        for (const DrawItem& it : list_.Items()) {
            DrawItem& c = shaded.Add(*it.part, it.xf, it.group, it.brightness * shade);
            c.alpha = it.alpha;
            c.additive = it.additive;
            c.tint = it.tint;
        }
        BeginDraw();
        shaded.Draw(alpha, flash);
        EndDraw();
    } else {
        BeginDraw();
        list_.Draw(alpha, flash);
        EndDraw();
    }
    if (g_record) g_last = record_;
}

} // namespace rig
} // namespace ecl

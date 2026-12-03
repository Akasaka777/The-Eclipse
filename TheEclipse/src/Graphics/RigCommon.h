//==============================================================================
// RigCommon.h : 見た目の種別ごとのリグで共通に使う道具（内部用）
//==============================================================================
#pragma once

#include "Graphics/CharacterRig.h"
#include "Graphics/RigModels.h"

#include <functional>
#include <string>

namespace ecl {
namespace rig {

// リグ単位 → 画面：足元 feet、1 単位 = s 画素、facing が負なら左右反転
Xf WorldXf(const Vec2& feet, float s, int facing);

// 部品一式をキャッシュから取り出す（無ければ build で塗ってしまう）
const PartSet* CachedSet(const std::string& key, const std::function<PartSet()>& build);

// 色を 16 進の文字列にしてキーに足す
void AppendKey(std::string& key, const ColorRGB& c);
std::string DensityKey(float density);

//------------------------------------------------------------------------------
// 1 体ぶんの描画（部品を奥から順に積んで、最後にまとめて描く）
//------------------------------------------------------------------------------
class Scene
{
public:
    Scene(const PartSet& set, const Xf& world, const std::string& key);

    // local はリグ空間（足元が原点）での部品の置き方
    void Add(const char* name, const Xf& local, int group, float brightness = 1.0f, int alpha = 255);
    // 加算で重ねる光（墨なし）
    void AddGlow(const char* name, const Xf& local, const ColorRGB& tint, int alpha);
    // 骨（テストの記録用。リグ空間の 2 点）
    void Bone(const char* name, const Vec2& a, const Vec2& b);
    // 顔の中心と半径（リグ空間）。測るとき（BeginHeadProbe）だけ覚える
    void Face(const Vec2& center, float radius);

    void Draw(int alpha, float flash, float shade);
    const Xf& World() const { return world_; }

private:
    const PartSet& set_;
    Xf world_;
    DrawList list_;
    RigRecord record_;
};

} // namespace rig
} // namespace ecl

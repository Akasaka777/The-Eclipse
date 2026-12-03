//==============================================================================
// RigModels.h : 見た目の種別ごとの 2D パーツアニメーション
//   人型（プレイヤー・コボルド・インプ・騎士・終焉の王）、四足獣、岩石の巨人、浮遊する霊、竜、仏像。
//   どれも部品の絵（Painter で塗った画像）を関節の支点で回して重ねて描く。
//==============================================================================
#pragma once

#include "Graphics/CharacterArt.h"
#include "Graphics/CharacterRig.h"

#include <string>
#include <vector>

namespace ecl {
namespace rig {

// 表示の大きさ（画面の画素 / リグ単位）から部品の画像の解像度を決める（段階的に丸める）
float DensityFor(float pixelsPerUnit);

// rect は足元を下辺の中央にした描画範囲（Actor::DrawBody と同じ）
void DrawHumanoidRig(const Rect& rect, int facing, PoseKind pose, float phase, const ActorArt& art,
                     int alpha, float flash, int variant);
void DrawBeastRig(const Rect& rect, int facing, PoseKind pose, float phase, const ActorArt& art,
                  int alpha, float flash);
void DrawGolemRig(const Rect& rect, int facing, PoseKind pose, float phase, const ActorArt& art,
                  int alpha, float flash);
void DrawWispRig(const Rect& rect, int facing, PoseKind pose, float phase, const ActorArt& art,
                 int alpha, float flash);
void DrawDragonRig(const Rect& rect, int facing, PoseKind pose, float phase, const ActorArt& art,
                   int alpha, float flash);
void DrawStatueRig(const Rect& rect, int facing, PoseKind pose, float phase, const ActorArt& art,
                   int alpha, float flash, int variant);

//------------------------------------------------------------------------------
// 顔の位置を測る：BeginHeadProbe と EndHeadProbe の間に呼んだ Draw...Rig は何も描かず、
//   顔の中心（画面座標）と半径だけを覚える。ボスの HP バーを顔の横に出すのに使う
//------------------------------------------------------------------------------
void BeginHeadProbe();
bool EndHeadProbe(Vec2& center, float& radius);   // 顔が見つからなければ false

//------------------------------------------------------------------------------
// 先に塗る：BeginWarm と EndWarm の間に呼んだ Draw...Rig は部品の絵を塗ってキャッシュに入れるだけで、
//   画面には描かない（フロアの読み込み中に呼んで、戦闘中に初めて描くときの引っかかりをなくす）
//------------------------------------------------------------------------------
void BeginWarm();
void EndWarm();

//------------------------------------------------------------------------------
// テスト用：最後に描いたキャラクターの記録
//------------------------------------------------------------------------------
struct RigRecord
{
    std::string key;                 // 部品一式のキー
    std::vector<std::string> order;  // 描いた部品の名前（奥から順）
    std::vector<int> graphs;         // 描いた部品の画像（order と同じ並び）
    // 骨の両端（画面座標）。継ぎ目のテストで、骨に沿って絵が途切れていないか調べる
    struct Bone { std::string name; Vec2 a; Vec2 b; };
    std::vector<Bone> bones;
};
const RigRecord& LastRecord();
// 記録を残すか（テストだけ有効にする）
void EnableRecord(bool enable);

} // namespace rig
} // namespace ecl

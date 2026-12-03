//==============================================================================
// CharacterRig.h : 2D パーツアニメーションの土台
//   キャラクターを「頭・胴・腰・左右の上腕と前腕と手・左右の太ももとすねと足・武器・盾・髪・顔」などの
//   独立した部品の画像（Painter で塗ったテクスチャ）に分け、関節の支点を中心に別々に回して重ねる。
//
//   ・部品の画像は「関節の支点」の位置を持つ（Part::pivotX / pivotY）。
//   ・骨の変換（Xf）は「支点をどこに置き、どちら向きに回すか」。手足は下向きが回転 0。
//   ・手足の端は支点を中心にした丸い形に塗ってあり、上に重なる部品の端で関節を隠すので、
//     どれだけ回しても継ぎ目に隙間や切れ目が出ない。
//   ・関節の継ぎ目に線が出ないよう、縁取りは部品ごとの別の画像（墨の画像）にしてある。
//     同じ組（腕・脚など）の部品は「墨を全部 → 色を全部」の順に描くので、組の外側だけに縁取りが付き、
//     組の中の継ぎ目（肘・膝）には線も隙間も出ない。組と組の間（腕と胴など）には縁取りが出て前後がわかる。
//   ・単位は「リグ単位」（身長 160 の基準のキャラクター）。画像は表示の大きさに合わせた解像度で塗る。
//==============================================================================
#pragma once

#include "Common/Types.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace ecl {
namespace rig {

// 基準の身長（リグ単位）
constexpr float kBaseHeight = 160.0f;

//------------------------------------------------------------------------------
// 部品の画像
//------------------------------------------------------------------------------
struct Part
{
    int   graph = -1;      // 色の画像（-1 なら描かない）
    int   ink = -1;        // 縁取り（墨）の画像（-1 なら縁取りなし）
    int   w = 0;
    int   h = 0;
    float pivotX = 0.0f;   // 支点（画像の画素）
    float pivotY = 0.0f;
    float density = 1.0f;  // リグ単位 1 あたりの画素

    bool Valid() const { return graph >= 0; }
};

//------------------------------------------------------------------------------
// 2D のアフィン変換  x' = a*x + c*y + tx,  y' = b*x + d*y + ty
//------------------------------------------------------------------------------
struct Xf
{
    float a = 1.0f, b = 0.0f, c = 0.0f, d = 1.0f, tx = 0.0f, ty = 0.0f;

    Vec2 Apply(const Vec2& p) const { return Vec2(a * p.x + c * p.y + tx, b * p.x + d * p.y + ty); }
    // 向きだけ（平行移動なし）
    Vec2 ApplyDir(const Vec2& p) const { return Vec2(a * p.x + c * p.y, b * p.x + d * p.y); }
    Xf operator*(const Xf& o) const;   // this ∘ o（o を先に掛ける）
};

Xf Translate(float x, float y);
Xf Rotate(float radians);   // 画面座標で時計回りが正
Xf Scale(float sx, float sy);
// 支点を pos に置き、angle だけ回す
Xf At(const Vec2& pos, float angle);
// 下向き（+y）を dir の向きへ回す角度
float AngleOfDown(const Vec2& dir);
// 2 本の骨でつながる関節（膝・肘）の位置。bendX は関節を曲げる向き（+1 で右、-1 で左）。
//   届かないときは伸ばし切る
Vec2 Joint(const Vec2& root, const Vec2& end, float len1, float len2, float bendX);
// root から reach より遠い target は、reach の距離まで引き寄せる（手足を伸ばし切ったところで止める）
Vec2 ClampReach(const Vec2& root, const Vec2& target, float reach);

//------------------------------------------------------------------------------
// 描画
//   world はリグ単位の部品座標（支点が原点）を画面座標へ移す変換。
//   alpha は全体の不透明度、flash は被弾時の白い光（0〜1）
//------------------------------------------------------------------------------
void BeginDraw();   // 画像をなめらかに拡大縮小する設定にする
void EndDraw();
void DrawPart(const Part& part, const Xf& world, int alpha, float flash, float brightness = 1.0f);
void DrawInk(const Part& part, const Xf& world, int alpha);
// 部品の画像の四隅の画面上の位置（0 = 左上, 1 = 右上, 2 = 右下, 3 = 左下）
Vec2 PartCorner(const Part& part, const Xf& world, int corner);

//------------------------------------------------------------------------------
// 描く順番の一覧
//   Add した順に奥から描く。group が同じで続けて並んだ部品は 1 つの組として
//   「墨を全部 → 色を全部」の順に描く（組の中の継ぎ目に線が出ない）。
//   group = 0 は組なし（その部品だけで墨 → 色）
//------------------------------------------------------------------------------
struct DrawItem
{
    const Part* part = nullptr;
    Xf    xf;
    int   group = 0;
    float brightness = 1.0f;
    int   alpha = 255;      // 部品ごとの濃さ（全体の濃さに掛ける）
    bool  additive = false; // 光（加算で重ねる。墨は描かない）
    ColorRGB tint = ColorRGB(255, 255, 255);
};

class DrawList
{
public:
    void Clear() { items_.clear(); }
    DrawItem& Add(const Part& part, const Xf& xf, int group = 0, float brightness = 1.0f);
    void Draw(int alpha, float flash) const;
    const std::vector<DrawItem>& Items() const { return items_; }

private:
    std::vector<DrawItem> items_;
};

//------------------------------------------------------------------------------
// 部品の画像の置き場（見た目ごとにまとめて作り、使い回す）
//------------------------------------------------------------------------------
struct PartSet
{
    std::unordered_map<std::string, Part> parts;
    const Part& Get(const std::string& name) const;
    bool Has(const std::string& name) const;
};

class PartCache
{
public:
    static PartCache& Instance();
    // key の部品一式（無ければ nullptr）
    const PartSet* Find(const std::string& key);
    // 作った一式をしまう（古いものから捨てる）
    const PartSet& Store(const std::string& key, PartSet set);
    int  Size() const { return static_cast<int>(sets_.size()); }
    void Clear();

private:
    std::unordered_map<std::string, PartSet> sets_;
    std::vector<std::string> order_;   // 古い順
};

} // namespace rig
} // namespace ecl

//==============================================================================
// QuadrupedModel.h : 四足の獣と竜の部品の見た目と骨の寸法（内部用）
//   狼（フォレストウルフ・ファングルフ）、溶岩のトカゲ（マグマリザード）、
//   世界を喰らう獣（ワールドイーター）、竜（ドレイク・ハッチリング・竜王・アビスドラゴン）。
//
//   部品（右向き・リグ単位。身長 160 の枠に合わせる）
//     胴の前（肩・胸）と胴の後ろ（腰・尻）を背骨の中ほどで重ね、走るときは背骨をしならせる。
//     首（竜は 3 節）・頭・下顎・口の中・耳（角）・たてがみ、
//     前脚（上腕・前腕・足先）・後脚（太もも・すね・かかと・足先）を 4 本、尾（3〜4 節）、竜は翼（腕と指）。
//==============================================================================
#pragma once

#include "Graphics/CharacterArt.h"
#include "Graphics/CharacterRig.h"
#include "Graphics/PartPainter.h"

#include <string>

namespace ecl {
namespace rig {
namespace quad {

enum class Kind
{
    Wolf,       // 狼
    Lizard,     // 溶岩のトカゲ
    Devourer,   // 世界を喰らう獣
    Dragon      // 竜
};

// 骨の寸法（右向き・足元が原点・上が負）
struct Build
{
    Vec2  mid;          // 背骨の中ほど（胴の前後の部品の支点）
    Vec2  shoulder;     // 肩（胴の前の部品から）
    Vec2  hip;          // 股関節（胴の後ろの部品から）
    Vec2  neckBase;     // 首の付け根（胴の前の部品から）
    Vec2  tailRoot;     // 尾の付け根（胴の後ろの部品から）
    Vec2  wingRoot;     // 翼の付け根（胴の前の部品から。竜だけ）
    float upper = 30.0f, fore = 36.0f, wrist = 6.0f;      // 前脚：上腕・前腕・手首の高さ
    float thigh = 30.0f, shin = 30.0f, hock = 20.0f;      // 後脚：太もも・すね・かかと
    int   neckSegs = 1;
    float neckLen = 24.0f;    // 首 1 節の長さ
    float neckRest = -2.36f;  // 首の付け根の角度（下向きが 0）
    float neckCurve = 0.0f;   // 節ごとの曲がり（竜の S 字）
    float neckR0 = 14.0f, neckR1 = 12.0f;   // 首の太さ（付け根・先）
    Vec2  jawHinge;           // 顎の支点（頭から）
    Vec2  earNear, earFar;    // 耳・角の付け根（頭から）
    Vec2  eye;                // 目（頭から）
    Vec2  mouth;              // 口の先（頭から。炎・光の出どころ）
    float jawOpen = 0.6f;     // 顎を開く最大の角度
    int   tailSegs = 3;
    float tailLen = 16.0f;    // 尾 1 節の長さ
    float tailRest = 1.0f;    // 尾の付け根の角度（下向きが 0、後ろが +π/2）
    float tailCurve = 0.3f;   // 節ごとの曲がり
    float farOffset = 7.0f;   // 奥の脚を前へずらす量
    float belly = 36.0f;      // 背骨の中ほどから腹の下まで
    float aspect = 0.87f;     // 当たり判定の 幅 / 高さ の基準（ずれた分だけ横に伸び縮みさせる）
    float headScale = 1.0f;   // 頭の大きさ
};

struct Look
{
    Kind     kind = Kind::Wolf;
    ColorRGB hide, dark, belly, claw, eye, glow, horn, membrane, mouth;
    unsigned int seed = 1u;
    Build    b;
};

Look MakeLook(const ActorArt& art, Kind kind);
std::string KeyOf(const Look& look, float density);
PartSet BuildParts(const Look& look, float density);

} // namespace quad
} // namespace rig
} // namespace ecl

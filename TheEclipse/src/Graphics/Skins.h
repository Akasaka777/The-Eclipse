//==============================================================================
// Skins.h : プレイヤーのスキン（見た目の組み合わせ）
//   髪・肌・瞳・コート・飾り・服・革・金属の色と、髪型・コートの生地（テクスチャ）をまとめたもの。
//   装備画面のプレビューで切り替えられ、セーブに残る。能力には影響しない。
//==============================================================================
#pragma once

#include "Common/Types.h"

namespace ecl {

// コートの生地
enum class CoatFabric
{
    Cloth,      // 織り布
    Leather,    // なめし革
    Brocade,    // 金糸の刺繍入りの布
    Scale       // 小札（うろこ状の札を綴った鎧下）
};

// 髪型
enum class HairStyle
{
    Short,      // 短い跳ね髪
    Ponytail,   // ひとつ結び
    Long        // 背中までの長髪
};

struct SkinDef
{
    const char* name;        // 名前
    const char* note;        // ひとこと説明（生地など）
    ColorRGB    hair;
    ColorRGB    skin;
    ColorRGB    eye;
    ColorRGB    coat;        // コート（weaponTint のときは武器種の色を使う）
    ColorRGB    trim;        // 縁取り・刺繍
    ColorRGB    inner;       // 中に着るシャツ
    ColorRGB    pants;
    ColorRGB    leather;     // ベルト・ブーツ・手袋
    ColorRGB    metal;       // 胸当て・肩当てなどの金属
    CoatFabric  fabric;
    HairStyle   hairStyle;
    bool        weaponTint;  // コートの色を武器種で変える（初期スキン）
};

int SkinCount();
// 範囲外は 0 番（初期スキン）
const SkinDef& SkinAt(int index);
int ClampSkin(int index);

} // namespace ecl

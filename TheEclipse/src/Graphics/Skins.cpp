#include "Graphics/Skins.h"

namespace ecl {

namespace {

const SkinDef kSkins[] = {
    { "蒼の剣士", "織り布のロングコート（武器で色が変わる）",
      ColorRGB(58, 44, 40), ColorRGB(246, 214, 192), ColorRGB(52, 150, 210),
      ColorRGB(48, 58, 84), ColorRGB(96, 196, 240), ColorRGB(232, 232, 226),
      ColorRGB(52, 54, 66), ColorRGB(104, 70, 48), ColorRGB(196, 204, 218),
      CoatFabric::Cloth, HairStyle::Short, true },
    { "紅蓮の剣士", "金糸の刺繍を入れた深紅のコート",
      ColorRGB(176, 52, 40), ColorRGB(244, 210, 186), ColorRGB(214, 120, 40),
      ColorRGB(128, 28, 36), ColorRGB(236, 190, 92), ColorRGB(240, 226, 200),
      ColorRGB(40, 32, 34), ColorRGB(86, 50, 36), ColorRGB(214, 176, 104),
      CoatFabric::Brocade, HairStyle::Ponytail, false },
    { "白銀の聖騎士", "白い布に金の縁取り。磨いた銀の装甲",
      ColorRGB(226, 228, 236), ColorRGB(248, 222, 204), ColorRGB(70, 120, 220),
      ColorRGB(226, 226, 232), ColorRGB(226, 186, 92), ColorRGB(150, 176, 220),
      ColorRGB(170, 174, 190), ColorRGB(150, 112, 74), ColorRGB(232, 236, 246),
      CoatFabric::Brocade, HairStyle::Long, false },
    { "漆黒の剣士", "黒くなめした革のコート",
      ColorRGB(30, 30, 38), ColorRGB(238, 208, 188), ColorRGB(150, 150, 170),
      ColorRGB(34, 34, 42), ColorRGB(170, 176, 196), ColorRGB(70, 72, 84),
      ColorRGB(26, 26, 32), ColorRGB(44, 38, 40), ColorRGB(96, 100, 114),
      CoatFabric::Leather, HairStyle::Short, false },
    { "翠風の狩人", "森の色の布に革の当て布",
      ColorRGB(222, 188, 116), ColorRGB(240, 206, 176), ColorRGB(60, 160, 96),
      ColorRGB(50, 92, 62), ColorRGB(196, 226, 120), ColorRGB(226, 214, 180),
      ColorRGB(84, 70, 52), ColorRGB(122, 86, 52), ColorRGB(184, 150, 96),
      CoatFabric::Cloth, HairStyle::Ponytail, false },
    { "宵闇の魔剣士", "紫の小札を綴った鎧下",
      ColorRGB(84, 64, 140), ColorRGB(236, 212, 214), ColorRGB(200, 90, 230),
      ColorRGB(64, 42, 96), ColorRGB(232, 120, 255), ColorRGB(52, 40, 70),
      ColorRGB(36, 30, 48), ColorRGB(58, 42, 64), ColorRGB(150, 140, 176),
      CoatFabric::Scale, HairStyle::Long, false },
};

constexpr int kSkinCount = static_cast<int>(sizeof(kSkins) / sizeof(kSkins[0]));

} // namespace

int SkinCount()
{
    return kSkinCount;
}

int ClampSkin(int index)
{
    return (index < 0 || index >= kSkinCount) ? 0 : index;
}

const SkinDef& SkinAt(int index)
{
    return kSkins[ClampSkin(index)];
}

} // namespace ecl

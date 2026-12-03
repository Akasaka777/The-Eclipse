//==============================================================================
// Inventory.h : 所持品・装備中スロット・強化処理
//==============================================================================
#pragma once

#include "Game/Consumable.h"
#include "Game/Equipment.h"
#include "Graphics/CharacterArt.h"

#include <map>
#include <string>
#include <vector>

namespace ecl {

//------------------------------------------------------------------------------
// 強化に必要なコスト
//------------------------------------------------------------------------------
struct UpgradeCost
{
    int   col = 0;
    int   material = 0;      // 使う強化結晶の個数（プレイヤーが選ぶ）
    float successRate = 1.0f;
    bool  possible = false;
    // この強化で伸びる割合の下限・上限（結晶が多いほど幅が広がる）
    float minGrowth = 0.0f;
    float maxGrowth = 0.0f;
};

//------------------------------------------------------------------------------
// 強化で使える強化結晶の個数
//------------------------------------------------------------------------------
constexpr int kMinUpgradeCrystals = 1;
constexpr int kMaxUpgradeCrystals = 10;

//------------------------------------------------------------------------------
// 1 回の強化の結果（攻撃力・クリティカル率・クリティカル倍率の伸び）
//------------------------------------------------------------------------------
struct UpgradeResult
{
    bool  success = false;
    Stats before;   // 強化前の能力値
    Stats after;    // 強化後の能力値
};

class Inventory
{
public:
    void AddItem(const EquipmentItem& item);
    void AddItems(const std::vector<EquipmentItem>& items);
    // セーブデータの読み込み用
    void Clear();
    void SetCurrency(int col, int material);

    std::vector<EquipmentItem>&       Items() { return items_; }
    const std::vector<EquipmentItem>& Items() const { return items_; }
    EquipmentItem*       FindByUid(int uid);
    const EquipmentItem* FindByUid(int uid) const;

    // 指定スロットの所持品（個体値・戦力順にソート済み）
    std::vector<const EquipmentItem*> ItemsForSlot(EquipSlot slot) const;

    // --- 装備 ---------------------------------------------------------------
    // アイテム本来のスロットへ装備する（武器は右手）
    bool Equip(int uid);
    // スロットを指定して装備する（武器を左手に持たせる場合など）
    bool EquipTo(int uid, EquipSlot slot);
    void Unequip(EquipSlot slot);

    // --- 二刀流 -------------------------------------------------------------
    // ユニークスキル「二刀流」を習得しているか（PlayerData から設定する）
    void SetDualWieldEnabled(bool enabled);
    bool DualWieldEnabled() const { return dualWieldEnabled_; }
    // 実際に両手へ武器を持っているか
    bool IsDualWielding() const;
    // 指定スロットにこのアイテムを装備できるか
    bool CanEquipTo(int uid, EquipSlot slot) const;
    int  EquippedUid(EquipSlot slot) const;
    const EquipmentItem* Equipped(EquipSlot slot) const;
    bool IsEquipped(int uid) const;
    // 装備中の合計ステータス（左手の武器は控えめに加算する）
    Stats EquippedStats() const;
    // 装備中のアクセサリーの倍率バフ（攻撃力 +5% など）
    StatRates EquippedRates() const;
    // 指定アイテムを指定スロットに装備した場合のステータス（比較表示用）
    Stats PreviewStats(int uid, EquipSlot slot) const;
    // 指定アイテムを指定スロットに装備した場合の倍率バフ（比較表示用）
    StatRates PreviewRates(int uid, EquipSlot slot) const;
    WeaponType CurrentWeaponType() const;
    // どちらかの手に武器を持っているか（素手ならソードスキルを使えない）
    bool HasWeaponEquipped() const;
    // 装備中のスキンからキャラクターの見た目を組み立てる
    // 装備から見た目を組み立てる（skin は Graphics/Skins.h の番号。見える防具は装備から決まる）
    ActorArt BuildAppearance(int skin = 0) const;

    // --- 強化 ---------------------------------------------------------------
    // 使う強化結晶の個数（1〜10）を指定して費用と伸び幅を求める
    UpgradeCost CalcUpgradeCost(int uid, int crystals) const;
    // 強化を実行する。戻り値は「実行できたか」（失敗時も col と結晶は消費）
    bool TryUpgrade(int uid, int crystals, UpgradeResult& outResult);

    // --- 耐久力 -------------------------------------------------------------
    // 装備中のスロットの装備を摩耗させる
    void ApplyWear(EquipSlot slot, float amount);
    // 装備中の武器すべてを摩耗させる
    //   二刀流で両手に持っている場合は、左右どちらの武器も摩耗する。
    void ApplyWeaponWear(float amount);
    // 装備中の防具すべてを摩耗させる
    void ApplyArmorWear(float amount);
    // 耐久力が尽きた装備を消滅させる（消えた装備名を返す）
    std::vector<std::string> DestroyBrokenItems();
    // 装備中に耐久力が残りわずかなものがあるか
    bool HasWornEquipment() const;

    // 修理費用（0 なら修理不要）
    int  RepairCost(int uid) const;
    bool Repair(int uid);
    // 所持品すべての修理費用と一括修理
    int  RepairAllCost() const;
    int  RepairAll();

    // --- 売却 ---------------------------------------------------------------
    int  SellValue(int uid) const;
    bool Sell(int uid);

    // --- 通貨・素材 ----------------------------------------------------------
    int  Col() const { return col_; }
    void AddCol(int amount);
    int  Material() const { return material_; }
    void AddMaterial(int amount);

    // --- 消費アイテム・素材（ID ごとの個数で持つ）-------------------------------
    int  ItemCount(int itemId) const;
    // 上限（回復・バフ 99 / 素材 999）を超えたぶんは捨てる。実際に増えた数を返す
    int  AddItemCount(int itemId, int count);
    // 1 つ使う（無ければ false）
    bool ConsumeItem(int itemId);
    // 1 個以上持っているアイテムの ID 一覧（定義順）
    std::vector<int> OwnedItemIds(ConsumableKind kind) const;

    // 戦闘で使うアイテムの装備枠（0 なら空）。個数が 0 になっても枠は残す
    int  QuickItem(QuickSlot slot) const;
    // 種類が枠に合わないアイテムは装備できない（0 を渡すと外す）
    bool SetQuickItem(QuickSlot slot, int itemId);

private:
    std::vector<EquipmentItem> items_;
    int equippedUid_[static_cast<int>(EquipSlot::Count)] = {};
    int col_ = 3000;
    int material_ = 20;
    std::map<int, int> itemCounts_;
    int quickItems_[kQuickSlotCount] = {};
    bool dualWieldEnabled_ = false;

    // 装備 uid の配列からステータスを合計する内部処理
    Stats StatsFromSlots(const int equipped[static_cast<int>(EquipSlot::Count)]) const;
    // 同じく倍率バフを合計する
    StatRates RatesFromSlots(const int equipped[static_cast<int>(EquipSlot::Count)]) const;
    // 「この装備をこのスロットに着けたら」の装備 uid 配列を組む
    void BuildPreviewSlots(int uid, EquipSlot slot,
                           int out[static_cast<int>(EquipSlot::Count)]) const;
};

} // namespace ecl

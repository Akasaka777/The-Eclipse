//==============================================================================
// PlayerData.h : プレイヤーの永続情報（レベル / 所持品 / スキル構成）
//==============================================================================
#pragma once

#include "Game/Ability.h"
#include "Game/Inventory.h"
#include "Game/SwordSkill.h"
#include "Game/UniqueSkill.h"

#include <string>
#include <utility>
#include <vector>

namespace ecl {

//------------------------------------------------------------------------------
// 隠しフロアの抽選の進み具合（隠しフロアのあるクエストごと）
//   attempts  : 前回の抽選のあとに挑んだ回数
//   threshold : この回数に達した挑戦で抽選する（10〜30。0 ならまだ決めていない）
//   lotteryHeld : 今の挑戦で抽選したか（クエストを終えたら数え直す。セーブしない）
//------------------------------------------------------------------------------
struct HiddenFloorProgress
{
    int  questId = 0;
    int  attempts = 0;
    int  threshold = 0;
    bool lotteryHeld = false;
};

// 挑戦を始めたときの抽選の結果
struct HiddenFloorDraw
{
    bool held = false;   // この挑戦で抽選したか
    bool won = false;    // 当たったか（当たれば隠しフロアへ進める）
};

class PlayerData
{
public:
    PlayerData();

    // 初期装備とスキルを設定する
    // 新規プレイの初期化（選んだ武器種の武器だけを配る）
    void SetupNewGame(WeaponType weapon = WeaponType::OneHandSword);

    const std::string& Name() const { return name_; }
    // プレイヤー名を設定する（空文字や長すぎる名前は調整される）
    void SetName(const std::string& name);
    // 名前の最大文字数
    static int MaxNameLength();
    // 見た目のスキン（Graphics/Skins.h の番号。能力には影響しない）
    int  Skin() const { return skin_; }
    void SetSkin(int index);
    int Level() const { return level_; }
    int Exp() const { return exp_; }
    int ExpToNext() const;

    // 経験値加算（上がったレベル数を返す）
    int AddExp(int amount);

    // レベルのみから決まる基礎能力
    Stats BaseStats() const;
    // 基礎 + 装備（ステータス振り分けは反映しない）
    Stats EquippedStats() const;
    // 基礎 + 装備 + ステータス振り分け
    Stats TotalStats() const;
    int   Power() const { return TotalStats().Power(); }

    // --- 振り分けステータス（STR / AGI / VIT / INT / LUK）----------------------
    const AbilityScores& Abilities() const { return abilities_; }
    int  Ability(ecl::Ability ability) const { return abilities_.Get(ability); }
    int  AbilityPoints() const { return abilityPoints_; }
    // 1 ポイント使って伸ばす（ポイントが無ければ false）
    bool SpendAbilityPoint(ecl::Ability ability, int amount = 1);
    void AddAbilityPoints(int amount);
    // ドロップ率の倍率（LUK で上がる）
    float DropRateMultiplier() const { return AbilityDropRate(abilities_); }
    // 獲得経験値の倍率（LUK で上がる）
    float ExpRateMultiplier() const { return AbilityExpRate(abilities_); }

    Inventory&       GetInventory() { return inventory_; }
    const Inventory& GetInventory() const { return inventory_; }

    WeaponType CurrentWeaponType() const { return inventory_.CurrentWeaponType(); }
    // 武器を持っているか（素手ではソードスキルを使えない）
    bool HasWeaponEquipped() const { return inventory_.HasWeaponEquipped(); }

    // --- スキル構成 ----------------------------------------------------------
    // 武器種に合わせてロードアウトを組み直す（未解放スキルは外れる）
    //   空いた枠を自動で埋めることはしない。
    void RefreshSkillLoadout();
    // 装備変更後に呼ぶ。使えるスキルの系統（武器種／ユニーク）が変わった場合は
    // スロットを初期スキルだけの状態に戻す。
    void RefreshSkillLoadoutForEquipment();
    // 今の系統の初期スキル（通常は武器種の起点スキル。無ければ 0）
    int  StarterSkillForCurrentSet() const;
    // スロットを初期スキルだけの状態に戻す
    void ResetSkillLoadoutToStarter();
    const SwordSkill* SkillAt(int slotIndex) const;
    // スロットへ装備（未解放・武器種違いは失敗）
    bool SetSkillAt(int slotIndex, int skillId);
    void ClearSkillSlot(int slotIndex);
    bool IsSkillEquipped(int skillId) const;
    // 装備中のスロット番号（未装備なら -1）
    int  SkillSlotOf(int skillId) const;
    // 今の装備でユニークスキル専用のスキルを使う状態か
    //   二刀流なら「両手に片手剣を持っている間」だけ true になり、
    //   その間は通常の片手剣スキルは使えない（独立した系統として扱う）。
    bool UsesUniqueSkillSet() const;
    // そのスキルを装備できるか（今の系統に合うスキルだけ装備できる）
    bool CanEquipSkill(int skillId) const;
    // そのスキルが今の系統のものか（未解放でも判定する）
    bool MatchesCurrentSkillSet(const SwordSkill& skill) const;
    const int* SkillLoadout() const { return skillLoadout_; }

    // --- スキルツリー ---------------------------------------------------------
    int  SkillPoints() const { return skillPoints_; }
    void AddSkillPoints(int amount);
    bool IsSkillUnlocked(int skillId) const;
    // 前提スキルを満たしているか（ポイント不足でも true）
    bool IsSkillReachable(int skillId) const;
    bool CanUnlockSkill(int skillId) const;
    bool UnlockSkill(int skillId);

    // --- スキルのレベル（ローグライクモード用。本編のスキルは常に Lv 1）-------------
    int  SkillLevel(int skillId) const;
    void SetSkillLevel(int skillId, int level);
    // スキルポイントを使わずに習得する（ローグライクで拾ったスキル）
    void GrantSkill(int skillId);
    // 習得していないことにする（スロットとレベルからも外す）
    void RevokeSkill(int skillId);
    // 習得済みのスキル・スロット・レベル・スキルポイントをすべて消す（ローグライクの開始時）
    void ClearSkillsForRun();

    // --- ローグライクの記録（本編のキャラに残す）-----------------------------------
    int  RoguelikeRuns() const { return roguelikeRuns_; }
    int  RoguelikeClears() const { return roguelikeClears_; }
    int  RoguelikeBestFloor() const { return roguelikeBestFloor_; }
    // ランを 1 回終えたら呼ぶ（floorReached はたどり着いたフロア。1 始まり）
    void RecordRoguelikeRun(bool cleared, int floorReached);
    void RestoreRoguelikeRecord(int runs, int clears, int bestFloor);

    // --- ユニークスキル -------------------------------------------------------
    // 習得中のユニークスキル（未習得なら None）
    UniqueSkillType UniqueSkill() const { return uniqueSkill_; }
    bool HasUniqueSkill() const { return uniqueSkill_ != UniqueSkillType::None; }
    bool HasDualWield() const { return uniqueSkill_ == UniqueSkillType::DualWield; }
    bool HasHolySword() const { return uniqueSkill_ == UniqueSkillType::HolySword; }
    // 神聖剣を習得し、かつ盾を装備しているか（ガードが完全無効化になる条件）
    bool HasPerfectGuard() const;
    // 解放条件を満たしたか（満たすとスキルメニューに現れる）
    bool IsUniqueSkillAvailable(UniqueSkillType type) const;
    // どれか 1 つでも解放条件を満たしていると、他は二度と手に入らない
    bool IsUniqueSkillLocked() const { return !availableUniqueSkills_.empty(); }
    // 解放条件を満たした時に呼ぶ。既に他のユニークスキルが解放済みなら false。
    // force（デバッグ用）を立てると締め切りを無視して解放できる。
    bool MakeUniqueSkillAvailable(UniqueSkillType type, bool force = false);
    // 習得する。既に別のユニークスキルを習得済みなら失敗する（force で上書き）
    bool AcquireUniqueSkill(UniqueSkillType type, bool force = false);
    // --- パリィの累計成功回数（神聖剣の解放条件）--------------------------------
    int  ParrySuccessCount() const { return parrySuccessCount_; }
    void AddParrySuccess(int count = 1);
    // 解放条件を満たしていれば解放する（解放できたら true）
    bool TryUnlockByParry();

    // デバッグ用: 全ユニークスキルを解放可能にする
    void DebugUnlockAllUniqueSkills();
    // デバッグ用: 指定したユニークスキルを解放して習得する（締め切りを無視）
    bool DebugAcquireUniqueSkill(UniqueSkillType type);
    // デバッグ用: レベルを上げる（スキルポイントも付く）
    void DebugAddLevel(int levels);
    // デバッグ用: 全武器のスキルツリーを解放する
    void DebugUnlockAllSkills();

    // 装備できるスキル数
    //   ユニークスキルの系統を使っている間だけ 3 つに減る。
    //   通常スキルの系統に戻せば 4 つに復活する。
    int SkillSlotLimit() const;

    // --- クエスト進行 --------------------------------------------------------
    bool IsQuestCleared(int questId) const;
    void MarkQuestCleared(int questId);

    // --- 隠しフロアの抽選 ------------------------------------------------------
    // 隠しフロアのあるクエストに挑むたびに呼ぶ。回数を数え、抽選の回なら抽選する
    HiddenFloorDraw BeginHiddenFloorAttempt(int questId);
    // そのクエストを終えたら呼ぶ（クリア・戦闘不能・リタイアのどれでも）。抽選した回なら数え直す
    void EndHiddenFloorAttempt(int questId);
    // 進み具合（まだ一度も挑んでいなければ nullptr）
    const HiddenFloorProgress* HiddenFloor(int questId) const;
    const std::vector<HiddenFloorProgress>& HiddenFloors() const { return hiddenFloors_; }
    // セーブから戻す
    void RestoreHiddenFloor(int questId, int attempts, int threshold);

    // --- セーブデータの復元 ---------------------------------------------------
    void RestoreProgress(int level, int exp, int skillPoints,
                         const std::vector<int>& unlockedSkills,
                         const std::vector<int>& clearedQuests,
                         const int skillLoadout[4],
                         UniqueSkillType uniqueSkill,
                         const std::vector<int>& availableUniqueSkills,
                         int parrySuccessCount);
    // セーブから振り分けステータスを戻す
    void RestoreAbilities(const AbilityScores& scores, int abilityPoints);
    const std::vector<int>& AvailableUniqueSkills() const { return availableUniqueSkills_; }
    // 装備を戻した後にスキル構成だけを復元し直す（系統は装備で決まるため）
    void RestoreSkillLoadout(const int skillLoadout[4]);

private:
    std::string name_ = "プレイヤー";
    int skin_ = 0;
    int level_ = 1;
    int exp_ = 0;
    Inventory inventory_;
    int skillLoadout_[4] = { 0, 0, 0, 0 };
    // 直近にロードアウトを組んだ時の系統（装備変更の検知用。セーブしない）
    WeaponType lastLoadoutWeapon_ = WeaponType::OneHandSword;
    bool       lastLoadoutUnique_ = false;
    int skillPoints_ = 3;
    UniqueSkillType uniqueSkill_ = UniqueSkillType::None;
    std::vector<int> availableUniqueSkills_;
    int parrySuccessCount_ = 0;
    AbilityScores abilities_;
    int abilityPoints_ = 0;
    std::vector<int> unlockedSkills_;
    std::vector<int> clearedQuests_;
    std::vector<HiddenFloorProgress> hiddenFloors_;
    // スキルのレベル（Lv 2 以上のものだけ持つ。ローグライク用でセーブしない）
    std::vector<std::pair<int, int>> skillLevels_;
    int roguelikeRuns_ = 0;
    int roguelikeClears_ = 0;
    int roguelikeBestFloor_ = 0;

    HiddenFloorProgress& HiddenFloorEntry(int questId);
};

} // namespace ecl

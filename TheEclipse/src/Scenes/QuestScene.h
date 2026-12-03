//==============================================================================
// QuestScene.h : クエスト（戦闘）シーン
//   2〜4 フロアを進み、最終フロアのボスを倒すとクリア。
//==============================================================================
#pragma once

#include "Core/Camera.h"
#include "Core/Scene.h"
#include "Game/Boss.h"
#include "Game/Combat.h"
#include "Game/Enemy.h"
#include "Game/Pickup.h"
#include "Game/Player.h"
#include "Game/QuestDatabase.h"
#include "Game/Stage.h"
#include "UI/BattleHud.h"
#include "UI/BattleMenu.h"
#include "UI/RogueShopPanel.h"
#include "UI/SkillDraftPanel.h"
#include "UI/SmithPanel.h"
#include "UI/UIWidgets.h"

#include <memory>
#include <vector>

namespace ecl {

class QuestScene : public Scene
{
public:
    QuestScene();

    void OnEnter(GameContext& context) override;
    void Update(float dt, GameContext& context, SceneManager& manager) override;
    void Draw(GameContext& context) override;

    // 戦闘中のプレイヤー（HUD やテストからの参照用）
    const Player& GetPlayer() const { return player_; }

private:
    enum class Phase
    {
        FloorIntro,  // フロア名の表示
        BossIntro,   // ボスフロアの登場演出（カメラがボスへ寄り、咆哮と名前の札）
        Battle,      // 戦闘中
        FloorClear,  // 全滅後、ゲートへ
        Victory,     // ボス撃破
        Defeat,      // 戦闘不能
        Finished     // リザルトへ遷移中
    };

    void LoadFloor(int index, GameContext& context);
    void SpawnFloorEnemies(const GameContext& context);
    // キャラクターの部品の絵を先に塗る（フロアの読み込み中に済ませ、戦闘中の引っかかりをなくす）
    void WarmCharacterArt();
    void UpdateActors(float dt, GameContext& context);
    void ResolveHitBoxes(GameContext& context);
    void ResolveProjectiles(GameContext& context);
    void CleanupDead(GameContext& context);
    // 装備を消耗させ、壊れたらその場で反映する
    void WearEquipment(GameContext& context, EquipSlot slot, float amount);
    // 持っている武器すべて（二刀流なら左右とも）を摩耗させる
    void WearWeapons(GameContext& context, float amount);
    void WearArmor(GameContext& context, float amount);
    // 壊れた装備を取り除き、プレイヤーへ反映する
    void HandleBrokenEquipment(GameContext& context);
    void DrawBreakNotice() const;
    void UpdateFloorTransition(float dt, GameContext& context);
    // パリィ成功時の共通処理（攻撃者をよろけさせる）
    void HandleParrySuccess(GameContext& context);
    // アイテムスライダーで選んでいる枠のアイテムを使う
    void UseQuickItem(GameContext& context);
    // ID からアクターを探す
    Actor* FindActorById(int actorId);
    void FinishQuest(bool cleared, bool retired, GameContext& context);

    // --- ボスの登場演出 ---------------------------------------------------------
    void StartBossIntro();
    void UpdateBossIntro(float dt, const Input& input);
    void EndBossIntro();
    // 演出中のカメラの狙い（ワールド X）
    float BossIntroCameraX() const;
    void DrawBossIntro() const;

    void DrawWorld(const GameContext& context);
    void DrawBanner() const;
    void DrawDefeatOverlay() const;
    void DrawVictoryOverlay() const;

    int  AliveEnemyCount() const;
    bool BossAlive() const;

    // --- 隠しフロア -------------------------------------------------------------
    //   フロアの番号は floors の順。隠しフロアのあるクエストでは、FloorCount() 番目が隠しフロア。
    const FloorDef& FloorAt(int index) const;
    int  LastFloorIndex() const;
    bool IsHiddenFloor(int index) const;
    // 最後のボスを倒したあと、抽選に当たっていれば隠しフロアへのゲートを開く
    void OpenHiddenGate();

    // --- ボスラッシュ -------------------------------------------------------------
    // 中ボスを倒したフロアのゲートを開く（最後のフロア以外）
    void OpenBossRushGate();
    // 最後のフロアで中ボスを倒したあと、最後のボスを出して登場演出を始める
    void SpawnFinalBoss();
    // 今のフロアの中ボスを倒すと最後のボスが出るか（まだ出していない）
    bool FinalBossPending() const;

    // --- ローグライクモード ----------------------------------------------------------
    //   GameContext::roguelike が立っているときは、生成したフロア（roguelike.quest）を進む。
    //   敵は col・アイテム・強化結晶・スキル（ボスは装備も）をその場に落とし、フロアの施設で
    //   買い物と強化ができる。倒れたら（リタイアしても）ランの成果はすべて失う。
    bool  IsRoguelike() const { return roguelike_; }
    // フロアの敵・ボスの強さの倍率（フロアで決めていればそれ、無ければクエストの値）
    float FloorPowerScale(const FloorDef& floor) const;
    // 施設・スキル選択の画面を開いているか（開いている間はゲームが止まる）
    bool  RoguelikePanelOpen() const;
    void  UpdateRoguelikePanels(float dt, const Input& input, GameContext& context);
    void  UpdateFacilities(const Input& input, GameContext& context);
    void  UpdatePickups(float dt, GameContext& context);
    void  HandlePickups(const std::vector<Pickup>& collected, GameContext& context);
    void  OpenNextDraft(GameContext& context);
    // ランのキャラに経験値を渡す（levelShare は「次のレベルまでの何割か」。
    //   レベルが上がったらステータスを自動で振り、少し回復する）。渡した経験値を返す
    int   GrantRunExp(float levelShare, GameContext& context);
    void  DropMobLoot(const Enemy& enemy, GameContext& context);
    void  DropBossLoot(GameContext& context);
    // 入口の前に立っている施設（今のフロアの facilities の番号。いなければ -1）
    int   FacilityNear() const;
    bool  EnemyNear(float x, float range) const;
    void  DrawFacilities() const;
    void  DrawRunInfo(const GameContext& context) const;
    void  ShowRunNotice(const std::string& text, bool good = true);
    void  FinishRoguelike(bool cleared, bool retired, GameContext& context);

    // --- デバッグモード -------------------------------------------------------
    void UpdateDebug(const Input& input, GameContext& context);
    void DrawDebugOverlay(const GameContext& context) const;
    // フロア移動のボタン（◀ / 1F〜 / ボス / ▶）を情報パネルの中に並べる（フロア数はクエストで変わる）
    void LayoutDebugFloorButtons();
    void UpdateDebugFloorButtons(const Input& input, float dt);
    // いまフロアを移動できるか（暗転中・撃破後・戦闘不能のあとは移動しない）
    bool DebugFloorMoveAllowed() const;
    // 暗転してから index のフロアを読み込む
    void DebugMoveToFloor(int index);
    // 「2F」「ボスフロア」「隠しフロア」などの呼び名
    std::string DebugFloorName(int index) const;

    const QuestDef* quest_ = nullptr;
    // ローグライクモード
    bool  roguelike_ = false;
    PickupField pickups_;
    ui::SkillDraftPanel draft_;
    ui::RogueShopPanel  shop_;
    ui::SmithPanel      smith_;
    int   pendingDrafts_ = 0;      // まだ選んでいないスキル（続けて拾ったとき）
    int   nearFacility_ = -1;
    std::string runNotice_;
    bool  runNoticeGood_ = true;
    float runNoticeTimer_ = 0.0f;
    float worldTime_ = 0.0f;       // 拾い物・施設の動き用
    Stage  stage_;
    Player player_;
    Camera camera_;
    CombatSystem combat_;
    std::vector<std::unique_ptr<Enemy>> enemies_;
    std::unique_ptr<Boss> boss_;

    ui::BattleHud  hud_;
    ui::BattleMenu menu_;

    Phase phase_ = Phase::FloorIntro;
    int   floorIndex_ = 0;
    float phaseTimer_ = 0.0f;
    float questTime_ = 0.0f;
    float hitStop_ = 0.0f;

    // フロア間の暗転
    bool  transitioning_ = false;
    float transitionAlpha_ = 0.0f;
    int   pendingFloor_ = 0;
    std::string transitionText_;   // 暗転中に出す文字

    // ボスの登場演出
    float bossIntroTimer_ = 0.0f;
    bool  bossIntroRoared_ = false;
    bool  bossIntroSkipped_ = false;
    float bossIntroOutroFromX_ = 0.0f;   // 戻りのパンを始めたときのカメラ位置
    bool  bossIntroOutroStarted_ = false;

    // バナー表示
    std::string bannerMain_;
    std::string bannerSub_;
    float bannerTimer_ = 0.0f;

    // 集計
    int   enemiesDefeated_ = 0;
    int   totalDamage_ = 0;
    int   damageTaken_ = 0;
    int   expGained_ = 0;
    int   colGained_ = 0;
    bool  bossRewardGranted_ = false;

    // 隠しフロア
    bool  hiddenLotteryHeld_ = false;   // 今回の挑戦で抽選したか
    bool  hiddenRoute_ = false;         // 抽選に当たったか（最後のボスを倒すと隠しフロアへのゲートが開く）
    bool  mainBossDefeated_ = false;    // 最後のボス（隠しボスではない）を倒したか
    bool  hiddenFloorReached_ = false;  // 隠しフロアに入ったか
    bool  hiddenBossDefeated_ = false;  // 隠しボスを倒したか

    // ボスラッシュ
    bool  finalBossSpawned_ = false;    // 最後のフロアで最後のボスを出したか
    bool  awaitingFinalBoss_ = false;   // 中ボスを倒して、最後のボスが現れるのを待っている
    float finalBossTimer_ = 0.0f;
    int   combo_ = 0;
    int   maxCombo_ = 0;
    int   parryCount_ = 0;

    // クエスト中に壊れた装備（リザルトで報告する）
    std::vector<std::string> brokenItems_;
    // 破損通知の表示
    std::string breakNotice_;
    float breakNoticeTimer_ = 0.0f;
    float comboTimer_ = 0.0f;

    // デバッグ
    bool  debugInvincible_ = false;
    bool  debugShowHitBoxes_ = false;
    std::string debugMessage_;
    float debugMessageTimer_ = 0.0f;
    // フロア移動のボタン
    ui::Button debugPrevFloorButton_;
    ui::Button debugNextFloorButton_;
    std::vector<ui::Button> debugFloorButtons_;
    ui::Button debugHiddenFloorButton_;   // 「隠しフロア」（隠しフロアのあるクエストだけ押せる）
    bool  debugClickConsumed_ = false;   // ボタンを押したフレームは、同じクリックで攻撃しない
};

} // namespace ecl

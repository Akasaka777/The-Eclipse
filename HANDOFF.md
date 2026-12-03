# HANDOFF（引き継ぎメモ）

前のセッションの会話は読めない前提で、このファイルだけで作業を再開できるようにまとめたものです。
**【確認済み】** は実際に動かして・見て確かめたこと、**【推測】** は確かめていないことです。

- 作成日：2026-11-05
- リポジトリ：`Akasaka777/The-Eclipse`（https://github.com/Akasaka777/The-Eclipse）
- 作業ブランチ：`claude/cool-clarke-2e2wss`（`main` は「Initial commit」だけで、作業はすべてこのブランチ）
- 公開済みの最新版：v0.7.0（コミット `bdfe659`）。このファイルは v0.7.1 として push（下の「0.」を参照）
- 2026-11-05 追記：v0.7.1 の公開を確認。続けて「左上のプレイヤーステータスのグラフィック向上」を v0.8.0、
  「HP / MP バーの流れるハイライトをなくす」を v0.8.1、「公式サイトにつながらないときは DXライブラリのキャッシュを使う」を
  v0.8.2 として push（下の「2.」の表）
- 2026-11-20 追記：「端でカメラをゆっくり止める」「LUK で獲得経験値を上げる」を v0.9.0 として push（下の「2.」の表）
- 2026-11-22 追記：ゲーム名を **Ars Gladii** に変更し、竜王の火山の隠しフロア・隠しボス・黒い剣・開発者モードのボタンを
  v0.10.0 として push（下の「2.」の表）。リポジトリ名・プロジェクト名・フォルダ名（TheEclipse）は変えていない
- 2026-11-22 追記：タイトル画面の背景とサブタイトルを Ars Gladii に合わせて作り直し、v0.10.1 として push
- 2026-11-23 追記：ボスフロアのゲート削除・アイテムの待ち時間・推奨戦力の見直し・リザルトの素材の列・
  100 層「世界終焉の玉座」（ボスラッシュ）・歩いて回れるホームの街を v0.11.0 として push（下の「2.」の表）
- 2026-11-28 追記：ローグライクモード（迷宮の門・持ち込み不可・ランダム生成・ドロップ・スキルの Lv・パーマデス）を
  v0.12.0 として push（下の「2.」の表）
- 2026-12-03 追記：キャラクターの描画を 2D パーツアニメーションに作り直し（プレイヤー 5.5 頭身・斜め前向き・スキン 6 種、
  敵とボスすべて）、v0.13.0 として push（下の「2.」の表）

---

## 0. 最初に守ること（作業の決まり）

- **やり取り・コードのコメント・UI の文字・コミットメッセージ・README は日本語。**
- **`CLAUDE.md` を必ず読む。** 「変更を GitHub に push するときは命名規定でバージョンを上げ、そのつど Releases に公開する」
  という決まりがある（ユーザーの指示。2026-10-27）。
  - 命名規定：ゲーム内は `Ver. X.Y.Z`、タグ・Releases は `vX.Y.Z`。
    X＝大規模改修・互換性のない変更（Y・Z を 0 に）、Y＝新ステージ・新機能・大幅なバランス調整（Z を 0 に）、
    Z＝細かなバグ修正・誤字・軽微な調整。
  - 1 回に複数の種類が入るときは大きい方に合わせる（新機能＋修正なら Y）。← これは規定に無かったので前任が決めた解釈。
  - このファイルを追加するだけの push も、この決まりに従って Z を上げた（v0.7.1。ゲームの中身は v0.7.0 と同じ）。
- push 先は指定されたブランチだけ（前回は `claude/cool-clarke-2e2wss`。次のセッションで別のブランチ名を
  指定されたらそちらに従う）。`git push -u origin <ブランチ名>`。
- **プルリクエストはユーザーに頼まれるまで作らない。**
- コミットメッセージの末尾にはセッションの指示にある帰属行（`Co-Authored-By: …` と `Claude-Session: …`）を付ける。
  モデル名・モデル ID はコミット・README・コードに書かない。
- `gh` コマンドは使えない。GitHub の Actions・Releases の確認は GitHub の MCP ツール
  （`mcp__github__actions_list` / `actions_get` / `get_job_logs` / `get_release_by_tag` / `list_releases`）を使う。

---

## 1. タスクの目的と完了条件

### 目的
DxLib / C++17 / Visual Studio 2022 / 1920x1080 の横スクロール 2D アクション RPG「The Eclipse」に、
ユーザーから来る「変更・修正・追加」の依頼を順に実装していく。

### 1 件の依頼の完了条件（これまでの進め方）
1. 実装する（Windows 専用の API 以外は Linux のテスト環境で動かして確かめる。下の「付録」）
2. テストを足して全部通す（壊して NG になることも確かめる）
3. README（と必要なら CHANGELOG）を更新する
4. `Version.h` と `CHANGELOG.md` を命名規定で上げ、同じコミットで push する
5. GitHub Actions の「リリース」が成功し、Releases に `vX.Y.Z` と zip が載ったことを MCP ツールで確かめる
6. 日本語で報告する（スクリーンショットはテスト環境の簡易描画であることを添える）

### いまの状態【確認済み】
- ユーザーからの依頼はすべて完了（最後はキャラクター描画の作り直し＝v0.13.0）。**未着手の依頼は無い。**
- Releases に各版が zip 付きで載っている（v0.12.0 までは MCP で確認済み。v0.13.0 は下の「7.」の 1）。
  https://github.com/Akasaka777/The-Eclipse/releases

---

## 2. 完了したこと

| 版 / コミット | 依頼（要約） | やったこと |
|---|---|---|
| `c25653b` | 二刀流の左手を奥に・ショップの購入数・ボスの形態変化・HP バー・ボス名・キー設定・リザルトの開放演出・HP バー本数 3〜10 | すべて実装 |
| `eefd90e` | ボスフロア到着時のボス演出 | 登場演出（パン・咆哮・名前の札・HP バーが溜まる） |
| `eb286dc` | リザルトの戦闘記録からユニークスキル通知を削除・HP バーを湾曲・名前を頭上・マウスのサイドボタン | 実装 |
| `744605a` → `93a17c5` → `99ccc75` → `532588d` | HP バーの形の試行錯誤（下の「4.」） | 最終的に「小さなまっすぐのバーを顔の右横」 |
| `abab403` | ボス名が左にずれる→小さく／バーの上で真ん中に | 名前を 14px にしてバーの上の中央へ |
| `0aec2fc`（v0.6.0） | ゲームのバージョンを追加・過去のバージョンを GitHub からダウンロード可能に | `Version.h`・`CHANGELOG.md`・リリース用ワークフロー。v0.1.0〜v0.6.0 を公開 |
| `770272a` | クエストのデバッグモードにフロア移動ボタン | ◀ / 1F〜 / ボス / ▶ |
| `bdfe659`（v0.7.0） | 今後は命名規定に従って GitHub に投稿 | 規定を README・Version.h・CLAUDE.md に記載。表記を `Ver. X.Y.Z` に。v0.7.0 を公開 |
| v0.8.0 | 画面左上のプレイヤーステータス（アイコン・HP・MP）のグラフィックを向上 | `UI/BattleHud.*` の `DrawPlayerStatus` / `DrawPortrait` を作り直し（丸いメダル・レベルの札・薄れる板・目盛りとつやのあるバー・被弾 / 回復の光・瀕死の赤い脈動）。配置は `BattleHud::StatusLayout()`、定数は `BattleHud.cpp` 冒頭 |
| v0.8.1 | プレイヤーの HP バーと MP バーの流れるハイライトをなくす | `DrawGauge` の流れる光と `kShimmer*` を削除（先端の光・被弾 / 回復の光・瀕死の脈動は残す）。**流れる光を戻さないこと** |
| v0.8.2 | リリースで DXライブラリの公式サイトにつながらないときはキャッシュを使う | v0.8.1 の 1 回目のリリースが公式サイトへの接続の時間切れ（WinError 10060）で失敗したため。`release.py` の `dxlib-url` は 3 回読み直し、だめなら `url=`（空）を出して止めない。ワークフローは url が空のとき `actions/cache/restore@v4`（`restore-keys: dxlib-http`、`fail-on-cache-miss`）で前回のキャッシュを使う |
| v0.9.0 | 端でカメラがいきなり止まる → 端に近づくとカメラを遅くする／LUK で経験値の獲得倍率を上げる | カメラ：`Core/Camera.*` の `EaseIntoRange` と `kCameraEdgeEase = 240`（追従の目標を端の内側 240px から寄せ、外側 240px でちょうど端。ボス登場演出は `SnapToTarget(false)` / `Update(dt, false)` で今までどおり）。LUK：`Game/Ability.*` の `kLukExpRatePerPoint = 0.01` と `AbilityExpRate`、`PlayerData::ExpRateMultiplier`、`QuestScene::FinishQuest` で合計に掛けて四捨五入（`QuestResult::expRate`）。ステータス画面に「獲得経験値」の行、リザルトに「LUK 補正 ×1.20 込み」 |
| v0.10.0 | ゲーム名を Ars Gladii に／竜王の火山に隠しフロア（10〜30 回に 1 回の抽選）／隠しボス ヴァジュラ・ラグナシュラ（上半身の仏像・腕 6 本・空から遠距離、たまに降りる）／黒い剣（1%・戦力 700〜710・クエスト詳細に出さない）／開発者モードに「隠しフロア」「隠しクエスト」 | 名前：`config::kGameTitle`。リリース：`release.py` の `product()` / `RENAMED_VERSION = (0,10,0)` で zip・exe・題名を版ごとに切り替え（ワークフローは `matrix.asset` / `matrix.title`）。抽選：`QuestDatabase.h` の `kHiddenFloor*`（確率 50% は**仕様に無く私が決めた**）、`PlayerData::Begin/EndHiddenFloorAttempt`、セーブの `hiddenfloor` 行。隠しフロア：`QuestDef::hasHiddenFloor / hiddenFloor / hiddenBoss*`（floors には含めず、番号は `FloorCount()`）、`QuestScene::FloorAt / IsHiddenFloor / OpenHiddenGate`、テーマ `StageTheme::Sanctum`。ボス：`kVajraBossId = 6`、`BossDef::flying / hoverHeight = 240`、攻撃 `SkyVolley / SkyThunder / SkyHalo / DiveSlam`、描画 `ArtStyle::Statue`（`CharacterArt.cpp` の `DrawStatue`）、雷 `CombatSystem::AddBolt`。剣：`kBlackSwordId = 170`、個体値 98〜100 で落とす。隠しクエストのボタンは**未実装の案内だけ** |
| v0.12.0 | ローグライクモード（全クエストクリアで解放・デバッグに「クエストをすべてクリア」・持ち込み不可・ランダムなマップ・ランダムな場所のショップと鍛冶屋・敵はランダム・col / アイテム / 装備のドロップ・ラスボスから低確率で装備・雑魚敵は装備を落とさない・パーマデス・装備を強化して強くなる・スキルのドロップと選択・同じスキルで Lv アップ（最大 Lv 5）） | 中身：`Game/Roguelike.*`（`rogue::RunState`・`GenerateRun`・`StartRun / EndRun`・`RollMobDrop / RollBossDrop`・`DraftSkills / ApplySkillPick`・`ShopAt / Buy`）、拾い物 `Game/Pickup.*`、画面 `UI/RoguelikePanel.*`（迷宮の門）・`UI/SkillDraftPanel.*`・`UI/RogueShopPanel.*`。**ランの間は `GameContext::player` をランのキャラにして、本編のキャラは `roguelike.mainPlayer` にしまう**（`SaveSystem::Save` は `roguelike.active` のとき mainPlayer を書く）。戦闘は `QuestScene` を使い回す（`roguelike_`・`FloorDef::enemyPowerScale` / `facilities`・`FinishRoguelike`）。ボスと敵はローグライク用の写し（ID 100 + 元の ID）。スキルの Lv は `PlayerData::SkillLevel`（`SwordSkill.h` の `kMaxSkillLevel` など、セーブしない）。**私が決めたこと**：3 階層 × 4 フロア、Lv 1・初期装備・ポーション 3 個・0 col から、経験値は「次のレベルまでの割合」（雑魚 0.24・ボス 1.2）、レベルアップの振り分けは自動、階層のボスは装備を必ず落とす、ラスボスの装備（ラビリンスシリーズ 11 点・10%）はクリアしたときだけ本編へ持ち帰る、スキルは今の 4 スロットだけを持つ（入れ替えたら忘れる）、近くに敵がいると施設に入れない、ランの途中からは再開できない |
| v0.11.0 | ボスのステージのゲートを削除／アイテムのクールタイムを効果が強いほど長く／森・石牢・祭壇の推奨戦力を見直し（火山が 50 層）／リザルトのドロップ装備の隣に素材／100 層「世界終焉の玉座」（推奨 55,000・5 フロア・ボスラッシュ・中ボス 5 体・最後のボス アークゼノス・武器全種とエンドワールドシリーズ）／ホームに歩いて回れる街 | ゲート：`Stage::DrawGate` で `IsBossFloor()` かつ閉じているときは描かない。待ち時間：`ConsumableDef::UseCooldown()`（`Consumable.h` の `kItemCooldown*`）、`Player::itemCooldownMax_`、HUD の札に残り秒数。推奨戦力：`RecommendedPowerForFloor`（`kPowerAnchor*`）と `QuestDef::floorLevel`（森 1 / 石牢 12 / 祭壇 25 / 火山 50 / 玉座 100）。**層の割り振りと、石牢 ×1.98・祭壇 ×4.66 の敵と報酬の引き上げは私が決めた**（ユーザーの指示は「バランスよく。100 層は 50,000〜100,000 なら可」）。リザルト：`ResultScene` の `kRewardPanel` / `MakeRewardLayout` / `DrawDropColumn` / `DrawMaterialColumn`（はみ出しも修正）。ボスラッシュ：`QuestDef::bossRush`、`FloorDef::finalBossId`、`QuestScene::OpenBossRushGate / SpawnFinalBoss / FinalBossPending / awaitingFinalBoss_`（`kFinalBossDelay = 2.8`）。ボス：ID 7〜12（`kWorldEaterBossId`〜`kArcXenosBossId`）、`BossDef::attackNames`、描画 `ArtStyle::Sovereign`（`DrawHumanoid` の中で翼・光輪・冠）、背景 `StageTheme::Throne`。**4・5 体目の中ボスの名前（ヴォイド・コロッサス / ネメシス・インフェルノ）とボスの強さは私が決めた**（戦力 55,000 の基準＝Lv 99・エンドワールド一式・個体値 100・+14 で 54,356）。装備：ID 180〜184・205・215・225・233・243・253（`IsEndWorldSetItem`）。素材 1214〜1216。街：`Scenes/HomeTown.*`（`kBuildings`・`kDoorRange`・`kTownWidth = 4400`）、`HomeScene::nearBuilding_`、ENTER（`GameAction::Confirm`）で入る |
| v0.13.0 | キャラクター：プレイヤーは 5〜6 頭身・斜め前から見た顔と装備が見えるデザイン／プレイヤーも敵もドット絵・絵文字・文字記号・単純な丸や四角で代用しない／頭・胴・左右の腕・左右の脚・武器・髪・顔を独立した部品にして関節の支点で回す 2D パーツアニメーション／重なりに隙間や切断面を出さない／装備や腕の前後関係を調節／スキンとテクスチャを追加 | 塗り：`Graphics/Painter.*`（マスク・パス・ぼかし・ノイズ・キャンバス）と `PartPainter.*`（リグ単位で部品を塗る・材質 `Mat`・質感 `Tex`・縁取りの画像を別に作る `Finish`）。骨組み：`CharacterRig.*`（`Xf`・`Joint`（2 本の骨の IK）・`ClampReach`・`DrawList`：**同じ組の部品は縁取りを全部描いてから中身を描く**ので内側に線が出ない・`PartCache`（上限 `kMaxSets`、古いものから画像ごと捨てる））。リグ：人型 `HumanoidRig.cpp`（部品 `HumanoidParts.cpp`・武器と盾 `WeaponParts.cpp`）、四足獣と竜 `QuadrupedRig.cpp`（`MakeBuild` の骨の寸法・`MakeQPose`、部品 `QuadrupedParts.cpp`）、`GolemRig.cpp`・`WispRig.cpp`・`StatueRig.cpp`、共通 `RigCommon.*`・`RigKit.h`。入口 `CharacterArt.cpp` の `DrawRig`（**旧来の図形の描画と `DrawWeapon` は削除**）。見た目の作り分けは `ActorArt::look`（`kLookLizard / kLookDevourer / kLookVoid / kLookFlame`、`EnemyDef::look` / `BossDef::look`）。スキン：`Graphics/Skins.*`（6 種）、`PlayerData::Skin / SetSkin`、セーブの `skin` 行、`Inventory::BuildAppearance(skin)`（着けた防具スロットを `ActorArt::gear` に）、装備画面のプレビューの ◀ ▶（`EquipPanel::skinPrev/NextButton_`）、ローグライクへ持ち込み。奥の暗さは `ActorArt::shade`（色を変えないのでキャッシュが効く）。フロアの読み込み中に部品の絵を先に塗る `QuestScene::WarmCharacterArt` → `WarmActorArt`（`rig::BeginWarm / EndWarm` の間は塗るだけで描かない。手前と奥（`config::kFarScale`）の 2 つの大きさで塗る。中ボスのあとのボスは `Boss::ArtOf(def)` で見た目を作って塗る）。ボスの HP バーは `MeasureActorHead`（`rig::BeginHeadProbe / EndHeadProbe` の間は描かず `Scene::Face` の位置だけ覚える）で顔を測る。**私が決めたこと**：5.5 頭身、スキン 6 種の名前と配色、敵の見た目の作り分け（コボルドは犬頭、ネメシスは骨の仮面など）、防具はスロットごとに決まった形（額当て・胸当て・肩当て・籠手・すね当て）で個々の装備ごとには変えない |
| v0.10.1 | タイトル画面を Ars Gladii に合う背景・サブタイトルへ | `Scenes/TitleScene.cpp` の `DrawTitleBackground`（夜明けの空・朝日と光の筋・山並み・丘・`PlantedSword`・`GreatSword`・火の粉・`Vignette`）。サブタイトル `kTitleSubtitle`「― 剣は技となり、技は道となる ―」、添え書き `kTitleCaption`、金色 `kTitleGold`（ボタンの縁も） |

過去の版とコミットの対応（`CHANGELOG.md` に書いてある）：
v0.1.0=`27072c7`、v0.2.0=`fcc879d`、v0.3.0=`9c6c725`、v0.4.0=`dd109be`、v0.5.0=`d81fcf4`、
v0.6.0=`0aec2fc`、v0.7.0=`bdfe659`。v0.5.0 以前はバージョンの仕組みを入れる前のコミットを後からビルドしたもの。

---

## 3. 変更したファイルと要点（`d81fcf4..HEAD`）

### ボスの HP バー・形態変化・登場演出
- `TheEclipse/src/Game/Boss.h / Boss.cpp`
  - HP バー本数 `kMinBossHpBars = 3`〜`kMaxBossHpBars = 10`。`Setup(def, pos, powerScale, hpBars)`。
  - 1 本削りきるごとに形態変化。1 回の攻撃でバーの境目までしか削れない（`ApplyDirectDamage` で上限）。
    デバッグの殲滅用に `ForceKill`。`HpBarFill(ratio, index, bars)` で各バーの残量。
  - 登場演出用：`HoldIntro` / `RevealHpBars` / `SetIntroRoar` / `barReveal_`。
  - 表示：`HeadCircle()` で顔の位置（竜・獣は体の前、振り向くと `headSide_` でなめらかに移る）、
    `HpBarLayout()` でバーと名前の位置、`DrawHpBars()` で描画。定数は `Boss.cpp` の HP バーの節：
    ```cpp
    constexpr float kHpBarWidth = 72.0f;   kHpBarHeight = 7.0f;  kHpBarGap = 7.0f;  kHpBarStagger = 2.0f;
    constexpr float kHpBarFaceGap = 12.0f; kHpBarNameGap = 6.0f; kHpBarNameMargin = 8.0f;
    constexpr FontSize kHpBarNameFont = FontSize::Tiny;   // 14px
    ```
  - 配置：いちばん下のバーが顔の高さ、上へ重ねる（上ほど 2px 右）。上のバーから右端→左へ減る。
    名前はいちばん上のバーの上でバー全体の中央（画面端では内側に寄せる）、その上に赤いひし形、さらに上に攻撃の予告。
- `TheEclipse/src/Game/QuestDatabase.h / .cpp`：`QuestDef::bossHpBars`（0 なら推奨戦力から）、
  `BossHpBarCountForPower()`：推奨戦力 1500 で 4 本、以降 2 倍ごとに +1（`kBossHpBarBasePower` / `kBossHpBarPowerStep`）。
- `TheEclipse/src/Scenes/QuestScene.h / .cpp`：`Phase::BossIntro` と `StartBossIntro` / `UpdateBossIntro` /
  `EndBossIntro` / `BossIntroCameraX` / `DrawBossIntro`、時間は冒頭の `kBossIntro*`。演出中は HUD を隠す。

### デバッグモードのフロア移動（v0.7.0）
- `TheEclipse/src/Scenes/QuestScene.h / .cpp`
  - 情報パネル（左上、`DebugPanelRect()` = x28 y254 w420 h230）の下の段に ◀ / 1F〜 / ボス / ▶。
  - `LayoutDebugFloorButtons()`（`OnEnter` で）、`UpdateDebugFloorButtons()`、`DebugFloorMoveAllowed()`、
    `DebugMoveToFloor()`、`DebugFloorName()`。
  - ゲートと同じ暗転（`transitioning_` / `pendingFloor_`）で移動。暗転の文字は `transitionText_`。
  - 押せない場面：いるフロア・暗転中・Victory / Defeat / Finished。ボタンのクリックは `debugClickConsumed_` で攻撃に回さない。

### キー設定（マウスのサイドボタン含む）
- `TheEclipse/src/Core/KeyConfig.h / .cpp`（新規）：アクションごとに 2 枠。入力コードは 0〜255 がキー、
  `1000 + MouseButton`（Left, Right, Middle, SideBack=3, SideForward=4）がマウス、-1 が未設定。
  メニュー・決定・取り消しは固定。同じ入力は入れ替え。
- `TheEclipse/src/Core/Input.h / .cpp`：`ApplyKeyConfig`、`FirstPressedKey`。サイドボタンは DxLib の
  `MOUSE_INPUT_4/5` に加え、Windows では `GetAsyncKeyState(VK_XBUTTON1/2)` も見る（`Input.cpp` 56〜57 行）。
- `TheEclipse/src/UI/KeyConfigPanel.h / .cpp`（新規）、`UI/SettingsPanel.*`（「キー設定を変更」ボタン・操作一覧）、
  `UI/BattleHud.cpp`（キー表示）、`Game/SaveData.cpp`（`keybind` 行で保存）、`Core/GameConfig.h`（`settings.keys`）。

### そのほか
- `Graphics/CharacterArt.cpp`：二刀流の左手の武器を体の奥に描く。
- `UI/ShopPanel.*`・`UI/ItemPanel.cpp`：購入数の増減ボタン。
- `Scenes/ResultScene.*`・`Game/GameContext.h`：習得・開放したものを暗転＋中央に出す。戦闘記録の通知は削除。
- `Scenes/HomeScene.cpp`：設定の中の画面を ESC で閉じると設定が開き直す不具合を修正。

### バージョンと Releases（v0.6.0〜）
- `TheEclipse/src/Core/Version.h`（新規）：
  ```cpp
  constexpr const char* kVersion = "0.7.1";          // このファイルを足した時点
  constexpr const char* kVersionDate = "2026-11-05";
  constexpr const char* kVersionLabel = "Ver. 0.7.1";
  ```
  表示先：`Scenes/TitleScene.cpp`（右下）、`UI/SettingsPanel.cpp`（左下）、`Core/Application.cpp`（ウィンドウのタイトル）、
  `Game/SaveData.cpp`（1 行目のコメント。読み込みには影響しない）。
- `CHANGELOG.md`（新規）：`## vX.Y.Z（YYYY-MM-DD）` が版の区切り。過去版は見出しの下に `コミット: …`。
  `## 未公開` のような版でない見出しは公開対象にならない。
- `.github/workflows/release.yml`（新規）：`CHANGELOG.md` / `Version.h` / ワークフロー / スクリプトが変わった push で動く。
  - plan（ubuntu）→ build（`windows-2022`、DXライブラリを公式サイトから取得・キャッシュ、`msbuild TheEclipse.sln -p:Configuration=Release -p:Platform=x64`）
    → publish（`gh release create vX.Y.Z zip --target <commit>`、古い順に 1 つずつ）。
- `.github/scripts/release.py`（新規）：`plan` / `notes` / `dxlib-url` / `dxlib` / `package`。
  - 版のコミット＝見出しの下の `コミット:`、無ければ「CHANGELOG の見出し」と「Version.h の番号」の両方がそろった最初のコミット。
  - そのコミットの `Version.h` の番号・日付・表記が CHANGELOG と合わなければ止める（表記は `Ver. X.Y.Z`、v0.6.0 までの `Ver X.Y.Z` も通す）。
  - zip：`TheEclipse-vX.Y.Z/` に `TheEclipse.exe`・`README.txt`（BOM 付き UTF-8・CRLF）・`assets/`・`licenses/`（DXライブラリの文書）。
- `CLAUDE.md`（新規）：命名規定と公開の手順。`README.md` の「7. バージョン」に詳しい説明。
- `.gitignore`：`__pycache__/` を追加。

---

## 4. 決めたことと、その理由

- **ボスの HP バーの形**：ユーザーとのやり取りで次の順に変わった。**同じ案をもう一度出さないこと。**
  頭の周り → 頭を包む弧（湾曲）→ 頭の側面に沿う軽い湾曲 →「湾曲させる前（頭上に重ねる）に戻して」→
  SAO の参考画像のような反り返り＋ひし形（画像 2 枚）→「小さくして顔の横に、ぱっと見で見やすく」（3 枚目の画像）＋
  「HP バーはまっすぐに戻して」→ 名前が左にずれる →「小さくするかバーの上にして真ん中に」。
  いまは「小さなまっすぐのバーを顔の右横に重ね、名前（14px）と赤いひし形をバーの上の中央」。
  左端の斜めのカットは「まっすぐ」に合わせて外した（戻せると伝えたが返事は無い）。
- **形態変化はバー 1 本ごと**：依頼どおり。1 回の攻撃でバーの境目を越えて削れないようにしたので、F2（殲滅）は `ForceKill` を使う。
- **バー本数は推奨戦力から自動**：今後クエストを 100 個ほど作る予定（ユーザー談）なので、クエストごとに手で決めなくてよいようにした。個別指定は `bossHpBars`。
- **過去のバージョンの番号**：履歴を日付と内容で区切って v0.1.0〜v0.5.0 を後付けした（上の表）。v0.1.0 はビルドエラー修正後の `27072c7`（その前の `38e2cdb` は Debug 構成でビルドエラー）。
- **CHANGELOG.md を版の一覧の元にした**：人が読む履歴と公開の一覧を 1 か所にして書き忘れを防ぐため。README からは版の一覧表と「現在のバージョン」の数字を消した（毎回書き換えが要るため）。
- **DXライブラリは CI で毎回公式サイトから取得**：リポジトリに含めない方針（`.gitignore` の `external/`）を守るため。版によってライブラリの置き場所の想定が違っても通るよう、`external/DxLib` と `external/DxLib/x64` の両方に置く。
- **`windows-2022` ランナー**：プロジェクトが `PlatformToolset v143`（VS2022）のため。
- **zip 内のファイル名は英数字だけ**：Windows のエクスプローラーで日本語名が化けることがあるため（DXライブラリの文書も英数字名に変えて同梱）。
- **デバッグのフロア移動は「暗転して読み込む」**：ゲートを通ったときと同じ処理にして、状態の食い違いを避けるため。HP / MP・経過時間・撃破数は引き継ぐ。
- **このファイルの push も Z を上げた**：`CLAUDE.md` の「push のたびに上げて公開」に文字どおり従った。ゲームの中身は変わらない。
- **推奨戦力の層（v0.11.0）**：1 つ上のクエストがおよそ 3〜4 倍になるよう、石牢 12 層・祭壇 25 層にした。
  100 層の 55,000 は、Lv 99 でエンドワールド一式（個体値 100・+14）をそろえた戦力（54,356）とほぼ同じ。
  竜王の火山の 14,000 が「竜王のセットをそろえた Lv 50」とほぼ同じなのと同じ考え方。
- **ボスラッシュの最後のボス**：5 フロアのまま、5 フロア目の中ボスのあとに同じフロアで現れるようにした（フロアを増やさないため）。
- **v0.11.0 は直したコミットから公開した**：壊れたコミット（`accfa7e`）はタグも Releases もできていなかったので、
  番号は上げずに、CHANGELOG の v0.11.0 の見出しの下に「コミット:」の行を書いて直したコミットから作るようにした
  （`release.py` は「コミット:」の行があればそのコミットを使う）。CLAUDE.md の「push のたびに番号を上げる」とは
  食い違うので、ユーザーに伝えた。
- **ホームの街の入り方**：ジャンプ（SPACE）と重ならないよう、決定キー（ENTER）で入る。ダンジョン入口だけは、
  以前の「出撃ゲートに触れるとクエスト選択」と同じく、奥の門に踏み込んだときも開く。

---

## 5. 試してうまくいかなかったこと（と理由）

- **v0.13.0 のキャラ描画**：部品ごとに縁取りを付けると、関節や体の内側に線が出て「切り絵」に見えた → 同じ体の部品を
  1 つの組にして「縁取りを全部 → 中身を全部」の順に描くようにした。手前の脚の付け根も胴と同じ組にしないと、
  胴の中に楕円の線が出た。
- **炎の霊（ダーク・ウィスプ / ネメシス）**：炎の舌を 1 枚ずつ縁取ると、ウニのようなトゲの塊に見えた → 体と同じ組に入れ、
  根元に縁の色を付けない（`FlameFill` の `edgeShape`）。ネメシスの腕を肩から斜めに出すと仮面の顔に重なったので、
  付け根を仮面の下へ下げた。
- **槍**：待機中に腕ごと頭の上へ掲げていた → 構えの手の位置を姿勢ごとに決めた（`SpearRestHand`）。
- **テスト（rig_check）が 15 分以上かかった**：ASan 付きで 420px の大きさに 840 回描いていたため。大きさと回数を減らした。
- **わざと壊すテストで「前腕を短くする」が効かなかった**：`limb(from, to)` は向きしか使わず、部品の長さは部品の絵で決まるため。
  また手前の腕はたいてい胴の上に重なるので、腕の部品を外しても下の胴の絵で骨が覆われ、隙間として見つからない。
  隙間のテストを壊して試すときは、脚（すね）の部品の付け根をずらす（人型・狼とも NG になることを確認済み）。
- **戦闘画面の撮影でプレイヤーが半透明に写った**：デバッグの「無敵」が無敵時間を張り続け、点滅で 1/3 の濃さになるため（不具合ではない）。
  撮影の直前に `invincibleTimer = 0` にする。

- **湾曲した HP バー**：`DrawArcRange` に逆向きの角度を渡すと側面の弧が描かれなかった（角度を入れ替えて直した）。その後ユーザーの指示で湾曲自体をやめた。
- **登場演出の名前の札のグラデーション**：帯の継ぎ目が見えたので 1 枚の塗りにした。
- **HP バーが溜まる演出が画面外で起きていた**：演出の中へ移した。
- **スクリーンショットに古い描画が出た**：わざと壊して試したあと、オブジェクトを作り直さずに撮影用プログラムをリンクしたため。撮影の前に必ず `build_lib.sh` を通す。
- **バージョンのテストで保存に失敗**：テスト用ハーネスが `autoSaveEnabled = false` にしているため `SaveSystem::Save` が false を返した。テスト側で true にした。
- **`__pycache__` をコミットしてしまった**：push 前に気づいて取り除き、`.gitignore` に追加した。
- **デバッグのフロア移動のテストが 1 件 NG**：「聖剣の試練」はボス戦だけの 1 フロアなので、最初のフロアが「1F」ではなく「ボスフロア」になる。テストの期待値の誤りで、コードは正しかった。
- **クラウドのコンテナから DXライブラリのサイトに接続できない**（ローカルでのパッケージ確認ができない）：
  ```
  curl: (56) CONNECT tunnel failed, response 403
  dxlib.xsrv.jp:443 — connect_rejected
  ```
  GitHub Actions からは取得できる（`https://dxlib.xsrv.jp/DxLib/DxLib_VC3_25a.zip` を使ってビルド成功）。
- **v0.11.0 の最初の push（`accfa7e`）が Windows でビルドできなかった**：最後のボスの翼を描くラムダの引数名を `far` に
  していたため（Windows のヘッダ windef.h が `far` / `near` を空のマクロにしている。Linux では通る）。
  ```
  CharacterArt.cpp(330,39): error C2760: syntax error: '?' was unexpected here; expected 'expression'
  ```
  名前を `distant` に変えて直した。テスト環境の DxLib スタブにも `#define far` / `#define near` を入れ、Linux でも
  同じエラーになることを確かめた（スタブはリポジトリの外）。**変数名に `far` / `near` を使わないこと。**
- **`get_job_logs` の出力が大きすぎて読めない**：DXライブラリの C4828 警告が数千行出るため。ファイルに保存されたログを `grep -v C4828` で絞って読む。

---

## 6. 未解決の問題

### 確認済み（実際に出ている）
- **DXライブラリの文字コードの警告（大量・ビルドは成功）**。GitHub Actions のビルドで 1 回のビルドに 1,600 件以上：
  ```
  D:\a\The-Eclipse\The-Eclipse\game\external\DxLib\DxLib.h(5576,1): warning C4828: The file contains a character starting at offset 0x9cbbf that is illegal in the current source character set (codepage 65001).
  ```
  原因は `/utf-8` と DxLib.h の Shift_JIS のコメント。害は無いが、消すなら vcxproj に `/wd4828` を足す（未対応・ユーザーに未提案）。
- **GitHub Actions の Node.js 20 の非推奨警告**（動作はする）。保存したログの 1 行（末尾は途中で切れている）：
  ```
  ##[warning]Node.js 20 is deprecated. The following actions target Node.js 20 but are being forced to run on Node.js 24: actions/cache@v4, actions/setup-python@v5, actions/upload-artifact@v4, microsoft/setup-msbuild@v2. For more inf
  ```
  新しい版のアクションに上げれば消える【推測：どの版が Node 24 対応かは未確認】。
- **Actions の「Run workflow」（手動実行）が使えない**：ワークフローが既定のブランチ（`main`）に無いため。`main` は Initial commit のまま。マージやプルリクエストはユーザーの指示待ち。

### 推測・未確認
- **実機（Windows）でゲームを動かしていない**。見た目の確認はすべて Linux の簡易描画（IPA フォント）。DxLib の実際の見た目（フォント・アンチエイリアス）とは違う可能性がある。
- **マウスのサイドボタン**：Windows 専用の `GetAsyncKeyState(VK_XBUTTON1/2)` の経路は動かしていない（コンパイルは CI で通っている）。
- **DXライブラリの使用条件**：zip に `licenses/dxlicense.html`（パッケージ同梱の著作権関係の文書）を入れているが、条件を満たしているかは確認していない。一般公開の前にユーザーに確認してもらう必要がある（ユーザーには伝え済み）。
- **古い版（v0.1.0〜v0.5.0）の zip が実際に遊べるか**：ビルドは成功したが、起動は確かめていない。
- **v0.13.0 のキャラ描画の実機での速さ**：部品の絵は CPU で塗り（`PartPainter`）、画像にしてキャッシュする
  （`PartCache`、上限 64 一式）。Linux のテスト環境（`-O2`・ASan なし）で測った塗る時間は、1 一式あたり
  勇者 約 20〜40 ms・狼や竜 約 30〜65 ms（画面の高さ 150〜320px）。戦闘中に塗ると 1〜4 フレーム止まるので、
  フロアの読み込み中に先に塗る（`QuestScene::WarmCharacterArt`）。装備やスキンを変えたときはメニューの中で塗り直す。
  Windows の実機での塗る時間・画像メモリの量・`DrawModiGraphF` の見た目（補間・半透明の縁）は確かめていない。
- **v0.13.0 の見た目の評価**：見た目の確認はすべて Linux の簡易描画（`DrawModiGraphF` をテスト環境で実装したもの）。
  実際の DxLib の補間と違うと、部品の縁の 1 画素ぶんのにじみ方が少し変わる可能性がある。

---

## 7. 次にやること（優先順）

1. **v0.13.0 の公開を確かめる**：GitHub Actions の「リリース」が成功し、Releases に `v0.13.0` と
   `TheEclipse-v0.13.0-win64.zip` が載っているか（`mcp__github__get_release_by_tag` で `v0.13.0`）。失敗していたらログを見て直す。
   Windows のビルドで新しい `Graphics/*.cpp` が vcxproj に入っていないと LNK2019 になるので、まずそこを見る。
2. **ユーザーの次の依頼を待つ／受けたら「1. 完了条件」の手順で進める**（push のたびに命名規定で版を上げて公開）。
3. （ユーザーが望めば）Windows の実機で、キャラの見た目（部品の継ぎ目・前後関係・スキンの切り替え）、初めて描くときの引っかかり、
   ボスの HP バーの位置を確かめてもらう。
4. （提案どまり）C4828 警告の抑止（`/wd4828`）、Actions のアクションを Node 24 対応の版へ、`main` へのマージ。どれもユーザーの了承を得てから。

---

## 付録：前のセッションのテスト環境（消えている）

前のセッションでは、Windows が無い Linux のコンテナでゲームのロジックと描画を確かめるため、
**セッション専用の作業フォルダ（scratchpad）に** 次のものを作っていた。**リポジトリには入っていないので、
新しいセッションには残っていない。** 必要なら作り直す（下は作り方の要点）。

- `dxstub/DxLib.h`・`dxstub.cpp`：DxLib の代わり。使っている関数だけを宣言し、キー（DIK コード）・マウス
  （`MOUSE_INPUT_1〜5`）の状態をテストから入れられるようにし、文字・矩形・線・三角形・円の描画を記録
  （`g_stubTexts` / `g_stubBoxes` / … 、ブレンドモード付き）。4x4 のスーパーサンプリングで PPM に描く簡易キャンバス、
  `SetMainWindowText` の記録（`g_stubWindowTitle`）。
- `build_lib.sh`：`TheEclipse/src` の `main.cpp` 以外を `g++ -std=c++17 -Wall -Wextra -Wshadow -fsanitize=address,undefined` で
  オブジェクトにする（警告は warn.txt。最終的に 0 件）。
- `tests/harness.h`：`#define private public` で中を覗く。`Harness{ctx, sm}`、`Step(n)`（1/60 秒）、`Click` / `Press` / `Hold` /
  `MoveMouse`、`HasText` / `FindText`、`CHECK` マクロ、`Finish`。
- テスト（最終結果はすべて fail=0）：boss_intro 205、boss_phase 2499、debug_floor 169、dual_wield 108、keyconfig 700、
  result_announce 50、shop_qty 68、smoke 61、version 20。
- 2026-11-05 のセッションで dxstub・build_lib.sh・harness.h を作り直し、status_hud（88 件、fail=0）と
  shots_status（左上の撮影）を足した。これらもリポジトリには入っていない。
- 2026-11-20 のセッションでは camera_edge（50 件）・luk_exp（36 件）・shots_luk を足した（すべて fail=0）。
- 2026-11-22 のセッションでは hidden_floor（150 件）・test_release_names.py（20 件）・shots_vajra・shots_debug を足した。
  続けて title_screen（16 件）・shots_title を足した。
- 2026-11-28 のセッションでは rogue（41,950 件。解放・迷宮の門・持ち込み不可とセーブの保護・生成・ドロップ・スキル・
  ラン中の画面・クリアとリタイア・本編への影響なし）と shots_rogue・probe_rogue（成長の目安）を足した。
  壊しテストは break_rogue.sh（15 通り。どれも NG）。hidden_floor のデバッグボタンの確認は名前で探すように直した。
  DxLib スタブに `#define far` / `#define near` を入れてある（Windows でだけ起きるビルドエラーに気づくため）。
- 2026-11-23 のセッションでは v011（219 件。待ち時間・推奨戦力・ボスフロアのゲート・リザルト・ボスラッシュ・街）と
  shots_result・shots_rush・shots_town・probe_boss（戦力とボスの強さの釣り合いを測る）を足した。
  壊しテストは break_v011.sh（13 通り。どれも NG になることを確認）。壊したあとは中間ファイルを消して必ず作り直す。
- `tests/shots.cpp` ＋ FreeType（IPAGothic）：スクリーンショット。
- `regen_vcxproj.py`：`src` 以下の .cpp / .h から vcxproj と .filters の一覧を作り直す（ファイルを足したら必要）。

ファイルを足したときは **`TheEclipse/TheEclipse.vcxproj` と `.vcxproj.filters` に登録する** のを忘れないこと
（Visual Studio でビルドされない）。

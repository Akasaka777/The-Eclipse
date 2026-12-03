//==============================================================================
// CharacterArt.cpp : キャラクターの描画の入口
//   スプライト（assets/sprites）があればそれを、なければ見た目の種別ごとの
//   2D パーツアニメーション（RigModels.h）で描く。
//==============================================================================
#include "Graphics/CharacterArt.h"

#include "Common/MathUtil.h"
#include "Core/DxInclude.h"
#include "Graphics/DrawUtil.h"
#include "Graphics/RigModels.h"

namespace ecl {

namespace {

// 見た目の種別ごとの 2D パーツアニメーション
void DrawRig(const Rect& screenRect, int facing, PoseKind pose, float phase, const ActorArt& art, int alpha, float flash,
             int motionVariant)
{
    switch (art.style) {
    case ArtStyle::Beast:
        rig::DrawBeastRig(screenRect, facing, pose, phase, art, alpha, flash);
        return;
    case ArtStyle::Dragon:
        rig::DrawDragonRig(screenRect, facing, pose, phase, art, alpha, flash);
        return;
    case ArtStyle::Golem:
        rig::DrawGolemRig(screenRect, facing, pose, phase, art, alpha, flash);
        return;
    case ArtStyle::Wisp:
        rig::DrawWispRig(screenRect, facing, pose, phase, art, alpha, flash);
        return;
    case ArtStyle::Statue:
        rig::DrawStatueRig(screenRect, facing, pose, phase, art, alpha, flash, motionVariant);
        return;
    case ArtStyle::Humanoid:
    case ArtStyle::Knight:
    case ArtStyle::Sovereign:
    case ArtStyle::Imp:
    default:
        rig::DrawHumanoidRig(screenRect, facing, pose, phase, art, alpha, flash, motionVariant);
        return;
    }
}

} // namespace

void DrawActorShadow(float centerX, float groundY, float width, int alpha)
{
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, math::ClampInt(alpha, 0, 255));
    DrawOvalAA(centerX, groundY, width * 0.5f, width * 0.16f, 20, draw::ToDx(ColorRGB(0, 0, 0)), TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void DrawActor(const Rect& screenRect, int facing, PoseKind pose, float phase,
               const ActorArt& art, const Animator* animator, int alpha, float flash,
               int motionVariant)
{
    // --- スプライトがあればそちらを使う ---------------------------------------
    if (animator != nullptr && animator->HasArt()) {
        const AnimationClip* clip = animator->Clip();
        const TextureAsset* asset = clip->asset;
        const int handle = asset->Frame(animator->FrameIndex());
        if (handle >= 0) {
            const float rate = (asset->frameHeight > 0)
                             ? screenRect.Height() / static_cast<float>(asset->frameHeight)
                             : 1.0f;
            const int cx = static_cast<int>(screenRect.CenterX());
            const int cy = static_cast<int>(screenRect.bottom - screenRect.Height() * 0.5f);

            if (alpha < 255) SetDrawBlendMode(DX_BLENDMODE_ALPHA, math::ClampInt(alpha, 0, 255));
            DrawRotaGraph2(cx, cy, asset->frameWidth / 2, asset->frameHeight / 2,
                           static_cast<double>(rate), 0.0, handle, TRUE, facing < 0 ? TRUE : FALSE);
            if (alpha < 255) SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

            // 被弾フラッシュ
            if (flash > 0.01f) {
                SetDrawBlendMode(DX_BLENDMODE_ADD, math::ClampInt(static_cast<int>(flash * 255.0f), 0, 255));
                DrawRotaGraph2(cx, cy, asset->frameWidth / 2, asset->frameHeight / 2,
                               static_cast<double>(rate), 0.0, handle, TRUE, facing < 0 ? TRUE : FALSE);
                SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
            }
            return;
        }
    }

    // --- 2D パーツアニメーション -----------------------------------------------
    DrawRig(screenRect, facing, pose, phase, art, alpha, flash, motionVariant);
}

bool MeasureActorHead(const Rect& screenRect, int facing, const ActorArt& art, Vec2& center, float& radius)
{
    rig::BeginHeadProbe();
    DrawRig(screenRect, facing, PoseKind::Idle, 0.0f, art, 255, 0.0f, 0);
    return rig::EndHeadProbe(center, radius);
}

void WarmActorArt(float halfWidth, float height, float farScale, const ActorArt& art)
{
    // 絵の細かさは大きさで段階的に変わるので、いちばん手前といちばん奥の大きさで塗れば間の段階も入る
    rig::BeginWarm();
    for (const float scale : { 1.0f, farScale }) {
        DrawRig(Rect::FromFoot(0.0f, 0.0f, halfWidth * scale, height * scale), 1, PoseKind::Idle, 0.0f, art, 255, 0.0f, 0);
    }
    rig::EndWarm();
}

} // namespace ecl

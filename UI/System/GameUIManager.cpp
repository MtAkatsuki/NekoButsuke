#include "GameUIManager.h"
#include "../../Core/GameContext.h"
#include "../../Actor/Character/Player.h"
#include "../../Actor/Character/Ally.h"
#include "../../System/Camera.h"
#include "../../System/Utility/WorldToScreen.h"
#include "../../Core/Application.h"
#include "../../UI/Component/DialogueUI.h"
#include "../../System/ControlHintTunables.h"
#include <cmath>

namespace {
    // --- プレイヤー頭上矢印 ---
    const float ACTIVE_ARROW_Y_OFFSET = 1.5f;   // 矢印のワールド空間での頭上高さ
    const float ARROW_HOVER_SPEED = 3.0f;       // 矢印の上下ホバー速度
    const float ARROW_HOVER_AMP = 10.0f;        // 矢印の上下ホバー振幅（px）

    // --- 画面外カリング ---
    const float SCREEN_CULL_MARGIN = 50.0f;

    // --- UIスプライトのテクスチャ実寸（px） ---
    const float GUIDE_ARROW_TEX_W = 87.5f;
    const float GUIDE_ARROW_TEX_H = 59.0f;
    const float ACTIVE_ARROW_TEX_W = 38.6f;
    const float ACTIVE_ARROW_TEX_H = 70.6f;

    // --- 右下キー操作ヒントの基準テクスチャ寸法（4枚統一・px） ---
    const float HINT_BASE_W = 221.0f;
    const float HINT_BASE_H = 50.0f;

    // --- カメラ回転ヒントUI ---
    const float CAM_HINT_SCALE = 0.5f;
    const float CAM_HINT_POS_X = 87.0f;
    const float CAM_HINT_TEX_W = 306.0f;
    const float CAM_HINT_TEX_H = 270.0f;
    const float CAM_HINT_Y_ADJUST = 50.0f;

    // --- ガイドUIアニメーション設定 ---
    const float GUIDE_SHAKE_SPEED = 20.0f;
    const float GUIDE_SHAKE_AMP = 5.0f;
    const float GUIDE_TARGET_Y_OFFSET = 0.5f;
    const float GUIDE_TIME_POP_IN = 0.2f;
    const float GUIDE_TIME_FADE_START = 0.8f;
    const float GUIDE_TIME_END = 1.0f;
}

void GameUIManager::Init(GameContext* context) {
    m_context = context;

    // 1. 右下キー操作ヒント（4枚とも同寸で描画）
    m_escHintSprite = std::make_unique<CSprite>(HINT_BASE_W, HINT_BASE_H, "Assets/texture/ui/ui_text_cancel.png"); // AIM：取消
    m_enterHintSprite = std::make_unique<CSprite>(HINT_BASE_W, HINT_BASE_H, "Assets/texture/ui/ui_text_enter.png");  // AIM：確認
    m_attackHintSprite = std::make_unique<CSprite>(HINT_BASE_W, HINT_BASE_H, "Assets/texture/ui/ui_text_attack.png"); // FreeMove：攻撃
    m_endHintSprite = std::make_unique<CSprite>(HINT_BASE_W, HINT_BASE_H, "Assets/texture/ui/ui_text_end.png");    // FreeMove：終了

    // 2. WASD 矢印のロード
    std::string arrowFiles[4] = {
        "Assets/texture/ui/ui_arrow_w.png",
        "Assets/texture/ui/ui_arrow_s.png",
        "Assets/texture/ui/ui_arrow_a.png",
        "Assets/texture/ui/ui_arrow_d.png"
    };

    m_arrows.clear();
    float offsetDist = 90.0f; // baseOffset は方向定義用（実距離は ControlHintUI で再スケール）

    for (int i = 0; i < 4; ++i) {
        TutorialArrow arrow;
        arrow.sprite = std::make_unique<CSprite>(GUIDE_ARROW_TEX_W, GUIDE_ARROW_TEX_H, arrowFiles[i]);
        arrow.currentShake = Vector3(0, 0, 0);
        arrow.shakeTimer = 0.0f;

        if (i == 0)      arrow.baseOffset = Vector3(0, -offsetDist, 0); // W (上)
        else if (i == 1) arrow.baseOffset = Vector3(0, offsetDist, 0);  // S (下)
        else if (i == 2) arrow.baseOffset = Vector3(-offsetDist, 0, 0); // A (左)
        else if (i == 3) arrow.baseOffset = Vector3(offsetDist, 0, 0);  // D (右)

        m_arrows.push_back(std::move(arrow));
    }

    m_isGuideActive = false;

    // 3. プレイヤー頭上／味方頭上の指示矢印
    m_activeArrow = std::make_unique<CSprite>(ACTIVE_ARROW_TEX_W, ACTIVE_ARROW_TEX_H, "Assets/texture/ui/ui_arrow_down.png");
    m_allyArrow = std::make_unique<CSprite>(ACTIVE_ARROW_TEX_W, ACTIVE_ARROW_TEX_H, "Assets/texture/ui/ui_arrow_down_ally.png");

    // 4. カメラ回転UI
    m_cameraRotateScale = CAM_HINT_SCALE;
    m_cameraRotateHint = std::make_unique<CSprite>(CAM_HINT_TEX_W, CAM_HINT_TEX_H, "Assets/texture/ui/ui_text_camera_rotate.png");
    m_cameraRotatePos.x = CAM_HINT_POS_X;
    m_cameraRotatePos.y = (float)Application::GetHeight() - (CAM_HINT_TEX_H * m_cameraRotateScale) + CAM_HINT_Y_ADJUST;
}

void GameUIManager::Update(float deltaSeconds) {
    UpdateGuideUI(deltaSeconds);

    // プレイヤー頭上の矢印用単振動
    m_arrowTimer += deltaSeconds;
    m_arrowHoverY = std::sinf(m_arrowTimer * ARROW_HOVER_SPEED) * ARROW_HOVER_AMP;
}

void GameUIManager::Draw() {
    Renderer::SetUISamplerMode(true);

    Player* player = m_context->GetPlayer();
    Camera* camera = m_context->GetCamera();

    if (player && camera) {
        float screenW = (float)Application::GetWidth();
        float screenH = (float)Application::GetHeight();

        // 1. プレイヤー頭上の矢印描画
        if (m_context->GetTurnManager()->GetTurnState() == TurnState::PlayerPhase) {
            Vector3 arrowWorldPos = player->GetSRT().pos;
            arrowWorldPos.y += ACTIVE_ARROW_Y_OFFSET;

            Vector2 arrowScreenPos = WorldToScreen(arrowWorldPos, camera->GetViewMatrix(), camera->GetProjMatrix(), screenW, screenH);

            if (arrowScreenPos.x > -SCREEN_CULL_MARGIN && arrowScreenPos.x < screenW + SCREEN_CULL_MARGIN &&
                arrowScreenPos.y > -SCREEN_CULL_MARGIN && arrowScreenPos.y < screenH + SCREEN_CULL_MARGIN) {

                Vector3 arrowPos(std::round(arrowScreenPos.x), std::round(arrowScreenPos.y + m_arrowHoverY), 0);
                if (m_activeArrow) {
                    m_activeArrow->Draw(Vector3(1.0f, 1.0f, 1.0f), Vector3(0, 0, 0), arrowPos);
                }
            }
        }

        // 味方頭上の矢印描画（保護対象の常時明示）
        if (Ally* ally = m_context->GetAlly()) {
            bool dialogueShowing = m_context->GetDialogueUI() && m_context->GetDialogueUI()->IsShowing();
            if (ally->GetHP() > 0 && !ally->IsEscapeDone() && !dialogueShowing) {
                Vector3 allyArrowWorldPos = ally->GetSRT().pos;
                allyArrowWorldPos.y += ACTIVE_ARROW_Y_OFFSET;

                Vector2 allyArrowScreenPos = WorldToScreen(allyArrowWorldPos, camera->GetViewMatrix(), camera->GetProjMatrix(), screenW, screenH);

                if (allyArrowScreenPos.x > -SCREEN_CULL_MARGIN && allyArrowScreenPos.x < screenW + SCREEN_CULL_MARGIN &&
                    allyArrowScreenPos.y > -SCREEN_CULL_MARGIN && allyArrowScreenPos.y < screenH + SCREEN_CULL_MARGIN) {

                    Vector3 allyArrowPos(std::round(allyArrowScreenPos.x), std::round(allyArrowScreenPos.y + m_arrowHoverY), 0);
                    if (m_allyArrow) {
                        m_allyArrow->Draw(Vector3(0.85f, 0.85f, 1.0f), Vector3(0, 0, 0), allyArrowPos);
                    }
                }
            }
        }
    }

    if (m_showCameraRotate && m_cameraRotateHint) {
        m_cameraRotateHint->Draw(
            Vector3(m_cameraRotateScale, m_cameraRotateScale, 1.0f),
            Vector3(0, 0, 0),
            m_cameraRotatePos
        );
    }

    DrawGuideUI();
    DrawControlHints();   // 状態駆動の常駐キーヒント
    Renderer::SetUISamplerMode(false);
}

void GameUIManager::Clear() {
    CloseMenu();
    HideGuideUI();
}

// 旧・頭上メインメニューは廃止。呼び出し側互換のため空実装のみ残す。
void GameUIManager::CloseMenu() {
}

void GameUIManager::ShowGuideUI(const Vector3& targetPos, GuideOptions options) {
    m_isGuideActive = true;
    m_guideTargetPos = targetPos;
    m_showArrows = options.showArrows;
    m_guideTimer = 0.0f;
}

void GameUIManager::HideGuideUI() {
    m_isGuideActive = false;
}

void GameUIManager::UpdateGuideUI(float deltaSeconds) {
    if (!m_isGuideActive) return;

    m_guideTimer += deltaSeconds;

    if (m_guideTimer > GUIDE_TIME_END) {
        m_isGuideActive = false;
        return;
    }

    // 各矢印のシェイク（揺れ）位置を計算
    for (auto& arrow : m_arrows) {
        arrow.shakeTimer += deltaSeconds;
        float offsetVal = std::sinf(arrow.shakeTimer * GUIDE_SHAKE_SPEED) * GUIDE_SHAKE_AMP;
        if (arrow.isVertical) {
            arrow.currentShake = Vector3(0.0f, offsetVal, 0.0f);
        }
        else {
            arrow.currentShake = Vector3(offsetVal, 0.0f, 0.0f);
        }
    }
}

void GameUIManager::DrawGuideUI() {
    if (!m_isGuideActive || !m_context || !m_context->GetCamera()) return;
    if (!m_showArrows) return;

    float sw = static_cast<float>(Application::GetWidth());
    float sh = static_cast<float>(Application::GetHeight());
    Camera* cam = m_context->GetCamera();

    // 経過時間に基づくスケール（ポップイン→保持→フェード）
    float scale = 1.0f;
    if (m_guideTimer < GUIDE_TIME_POP_IN) {
        scale = m_guideTimer / GUIDE_TIME_POP_IN;
        scale = 1.0f + 2.0f * std::pow(scale - 1.0f, 3.0f) + std::pow(scale - 1.0f, 2.0f);
    }
    else if (m_guideTimer > GUIDE_TIME_FADE_START) {
        float elapsed = m_guideTimer - GUIDE_TIME_FADE_START;
        float duration = GUIDE_TIME_END - GUIDE_TIME_FADE_START;
        float t = elapsed / duration;
        scale = std::max(0.0f, 1.0f - t);
    }

    MATERIAL mtrl;
    mtrl.Diffuse = Color(1.0f, 1.0f, 1.0f, std::min(scale, 1.0f));
    mtrl.TextureEnable = TRUE;

    Vector3 targetPos = m_guideTargetPos;
    targetPos.y += GUIDE_TARGET_Y_OFFSET;
    Vector2 screenPos = WorldToScreen(targetPos, cam->GetViewMatrix(), cam->GetProjMatrix(), sw, sh);

    for (const auto& arrow : m_arrows) {
        if (!arrow.sprite) continue;
        // baseOffset は方向定義。実距離は ImGui の WasdArrowDist で再スケール
        float len = std::sqrt(arrow.baseOffset.x * arrow.baseOffset.x + arrow.baseOffset.y * arrow.baseOffset.y);
        Vector3 unit = (len > 0.0001f)
            ? Vector3(arrow.baseOffset.x / len, arrow.baseOffset.y / len, 0.0f)
            : Vector3(0, 0, 0);

        Vector3 drawPos;
        drawPos.x = screenPos.x + unit.x * ControlHintUI::WasdArrowDist + arrow.currentShake.x;
        drawPos.y = screenPos.y + unit.y * ControlHintUI::WasdArrowDist + arrow.currentShake.y;
        drawPos.z = 0.0f;

        arrow.sprite->ModifyMtrl(mtrl);
        float as = scale * ControlHintUI::WasdArrowScale;
        arrow.sprite->Draw(Vector3(as, as, 1.0f), Vector3(0, 0, 0), drawPos);
    }
}

// =========================================================
// 状態駆動の常駐キーヒント（右下・2段積み）
//   FREE_MOVE → 攻撃(上) / 終了(下)
//   AIM       → 確認(上) / 取消(下)
// =========================================================
void GameUIManager::DrawControlHints() {
    if (!m_context) return;
    Player* player = m_context->GetPlayer();
    if (!player) return;
    // プレイヤーターン以外（敵ターン・演出中）は出さない
    if (!m_context->GetTurnManager() ||
        m_context->GetTurnManager()->GetTurnState() != TurnState::PlayerPhase) return;

    CSprite* top = nullptr;
    CSprite* bottom = nullptr;
    switch (player->GetState()) {
    case PlayerState::FREE_MOVE:
        top = m_attackHintSprite.get();
        bottom = m_endHintSprite.get();
        break;
    case PlayerState::AIM:
        top = m_enterHintSprite.get();
        bottom = m_escHintSprite.get();   // cancel
        break;
    default:
        return;
    }

    const float sw = (float)Application::GetWidth();
    const float sh = (float)Application::GetHeight();
    const float s = ControlHintUI::HintScale;
    const float dispW = HINT_BASE_W * s;
    const float dispH = HINT_BASE_H * s;

    // pos はスプライト中心。右下アンカーから半分ぶん内側へ寄せる
    const float cx = sw - ControlHintUI::HintMarginX - dispW * 0.5f;
    const float bottomY = sh - ControlHintUI::HintMarginY - dispH * 0.5f;
    const float topY = bottomY - (dispH + ControlHintUI::HintRowGap);

    // GuideUI 側でフェード用 alpha を書き換えている可能性があるため、毎回白・不透明へ戻す
    MATERIAL mtrl;
    mtrl.Diffuse = Color(1.0f, 1.0f, 1.0f, 1.0f);
    mtrl.TextureEnable = TRUE;

    if (top) {
        top->ModifyMtrl(mtrl);
        top->Draw(Vector3(s, s, 1.0f), Vector3(0, 0, 0), Vector3(cx, topY, 0.0f));
    }
    if (bottom) {
        bottom->ModifyMtrl(mtrl);
        bottom->Draw(Vector3(s, s, 1.0f), Vector3(0, 0, 0), Vector3(cx, bottomY, 0.0f));
    }
}
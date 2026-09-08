#pragma once
#include <vector>
#include <memory>
#include <string>
#include "../../System/CSprite.h"

class GameContext;

// 矢印UIごとのアニメーション情報
struct TutorialArrow {
	std::unique_ptr<CSprite> sprite;
	Vector3 baseOffset;   // 方向定義（実距離はControlHintUI::WasdArrowDistで再スケール）
	Vector3 currentShake; // シェイクアニメーションの現在値
	float shakeTimer;     // 個別のタイマー
	bool isVertical;      // 縦揺れか横揺れか
};

struct GuideOptions {
	bool showArrows = true;
};

// =========================================================
// GameUIManager
// WASD操作ガイド／頭上マーカー／状態駆動の操作ヒントUIを統合管理する
//（旧・頭上メインメニューは廃止済み。CloseMenuのみ呼び出し互換で空実装を残す）
// =========================================================
class GameUIManager {
public:
	GameUIManager() = default;
	~GameUIManager() = default;

	// ---- ライフサイクル ----
	void Init(GameContext* context);
	void Update(float deltaSeconds);
	void Draw();
	void Clear();

	// ---- メニュー互換（廃止済み。呼び出し側互換のため空実装） ----
	void CloseMenu();

	bool IsAnimating() const { return m_isEventBlocked; }
	void SetEventBlock(bool block) { m_isEventBlocked = block; }

	// ---- ガイドUI制御 ----
	void ShowGuideUI(const Vector3& pos, GuideOptions options = {});
	void HideGuideUI();
	void SetCameraRotateVisible(bool visible) { m_showCameraRotate = visible; }

	// --- Debug調節用 ---
	Vector3& GetCameraRotatePos() { return m_cameraRotatePos; }
	float& GetCameraRotateScale() { return m_cameraRotateScale; }

private:
	// ---- 内部サブルーチン ----
	void UpdateGuideUI(float deltaSeconds);
	void DrawGuideUI();
	void DrawControlHints();   // 状態駆動の常駐キー操作ヒント（FreeMove／AIM）

	// ================= メンバー変数 =================
	GameContext* m_context = nullptr;

	// --- プレイヤー頭上の矢印用単振動 ---
	float m_arrowTimer = 0.0f;
	float m_arrowHoverY = 0.0f;

	bool m_isEventBlocked = false;

	// --- WASDガイドUI関連（進入時に一度だけ再生） ---
	bool m_isGuideActive = false;
	bool m_showArrows = false;
	Vector3 m_guideTargetPos{ 0,0,0 };
	float m_guideTimer = 0.0f;

	// --- 右下キー操作ヒント（4枚とも同寸で描画） ---
	std::unique_ptr<CSprite> m_escHintSprite;    // AIM：取消
	std::unique_ptr<CSprite> m_enterHintSprite;  // AIM：確認
	std::unique_ptr<CSprite> m_attackHintSprite; // FreeMove：攻撃
	std::unique_ptr<CSprite> m_endHintSprite;    // FreeMove：終了

	// --- 頭上マーカー ---
	std::unique_ptr<CSprite> m_activeArrow; // プレイヤー頭上
	std::unique_ptr<CSprite> m_allyArrow;   // 味方頭上（保護対象）
	std::vector<TutorialArrow> m_arrows;

	// --- カメラ回転ガイドUI ---
	std::unique_ptr<CSprite> m_cameraRotateHint;
	bool m_showCameraRotate = false;
	Vector3 m_cameraRotatePos{ 171.0f, 1018.0f, 0.0f };
	float m_cameraRotateScale = 1.0f;
};

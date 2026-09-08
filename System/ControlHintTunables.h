#pragma once
#include "CommonTypes.h"   // Color / Vector3 など

// FreeMove／AIM中に表示する操作ヒントUIの見た目パラメータを一括管理。
//  - 右下のキー操作ヒント（攻撃／終了／確認／取消）：4枚とも同寸・同一アンカーで2段積み
//  - WASD移動ガイド矢印：頭上に一度だけ再生（距離とスケールのみ調整）
namespace ControlHintUI {
    // --- 右下キー操作ヒント（右下アンカー・2段積み・全て同寸で描画） ---
    inline float HintScale = 0.9f;    // 表示スケール
    inline float HintMarginX = 30.0f;   // 画面右端からの余白（px）
    inline float HintMarginY = 30.0f;   // 画面下端からの余白（px：下段の下端まで）
    inline float HintRowGap = 8.0f;    // 上段と下段の縦方向の間隔（px）

    // --- WASD移動ガイド矢印（頭上に一度だけ再生） ---
    inline float WasdArrowDist = 90.0f;  // 頭上中心からの距離（px）
    inline float WasdArrowScale = 1.0f;   // 矢印スケール（ポップ／フェード演出量に乗算）
}

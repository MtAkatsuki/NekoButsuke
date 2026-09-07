#pragma once

// 移動距離（1ターンで移動可能な半径＝行動円の大きさ）を一括管理。
// プレイヤーと敵で個別に調整でき、ImGuiから実行時に変更できる。
namespace MoveTune {
    inline float PlayerMoveRange = 4.0f;   // プレイヤーの1ターンの移動可能半径
    inline float EnemyMoveRange = 4.0f;   // 敵の1ターンの移動可能半径
}

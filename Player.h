/**
 * @file Player.h
 * @brief 玩家邏輯標頭檔 - 宣告玩家移動、死亡、重生等函式
 * @author GameLogic
 */

#ifndef PLAYER_H
#define PLAYER_H

#include "Game.h"

/**
 * @brief 初始化玩家狀態
 * @param player  玩家結構指標
 * @param startX  初始 X 座標
 * @param startY  初始 Y 座標
 * @author GameLogic
 */
void PlayerInit(Player *player, int startX, int startY);

/**
 * @brief 移動玩家
 * @param player  玩家結構指標
 * @param dx      X 方向增量（-1, 0, 1）
 * @param dy      Y 方向增量（-1, 0, 1）
 * @param level   關卡資料（用於檢查障礙物）
 * @return 1=成功移動, 0=無法移動（撞到障礙物或越界）
 * @author GameLogic
 */
int PlayerMove(Player *player, int dx, int dy, const Level *level);

/**
 * @brief 處理玩家死亡
 * @param player  玩家結構指標
 * @param ctx     遊戲上下文（用於設定遊戲狀態）
 * @author GameLogic
 */
void PlayerDie(Player *player, GameContext *ctx);

/**
 * @brief 玩家重生
 * @param player  玩家結構指標
 * @author GameLogic
 */
void PlayerRespawn(Player *player);

#endif /* PLAYER_H */
/**
 * @file Collision.h
 * @brief 碰撞偵測標頭檔 - 宣告玩家與地形/物體的碰撞檢查函式
 * @author GameLogic
 */

#ifndef COLLISION_H
#define COLLISION_H

#include "Game.h"

/**
 * @brief 檢查玩家與關卡的碰撞
 * @param player  玩家結構指標
 * @param level   關卡資料
 * @return 碰撞類型（COLLISION_NONE=安全, 其他=危險）
 * @author GameLogic
 */
CollisionType CheckPlayerCollision(const Player *player, const Level *level);

/**
 * @brief 檢查玩家是否站在原木上
 * @param player  玩家結構指標
 * @param row     玩家所在的地形層
 * @return 原木索引（>=0），若不在原木上回傳 -1
 * @author GameLogic
 */
int IsOnLog(const Player *player, const TerrainRow *row);

/**
 * @brief 檢查玩家位置是否有障礙物
 * @param player  玩家結構指標
 * @param row     玩家所在的地形層
 * @return 1=有障礙物, 0=無
 * @author GameLogic
 */
int IsObstacleAt(const Player *player, const TerrainRow *row);

#endif /* COLLISION_H */
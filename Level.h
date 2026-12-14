/**
 * @file Level.h
 * @brief 關卡標頭檔 - 宣告關卡生成與更新函式
 * @author GameLogic
 */

#ifndef LEVEL_H
#define LEVEL_H

#include "Game.h"

/**
 * @brief 隨機生成關卡
 * @param level  關卡結構指標
 * @param seed   隨機種子（傳入 0 則使用時間作為種子）
 * @author GameLogic
 */
void LevelGenerate(Level *level, int seed);

/**
 * @brief 更新關卡中所有移動物體的位置
 * @param level      關卡結構指標
 * @param deltaTime  幀時間（秒）
 * @author GameLogic
 */
void LevelUpdate(Level *level, float deltaTime);

#endif /* LEVEL_H */
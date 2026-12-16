/**
 * @file Input.h
 * @brief 輸入處理標頭檔 - 宣告方向鍵輸入函式
 * @author GameLogic
 */

#ifndef INPUT_H
#define INPUT_H

#include "Game.h"

/**
 * @brief 取得玩家輸入方向
 * @param dx  輸出：X 方向增量（-1=左, 0=無, 1=右）
 * @param dy  輸出：Y 方向增量（-1=上, 0=無, 1=下）
 * @author GameLogic
 */
void InputGetDirection(int *dx, int *dy);

#endif /* INPUT_H */
/**
 * @file Input.c
 * @brief 輸入處理實作 - 使用 raylib 讀取方向鍵
 * @author GameLogic
 */

#include "Input.h"

/**
 * @brief 取得玩家輸入方向
 * @param dx  輸出：X 方向增量（-1=左, 0=無, 1=右）
 * @param dy  輸出：Y 方向增量（-1=上, 0=無, 1=下）
 * @author GameLogic
 *
 * 使用 raylib 的 IsKeyPressed() 偵測方向鍵，
 * 每幀只回應一次按鍵，避免玩家移動過快。
 */
void InputGetDirection(int *dx, int *dy)
{
    *dx = 0;
    *dy = 0;

    /* 偵測方向鍵（按下瞬間觸發） */
    if (IsKeyPressed(KEY_LEFT)) {
        *dx = -1;
    } else if (IsKeyPressed(KEY_RIGHT)) {
        *dx = 1;
    } else if (IsKeyPressed(KEY_UP)) {
        *dy = -1;
    } else if (IsKeyPressed(KEY_DOWN)) {
        *dy = 1;
    }
}
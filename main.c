/**
 * @file main.c
 * @brief 程式進入點 - 初始化遊戲並執行主迴圈
 * @author GameLogic
 *
 * 整合說明：
 * - 此檔案為遊戲進入點，負責初始化所有模組並啟動遊戲。
 * - 整合時，請確保所有模組（Terrain、Render、Audio）都已實作。
 */

#include "Game.h"
#include "Render.h"
#include "Audio.h"

/**
 * @brief 主函式 - 程式進入點
 * @return 0 表示正常結束
 * @author GameLogic
 */
int main(void)
{
    /* 遊戲上下文 */
    GameContext ctx;

    /* 初始化音效系統（由 SkinAudio 實作） */
    AudioInit();

    /* 初始化繪圖系統（由 SkinAudio 實作，目前使用預設實作） */
    RenderInit(GRID_WIDTH * CELL_SIZE, GRID_HEIGHT * CELL_SIZE);

    /* 初始化遊戲 */
    GameInit(&ctx);

    /* 執行遊戲主迴圈 */
    GameRun(&ctx);

    /* 關閉繪圖系統 */
    RenderShutdown();

    /* 關閉音效系統 */
    AudioShutdown();

    return 0;
}
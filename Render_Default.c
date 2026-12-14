/**
 * @file Render_Default.c
 * @brief 預設繪圖實作 - 簡易測試用，整合時由 SkinAudio 替換
 * @author GameLogic（預設實作）
 *
 * 注意：此檔案僅供 GameLogic 分支獨立測試使用。
 * 整合時請刪除本檔案，改用 SkinAudio 分支的 Render.c。
 */

#include "Render.h"

/**
 * @brief 初始化繪圖系統（建立視窗）
 * @param screenWidth   視窗寬度（像素）
 * @param screenHeight  視窗高度（像素）
 * @author GameLogic（預設實作）
 */
void RenderInit(int screenWidth, int screenHeight)
{
    InitWindow(screenWidth, screenHeight, "Crossy Road - GameLogic Test");
    SetTargetFPS(60);
}

/**
 * @brief 開始繪製（清除畫面）
 * @author GameLogic（預設實作）
 */
void RenderBeginDraw(void)
{
    BeginDrawing();
    ClearBackground(RAYWHITE);
}

/**
 * @brief 繪製整個關卡（所有地形層）
 * @param level  關卡資料
 * @author GameLogic（預設實作）
 */
void RenderDrawLevel(const Level *level)
{
    for (int y = 0; y < level->rowCount; y++) {
        const TerrainRow *row = &level->rows[y];
        int py = y * CELL_SIZE;

        /* 根據地形類型繪製背景色 */
        Color bgColor;
        switch (row->type) {
            case TERRAIN_GRASS:  bgColor = GREEN;  break;
            case TERRAIN_ROAD:   bgColor = DARKGRAY; break;
            case TERRAIN_RAIL:   bgColor = BROWN;  break;
            case TERRAIN_RIVER:  bgColor = BLUE;   break;
            case TERRAIN_GOAL:   bgColor = YELLOW; break;
            default:             bgColor = LIGHTGRAY; break;
        }
        DrawRectangle(0, py, GRID_WIDTH * CELL_SIZE, CELL_SIZE, bgColor);

        /* 繪製移動物體（汽車、火車、原木） */
        for (int i = 0; i < row->objectCount; i++) {
            const MovingObject *obj = &row->objects[i];
            int px = (int)(obj->x * CELL_SIZE);
            int pw = obj->width * CELL_SIZE;

            Color objColor;
            if (row->type == TERRAIN_ROAD)       objColor = RED;     /* 汽車 */
            else if (row->type == TERRAIN_RAIL)  objColor = MAROON;  /* 火車 */
            else                                 objColor = DARKBROWN; /* 原木 */

            DrawRectangle(px, py + 4, pw, CELL_SIZE - 8, objColor);
        }

        /* 繪製障礙物（樹木） */
        for (int i = 0; i < row->obstacleCount; i++) {
            int px = row->obstacles[i] * CELL_SIZE;
            DrawRectangle(px + 4, py + 4, CELL_SIZE - 8, CELL_SIZE - 8, DARKGREEN);
        }
    }
}

/**
 * @brief 繪製玩家
 * @param player  玩家資料
 * @author GameLogic（預設實作）
 */
void RenderDrawPlayer(const Player *player)
{
    int px = player->x * CELL_SIZE;
    int py = player->y * CELL_SIZE;
    DrawRectangle(px + 4, py + 4, CELL_SIZE - 8, CELL_SIZE - 8, LIME);
}

/**
 * @brief 繪製 UI（分數、生命、遊戲狀態）
 * @param ctx  遊戲上下文
 * @author GameLogic（預設實作）
 */
void RenderDrawUI(const GameContext *ctx)
{
    /* 顯示分數與生命 */
    DrawText(TextFormat("Score: %d", ctx->player.score), 10, 10, 20, BLACK);
    DrawText(TextFormat("Lives: %d", ctx->player.lives), 10, 30, 20, BLACK);

    /* 顯示遊戲狀態 */
    if (ctx->state == STATE_WIN) {
        DrawText("YOU WIN! Press R to restart", 100, 100, 30, DARKGREEN);
    } else if (ctx->state == STATE_GAMEOVER) {
        DrawText("GAME OVER! Press R to restart", 100, 100, 30, RED);
    }
}

/**
 * @brief 結束繪製（顯示畫面）
 * @author GameLogic（預設實作）
 */
void RenderEndDraw(void)
{
    EndDrawing();
}

/**
 * @brief 關閉繪圖系統
 * @author GameLogic（預設實作）
 */
void RenderShutdown(void)
{
    CloseWindow();
}
/**
 * @file Render.c
 * @brief 繪圖模組實作 - 小雞角色、地形、UI 與開始畫面
 * @author SkinAudio
 *
 * 分工：
 * - SkinAudio：實作 2D 繪圖、角色外觀、UI 顯示
 * - 只使用 raylib 基本幾何圖形與顏色，不需要外部圖片資源
 * - 完全依照 Render.h 的介面實作，不更改任何函式名稱與參數
 */

#include "Render.h"

/* ==================== 靜態輔助函式 ==================== */

/**
 * @brief 繪製小雞角色（外觀限制在一個 CELL_SIZE 格子內）
 * @param px  格子左上角的像素 X 座標
 * @param py  格子左上角的像素 Y 座標
 * @author SkinAudio
 */
static void DrawChick(int px, int py)
{
    Color bodyColor = (Color){ 255, 244, 200, 255 };   /* 淡黃色身體 */

    /* 雞冠（頭頂的紅色小方塊） */
    DrawRectangle(px + 13, py + 2, 6, 6, RED);

    /* 身體（淡黃色圓形） */
    DrawCircle(px + 16, py + 17, 10, bodyColor);

    /* 眼睛（兩顆黑色圓點） */
    DrawCircle(px + 12, py + 14, 2, BLACK);
    DrawCircle(px + 20, py + 14, 2, BLACK);

    /* 嘴巴（橘色三角形）：頂點要逆時針排列，三角形才畫得出來 */
    DrawTriangle(
        (Vector2){ px + 14, py + 17 },
        (Vector2){ px + 16, py + 21 },
        (Vector2){ px + 18, py + 17 },
        ORANGE);

    /* 腳（兩隻橘色小腳） */
    DrawRectangle(px + 11, py + 27, 4, 3, ORANGE);
    DrawRectangle(px + 17, py + 27, 4, 3, ORANGE);
}

/**
 * @brief 繪製樹木（草地障礙物：樹幹＋樹冠）
 * @param px  格子左上角的像素 X 座標
 * @param py  格子左上角的像素 Y 座標
 * @author SkinAudio
 */
static void DrawTree(int px, int py)
{
    /* 樹幹（棕色） */
    DrawRectangle(px + 13, py + 16, 6, 12, BROWN);

    /* 樹冠（深綠色圓形） */
    DrawCircle(px + 16, py + 12, 9, DARKGREEN);
}

/**
 * @brief 繪製汽車（車身＋車窗＋輪子）
 * @param px     汽車左上角的像素 X 座標
 * @param py     汽車左上角的像素 Y 座標
 * @param width  汽車寬度（像素，= 格子數 x CELL_SIZE）
 * @author SkinAudio
 */
static void DrawCar(int px, int py, int width)
{
    /* 車身（紅色長方形） */
    DrawRectangle(px + 2, py + 6, width - 4, CELL_SIZE - 12, RED);

    /* 車窗（淺藍色長方形） */
    DrawRectangle(px + width / 4, py + 8, width / 2, 6, SKYBLUE);

    /* 輪子（兩個黑色圓形） */
    DrawCircle(px + 8, py + CELL_SIZE - 6, 4, BLACK);
    DrawCircle(px + width - 8, py + CELL_SIZE - 6, 4, BLACK);
}

/**
 * @brief 繪製火車（長方形車身＋一排車窗）
 * @param px     火車左上角的像素 X 座標
 * @param py     火車左上角的像素 Y 座標
 * @param width  火車寬度（像素）
 * @author SkinAudio
 */
static void DrawTrain(int px, int py, int width)
{
    /* 車身（深紅色長方形） */
    DrawRectangle(px + 2, py + 6, width - 4, CELL_SIZE - 12, MAROON);

    /* 車窗（一排淺藍色小方塊） */
    for (int wx = px + 8; wx < px + width - 12; wx += 12) {
        DrawRectangle(wx, py + 10, 8, 6, SKYBLUE);
    }
}

/**
 * @brief 繪製漂浮原木（棕色長條＋木紋）
 * @param px     原木左上角的像素 X 座標
 * @param py     原木左上角的像素 Y 座標
 * @param width  原木寬度（像素）
 * @author SkinAudio
 */
static void DrawLog(int px, int py, int width)
{
    /* 原木主體（棕色長條） */
    DrawRectangle(px + 1, py + 8, width - 2, CELL_SIZE - 16, BROWN);

    /* 木紋（兩條深棕色細線） */
    DrawRectangle(px + 4, py + 12, width - 8, 2, DARKBROWN);
    DrawRectangle(px + 4, py + 18, width - 8, 2, DARKBROWN);
}

/**
 * @brief 在視窗水平中心繪製文字
 * @param text      要顯示的文字
 * @param y         文字頂端的像素 Y 座標
 * @param fontSize  字體大小
 * @param color     文字顏色
 * @author SkinAudio
 */
static void DrawCenteredText(const char *text, int y, int fontSize, Color color)
{
    int textWidth = MeasureText(text, fontSize);
    DrawText(text, (GetScreenWidth() - textWidth) / 2, y, fontSize, color);
}

/**
 * @brief 顯示開始畫面（回傳前等待玩家按 ENTER 或關閉視窗）
 * @author SkinAudio
 *
 * 此函式在 RenderInit() 中呼叫，此時遊戲邏輯（GameInit/GameRun）尚未開始，
 * 因此不影響遊戲狀態。若玩家在開始畫面直接關閉視窗，
 * WindowShouldClose() 會結束此迴圈，GameRun() 的主迴圈就不會執行，
 * 視窗的實際關閉仍由 RenderShutdown() 統一處理，不會重複釋放資源。
 */
static void DrawStartScreen(void)
{
    Color grassColor = (Color){ 100, 180, 80, 255 };   /* 草地綠背景 */

    /* 迴圈繪製開始畫面，直到玩家按 ENTER 或關閉視窗 */
    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(grassColor);

        /* 遊戲標題 */
        DrawCenteredText("CROSSY ROAD", 120, 40, WHITE);

        /* 小雞角色（視窗中央） */
        DrawChick((GetScreenWidth() - CELL_SIZE) / 2, 220);

        /* 操作說明 */
        DrawCenteredText("Arrow Keys to Move", 320, 20, WHITE);

        /* 開始提示 */
        DrawCenteredText("Press ENTER to Start", 380, 20, YELLOW);

        EndDrawing();

        /* 按 ENTER 開始遊戲 */
        if (IsKeyPressed(KEY_ENTER)) break;
    }
}

/* ==================== Render.h 宣告的七個函式 ==================== */

/**
 * @brief 初始化繪圖系統（建立視窗）並顯示開始畫面
 * @param screenWidth   視窗寬度（像素）
 * @param screenHeight  視窗高度（像素）
 * @author SkinAudio
 */
void RenderInit(int screenWidth, int screenHeight)
{
    /* 建立遊戲視窗並設定每秒幀數 */
    InitWindow(screenWidth, screenHeight, "Crossy Road");
    SetTargetFPS(60);

    /* 顯示開始畫面（等待 ENTER 或關閉視窗後才返回） */
    DrawStartScreen();
}

/**
 * @brief 開始繪製（清除畫面）
 * @author SkinAudio
 */
void RenderBeginDraw(void)
{
    BeginDrawing();
    ClearBackground(RAYWHITE);
}

/**
 * @brief 繪製整個關卡（所有地形層、移動物體與障礙物）
 * @param level  關卡資料
 * @author SkinAudio
 *
 * 位置、寬度與數量完全讀自 Level/TerrainRow 資料，
 * 不重新實作地形生成或物件移動邏輯。
 */
void RenderDrawLevel(const Level *level)
{
    int screenWidth = GRID_WIDTH * CELL_SIZE;

    for (int y = 0; y < level->rowCount; y++) {
        const TerrainRow *row = &level->rows[y];
        int py = y * CELL_SIZE;

        /* --- 1. 地形背景 --- */
        switch (row->type) {
            case TERRAIN_GRASS:
                /* 草地：深淺兩色綠色相間，方便辨識行 */
                DrawRectangle(0, py, screenWidth, CELL_SIZE,
                    (y % 2 == 0) ? (Color){ 109, 176, 78, 255 }
                                 : (Color){ 96, 163, 68, 255 });
                break;
            case TERRAIN_ROAD:
                /* 馬路：深灰色背景 */
                DrawRectangle(0, py, screenWidth, CELL_SIZE, DARKGRAY);
                /* 道路標線（白色虛線） */
                for (int x = 0; x < screenWidth; x += 24) {
                    DrawRectangle(x, py + CELL_SIZE / 2 - 1, 12, 2, WHITE);
                }
                break;
            case TERRAIN_RAIL:
                /* 鐵軌：深褐色背景 */
                DrawRectangle(0, py, screenWidth, CELL_SIZE, (Color){ 90, 70, 50, 255 });
                /* 枕木（深棕色小方塊） */
                for (int x = 0; x < screenWidth; x += 12) {
                    DrawRectangle(x + 2, py + 4, 6, CELL_SIZE - 8, DARKBROWN);
                }
                /* 兩條鐵軌（淺灰色長條） */
                DrawRectangle(0, py + 8, screenWidth, 3, LIGHTGRAY);
                DrawRectangle(0, py + CELL_SIZE - 11, screenWidth, 3, LIGHTGRAY);
                break;
            case TERRAIN_RIVER:
                /* 河流：藍色背景 */
                DrawRectangle(0, py, screenWidth, CELL_SIZE, BLUE);
                break;
            case TERRAIN_GOAL:
                /* 終點：亮綠色安全區域＋白色邊框＋GOAL 文字 */
                DrawRectangle(0, py, screenWidth, CELL_SIZE, LIME);
                DrawRectangleLines(0, py, screenWidth, CELL_SIZE, WHITE);
                DrawCenteredText("GOAL", py + 6, 18, DARKGREEN);
                break;
            default:
                DrawRectangle(0, py, screenWidth, CELL_SIZE, LIGHTGRAY);
                break;
        }

        /* --- 2. 移動物體（汽車、火車、原木） --- */
        for (int i = 0; i < row->objectCount; i++) {
            const MovingObject *obj = &row->objects[i];
            int px = (int)(obj->x * CELL_SIZE);
            int pw = obj->width * CELL_SIZE;

            if (row->type == TERRAIN_ROAD) {
                DrawCar(px, py, pw);
            } else if (row->type == TERRAIN_RAIL) {
                DrawTrain(px, py, pw);
            } else {
                DrawLog(px, py, pw);      /* 河流：漂浮原木 */
            }
        }

        /* --- 3. 靜態障礙物（樹木，長在草地上） --- */
        for (int i = 0; i < row->obstacleCount; i++) {
            DrawTree(row->obstacles[i] * CELL_SIZE, py);
        }
    }
}

/**
 * @brief 繪製玩家（小雞角色）
 * @param player  玩家資料
 * @author SkinAudio
 *
 * 只負責繪製，不涉及移動、死亡或碰撞判斷。
 */
void RenderDrawPlayer(const Player *player)
{
    /* 玩家 X 為浮點數（站在原木上時精確跟隨），轉為整數像素繪製 */
    int px = (int)(player->x * CELL_SIZE);
    int py = player->y * CELL_SIZE;
    DrawChick(px, py);
}

/**
 * @brief 繪製獎勵道具
 * @param rewards  道具系統資料
 * @author RewardItem
 *
 * 根據道具類型繪製不同圖形：
 * - 金幣：金色圓形
 * - 護盾：藍色方形
 * - 彈簧鞋：綠色三角形
 * - 子彈時間：紫色圓形
 */
void RenderDrawRewards(const RewardSystem *rewards)
{
    for (int i = 0; i < rewards->itemCount; i++) {
        const RewardItemInstance *item = &rewards->items[i];
        if (!item->active) continue;

        int px = item->x * CELL_SIZE;
        int py = item->y * CELL_SIZE;
        int centerX = px + CELL_SIZE / 2;
        int centerY = py + CELL_SIZE / 2;

        switch (item->type) {
            case REWARD_COIN:
                /* 金幣：金色圓形 */
                DrawCircle(centerX, centerY, 10, GOLD);
                DrawCircleLines(centerX, centerY, 10, DARKGOLD);
                break;

            case REWARD_SHIELD:
                /* 護盾：藍色方形 */
                DrawRectangle(px + 8, py + 8, CELL_SIZE - 16, CELL_SIZE - 16, BLUE);
                DrawRectangleLines(px + 8, py + 8, CELL_SIZE - 16, CELL_SIZE - 16, DARKBLUE);
                break;

            case REWARD_SPRING:
                /* 彈簧鞋：綠色三角形（向上箭頭） */
                DrawTriangle(
                    (Vector2){ centerX, py + 6 },
                    (Vector2){ px + 6, py + CELL_SIZE - 6 },
                    (Vector2){ px + CELL_SIZE - 6, py + CELL_SIZE - 6 },
                    GREEN);
                break;

            case REWARD_SLOWMO:
                /* 子彈時間：紫色圓形 */
                DrawCircle(centerX, centerY, 10, PURPLE);
                DrawCircleLines(centerX, centerY, 10, DARKPURPLE);
                break;

            default:
                break;
        }
    }
}

/**
 * @brief 繪製 UI（分數、生命、勝利與遊戲結束畫面）
 * @param ctx  遊戲上下文
 * @author SkinAudio
 *
 * 分數與生命直接讀自 ctx->player，不自行計算。
 */
void RenderDrawUI(const GameContext *ctx)
{
    /* --- 左下角：分數與生命（半透明小面板） ---
     * 放在左下角的原因：
     * 1. 最上方是終點（GOAL）行，不遮擋終點
     * 2. 最下方一行是玩家起始草地，保證沒有障礙物與移動物體
     * 3. 玩家出生與重生都在底部中央，不會被面板遮住
     * 面板為半透明，即使玩家走到左下角仍看得到角色
     * 分數與生命同一行顯示，面板高度壓在底部一個格子（CELL_SIZE）內 */
    int panelH = 24;                              /* 面板高度：小於一個格子（32px） */
    int panelY = GetScreenHeight() - panelH - 4;  /* 貼著畫面最底部 */
    DrawRectangle(4, panelY, 200, panelH, Fade(BLACK, 0.4f));
    DrawText(TextFormat("Score: %d   Lives: %d", ctx->player.score, ctx->player.lives),
             12, panelY + 4, 16, WHITE);

    /* --- 勝利或遊戲結束：半透明覆蓋畫面＋置中文字 --- */
    if (ctx->state == STATE_WIN) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.6f));
        DrawCenteredText("YOU WIN!", 220, 40, LIME);
        DrawCenteredText(TextFormat("Final Score: %d", ctx->player.score), 280, 20, WHITE);
        DrawCenteredText("Press R to Restart", 320, 20, YELLOW);
    } else if (ctx->state == STATE_GAMEOVER) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.6f));
        DrawCenteredText("GAME OVER", 220, 40, RED);
        DrawCenteredText(TextFormat("Final Score: %d", ctx->player.score), 280, 20, WHITE);
        DrawCenteredText("Press R to Restart", 320, 20, YELLOW);
    }
}

/**
 * @brief 結束繪製（顯示畫面）
 * @author SkinAudio
 */
void RenderEndDraw(void)
{
    EndDrawing();
}

/**
 * @brief 關閉繪圖系統
 * @author SkinAudio
 */
void RenderShutdown(void)
{
    CloseWindow();
}
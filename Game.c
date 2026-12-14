/**
 * @file Game.c
 * @brief 遊戲主迴圈實作 - 處理遊戲初始化、狀態管理與主迴圈
 * @author GameLogic
 */

#include "Game.h"
#include "Player.h"
#include "Input.h"
#include "Collision.h"
#include "Level.h"
#include "Render.h"
#include "Audio.h"

/**
 * @brief 初始化遊戲
 * @param ctx  遊戲上下文指標
 * @author GameLogic
 */
void GameInit(GameContext *ctx)
{
    /* 初始化關卡 */
    LevelGenerate(&ctx->level, 0);

    /* 初始化玩家（底部草地中央） */
    PlayerInit(&ctx->player, GRID_WIDTH / 2, GRID_HEIGHT - 1);

    /* 初始化遊戲狀態 */
    ctx->state = STATE_PLAYING;
    ctx->currentLevel = 1;
    ctx->maxRow = GRID_HEIGHT - 1;
}

/**
 * @brief 執行遊戲主迴圈
 * @param ctx  遊戲上下文指標
 * @author GameLogic
 *
 * 主迴圈流程：
 * 1. 處理輸入（方向鍵）
 * 2. 移動玩家
 * 3. 更新關卡（移動物體）
 * 4. 檢查碰撞
 * 5. 繪製畫面
 * 6. 檢查勝負條件
 */
void GameRun(GameContext *ctx)
{
    while (!WindowShouldClose()) {

        /* === 繪製畫面 === */
        RenderBeginDraw();

        /* === 遊戲進行中 === */
        if (ctx->state == STATE_PLAYING) {

            /* 1. 處理輸入 */
            int dx, dy;
            InputGetDirection(&dx, &dy);

            /* 2. 移動玩家 */
            if (dx != 0 || dy != 0) {
                if (PlayerMove(&ctx->player, dx, dy, &ctx->level)) {
                    AudioPlay(SOUND_MOVE);

                    /* 更新最高行記錄（用於計分） */
                    if (ctx->player.y < ctx->maxRow) {
                        ctx->maxRow = ctx->player.y;
                        ctx->player.score++;
                    }
                }
            }

            /* 3. 記錄玩家目前踩踏的原木位置（更新前） */
            TerrainRow *currentRow = &ctx->level.rows[ctx->player.y];
            int logIdx = IsOnLog(&ctx->player, currentRow);
            float logPrevX = (logIdx >= 0) ? currentRow->objects[logIdx].x : 0.0f;

            /* 4. 更新關卡（移動物體） */
            LevelUpdate(&ctx->level, GetFrameTime());

            /* 5. 若玩家站在原木上，跟隨原木移動（套用原木的位移量） */
            if (logIdx >= 0) {
                float logDelta = currentRow->objects[logIdx].x - logPrevX;
                ctx->player.x += (int)(logDelta + (logDelta >= 0 ? 0.5f : -0.5f));
                ctx->player.isOnLog = 1;
                ctx->player.logIndex = logIdx;

                /* 若玩家被原木帶出畫面，溺水 */
                if (ctx->player.x < 0 || ctx->player.x >= GRID_WIDTH) {
                    AudioPlay(SOUND_DROWN);
                    PlayerDie(&ctx->player, ctx);
                }
            } else {
                ctx->player.isOnLog = 0;
                ctx->player.logIndex = -1;
            }

            /* 6. 檢查碰撞 */
            CollisionType collision = CheckPlayerCollision(&ctx->player, &ctx->level);

            if (collision == COLLISION_GOAL) {
                /* 抵達終點，勝利！ */
                AudioPlay(SOUND_WIN);
                ctx->state = STATE_WIN;
            } else if (collision == COLLISION_CAR) {
                /* 被汽車撞到 */
                AudioPlay(SOUND_CAR_HIT);
                PlayerDie(&ctx->player, ctx);
                if (ctx->state == STATE_GAMEOVER)
                    AudioPlay(SOUND_GAMEOVER);
            } else if (collision == COLLISION_TRAIN) {
                /* 被火車撞到 */
                AudioPlay(SOUND_TRAIN_HIT);
                PlayerDie(&ctx->player, ctx);
                if (ctx->state == STATE_GAMEOVER)
                    AudioPlay(SOUND_GAMEOVER);
            } else if (collision == COLLISION_DROWN) {
                /* 掉入水中（不在原木上） */
                AudioPlay(SOUND_DROWN);
                PlayerDie(&ctx->player, ctx);
                if (ctx->state == STATE_GAMEOVER)
                    AudioPlay(SOUND_GAMEOVER);
            }
        }

        /* === 遊戲結束或勝利：按 R 鍵重新開始 === */
        else {
            if (IsKeyPressed(KEY_R)) {
                GameReset(ctx);
            }
        }

        /* === 繪製關卡、玩家、UI === */
        RenderDrawLevel(&ctx->level);
        RenderDrawPlayer(&ctx->player);
        RenderDrawUI(ctx);
        RenderEndDraw();
    }
}

/**
 * @brief 重置遊戲（重新開始）
 * @param ctx  遊戲上下文指標
 * @author GameLogic
 */
void GameReset(GameContext *ctx)
{
    /* 重新生成關卡 */
    LevelGenerate(&ctx->level, 0);

    /* 重置玩家 */
    PlayerInit(&ctx->player, GRID_WIDTH / 2, GRID_HEIGHT - 1);

    /* 重置遊戲狀態 */
    ctx->state = STATE_PLAYING;
    ctx->maxRow = GRID_HEIGHT - 1;
}
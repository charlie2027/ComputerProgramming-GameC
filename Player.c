/**
 * @file Player.c
 * @brief 玩家邏輯實作 - 處理玩家初始化、移動、死亡與重生
 * @author GameLogic
 */

#include "Player.h"

/**
 * @brief 初始化玩家狀態
 * @param player  玩家結構指標
 * @param startX  初始 X 座標
 * @param startY  初始 Y 座標
 * @author GameLogic
 */
void PlayerInit(Player *player, int startX, int startY)
{
    player->x = startX;
    player->y = startY;
    player->lives = PLAYER_LIVES;
    player->score = 0;
    player->isOnLog = 0;
    player->logIndex = -1;
}

/**
 * @brief 移動玩家
 * @param player  玩家結構指標
 * @param dx      X 方向增量（-1, 0, 1）
 * @param dy      Y 方向增量（-1, 0, 1）
 * @param level   關卡資料（用於檢查障礙物）
 * @return 1=成功移動, 0=無法移動（撞到障礙物或越界）
 * @author GameLogic
 */
int PlayerMove(Player *player, int dx, int dy, const Level *level)
{
    /* 鍵盤移動時 X 對齊到整數格子（原木漂移由 Game.c 獨立累加小數） */
    float rawX = player->x + dx;
    float newX = (float)(int)(rawX + (rawX >= 0 ? 0.5f : -0.5f));
    int newY = player->y + dy;

    /* 檢查是否越界 */
    if (newX < 0 || newX >= GRID_WIDTH)
        return 0;
    if (newY < 0 || newY >= GRID_HEIGHT)
        return 0;

    /* 檢查目標位置是否有障礙物（樹木） */
    if (newY >= 0 && newY < level->rowCount) {
        const TerrainRow *row = &level->rows[newY];
        if (row->type == TERRAIN_GRASS) {
            for (int i = 0; i < row->obstacleCount; i++) {
                if (row->obstacles[i] == (int)newX)
                    return 0;  /* 撞到樹木，無法移動（整數格子比較） */
            }
        }
    }

    /* 更新玩家位置 */
    player->x = newX;
    player->y = newY;
    player->isOnLog = 0;
    player->logIndex = -1;

    return 1;
}

/**
 * @brief 處理玩家死亡
 * @param player  玩家結構指標
 * @param ctx     遊戲上下文（用於設定遊戲狀態）
 * @author GameLogic
 */
void PlayerDie(Player *player, GameContext *ctx)
{
    player->lives--;

    if (player->lives <= 0) {
        /* 生命歸零，遊戲結束 */
        ctx->state = STATE_GAMEOVER;
    } else {
        /* 還有生命，重生 */
        PlayerRespawn(player);
    }
}

/**
 * @brief 玩家重生
 * @param player  玩家結構指標
 * @author GameLogic
 */
void PlayerRespawn(Player *player)
{
    /* 重置回起始位置（底部草地中央） */
    player->x = GRID_WIDTH / 2;
    player->y = GRID_HEIGHT - 1;
    player->isOnLog = 0;
    player->logIndex = -1;
}
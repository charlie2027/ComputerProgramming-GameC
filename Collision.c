/**
 * @file Collision.c
 * @brief 碰撞偵測實作 - 檢查玩家與汽車、火車、原木、障礙物的碰撞
 * @author GameLogic
 */

#include "Collision.h"

#define CONTACT_TOLERANCE 0.2f

/**
 * @brief 檢查玩家與關卡的碰撞
 * @param player  玩家結構指標
 * @param level   關卡資料
 * @return 碰撞類型（COLLISION_NONE=安全, 其他=危險）
 * @author GameLogic
 *
 * 檢查邏輯：
 * 1. 若玩家抵達終點行 → COLLISION_GOAL
 * 2. 若玩家在馬路/鐵軌行，檢查是否被汽車/火車撞到
 * 3. 若玩家在河流行，檢查是否站在原木上（不在則溺水）
 */
CollisionType CheckPlayerCollision(const Player *player, const Level *level)
{
    /* 確保 y 座標在有效範圍內 */
    if (player->y < 0 || player->y >= level->rowCount)
        return COLLISION_NONE;

    const TerrainRow *row = &level->rows[player->y];

    /* 檢查終點 */
    if (row->type == TERRAIN_GOAL)
        return COLLISION_GOAL;

    /* 檢查馬路（汽車）與鐵軌（火車） */
    if (row->type == TERRAIN_ROAD || row->type == TERRAIN_RAIL) {
        for (int i = 0; i < row->objectCount; i++) {
            const MovingObject *obj = &row->objects[i];
            float overlapStart = player->x > obj->x ? (float)player->x : obj->x;
            float playerEnd = (float)player->x + 1.0f;
            float objectEnd = obj->x + (float)obj->width;
            float overlapEnd = playerEnd < objectEnd ? playerEnd : objectEnd;

            /* 重疊超過容忍距離才判定被撞到，輕微擦邊不致死 */
            if (overlapEnd - overlapStart > CONTACT_TOLERANCE) {
                if (row->type == TERRAIN_ROAD)
                    return COLLISION_CAR;
                else
                    return COLLISION_TRAIN;
            }
        }
    }

    /* 檢查河流（溺水） */
    if (row->type == TERRAIN_RIVER) {
        /* 若玩家不在原木上，則溺水 */
        if (!player->isOnLog)
            return COLLISION_DROWN;
    }

    return COLLISION_NONE;
}

/**
 * @brief 檢查玩家是否站在原木上
 * @param player  玩家結構指標
 * @param row     玩家所在的地形層
 * @return 原木索引（>=0），若不在原木上回傳 -1
 * @author GameLogic
 */
int IsOnLog(const Player *player, const TerrainRow *row)
{
    /* 只有河流地形才有原木 */
    if (row->type != TERRAIN_RIVER)
        return -1;

    for (int i = 0; i < row->objectCount; i++) {
        const MovingObject *obj = &row->objects[i];
        /* 浮木邊緣容忍 0.2 格，避免輕微擦邊時溺水 */
        if ((float)player->x >= obj->x - CONTACT_TOLERANCE &&
            (float)player->x < obj->x + obj->width + CONTACT_TOLERANCE)
            return i;
    }

    return -1;
}

/**
 * @brief 檢查玩家位置是否有障礙物
 * @param player  玩家結構指標
 * @param row     玩家所在的地形層
 * @return 1=有障礙物, 0=無
 * @author GameLogic
 */
int IsObstacleAt(const Player *player, const TerrainRow *row)
{
    /* 只有草地才有樹木障礙 */
    if (row->type != TERRAIN_GRASS)
        return 0;

    for (int i = 0; i < row->obstacleCount; i++) {
        if (row->obstacles[i] == player->x)
            return 1;
    }

    return 0;
}
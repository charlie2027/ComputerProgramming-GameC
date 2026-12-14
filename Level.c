/**
 * @file Level.c
 * @brief 關卡實作 - 隨機生成地形與更新移動物體
 * @author GameLogic
 *
 * 注意：此檔案包含地形的預設實作，
 * 整合時將由 TerrainModule1/TerrainModule2 替換。
 */

#include "Level.h"
#include <stdlib.h>

/* ==================== 前向宣告（內部使用） ==================== */

/**
 * @brief 生成馬路行（汽車）
 * @param row  地形層指標
 * @author GameLogic
 */
static void GenerateRoadRow(TerrainRow *row);

/**
 * @brief 生成河流行（原木）
 * @param row  地形層指標
 * @author GameLogic
 */
static void GenerateRiverRow(TerrainRow *row);

/**
 * @brief 生成鐵軌行（火車）
 * @param row  地形層指標
 * @author GameLogic
 */
static void GenerateRailRow(TerrainRow *row);

/**
 * @brief 生成草地行（樹木障礙）
 * @param row  地形層指標
 * @author GameLogic
 */
static void GenerateGrassRow(TerrainRow *row);

/* ==================== 公開函式 ==================== */

/**
 * @brief 隨機生成關卡
 * @param level  關卡結構指標
 * @param seed   隨機種子（傳入 0 則使用時間作為種子）
 * @author GameLogic
 *
 * 關卡結構（由上到下）：
 * - 第 0 行：終點（GOAL）
 * - 中間行：隨機分配草地、馬路、鐵軌、河流
 * - 最後一行：草地（玩家起始區）
 */
void LevelGenerate(Level *level, int seed)
{
    /* 初始化隨機種子 */
    if (seed == 0)
        seed = (int)time(NULL);
    srand(seed);

    level->rowCount = GRID_HEIGHT;

    /* 第 0 行：終點 */
    level->rows[0].type = TERRAIN_GOAL;
    level->rows[0].y = 0;
    level->rows[0].objectCount = 0;
    level->rows[0].obstacleCount = 0;

    /* 最後一行：草地（玩家起始區，無障礙物） */
    level->rows[GRID_HEIGHT - 1].type = TERRAIN_GRASS;
    level->rows[GRID_HEIGHT - 1].y = GRID_HEIGHT - 1;
    level->rows[GRID_HEIGHT - 1].objectCount = 0;
    level->rows[GRID_HEIGHT - 1].obstacleCount = 0;

    /* 中間行：隨機生成地形 */
    for (int y = 1; y < GRID_HEIGHT - 1; y++) {
        level->rows[y].y = y;
        level->rows[y].objectCount = 0;
        level->rows[y].obstacleCount = 0;

        /* 隨機選擇地形類型 */
        int terrainRoll = rand() % 100;
        if (terrainRoll < 30) {
            /* 30% 機率：馬路 */
            level->rows[y].type = TERRAIN_ROAD;
            GenerateRoadRow(&level->rows[y]);
        } else if (terrainRoll < 50) {
            /* 20% 機率：河流 */
            level->rows[y].type = TERRAIN_RIVER;
            GenerateRiverRow(&level->rows[y]);
        } else if (terrainRoll < 65) {
            /* 15% 機率：鐵軌 */
            level->rows[y].type = TERRAIN_RAIL;
            GenerateRailRow(&level->rows[y]);
        } else {
            /* 35% 機率：草地（可能有樹木） */
            level->rows[y].type = TERRAIN_GRASS;
            GenerateGrassRow(&level->rows[y]);
        }
    }
}

/**
 * @brief 生成馬路行（汽車）
 * @param row  地形層指標
 * @author GameLogic
 */
static void GenerateRoadRow(TerrainRow *row)
{
    int numCars = 2 + rand() % 3;  /* 2~4 輛車 */
    row->objectCount = numCars;

    for (int i = 0; i < numCars; i++) {
        row->objects[i].x = (float)(rand() % GRID_WIDTH);
        row->objects[i].width = 2;  /* 汽車佔 2 格 */
        /* 速度：2~4 格/秒，方向隨機 */
        float speed = 2.0f + (float)(rand() % 3);
        row->objects[i].speed = (rand() % 2 == 0) ? speed : -speed;
    }
}

/**
 * @brief 生成河流行（原木）
 * @param row  地形層指標
 * @author GameLogic
 */
static void GenerateRiverRow(TerrainRow *row)
{
    int numLogs = 2 + rand() % 2;  /* 2~3 根原木 */
    row->objectCount = numLogs;

    for (int i = 0; i < numLogs; i++) {
        row->objects[i].x = (float)(rand() % GRID_WIDTH);
        row->objects[i].width = 3;  /* 原木佔 3 格 */
        /* 速度：1~3 格/秒，方向隨機 */
        float speed = 1.0f + (float)(rand() % 3);
        row->objects[i].speed = (rand() % 2 == 0) ? speed : -speed;
    }
}

/**
 * @brief 生成鐵軌行（火車）
 * @param row  地形層指標
 * @author GameLogic
 */
static void GenerateRailRow(TerrainRow *row)
{
    int numTrains = 1 + rand() % 2;  /* 1~2 列火車 */
    row->objectCount = numTrains;

    for (int i = 0; i < numTrains; i++) {
        row->objects[i].x = (float)(rand() % GRID_WIDTH);
        row->objects[i].width = 4;  /* 火車佔 4 格 */
        /* 速度：5~8 格/秒（較快），方向隨機 */
        float speed = 5.0f + (float)(rand() % 4);
        row->objects[i].speed = (rand() % 2 == 0) ? speed : -speed;
    }
}

/**
 * @brief 生成草地行（樹木障礙）
 * @param row  地形層指標
 * @author GameLogic
 */
static void GenerateGrassRow(TerrainRow *row)
{
    int numTrees = rand() % 4;  /* 0~3 棵樹 */
    row->obstacleCount = numTrees;

    for (int i = 0; i < numTrees; i++) {
        row->obstacles[i] = rand() % GRID_WIDTH;
    }
}

/**
 * @brief 更新關卡中所有移動物體的位置
 * @param level      關卡結構指標
 * @param deltaTime  幀時間（秒）
 * @author GameLogic
 */
void LevelUpdate(Level *level, float deltaTime)
{
    for (int y = 0; y < level->rowCount; y++) {
        TerrainRow *row = &level->rows[y];

        /* 只更新有移動物體的地形層 */
        if (row->objectCount == 0)
            continue;

        for (int i = 0; i < row->objectCount; i++) {
            MovingObject *obj = &row->objects[i];

            /* 更新位置 */
            obj->x += obj->speed * deltaTime;

            /* 邊界處理：物體超出畫面時從另一側重生 */
            if (obj->x > GRID_WIDTH) {
                obj->x = -obj->width;
            } else if (obj->x + obj->width < 0) {
                obj->x = GRID_WIDTH;
            }
        }
    }
}
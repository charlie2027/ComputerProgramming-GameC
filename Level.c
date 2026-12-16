/**
 * @file Level.c
 * @brief 關卡實作 - 隨機生成地形與更新移動物體
 * @author GameLogic
 *
 * 注意：此檔案包含地形的預設實作，
 * 整合時將由 TerrainModule1/TerrainModule2 替換。
 */

#include "Level.h"
#include "Terrain.h"
#include <stdlib.h>

/* ==================== 前向宣告（內部使用） ==================== */

/**
 * @brief 生成馬路行（汽車）
 * @param row  地形層指標
 * @author GameLogic
 */
static void GenerateRoadRow(TerrainRow *row);

/**
 * @brief 生成鐵軌行（火車）
 * @param row  地形層指標
 * @author GameLogic
 */
static void GenerateRailRow(TerrainRow *row);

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
    TerrainInitRow(&level->rows[0], TERRAIN_GOAL, 0, seed);

    /* 最後一行：草地（玩家起始區，無障礙物） */
    level->rows[GRID_HEIGHT - 1].type = TERRAIN_GRASS;
    level->rows[GRID_HEIGHT - 1].y = GRID_HEIGHT - 1;
    level->rows[GRID_HEIGHT - 1].objectCount = 0;
    level->rows[GRID_HEIGHT - 1].obstacleCount = 0;

    /* 中間行：隨機生成地形，限制連續的危險地形與草地 */
    int consecutiveHazardRows = 0;
    int consecutiveGrassRows = 1;  /* 最後一行是固定的起始草地 */
    for (int y = GRID_HEIGHT - 2; y > 0; y--) {
        level->rows[y].y = y;
        level->rows[y].objectCount = 0;
        level->rows[y].obstacleCount = 0;

        if (consecutiveHazardRows >= 5) {
            TerrainInitRow(&level->rows[y], TERRAIN_GRASS, y, seed);
            consecutiveHazardRows = 0;
            consecutiveGrassRows++;
            continue;
        }

        /* 隨機選擇地形類型 */
        int terrainRoll = rand() % (consecutiveGrassRows >= 2 ? 60 : 100);
        if (terrainRoll < 20) {
            /* 20% 機率：馬路 */
            level->rows[y].type = TERRAIN_ROAD;
            GenerateRoadRow(&level->rows[y]);
            consecutiveHazardRows++;
            consecutiveGrassRows = 0;
        } else if (terrainRoll < 45) {
            /* 25% 機率：河流 */
            TerrainInitRow(&level->rows[y], TERRAIN_RIVER, y, seed);
            consecutiveHazardRows++;
            consecutiveGrassRows = 0;
        } else if (terrainRoll < 60) {
            /* 15% 機率：鐵軌 */
            level->rows[y].type = TERRAIN_RAIL;
            GenerateRailRow(&level->rows[y]);
            consecutiveHazardRows++;
            consecutiveGrassRows = 0;
        } else {
            /* 40% 機率：草地（可能有樹木） */
            TerrainInitRow(&level->rows[y], TERRAIN_GRASS, y, seed);
            consecutiveHazardRows = 0;
            consecutiveGrassRows++;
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
    int numCars = 2 + rand() % 2;  /* 2~3 輛車 */
    float speed = 2.0f + (float)(rand() % 3);
    int startX = rand() % GRID_WIDTH;
    row->objectCount = numCars;

    for (int i = 0; i < numCars; i++) {
        row->objects[i].x = (float)((startX + i * GRID_WIDTH / numCars) % GRID_WIDTH);
        row->objects[i].width = 2;  /* 汽車佔 2 格 */
        /* 速度：2~4 格/秒，全部由右向左行駛 */
        row->objects[i].speed = -speed;
    }
}

/**
 * @brief 生成鐵軌行（火車）
 * @param row  地形層指標
 * @author GameLogic
 */
static void GenerateRailRow(TerrainRow *row)
{
    int numTrains = 1;  /* 每排固定一列火車 */
    float speed = 5.0f + (float)(rand() % 2);
    int startX = rand() % GRID_WIDTH;
    row->objectCount = numTrains;

    for (int i = 0; i < numTrains; i++) {
        row->objects[i].x = (float)((startX + i * GRID_WIDTH / numTrains) % GRID_WIDTH);
        row->objects[i].width = 4;  /* 火車佔 4 格 */
        /* 速度：5~6 格/秒，比汽車快，全部由右向左行駛 */
        row->objects[i].speed = -speed;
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

        /* 河流、馬路、鐵軌有移動物體，需要更新 */
        if (row->type == TERRAIN_RIVER || row->type == TERRAIN_ROAD || row->type == TERRAIN_RAIL) {
            TerrainUpdateRow(row, deltaTime);
        }
    }
}
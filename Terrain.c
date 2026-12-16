/**
 * @file Terrain.c
 * @brief 地形模組實作 - 河流（原木）、草地（樹木）、終點
 * @author TerrainModule2
 *
 * 實作 Terrain.h 定義的兩個函式：
 * - TerrainInitRow：依地形類型生成原木/樹木/清空
 * - TerrainUpdateRow：每幀移動移動物體＋環形回收
 */

#include "Terrain.h"
#include <stdlib.h>

/* ==================== 內部輔助函式 ==================== */

/**
 * @brief 生成河流行：2~3 根原木，間距散開，避免重疊
 * @param row  地形層指標
 */
static void InitRiverRow(TerrainRow *row)
{
    int numLogs = 2 + rand() % 2;    /* 2~3 根 */
    int logWidth = 2 + rand() % 3;
    float speed = -(1.25f + (float)(rand() % 3));
    float cycle = (float)(GRID_WIDTH + logWidth);
    float spacing = cycle / (float)numLogs;
    float startX = (float)(rand() % 1001) / 1000.0f *
                   (float)(GRID_WIDTH - logWidth);

    row->objectCount = numLogs;

    for (int i = 0; i < numLogs; i++) {
        float x = startX - (float)i * spacing;
        while (x < -(float)logWidth)
            x += cycle;
        while (x > (float)GRID_WIDTH)
            x -= cycle;
        row->objects[i].x = x;
        row->objects[i].width = logWidth;
        row->objects[i].speed = speed;
    }
}

/**
 * @brief 生成草地行：0~3 棵樹，低密度，避免堵死
 * @param row  地形層指標
 */
static void InitGrassRow(TerrainRow *row)
{
    int numTrees = rand() % 4;  /* 0~3 棵 */
    row->obstacleCount = 0;

    for (int i = 0; i < numTrees; i++) {
        int x = rand() % GRID_WIDTH;

        /* 避免同一格放兩棵樹 */
        int duplicate = 0;
        for (int j = 0; j < row->obstacleCount; j++) {
            if (row->obstacles[j] == x) {
                duplicate = 1;
                break;
            }
        }

        if (!duplicate && row->obstacleCount < MAX_OBSTACLES) {
            row->obstacles[row->obstacleCount] = x;
            row->obstacleCount++;
        }
    }
}

/**
 * @brief 生成終點行：清空所有物件
 * @param row  地形層指標
 */
static void InitGoalRow(TerrainRow *row)
{
    row->objectCount = 0;
    row->obstacleCount = 0;
}

/* ==================== 公開函式（Terrain.h 介面） ==================== */

/**
 * @brief 初始化單一地形層
 * @param row   地形層指標
 * @param type  地形類型
 * @param y     所在行
 * @param seed  隨機種子（目前未使用，沿用 LevelGenerate 的 srand）
 * @author TerrainModule2
 */
void TerrainInitRow(TerrainRow *row, TerrainType type, int y, int seed)
{
    (void)seed;  /* 種子由 LevelGenerate 統一 srand，此處不重設 */

    row->type = type;
    row->y = y;
    row->objectCount = 0;
    row->obstacleCount = 0;

    switch (type) {
        case TERRAIN_RIVER:
            InitRiverRow(row);
            break;
        case TERRAIN_GRASS:
            InitGrassRow(row);
            break;
        case TERRAIN_GOAL:
            InitGoalRow(row);
            break;
        default:
            /* ROAD / RAIL 由 TerrainModule1 負責，此處不處理 */
            break;
    }
}

/**
 * @brief 更新單一地形層的移動物體（每幀呼叫）
 * @param row        地形層指標
 * @param deltaTime  幀時間（秒）
 * @author TerrainModule2
 */
void TerrainUpdateRow(TerrainRow *row, float deltaTime)
{
    /* 只更新有移動物體的地形層 */
    if (row->objectCount == 0)
        return;

    for (int i = 0; i < row->objectCount; i++) {
        MovingObject *obj = &row->objects[i];

        /* 更新位置 */
        obj->x += obj->speed * deltaTime;

        /* 物體離開畫面後從行進方向的另一側重生，保留小數相位。 */
        float cycle = (float)(GRID_WIDTH + obj->width);
        if (obj->speed < 0.0f) {
            while (obj->x + obj->width < 0) {
                obj->x += cycle;
            }
        } else {
            while (obj->x > GRID_WIDTH) {
                obj->x -= cycle;
            }
        }
    }
}

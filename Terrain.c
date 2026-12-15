/**
 * @file Terrain.c
 * @brief 地形模組實作 - 河流（原木＋荷葉）、草地（樹木）、終點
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
 * @brief 檢查某格是否已被原木佔用（避免重疊）
 * @param occupied  長度 GRID_WIDTH 的佔用標記陣列
 * @param x         起始格
 * @param width     佔用寬度
 * @return 1=有重疊, 0=無
 */
static int IsOccupied(const int *occupied, int x, int width)
{
    for (int i = 0; i < width; i++) {
        if (occupied[x + i])
            return 1;
    }
    return 0;
}

/**
 * @brief 在河流行放置一根原木（不重疊、間距散開）
 * @param row        地形層指標
 * @param occupied   佔用標記陣列（會被更新）
 * @param direction  移動方向（+1 或 -1）
 */
static void PlaceLog(TerrainRow *row, int *occupied, int direction)
{
    /* 原木寬度：2~4 格 */
    int width = 2 + rand() % 3;

    /* 嘗試最多 20 次找到不重疊的位置 */
    int maxAttempts = 20;
    for (int attempt = 0; attempt < maxAttempts; attempt++) {
        int x = rand() % (GRID_WIDTH - width + 1);

        if (!IsOccupied(occupied, x, width)) {
            /* 放置原木 */
            int idx = row->objectCount;
            row->objects[idx].x = (float)x;
            row->objects[idx].width = width;
            /* 速度：1~3 格/秒 */
            float speed = 1.0f + (float)(rand() % 3);
            row->objects[idx].speed = speed * direction;
            row->objectCount++;

            /* 標記佔用 */
            for (int i = 0; i < width; i++)
                occupied[x + i] = 1;
            return;
        }
    }
    /* 20 次都失敗表示這列太擠，放棄（可接受） */
}

/**
 * @brief 生成河流行：2~3 根原木，間距散開，避免重疊
 * @param row  地形層指標
 */
static void InitRiverRow(TerrainRow *row)
{
    int occupied[GRID_WIDTH] = {0};  /* 佔用標記 */
    int numLogs = 2 + rand() % 2;    /* 2~3 根 */

    row->objectCount = 0;

    for (int i = 0; i < numLogs; i++) {
        /* 方向：相鄰原木方向相反，模擬真實河流 */
        int direction = (i % 2 == 0) ? 1 : -1;
        PlaceLog(row, occupied, direction);
    }

    /* 機率高達 1 片荷葉（speed=0，靜止踏板） */
    if (rand() % 4 == 0 && row->objectCount < MAX_OBJECTS) {
        int x = rand() % GRID_WIDTH;
        if (!IsOccupied(occupied, x, 1)) {
            row->objects[row->objectCount].x = (float)x;
            row->objects[row->objectCount].width = 1;
            row->objects[row->objectCount].speed = 0.0f;  /* 靜止荷葉 */
            row->objectCount++;
            occupied[x] = 1;
        }
    }

    /* 安全上限：不超過 MAX_OBJECTS */
    if (row->objectCount > MAX_OBJECTS)
        row->objectCount = MAX_OBJECTS;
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

        /* 環形回收：完全離開畫面時從另一側重生。
           扣除/加上完整循環長度（GRID_WIDTH + width），保留小數相位，
           使物體重現的位置銜接連續軌跡，循環無縫跳動。
           用 while 迴圈確保即使 deltaTime 極大（lag spike）也能一次回收到位。 */
        float cycle = (float)(GRID_WIDTH + obj->width);
        while (obj->x > GRID_WIDTH) {
            obj->x -= cycle;
        }
        while (obj->x + obj->width < 0) {
            obj->x += cycle;
        }
    }
}

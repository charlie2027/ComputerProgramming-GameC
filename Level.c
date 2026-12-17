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
#include <string.h>

#define MIN_GRASS_ROWS_PER_LEVEL 7
#define MAX_GRASS_ROWS_PER_LEVEL 12
#define MAX_CONSECUTIVE_GRASS_ROWS 2
#define MAX_CONSECUTIVE_HAZARD_ROWS 4
#define GRASS_CHANCE 30
#define ROAD_WEIGHT 30
#define RIVER_WEIGHT 25
#define RAIL_WEIGHT 15
#define HAZARD_WEIGHT (ROAD_WEIGHT + RIVER_WEIGHT + RAIL_WEIGHT)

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

static int CanCompleteTerrainGeneration(int rowsRemaining, int grassRows,
                                        int consecutiveGrassRows,
                                        int grassPairRuns,
                                        int consecutiveHazardRows);
static void EnsureAdjacentLaneSpeedDiffers(TerrainRow *row,
                                           const TerrainRow *adjacentRow,
                                           const float *speeds,
                                           int speedCount);

static signed char terrainCompletionCache
    [GRID_HEIGHT][MAX_GRASS_ROWS_PER_LEVEL + 1]
    [MAX_CONSECUTIVE_GRASS_ROWS + 1][3]
    [MAX_CONSECUTIVE_HAZARD_ROWS + 1];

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
    memset(terrainCompletionCache, -1, sizeof(terrainCompletionCache));

    level->rowCount = GRID_HEIGHT;

    /* 第 0 行：終點 */
    TerrainInitRow(&level->rows[0], TERRAIN_GOAL, 0, seed);

    /* 最後一行：草地（玩家起始區，無障礙物） */
    level->rows[GRID_HEIGHT - 1].type = TERRAIN_GRASS;
    level->rows[GRID_HEIGHT - 1].y = GRID_HEIGHT - 1;
    level->rows[GRID_HEIGHT - 1].objectCount = 0;
    level->rows[GRID_HEIGHT - 1].obstacleCount = 0;

    /* 中間行：隨機選擇地形，同時保留足夠草地來分隔危險地形。 */
    int grassRows = 1;
    int consecutiveGrassRows = 1;
    int grassPairRuns = 0;
    int consecutiveHazardRows = 0;
    for (int y = GRID_HEIGHT - 2; y > 0; y--) {
        level->rows[y].y = y;
        level->rows[y].objectCount = 0;
        level->rows[y].obstacleCount = 0;

        int rowsRemaining = y - 1;
        int canGenerateGrass =
            consecutiveGrassRows < MAX_CONSECUTIVE_GRASS_ROWS &&
            grassRows < MAX_GRASS_ROWS_PER_LEVEL &&
            !(consecutiveGrassRows == 1 && grassPairRuns >= 2) &&
            CanCompleteTerrainGeneration(
                rowsRemaining, grassRows + 1, consecutiveGrassRows + 1,
                grassPairRuns + (consecutiveGrassRows == 1), 0);
        int canGenerateHazard =
            consecutiveHazardRows < MAX_CONSECUTIVE_HAZARD_ROWS &&
            CanCompleteTerrainGeneration(rowsRemaining, grassRows, 0,
                                         grassPairRuns,
                                         consecutiveHazardRows + 1);
        int generateGrass;

        if (!canGenerateGrass) {
            generateGrass = 0;
        } else if (!canGenerateHazard) {
            generateGrass = 1;
        } else {
            generateGrass = rand() % 100 < GRASS_CHANCE;
        }

        if (generateGrass) {
            TerrainInitRow(&level->rows[y], TERRAIN_GRASS, y, seed);
            if (consecutiveGrassRows == 1)
                grassPairRuns++;
            grassRows++;
            consecutiveGrassRows++;
            consecutiveHazardRows = 0;
        } else {
            int terrainRoll = rand() % HAZARD_WEIGHT;
            if (terrainRoll < ROAD_WEIGHT) {
                level->rows[y].type = TERRAIN_ROAD;
                GenerateRoadRow(&level->rows[y]);
                EnsureAdjacentLaneSpeedDiffers(
                    &level->rows[y], &level->rows[y + 1],
                    (const float[]){-2.0f, -3.0f, -4.0f}, 3);
            } else if (terrainRoll < ROAD_WEIGHT + RIVER_WEIGHT) {
                TerrainInitRow(&level->rows[y], TERRAIN_RIVER, y, seed);
                EnsureAdjacentLaneSpeedDiffers(
                    &level->rows[y], &level->rows[y + 1],
                    (const float[]){-1.25f, -2.25f, -3.25f}, 3);
            } else {
                level->rows[y].type = TERRAIN_RAIL;
                GenerateRailRow(&level->rows[y]);
            }
            consecutiveGrassRows = 0;
            consecutiveHazardRows++;
        }
    }
}

static int CanCompleteTerrainGeneration(int rowsRemaining, int grassRows,
                                        int consecutiveGrassRows,
                                        int grassPairRuns,
                                        int consecutiveHazardRows)
{
    signed char *cached = &terrainCompletionCache
        [rowsRemaining][grassRows][consecutiveGrassRows][grassPairRuns]
        [consecutiveHazardRows];
    if (*cached >= 0)
        return *cached;

    if (rowsRemaining == 0) {
        *cached = grassRows >= MIN_GRASS_ROWS_PER_LEVEL &&
                  grassRows <= MAX_GRASS_ROWS_PER_LEVEL;
        return *cached;
    }

    int canFinishWithGrass = 0;
    if (consecutiveGrassRows < MAX_CONSECUTIVE_GRASS_ROWS &&
        grassRows < MAX_GRASS_ROWS_PER_LEVEL &&
        !(consecutiveGrassRows == 1 &&
          grassPairRuns >= 2)) {
        canFinishWithGrass = CanCompleteTerrainGeneration(
            rowsRemaining - 1, grassRows + 1,
            consecutiveGrassRows + 1,
            grassPairRuns + (consecutiveGrassRows == 1), 0);
    }

    int canFinishWithHazard = 0;
    if (consecutiveHazardRows < MAX_CONSECUTIVE_HAZARD_ROWS) {
        canFinishWithHazard = CanCompleteTerrainGeneration(
            rowsRemaining - 1, grassRows, 0, grassPairRuns,
            consecutiveHazardRows + 1);
    }

    *cached = canFinishWithGrass || canFinishWithHazard;
    return *cached;
}

static void EnsureAdjacentLaneSpeedDiffers(TerrainRow *row,
                                           const TerrainRow *adjacentRow,
                                           const float *speeds,
                                           int speedCount)
{
    if (row->type != adjacentRow->type || row->objectCount == 0 ||
        adjacentRow->objectCount == 0 ||
        row->objects[0].speed != adjacentRow->objects[0].speed)
        return;

    int adjacentSpeedIndex = -1;
    for (int i = 0; i < speedCount; i++) {
        if (speeds[i] == adjacentRow->objects[0].speed) {
            adjacentSpeedIndex = i;
            break;
        }
    }
    if (adjacentSpeedIndex < 0 || speedCount < 2)
        return;

    int speedIndex = rand() % (speedCount - 1);
    if (speedIndex >= adjacentSpeedIndex)
        speedIndex++;
    for (int i = 0; i < row->objectCount; i++)
        row->objects[i].speed = speeds[speedIndex];
}

/**
 * @brief 生成馬路行（汽車）
 * @param row  地形層指標
 * @author GameLogic
 */
static void GenerateRoadRow(TerrainRow *row)
{
    int numCars = (rand() % 5 < 2) ? 3 : 2;  /* 平均 2.4 輛，約為原本的 80% */
    const int carWidth = 2;
    float speed = -(2.0f + (float)(rand() % 3));
    float cycle = (float)(GRID_WIDTH + carWidth);
    float spacing = cycle / (float)numCars;
    float startX = (float)(rand() % 1001) / 1000.0f *
                   (float)(GRID_WIDTH - carWidth);
    row->objectCount = numCars;

    for (int i = 0; i < numCars; i++) {
        float x = startX - (float)i * spacing;
        while (x < -(float)carWidth)
            x += cycle;
        while (x > (float)GRID_WIDTH)
            x -= cycle;
        row->objects[i].x = x;
        row->objects[i].width = carWidth;  /* 汽車佔 2 格 */
        row->objects[i].speed = speed;
    }
}

/**
 * @brief 生成鐵軌行（火車）
 * @param row  地形層指標
 * @author GameLogic
 */
static void GenerateRailRow(TerrainRow *row)
{
    int numTrains = 1 + rand() % 2;  /* 1 列與 2 列各 50% */
    const int trainWidth = 4;
    float speed = -(4.5f + (float)(rand() % 3));
    if (numTrains == 2)
        speed *= 0.9f;
    float cycle = (float)(GRID_WIDTH + trainWidth);
    float spacing = cycle / (float)numTrains;
    float startX = (float)(rand() % 1001) / 1000.0f *
                   (float)(GRID_WIDTH - trainWidth);
    row->objectCount = numTrains;

    for (int i = 0; i < numTrains; i++) {
        float x = startX - (float)i * spacing;
        while (x < -(float)trainWidth)
            x += cycle;
        while (x > (float)GRID_WIDTH)
            x -= cycle;
        row->objects[i].x = x;
        row->objects[i].width = trainWidth;  /* 火車佔 4 格 */
        row->objects[i].speed = speed;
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
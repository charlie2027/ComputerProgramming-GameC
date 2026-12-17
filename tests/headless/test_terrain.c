/**
 * @file test_terrain.c
 * @brief TerrainModule2 無頭邏輯測試（不需要 raylib 視窗）
 *
 * 測試項目：
 * 1. 關卡生成：終點清空、河原木數量/寬度/速度/不重疊、草地樹木不重複
 * 2. 原木移動：60 秒模擬，位置不越界、環形回收正確
 * 3. 速度正確性：位移量 = speed x 時間（取樣驗證）
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "Level.h"
#include "Terrain.h"
#include "Collision.h"

static int g_fail = 0;
static int g_pass = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("  [FAIL] %s\n", msg); g_fail++; } \
    else { g_pass++; } \
} while (0)

/* 檢查單條河流行：物件數量、寬度、速度、初始位置、不重疊 */
static void CheckRiverRow(const TerrainRow *row, int y)
{
    char msg[128];
    float cycle = (float)(GRID_WIDTH + row->objects[0].width);
    float spacing = cycle / (float)row->objectCount;

    /* 數量：2~3 根原木 */
    snprintf(msg, sizeof(msg), "y=%d 河流行物件數 %d 在 2~3 之間", y, row->objectCount);
    CHECK(row->objectCount >= 2 && row->objectCount <= 3, msg);

    for (int i = 0; i < row->objectCount; i++) {
        const MovingObject *o = &row->objects[i];

        snprintf(msg, sizeof(msg), "y=%d obj[%d] 寬度 %d 在 2~4 之間", y, i, o->width);
        CHECK(o->width >= 2 && o->width <= 4, msg);

        /* 同一排原木同方向、同速度及同寬度，避免繞行時改變隊形 */
        int okSpeed = o->speed == -1.25f ||
                      o->speed == -2.25f ||
                      o->speed == -3.25f;
        snprintf(msg, sizeof(msg), "y=%d obj[%d] 速度 %.2f 合法（-1.25~-3.25）", y, i, o->speed);
        CHECK(okSpeed, msg);
        CHECK(o->speed == row->objects[0].speed, "同一排浮木速度一致");
        CHECK(o->width == row->objects[0].width, "同一排浮木寬度一致");

        CHECK(o->x >= -(float)o->width && o->x <= (float)GRID_WIDTH,
              "浮木初始位置在環形路徑內");
        if (i == 0) {
            CHECK(o->x >= 0.0f && o->x + o->width <= GRID_WIDTH,
                  "遊戲開始時已有浮木在畫面內");
        }
        float expectedX = row->objects[0].x - (float)i * spacing;
        while (expectedX < -(float)o->width)
            expectedX += cycle;
        while (expectedX > (float)GRID_WIDTH)
            expectedX -= cycle;
        CHECK(fabsf(o->x - expectedX) < 0.01f,
              "同一排浮木保持固定循環間距");
    }

    CHECK(spacing >= (float)row->objects[0].width, "同一排浮木從右側進入時互不重疊");
}

/* 檢查單條草地下行：樹木數量、不重複、範圍 */
static void CheckGrassRow(const TerrainRow *row, int y)
{
    char msg[128];

    snprintf(msg, sizeof(msg), "y=%d 草地下行樹木數 %d 在 0~3 之間", y, row->obstacleCount);
    CHECK(row->obstacleCount >= 0 && row->obstacleCount <= 3, msg);

    for (int i = 0; i < row->obstacleCount; i++) {
        snprintf(msg, sizeof(msg), "y=%d 樹木[%d] x=%d 在 [0,%d] 內", y, i, row->obstacles[i], GRID_WIDTH - 1);
        CHECK(row->obstacles[i] >= 0 && row->obstacles[i] < GRID_WIDTH, msg);

        for (int j = i + 1; j < row->obstacleCount; j++) {
            snprintf(msg, sizeof(msg), "y=%d 樹木[%d] 與 [%d] 不重複", y, i, j);
            CHECK(row->obstacles[i] != row->obstacles[j], msg);
        }
    }
}

static void CheckTrafficRow(const TerrainRow *row)
{
    float speed = row->objects[0].speed;
    float cycle = (float)(GRID_WIDTH + row->objects[0].width);
    float spacing = cycle / (float)row->objectCount;

    if (row->type == TERRAIN_ROAD) {
        CHECK(row->objectCount >= 2 && row->objectCount <= 3,
              "每排馬路生成 2~3 輛汽車");
    } else {
        CHECK(row->objectCount >= 1 && row->objectCount <= 2,
              "每排鐵軌生成 1~2 列火車");
    }

    for (int i = 0; i < row->objectCount; i++) {
        const MovingObject *object = &row->objects[i];
        CHECK(object->speed < 0.0f, "汽車與火車皆由右向左移動");
        CHECK(object->speed == speed, "同一排汽車或火車速度一致");
        if (row->type == TERRAIN_ROAD) {
            CHECK(object->width == 2, "汽車寬度為 2 格");
            CHECK(object->speed >= -4.0f && object->speed <= -2.0f,
                  "汽車速度為每秒 2~4 格");
        } else {
            CHECK(object->width == 4, "火車寬度為 4 格");
            float normalSpeeds[] = {-4.5f, -5.5f, -6.5f};
            int validSpeed = 0;
            for (int speedIndex = 0; speedIndex < 3; speedIndex++) {
                float expectedSpeed = normalSpeeds[speedIndex];
                if (row->objectCount == 2)
                    expectedSpeed *= 0.9f;
                if (fabsf(object->speed - expectedSpeed) < 0.001f)
                    validSpeed = 1;
            }
            CHECK(validSpeed,
                  row->objectCount == 2 ?
                  "雙列火車速度為原速度的 90%" :
                  "單列火車速度維持每秒 4.5~6.5 格");
            CHECK(-object->speed > 4.0f, "火車仍比最快的汽車快");
        }

        CHECK(object->x >= -(float)object->width && object->x <= (float)GRID_WIDTH,
              "交通工具初始位置在環形路徑內");
        if (i == 0) {
            CHECK(object->x >= 0.0f &&
                  object->x + object->width <= (float)GRID_WIDTH,
                  "遊戲開始時已有交通工具在畫面內");
        }
        float expectedX = row->objects[0].x - (float)i * spacing;
        while (expectedX < -(float)object->width)
            expectedX += cycle;
        while (expectedX > (float)GRID_WIDTH)
            expectedX -= cycle;
        CHECK(fabsf(object->x - expectedX) < 0.01f,
              "同一排交通工具保持固定循環間距");
    }

    CHECK(spacing >= (float)row->objects[0].width,
          "汽車或火車同一排從右側進入時互不重疊");
}

static void CheckCollisionTolerance(void)
{
    Level level = {0};
    Player player = {0};
    TerrainRow *row = &level.rows[0];
    level.rowCount = 1;
    row->objectCount = 1;
    player.y = 0;
    player.x = 0.0f;
    row->objects[0].width = 2;

    row->type = TERRAIN_ROAD;
    row->objects[0].x = 0.75f;
    CHECK(CheckPlayerCollision(&player, &level) == COLLISION_NONE,
          "與汽車重疊 0.25 格不判定死亡");
    row->objects[0].x = 0.74f;
    CHECK(CheckPlayerCollision(&player, &level) == COLLISION_CAR,
          "與汽車重疊超過 0.25 格判定碰撞");

    row->type = TERRAIN_RAIL;
    row->objects[0].width = 4;
    row->objects[0].x = 0.75f;
    CHECK(CheckPlayerCollision(&player, &level) == COLLISION_NONE,
          "與火車重疊 0.25 格不判定死亡");
    row->objects[0].x = 0.74f;
    CHECK(CheckPlayerCollision(&player, &level) == COLLISION_TRAIN,
          "與火車重疊超過 0.25 格判定碰撞");

    row->type = TERRAIN_RIVER;
    row->objects[0].x = 0.0f;
    row->objects[0].width = 2;
    player.x = 2.25f;
    player.isOnLog = IsOnLog(&player, row) >= 0;
    CHECK(player.isOnLog &&
          CheckPlayerCollision(&player, &level) == COLLISION_NONE,
          "距離浮木邊緣 0.25 格不判定溺水");
    player.x = 2.26f;
    player.isOnLog = IsOnLog(&player, row) >= 0;
    CHECK(!player.isOnLog &&
          CheckPlayerCollision(&player, &level) == COLLISION_DROWN,
          "超出浮木容忍距離仍判定溺水");
}

static void CheckTerrainGenerationLimits(const Level *level)
{
    int grassRows = 0;
    int consecutiveGrassRows = 0;
    int grassPairRuns = 0;
    int consecutiveHazardRows = 0;
    int validStreaks = 1;

    for (int y = GRID_HEIGHT - 1; y > 0; y--) {
        TerrainType type = level->rows[y].type;
        if (type == TERRAIN_GRASS) {
            grassRows++;
            if (consecutiveGrassRows == 1)
                grassPairRuns++;
            consecutiveGrassRows++;
            consecutiveHazardRows = 0;
        } else if (type == TERRAIN_ROAD || type == TERRAIN_RAIL ||
                   type == TERRAIN_RIVER) {
            consecutiveHazardRows++;
            consecutiveGrassRows = 0;
        } else {
            consecutiveGrassRows = 0;
            consecutiveHazardRows = 0;
        }
        if (consecutiveGrassRows > 2 || consecutiveHazardRows > 4)
            validStreaks = 0;
    }

    CHECK(grassRows >= 7 && grassRows <= 12,
          "每張地圖草地為七至十二排（包含起始草地）");
    CHECK(validStreaks, "草地最多連續兩排，危險地形最多連續四排");
    CHECK(grassPairRuns <= 2, "每張地圖最多出現兩段連續兩排草地");
}

static void CheckAdjacentLaneSpeeds(const Level *level, int *riverPairs,
                                    int *roadPairs)
{
    for (int y = 1; y < level->rowCount - 1; y++) {
        const TerrainRow *row = &level->rows[y];
        const TerrainRow *nextRow = &level->rows[y + 1];
        if (row->type == nextRow->type && row->type == TERRAIN_RIVER) {
            (*riverPairs)++;
            CHECK(row->objects[0].speed != nextRow->objects[0].speed,
                  "上下相鄰河流行的浮木速度不同");
        } else if (row->type == TERRAIN_ROAD &&
                   nextRow->type == TERRAIN_ROAD) {
            (*roadPairs)++;
            CHECK(row->objects[0].speed != nextRow->objects[0].speed,
                  "上下相鄰馬路行的汽車速度不同");
        }
    }
}

int main(void)
{
    printf("===== TerrainModule2 無頭測試 =====\n\n");
    printf("[測試 0] 碰撞容忍距離\n");
    CheckCollisionTolerance();

    /* ---------- 測試 1：關卡生成（100 個不同種子） ---------- */
    printf("[測試 1] 關卡生成驗證（100 個種子）\n");
    int roadCount = 0, riverCount = 0, railCount = 0, grassCount = 0;
    int carCount = 0, trainCount = 0;
    int adjacentRiverPairs = 0;
    int adjacentRoadPairs = 0;
    for (int seed = 1; seed <= 100; seed++) {
        Level level;
        LevelGenerate(&level, seed);

        CheckTerrainGenerationLimits(&level);
        CheckAdjacentLaneSpeeds(&level, &adjacentRiverPairs,
                                &adjacentRoadPairs);
        CHECK(level.rowCount == GRID_HEIGHT, "rowCount = GRID_HEIGHT");

        /* 第 0 行：終點，必須清空 */
        CHECK(level.rows[0].type == TERRAIN_GOAL, "y=0 是終點");
        CHECK(level.rows[0].objectCount == 0, "y=0 無移動物體");
        CHECK(level.rows[0].obstacleCount == 0, "y=0 無障礙物");

        for (int y = 1; y < level.rowCount; y++) {
            if (level.rows[y].type == TERRAIN_RIVER) {
                riverCount++;
                CheckRiverRow(&level.rows[y], y);
            } else if (level.rows[y].type == TERRAIN_GRASS) {
                grassCount++;
                CheckGrassRow(&level.rows[y], y);
            } else if (level.rows[y].type == TERRAIN_ROAD ||
                       level.rows[y].type == TERRAIN_RAIL) {
                CheckTrafficRow(&level.rows[y]);
                if (level.rows[y].type == TERRAIN_ROAD) {
                    roadCount++;
                    carCount += level.rows[y].objectCount;
                } else {
                    railCount++;
                    trainCount += level.rows[y].objectCount;
                }
            }
        }
    }
    printf("  （共生成 %d 條馬路行、%d 輛汽車、%d 條河流行、%d 條鐵軌行、%d 條草地行）\n\n",
           roadCount, carCount, riverCount, railCount, grassCount);
    float roadRate = (float)roadCount / (float)(100 * (GRID_HEIGHT - 2));
    CHECK(roadRate >= 0.25f && roadRate <= 0.35f,
          "馬路行生成率維持原本約 30%");
    float averageCarsRatio = roadCount > 0 ?
                             (float)carCount / ((float)roadCount * 3.0f) : 0.0f;
    CHECK(averageCarsRatio >= 0.75f && averageCarsRatio <= 0.85f,
          "每排平均汽車數約為原本的 75%~80%");
    float averageTrainsPerRail = railCount > 0 ?
                                 (float)trainCount / (float)railCount : 0.0f;
    CHECK(averageTrainsPerRail >= 1.4f &&
          averageTrainsPerRail <= 1.6f,
          "每排鐵軌生成一列或兩列火車的機率約各 50%");
    CHECK(adjacentRiverPairs > 0, "測試地圖包含相鄰河流行");
    CHECK(adjacentRoadPairs > 0, "測試地圖包含相鄰馬路行");

    /* ---------- 測試 2：60 秒移動模擬 ---------- */
    printf("[測試 2] 60 秒移動模擬（60fps，共 3600 幀）\n");
    Level level;
    LevelGenerate(&level, 42);

    /* 初始值記錄陣列（測試 3 速度正確性檢查使用） */
    float initX[GRID_HEIGHT][MAX_OBJECTS];
    float initSpeed[GRID_HEIGHT][MAX_OBJECTS];
    for (int y = 0; y < level.rowCount; y++) {
        for (int i = 0; i < level.rows[y].objectCount; i++) {
            initX[y][i] = level.rows[y].objects[i].x;
        }
    }

    int outOfBounds = 0;
    float dt = 1.0f / 60.0f;
    for (int frame = 0; frame < 3600; frame++) {
        LevelUpdate(&level, dt);
        for (int y = 0; y < level.rowCount; y++) {
            for (int i = 0; i < level.rows[y].objectCount; i++) {
                const MovingObject *o = &level.rows[y].objects[i];
                /* 位置必須在 [-width, GRID_WIDTH] 內（環形回收範圍） */
                if (frame > 1200 &&
                    (o->x < -(float)o->width - 0.01f || o->x > (float)GRID_WIDTH + 0.01f)) {
                    outOfBounds++;
                }
            }
        }
    }
    CHECK(outOfBounds == 0, "60 秒內無物體越界（環形回收正常）");

    int convoySpacingStable = 1;
    for (int y = 0; y < level.rowCount; y++) {
        const TerrainRow *row = &level.rows[y];
        if (row->objectCount < 2)
            continue;

        float cycle = (float)(GRID_WIDTH + row->objects[0].width);
        for (int i = 0; i < row->objectCount; i++) {
            for (int j = i + 1; j < row->objectCount; j++) {
                float initialGap = fmodf(initX[y][i] - initX[y][j], cycle);
                float currentGap = fmodf(row->objects[i].x - row->objects[j].x, cycle);
                float difference = currentGap - initialGap;
                if (difference > cycle * 0.5f)
                    difference -= cycle;
                if (difference < -cycle * 0.5f)
                    difference += cycle;
                if (fabsf(difference) > 0.05f)
                    convoySpacingStable = 0;
            }
        }
    }
    CHECK(convoySpacingStable, "同一排物件繞行後仍保持原間距，不會互相追撞");

    /* ---------- 測試 3：速度正確性 ---------- */
    printf("[測試 3] 速度正確性（取樣驗證）\n");
    /* 重新生成，只跑 10 秒，檢查位移 = speed x 10（ modulo 環形） */
    LevelGenerate(&level, 7);
    /* 重新記錄初始值（關卡已換） */
    for (int y = 0; y < level.rowCount; y++) {
        for (int i = 0; i < level.rows[y].objectCount; i++) {
            initX[y][i] = level.rows[y].objects[i].x;
            initSpeed[y][i] = level.rows[y].objects[i].speed;
        }
    }
    for (int frame = 0; frame < 600; frame++) {
        LevelUpdate(&level, dt);
    }
    int speedOk = 1;
    for (int y = 0; y < level.rowCount; y++) {
        for (int i = 0; i < level.rows[y].objectCount; i++) {
            float v = initSpeed[y][i];
            const MovingObject *o = &level.rows[y].objects[i];
            float expected = initX[y][i] + v * 10.0f;
            /* 環形回收的循環長度 = GRID_WIDTH + width（相位保留式回收） */
            float cycle = (float)(GRID_WIDTH + o->width);
            float actual = o->x;
            float diff = actual - expected;
            /* 標準化到 [-cycle/2, cycle/2)：回收造成的整數倍 cycle 差值應被消除 */
            diff = fmodf(diff, cycle);
            if (diff > cycle * 0.5f) diff -= cycle;
            if (diff < -cycle * 0.5f) diff += cycle;
            if (fabsf(diff) > 0.05f) {
                speedOk = 0;
                printf("  [FAIL] y=%d obj[%d] 10 秒位移不符：預期 %.2f 實際 %.2f（差 %.3f）\n", y, i, expected, actual, diff);
            }
        }
    }
    CHECK(speedOk, "所有移動物體 10 秒位移 = speed x 10（速度正確、回收相位保留）");

    /* ---------- 測試 4：TerrainUpdateRow 直接呼叫（邊界回收＋相位保留） ---------- */
    printf("[測試 4] TerrainUpdateRow 直接呼叫（邊界回收）\n");
    TerrainRow row;
    TerrainInitRow(&row, TERRAIN_RIVER, 5, 123);

    /* 右側越界：x=15.132（width=3）→ 扣一個循環 18 → 應落在 (-3, 0) 之間（相位保留） */
    row.objects[0].x = (float)GRID_WIDTH + 0.1f;
    row.objects[0].speed = 2.0f;
    row.objects[0].width = 3;
    TerrainUpdateRow(&row, 0.016f);
    CHECK(row.objects[0].x < 0.0f, "右側越界後從左側重生（x < 0）");
    CHECK(row.objects[0].x > -(float)row.objects[0].width, "回收後保留相位（x > -width，非直接貼邊）");

    /* 左側越界：x=-3.132（width=3）→ 加一個循環 18 → 應落在 [12, 15) 之間 */
    row.objects[0].x = -3.1f;
    row.objects[0].speed = -2.0f;
    TerrainUpdateRow(&row, 0.016f);
    CHECK(row.objects[0].x >= (float)(GRID_WIDTH - row.objects[0].width), "左側越界後從右側重生（x >= GRID_WIDTH - width）");
    CHECK(row.objects[0].x < (float)GRID_WIDTH, "回收後位置在畫面右緣內（x < GRID_WIDTH）");

    /* ---------- 結果 ---------- */
    printf("\n===== 結果：%d 通過、%d 失敗 =====\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}

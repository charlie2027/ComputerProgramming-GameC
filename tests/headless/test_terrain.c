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

    /* 數量：2~3 根原木 */
    snprintf(msg, sizeof(msg), "y=%d 河流行物件數 %d 在 2~3 之間", y, row->objectCount);
    CHECK(row->objectCount >= 2 && row->objectCount <= 3, msg);

    for (int i = 0; i < row->objectCount; i++) {
        const MovingObject *o = &row->objects[i];

        snprintf(msg, sizeof(msg), "y=%d obj[%d] 寬度 %d 在 2~4 之間", y, i, o->width);
        CHECK(o->width >= 2 && o->width <= 4, msg);

        /* 同列原木共用 1~3 格/秒速度，全部由右向左移動 */
        int okSpeed = o->speed >= -3.0f && o->speed <= -1.0f;
        snprintf(msg, sizeof(msg), "y=%d obj[%d] 速度 %.1f 合法（-1~-3）", y, i, o->speed);
        CHECK(okSpeed, msg);
        CHECK(o->speed == row->objects[0].speed, "同一排浮木速度一致");

        /* 初始位置在畫面內 */
        snprintf(msg, sizeof(msg), "y=%d obj[%d] 初始 x=%.1f 在 [0, %d] 內", y, i, o->x, GRID_WIDTH);
        CHECK(o->x >= 0.0f && o->x <= (float)GRID_WIDTH, msg);
    }

    /* 初始不重疊（用佔用檢查） */
    int occupied[GRID_WIDTH] = {0};
    int overlap = 0;
    for (int i = 0; i < row->objectCount; i++) {
        const MovingObject *o = &row->objects[i];
        int startX = (int)o->x;
        for (int k = 0; k < o->width; k++) {
            int cx = startX + k;
            if (cx >= 0 && cx < GRID_WIDTH) {
                if (occupied[cx]) overlap = 1;
                else occupied[cx] = 1;
            }
        }
    }
    snprintf(msg, sizeof(msg), "y=%d 河流行初始無重疊", y);
    CHECK(!overlap, msg);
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
    int occupied[GRID_WIDTH] = {0};
    int overlap = 0;
    float speed = row->objects[0].speed;

    if (row->type == TERRAIN_RAIL)
        CHECK(row->objectCount == 1, "每排鐵軌只生成一列火車");
    else
        CHECK(row->objectCount >= 2 && row->objectCount <= 3,
              "每排馬路生成 2~3 輛汽車");

    for (int i = 0; i < row->objectCount; i++) {
        const MovingObject *object = &row->objects[i];
        CHECK(object->speed < 0.0f, "汽車與火車皆由右向左移動");
        CHECK(object->speed == speed, "同一排汽車或火車速度一致");
        if (row->type == TERRAIN_ROAD) {
            CHECK(object->speed >= -4.0f && object->speed <= -2.0f,
                  "汽車速度為每秒 2~4 格");
        } else {
            CHECK(object->speed >= -6.0f && object->speed <= -5.0f,
                  "火車速度為每秒 5~6 格，且比汽車快");
        }

        int startX = (int)object->x;
        for (int x = startX; x < startX + object->width; x++) {
            if (x >= 0 && x < GRID_WIDTH) {
                if (occupied[x])
                    overlap = 1;
                occupied[x] = 1;
            }
        }
    }

    CHECK(!overlap, "汽車或火車同一排初始位置不重疊");
}

static void CheckTerrainStreakLimits(const Level *level)
{
    int consecutiveHazardRows = 0;
    int consecutiveGrassRows = 0;
    int valid = 1;

    for (int y = 1; y < level->rowCount; y++) {
        TerrainType type = level->rows[y].type;
        if (type == TERRAIN_ROAD || type == TERRAIN_RAIL ||
            type == TERRAIN_RIVER) {
            consecutiveHazardRows++;
            if (consecutiveHazardRows > 5)
                valid = 0;
            consecutiveGrassRows = 0;
        } else if (type == TERRAIN_GRASS) {
            consecutiveGrassRows++;
            if (consecutiveGrassRows > 2)
                valid = 0;
            consecutiveHazardRows = 0;
        } else {
            consecutiveHazardRows = 0;
            consecutiveGrassRows = 0;
        }
    }

    CHECK(valid, "危險地形最多連續五行，草地最多連續兩行");
}

static void CheckVehicleCollisionTolerance(void)
{
    Level level = {0};
    Player player = {0};
    level.rowCount = 1;
    level.rows[0].type = TERRAIN_ROAD;
    level.rows[0].objectCount = 1;
    level.rows[0].objects[0].width = 2;
    player.x = 0;
    player.y = 0;

    level.rows[0].objects[0].x = 0.81f;
    CHECK(CheckPlayerCollision(&player, &level) == COLLISION_NONE,
          "與車輛重疊少於 0.2 格時不死亡");
    level.rows[0].objects[0].x = 0.79f;
    CHECK(CheckPlayerCollision(&player, &level) == COLLISION_CAR,
          "與車輛重疊超過 0.2 格時判定碰撞");

    level.rows[0].type = TERRAIN_RAIL;
    level.rows[0].objects[0].x = -1.81f;
    CHECK(CheckPlayerCollision(&player, &level) == COLLISION_NONE,
          "火車從另一側擦邊少於 0.2 格時不死亡");
    level.rows[0].objects[0].x = -1.79f;
    CHECK(CheckPlayerCollision(&player, &level) == COLLISION_TRAIN,
          "與火車重疊超過 0.2 格時判定碰撞");
}

static void CheckRiverLogTolerance(void)
{
    Level level = {0};
    Player player = {0};
    TerrainRow *row = &level.rows[0];
    level.rowCount = 1;
    row->type = TERRAIN_RIVER;
    row->objectCount = 1;
    row->objects[0].width = 3;
    player.y = 0;

    row->objects[0].x = 1.1f;
    player.x = 1;
    player.isOnLog = IsOnLog(&player, row) >= 0;
    CHECK(player.isOnLog && CheckPlayerCollision(&player, &level) == COLLISION_NONE,
          "距離浮木左側不超過 0.2 格時不會溺水");

    row->objects[0].x = 1.21f;
    player.isOnLog = IsOnLog(&player, row) >= 0;
    CHECK(!player.isOnLog && CheckPlayerCollision(&player, &level) == COLLISION_DROWN,
          "超出浮木邊緣容忍距離仍會溺水");

    row->objects[0].x = 1.0f;
    player.x = 4;
    player.isOnLog = IsOnLog(&player, row) >= 0;
    CHECK(player.isOnLog && CheckPlayerCollision(&player, &level) == COLLISION_NONE,
          "距離浮木右側不超過 0.2 格時不會溺水");

    player.x = 5;
    player.isOnLog = IsOnLog(&player, row) >= 0;
    CHECK(!player.isOnLog && CheckPlayerCollision(&player, &level) == COLLISION_DROWN,
          "離浮木超過 0.2 格時會溺水");
}

int main(void)
{
    printf("===== TerrainModule2 無頭測試 =====\n\n");

    printf("[測試 0] 汽車與火車碰撞容忍距離\n");
    CheckVehicleCollisionTolerance();
    printf("[測試 0] 浮木邊緣容忍距離\n");
    CheckRiverLogTolerance();

    /* ---------- 測試 1：關卡生成（10 個不同種子） ---------- */
    printf("[測試 1] 關卡生成驗證（10 個種子）\n");
    int riverCount = 0, grassCount = 0;
    for (int seed = 1; seed <= 10; seed++) {
        Level level;
        LevelGenerate(&level, seed);

        CheckTerrainStreakLimits(&level);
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
            }
        }
    }
    printf("  （共生成 %d 條河流行、%d 條草地下行）\n\n", riverCount, grassCount);

    /* ---------- 測試 2：60 秒移動模擬 ---------- */
    printf("[測試 2] 60 秒移動模擬（60fps，共 3600 幀）\n");
    Level level;
    LevelGenerate(&level, 42);

    /* 初始值記錄陣列（測試 3 速度正確性檢查使用） */
    float initX[GRID_HEIGHT][MAX_OBJECTS];
    float initSpeed[GRID_HEIGHT][MAX_OBJECTS];

    int outOfBounds = 0;
    float dt = 1.0f / 60.0f;
    for (int frame = 0; frame < 3600; frame++) {
        LevelUpdate(&level, dt);
        for (int y = 0; y < level.rowCount; y++) {
            for (int i = 0; i < level.rows[y].objectCount; i++) {
                const MovingObject *o = &level.rows[y].objects[i];
                /* 位置必須在 [-width, GRID_WIDTH] 內（環形回收範圍） */
                if (o->x < -(float)o->width - 0.01f || o->x > (float)GRID_WIDTH + 0.01f) {
                    outOfBounds++;
                }
            }
        }
    }
    CHECK(outOfBounds == 0, "60 秒內無物體越界（環形回收正常）");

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

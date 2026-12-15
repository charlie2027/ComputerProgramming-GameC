/**
 * @file test_terrain.c
 * @brief TerrainModule2 無頭邏輯測試（不需要 raylib 視窗）
 *
 * 測試項目：
 * 1. 關卡生成：終點清空、河原木數量/寬度/速度/不重疊、草地樹木不重複
 * 2. 原木移動：60 秒模擬，位置不越界、環形回收正確
 * 3. 荷葉（speed=0）：靜止不帶走
 * 4. 速度正確性：位移量 = speed x 時間（取樣驗證）
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "Level.h"
#include "Terrain.h"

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

    /* 數量：2~3 根原木 + 0~1 片荷葉 = 2~4 */
    snprintf(msg, sizeof(msg), "y=%d 河流行物件數 %d 在 2~4 之間", y, row->objectCount);
    CHECK(row->objectCount >= 2 && row->objectCount <= 4, msg);

    for (int i = 0; i < row->objectCount; i++) {
        const MovingObject *o = &row->objects[i];

        snprintf(msg, sizeof(msg), "y=%d obj[%d] 寬度 %d 在 1~4 之間", y, i, o->width);
        CHECK(o->width >= 1 && o->width <= 4, msg);

        /* 速度：0（荷葉）或 ±1~±3（原木） */
        int okSpeed = (o->speed == 0.0f) ||
                      (o->speed >= 1.0f && o->speed <= 3.0f) ||
                      (o->speed >= -3.0f && o->speed <= -1.0f);
        snprintf(msg, sizeof(msg), "y=%d obj[%d] 速度 %.1f 合法（0 或 ±1~3）", y, i, o->speed);
        CHECK(okSpeed, msg);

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

int main(void)
{
    printf("===== TerrainModule2 無頭測試 =====\n\n");

    /* ---------- 測試 1：關卡生成（10 個不同種子） ---------- */
    printf("[測試 1] 關卡生成驗證（10 個種子）\n");
    int riverCount = 0, grassCount = 0;
    for (int seed = 1; seed <= 10; seed++) {
        Level level;
        LevelGenerate(&level, seed);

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
            }
        }
    }
    printf("  （共生成 %d 條河流行、%d 條草地下行）\n\n", riverCount, grassCount);

    /* ---------- 測試 2：60 秒移動模擬 ---------- */
    printf("[測試 2] 60 秒移動模擬（60fps，共 3600 幀）\n");
    Level level;
    LevelGenerate(&level, 42);

    /* 記錄每根原木的初始速度與初始 x */
    float initX[GRID_HEIGHT][MAX_OBJECTS];
    float initSpeed[GRID_HEIGHT][MAX_OBJECTS];
    for (int y = 0; y < level.rowCount; y++) {
        for (int i = 0; i < level.rows[y].objectCount; i++) {
            initX[y][i] = level.rows[y].objects[i].x;
            initSpeed[y][i] = level.rows[y].objects[i].speed;
        }
    }

    int outOfBounds = 0;
    int lilyMoved = 0;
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
                /* 荷葉（speed=0）必須完全不動 */
                if (initSpeed[y][i] == 0.0f && o->x != initX[y][i]) {
                    lilyMoved++;
                }
            }
        }
    }
    CHECK(outOfBounds == 0, "60 秒內無物體越界（環形回收正常）");
    CHECK(lilyMoved == 0, "荷葉（speed=0）60 秒內完全靜止");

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
            if (v == 0.0f) continue; /* 荷葉已測 */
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

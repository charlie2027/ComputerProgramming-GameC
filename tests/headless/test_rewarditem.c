/**
 * @file test_rewarditem.c
 * @brief 獎勵道具模組無頭測試
 * @author ma xian ping
 *
 * 測試內容：
 * 1. 道具系統初始化（生成數量、類型分佈）
 * 2. 道具拾取檢查
 * 3. 道具效果套用（金幣、護盾、彈簧鞋、子彈時間）
 * 4. 子彈時間計時器遞減
 * 5. 護盾抵擋邏輯
 * 6. 彈簧鞋倍率邏輯
 */

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "Game.h"
#include "RewardItem.h"

/* ==================== 測試輔助函式 ==================== */

/**
 * @brief 建立測試用關卡（含草地、馬路、河流）
 */
static void CreateTestLevel(Level *level)
{
    level->rowCount = GRID_HEIGHT;

    /* 第 0 行：終點 */
    level->rows[0].type = TERRAIN_GOAL;
    level->rows[0].objectCount = 0;

    /* 第 1~5 行：草地 */
    for (int i = 1; i <= 5; i++) {
        level->rows[i].type = TERRAIN_GRASS;
        level->rows[i].objectCount = 0;
    }

    /* 第 6~10 行：馬路 */
    for (int i = 6; i <= 10; i++) {
        level->rows[i].type = TERRAIN_ROAD;
        level->rows[i].objectCount = 0;
    }

    /* 第 11~15 行：河流 */
    for (int i = 11; i <= 15; i++) {
        level->rows[i].type = TERRAIN_RIVER;
        level->rows[i].objectCount = 0;
    }

    /* 第 16~18 行：草地 */
    for (int i = 16; i <= 18; i++) {
        level->rows[i].type = TERRAIN_GRASS;
        level->rows[i].objectCount = 0;
    }

    /* 第 19 行：草地（起始區） */
    level->rows[19].type = TERRAIN_GRASS;
    level->rows[19].objectCount = 0;
}

/* ==================== 測試函式 ==================== */

/**
 * @brief 測試 1：道具系統初始化
 */
static void TestInit(void)
{
    printf("Test 1: RewardSystemInit...\n");

    Level level;
    CreateTestLevel(&level);

    RewardSystem sys;
    srand(42);  /* 固定種子，確保可重現 */
    RewardSystemInit(&sys, &level);

    /* 檢查：道具數量 > 0（草地行有 8 行，70% 機率放置） */
    assert(sys.itemCount > 0);
    printf("  ✓ 生成 %d 個道具\n", sys.itemCount);

    /* 檢查：所有道具都在草地行 */
    for (int i = 0; i < sys.itemCount; i++) {
        assert(level.rows[sys.items[i].y].type == TERRAIN_GRASS);
        assert(sys.items[i].active == 1);
    }
    printf("  ✓ 所有道具都在草地行\n");

    /* 檢查：初始狀態 */
    assert(sys.score == 0);
    assert(sys.shieldActive == 0);
    assert(sys.springActive == 0);
    assert(sys.slowMoTimer == 0.0f);
    assert(sys.slowMoFactor == 1.0f);
    printf("  ✓ 初始狀態正確\n");
}

/**
 * @brief 測試 2：道具拾取檢查
 */
static void TestPickup(void)
{
    printf("Test 2: RewardSystemCheckPickup...\n");

    Level level;
    CreateTestLevel(&level);

    RewardSystem sys;
    srand(42);
    RewardSystemInit(&sys, &level);

    /* 檢查：在道具位置拾取 */
    int foundType = RewardSystemCheckPickup(&sys, sys.items[0].x, sys.items[0].y);
    assert(foundType != -1);
    printf("  ✓ 在道具位置拾取成功（類型 %d）\n", foundType);

    /* 檢查：拾取後道具變為非 active */
    assert(sys.items[0].active == 0);
    printf("  ✓ 拾取後道具標記為已收集\n");

    /* 檢查：重複拾取失敗 */
    int repeatType = RewardSystemCheckPickup(&sys, sys.items[0].x, sys.items[0].y);
    assert(repeatType == -1);
    printf("  ✓ 重複拾取失敗\n");

    /* 檢查：在非道具位置拾取失敗 */
    int missType = RewardSystemCheckPickup(&sys, 0, 0);
    assert(missType == -1);
    printf("  ✓ 在非道具位置拾取失敗\n");
}

/**
 * @brief 測試 3：金幣效果
 */
static void TestCoinEffect(void)
{
    printf("Test 3: REWARD_COIN effect...\n");

    RewardSystem sys = {0};
    RewardSystemApplyEffect(&sys, REWARD_COIN);

    assert(sys.score == 100);
    printf("  ✓ 金幣 +100 分\n");

    RewardSystemApplyEffect(&sys, REWARD_COIN);
    assert(sys.score == 200);
    printf("  ✓ 金幣累加 +100 分\n");
}

/**
 * @brief 測試 4：護盾效果
 */
static void TestShieldEffect(void)
{
    printf("Test 4: REWARD_SHIELD effect...\n");

    RewardSystem sys = {0};
    RewardSystemApplyEffect(&sys, REWARD_SHIELD);

    assert(sys.shieldActive == 1);
    printf("  ✓ 護盾啟用\n");

    int blocked = RewardSystemTryShield(&sys);
    assert(blocked == 1);
    assert(sys.shieldActive == 0);
    printf("  ✓ 護盾抵擋成功並消耗\n");

    int blocked2 = RewardSystemTryShield(&sys);
    assert(blocked2 == 0);
    printf("  ✓ 護盾消耗後無法抵擋\n");
}

/**
 * @brief 測試 5：彈簧鞋效果
 */
static void TestSpringEffect(void)
{
    printf("Test 5: REWARD_SPRING effect...\n");

    RewardSystem sys = {0};
    int factor1 = RewardSystemGetSpringFactor(&sys);
    assert(factor1 == 1);
    printf("  ✓ 無彈簧鞋時倍率 = 1\n");

    RewardSystemApplyEffect(&sys, REWARD_SPRING);
    int factor2 = RewardSystemGetSpringFactor(&sys);
    assert(factor2 == 2);
    printf("  ✓ 彈簧鞋啟用後倍率 = 2\n");

    RewardSystemConsumeSpring(&sys);
    int factor3 = RewardSystemGetSpringFactor(&sys);
    assert(factor3 == 1);
    printf("  ✓ 消耗彈簧鞋後倍率 = 1\n");
}

/**
 * @brief 測試 6：子彈時間效果
 */
static void TestSlowMoEffect(void)
{
    printf("Test 6: REWARD_SLOWMO effect...\n");

    RewardSystem sys = {0};
    RewardSystemApplyEffect(&sys, REWARD_SLOWMO);

    assert(sys.slowMoTimer == 5.0f);
    assert(sys.slowMoFactor == 0.5f);
    printf("  ✓ 子彈時間啟用（5 秒，速度 0.5x）\n");

    /* 模擬 2 秒過去 */
    RewardSystemUpdate(&sys, 2.0f);
    assert(sys.slowMoTimer == 3.0f);
    assert(sys.slowMoFactor == 0.5f);
    printf("  ✓ 2 秒後剩餘 3 秒\n");

    /* 模擬 3 秒過去（總計 5 秒） */
    RewardSystemUpdate(&sys, 3.0f);
    assert(sys.slowMoTimer == 0.0f);
    assert(sys.slowMoFactor == 1.0f);
    printf("  ✓ 5 秒後子彈時間結束，速度恢復 1.0x\n");
}

/**
 * @brief 測試 7：子彈時間計時器遞減（多次Update）
 */
static void TestSlowMoTimerDecay(void)
{
    printf("Test 7: SlowMo timer decay...\n");

    RewardSystem sys = {0};
    RewardSystemApplyEffect(&sys, REWARD_SLOWMO);

    /* 模擬 0.5 秒 x 10 次 = 5 秒 */
    for (int i = 0; i < 10; i++) {
        RewardSystemUpdate(&sys, 0.5f);
    }

    assert(sys.slowMoTimer == 0.0f);
    assert(sys.slowMoFactor == 1.0f);
    printf("  ✓ 計時器正確遞減至 0\n");
}

/* ==================== 主函式 ==================== */

int main(void)
{
    printf("=== RewardItem Module Tests ===\n\n");

    TestInit();
    printf("\n");

    TestPickup();
    printf("\n");

    TestCoinEffect();
    printf("\n");

    TestShieldEffect();
    printf("\n");

    TestSpringEffect();
    printf("\n");

    TestSlowMoEffect();
    printf("\n");

    TestSlowMoTimerDecay();
    printf("\n");

    printf("=== All tests passed! ===\n");
    return 0;
}
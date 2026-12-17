/**
 * @file RewardItem.c
 * @brief 獎勵道具模組實作
 * @author ma xian ping
 *
 * 道具生成策略：
 * - 在草地行（TERRAIN_GRASS）隨機放置道具
 * - 每行最多 1 個道具
 * - 道具類型隨機分配（金幣 50%、護盾 20%、彈簧鞋 15%、子彈時間 15%）
 */

#include "RewardItem.h"
#include "Game.h"
#include <stdlib.h>

/* ==================== 內部輔助函式 ==================== */

/**
 * @brief 隨機選擇道具類型
 * @return 道具類型（REWARD_COIN ~ REWARD_SLOWMO）
 */
static int RandomRewardType(void)
{
    int roll = rand() % 100;
    if (roll < 50) return REWARD_COIN;
    if (roll < 70) return REWARD_SHIELD;
    if (roll < 85) return REWARD_SPRING;
    return REWARD_SLOWMO;
}

/* ==================== 公開函式 ==================== */

/**
 * @brief 初始化道具系統
 */
void RewardSystemInit(RewardSystem *sys, const Level *level)
{
    sys->itemCount = 0;
    sys->score = 0;
    sys->shieldActive = 0;
    sys->springActive = 0;
    sys->slowMoTimer = 0.0f;
    sys->slowMoFactor = 1.0f;

    /* 在草地行隨機放置道具 */
    for (int y = 1; y < level->rowCount - 1; y++) {
        if (level->rows[y].type == TERRAIN_GRASS) {
            /* 70% 機率在該行放置道具 */
            if (rand() % 100 < 70) {
                RewardItemInstance *item = &sys->items[sys->itemCount];
                item->type = RandomRewardType();
                item->x = rand() % GRID_WIDTH;
                item->y = y;
                item->active = 1;
                item->spawnTime = 0.0f;
                sys->itemCount++;
            }
        }
    }
}

/**
 * @brief 更新道具系統（每幀呼叫）
 */
void RewardSystemUpdate(RewardSystem *sys, float deltaTime)
{
    /* 更新子彈時間計時器 */
    if (sys->slowMoTimer > 0.0f) {
        sys->slowMoTimer -= deltaTime;
        if (sys->slowMoTimer <= 0.0f) {
            sys->slowMoTimer = 0.0f;
            sys->slowMoFactor = 1.0f;
        }
    }

    /* 更新道具動畫時間 */
    for (int i = 0; i < sys->itemCount; i++) {
        if (sys->items[i].active) {
            sys->items[i].spawnTime += deltaTime;
        }
    }
}

/**
 * @brief 檢查玩家是否拾取道具
 */
int RewardSystemCheckPickup(RewardSystem *sys, int playerX, int playerY)
{
    for (int i = 0; i < sys->itemCount; i++) {
        RewardItemInstance *item = &sys->items[i];
        if (item->active && item->x == playerX && item->y == playerY) {
            item->active = 0;  /* 標記為已收集 */
            return item->type;
        }
    }
    return -1;  /* 無拾取 */
}

/**
 * @brief 套用道具效果
 */
void RewardSystemApplyEffect(RewardSystem *sys, int type)
{
    switch (type) {
        case REWARD_COIN:
            sys->score += 100;
            break;

        case REWARD_SHIELD:
            sys->shieldActive = 1;
            break;

        case REWARD_SPRING:
            sys->springActive = 1;
            break;

        case REWARD_SLOWMO:
            sys->slowMoTimer = 5.0f;   /* 5 秒子彈時間 */
            sys->slowMoFactor = 0.5f;  /* 速度減半 */
            break;

        default:
            break;
    }
}

/**
 * @brief 取得子彈時間速度倍率
 */
float RewardSystemGetSlowMoFactor(const RewardSystem *sys)
{
    return sys->slowMoFactor;
}

/**
 * @brief 檢查護盾是否可抵擋碰撞
 */
int RewardSystemTryShield(RewardSystem *sys)
{
    if (sys->shieldActive) {
        sys->shieldActive = 0;  /* 消耗護盾 */
        return 1;               /* 抵擋成功 */
    }
    return 0;  /* 無護盾 */
}

/**
 * @brief 取得彈簧鞋移動倍率
 */
int RewardSystemGetSpringFactor(const RewardSystem *sys)
{
    return sys->springActive ? 2 : 1;
}

/**
 * @brief 消耗彈簧鞋效果
 */
void RewardSystemConsumeSpring(RewardSystem *sys)
{
    sys->springActive = 0;
}
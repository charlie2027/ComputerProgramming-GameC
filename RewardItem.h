/**
 * @file RewardItem.h
 * @brief 獎勵道具模組 - 金幣、護盾、彈簧鞋、子彈時間
 * @author ma xian ping
 *
 * 設計原則：
 * - 完全封裝，不依賴 Game.c / Player.c / Collision.c
 * - 提供 Init / Update / CheckCollision / ApplyEffect 介面
 * - 組員 A 只需在 Game.c 加 3~5 行呼叫即可接入
 */

#ifndef REWARDITEM_H
#define REWARDITEM_H

/* 需要的常數（與 Game.h 保持一致，避免循環包含） */
#ifndef MAX_OBJECTS
#define MAX_OBJECTS   5
#endif
#ifndef GRID_HEIGHT
#define GRID_HEIGHT   20
#endif
#ifndef GRID_WIDTH
#define GRID_WIDTH    15
#endif

/* 前向宣告 Level 結構（在 Game.h 中定義） */
struct Level;
typedef struct Level Level;

/* ==================== 道具類型 ==================== */

typedef enum {
    REWARD_COIN = 0,      /**< 金幣：+100 分 */
    REWARD_SHIELD,        /**< 護盾：抵擋一次碰撞 */
    REWARD_SPRING,        /**< 彈簧鞋：下一次移動距離 +2 */
    REWARD_SLOWMO,        /**< 子彈時間：所有移動物體速度 -50%（5 秒） */
    REWARD_TYPE_COUNT     /**< 道具類型數量（用於隨機生成） */
} RewardType;

/* ==================== 道具資料結構 ==================== */

/**
 * @brief 單一道具實例
 */
typedef struct {
    int type;             /**< RewardType */
    int x, y;             /**< 格子座標 */
    int active;           /**< 1=存在, 0=已收集 */
    float spawnTime;      /**< 生成時間（用於動畫） */
} RewardItemInstance;

/**
 * @brief 道具系統管理器
 */
typedef struct {
    RewardItemInstance items[MAX_OBJECTS * GRID_HEIGHT];  /**< 所有道具 */
    int itemCount;        /**< 當前道具數量 */
    int score;            /**< 累計分數 */
    int shieldActive;     /**< 護盾是否啟用 */
    int springActive;     /**< 彈簧鞋是否啟用 */
    float slowMoTimer;    /**< 子彈時間剩餘秒數（0=關閉） */
    float slowMoFactor;   /**< 子彈時間速度倍率（1.0=正常, 0.5=減速） */
} RewardSystem;

/* ==================== 公開函式 ==================== */

/**
 * @brief 初始化道具系統
 * @param sys   道具系統指標
 * @param level 關卡資料（用於決定哪些行可放置道具）
 * @author ma xian ping
 */
void RewardSystemInit(RewardSystem *sys, const Level *level);

/**
 * @brief 更新道具系統（每幀呼叫）
 * @param sys        道具系統指標
 * @param deltaTime  幀時間（秒）
 * @author ma xian ping
 */
void RewardSystemUpdate(RewardSystem *sys, float deltaTime);

/**
 * @brief 檢查玩家是否拾取道具
 * @param sys     道具系統指標
 * @param playerX 玩家 X 座標
 * @param playerY 玩家 Y 座標
 * @return 拾取的道具類型（-1=無拾取）
 * @author ma xian ping
 */
int RewardSystemCheckPickup(RewardSystem *sys, int playerX, int playerY);

/**
 * @brief 套用道具效果
 * @param sys   道具系統指標
 * @param type  道具類型
 * @author ma xian ping
 */
void RewardSystemApplyEffect(RewardSystem *sys, int type);

/**
 * @brief 取得子彈時間速度倍率（供 TerrainUpdateRow 使用）
 * @param sys  道具系統指標
 * @return 速度倍率（1.0=正常, 0.5=減速）
 * @author ma xian ping
 */
float RewardSystemGetSlowMoFactor(const RewardSystem *sys);

/**
 * @brief 檢查護盾是否可抵擋碰撞（碰撞前呼叫）
 * @param sys  道具系統指標
 * @return 1=護盾抵擋成功（消耗護盾）, 0=無護盾
 * @author ma xian ping
 */
int RewardSystemTryShield(RewardSystem *sys);

/**
 * @brief 取得彈簧鞋移動倍率（移動前呼叫）
 * @param sys  道具系統指標
 * @return 移動倍率（1=正常, 2=彈簧鞋）
 * @author ma xian ping
 */
int RewardSystemGetSpringFactor(const RewardSystem *sys);

/**
 * @brief 消耗彈簧鞋效果（移動後呼叫）
 * @param sys  道具系統指標
 * @author ma xian ping
 */
void RewardSystemConsumeSpring(RewardSystem *sys);

#endif /* REWARDITEM_H */
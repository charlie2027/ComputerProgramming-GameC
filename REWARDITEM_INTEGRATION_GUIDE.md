# RewardItem 模組接入指南

**分支**：`feature/RewardItem`  
**作者**：ma xian ping  
**日期**：2026-12-17

---

## 模組概述

`RewardItem` 是一個完全封裝的獎勵道具系統，提供：
- **金幣**（REWARD_COIN）：+100 分
- **護盾**（REWARD_SHIELD）：抵擋一次碰撞
- **彈簧鞋**（REWARD_SPRING）：下一次移動距離 +2
- **子彈時間**（REWARD_SLOWMO）：所有移動物體速度 -50%（5 秒）

**設計原則**：
- 不依賴 `Game.c` / `Player.c` / `Collision.c`
- 提供清晰的 API，組員 A 只需加 5~10 行呼叫即可接入
- 如果不接入，遊戲照樣能跑（道具系統只是「沒啟用」）

---

## 接入步驟（給組員 A）

### 1. 在 `Game.h` 加入道具系統欄位

```c
#include "RewardItem.h"

typedef struct {
    Level level;
    Player player;
    GameState state;
    int currentLevel;
    int maxRow;
    RewardSystem rewards;  // ← 新增這行
} GameContext;
```

### 2. 在 `GameInit()` 初始化道具系統

```c
void GameInit(GameContext *ctx)
{
    LevelGenerate(&ctx->level, 0);
    PlayerInit(&ctx->player, GRID_WIDTH / 2, GRID_HEIGHT - 1);
    
    RewardSystemInit(&ctx->rewards, &ctx->level);  // ← 新增
    
    ctx->state = STATE_PLAYING;
    ctx->currentLevel = 1;
    ctx->maxRow = GRID_HEIGHT - 1;
}
```

### 3. 在 `GameRun()` 更新迴圈加入道具邏輯

```c
void GameRun(GameContext *ctx)
{
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        
        // ... 現有的輸入處理、玩家移動 ...
        
        // === 新增：更新道具系統 ===
        RewardSystemUpdate(&ctx->rewards, dt);
        
        // === 新增：檢查道具拾取 ===
        int picked = RewardSystemCheckPickup(&ctx->rewards, 
                                             ctx->player.x, 
                                             ctx->player.y);
        if (picked != -1) {
            RewardSystemApplyEffect(&ctx->rewards, picked);
            // 可選：播放音效、顯示提示文字
        }
        
        // ... 現有的碰撞檢查 ...
        
        // === 修改：碰撞檢查前檢查護盾 ===
        CollisionType col = CheckPlayerCollision(&ctx->player, &ctx->level);
        if (col != COLLISION_NONE && col != COLLISION_GOAL) {
            if (RewardSystemTryShield(&ctx->rewards)) {
                // 護盾抵擋成功，跳過死亡邏輯
                // 可選：播放護盾音效、顯示「護盾抵擋！」提示
            } else {
                // 現有的死亡邏輯
                PlayerDie(&ctx->player, ctx);
            }
        }
        
        // ... 現有的繪製邏輯 ...
    }
}
```

### 4. （可選）子彈時間套用到移動物體

```c
// 在 TerrainUpdateRow() 呼叫前，取得速度倍率
float factor = RewardSystemGetSlowMoFactor(&ctx->rewards);

// 方法 1：修改 LevelUpdate() 介面，傳入 factor
LevelUpdate(&ctx->level, dt * factor);

// 方法 2：在 TerrainUpdateRow() 內部呼叫 RewardSystemGetSlowMoFactor()
// （需要修改 Terrain.c，不推薦）
```

### 5. （可選）彈簧鞋套用到玩家移動

```c
// 在 PlayerMove() 前取得倍率
int springFactor = RewardSystemGetSpringFactor(&ctx->rewards);

// 修改 dx, dy
int actualDx = dx * springFactor;
int actualDy = dy * springFactor;

// 呼叫 PlayerMove()
if (PlayerMove(&ctx->player, actualDx, actualDy, &ctx->level)) {
    // 移動成功，消耗彈簧鞋（如果有的話）
    RewardSystemConsumeSpring(&ctx->rewards);
}
```

### 6. （可選）繪製道具

```c
// 在 Render.c 或 Game.c 的繪製迴圈加入
for (int i = 0; i < ctx->rewards.itemCount; i++) {
    RewardItemInstance *item = &ctx->rewards.items[i];
    if (item->active) {
        int px = item->x * CELL_SIZE;
        int py = item->y * CELL_SIZE;
        
        switch (item->type) {
            case REWARD_COIN:
                DrawCircle(px + CELL_SIZE/2, py + CELL_SIZE/2, 8, GOLD);
                break;
            case REWARD_SHIELD:
                DrawRectangle(px + 8, py + 8, 16, 16, BLUE);
                break;
            case REWARD_SPRING:
                DrawTriangle((Vector2){px+16, py+8}, 
                            (Vector2){px+8, py+24}, 
                            (Vector2){px+24, py+24}, GREEN);
                break;
            case REWARD_SLOWMO:
                DrawCircleLines(px + CELL_SIZE/2, py + CELL_SIZE/2, 10, PURPLE);
                break;
        }
    }
}
```

---

## API 參考

### 初始化與更新

```c
void RewardSystemInit(RewardSystem *sys, const Level *level);
void RewardSystemUpdate(RewardSystem *sys, float deltaTime);
```

### 道具拾取與效果

```c
int RewardSystemCheckPickup(RewardSystem *sys, int playerX, int playerY);
void RewardSystemApplyEffect(RewardSystem *sys, int type);
```

### 護盾與彈簧鞋

```c
int RewardSystemTryShield(RewardSystem *sys);  // 回傳 1=抵擋成功
int RewardSystemGetSpringFactor(const RewardSystem *sys);  // 回傳 1 或 2
void RewardSystemConsumeSpring(RewardSystem *sys);
```

### 子彈時間

```c
float RewardSystemGetSlowMoFactor(const RewardSystem *sys);  // 回傳 1.0 或 0.5
```

---

## 測試

### 無頭測試

```bash
make test_rewarditem
```

測試內容：
1. 道具系統初始化（生成數量、類型分佈）
2. 道具拾取檢查
3. 金幣效果（+100 分）
4. 護盾效果（抵擋一次碰撞）
5. 彈簧鞋效果（移動倍率 2x）
6. 子彈時間效果（速度 0.5x，5 秒後恢復）
7. 子彈時間計時器遞減

### CI 整合

`.github/workflows/test.yml` 已加入 `test_rewarditem`，push 到 `feature/RewardItem` 會自動執行。

---

## 注意事項

1. **不要修改 `RewardItem.h` / `RewardItem.c`**：這是我的模組，如果你需要修改功能，請開 Issue 或告訴我。
2. **接入是「可選的」**：如果不接入，遊戲照樣能跑，只是沒有道具系統。
3. **子彈時間需要修改 `LevelUpdate()` 或 `TerrainUpdateRow()`**：這需要組員 A 或我（TM2）配合，不建議直接修改。
4. **道具生成在草地行**：如果你想要其他地形也有道具，請修改 `RewardSystemInit()` 的邏輯。

---

## 聯絡資訊

- **作者**：ma xian ping
- **Email**：nanphyusin2006@gmail.com
- **分支**：`feature/RewardItem`

---

**祝整合順利！** 🎮
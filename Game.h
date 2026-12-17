/**
 * @file Game.h
 * @brief 遊戲共同標頭檔 - 定義所有共用常數、列舉與結構體
 * @author GameLogic
 *
 * 此檔案為四人協作專案的共同標頭，所有模組皆需 include 此檔案。
 */

#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include <stdlib.h>
#include <time.h>
#include "RewardItem.h"

/* ==================== 遊戲常數 ==================== */

#define GRID_WIDTH    15      /**< 水平格子數 */
#define GRID_HEIGHT   20      /**< 垂直格子數（含終點與起始區） */
#define MAX_ROWS      20      /**< 最大地形層數 */
#define CELL_SIZE     32      /**< 每個格子的像素大小 */
#define PLAYER_LIVES  3       /**< 玩家初始生命數 */
#define MAX_OBJECTS   5       /**< 每層最大移動物體數 */
#define MAX_OBSTACLES 5       /**< 每層最大靜態障礙物數 */

/* ==================== 列舉定義 ==================== */

/**
 * @brief 地形類型列舉
 * @author GameLogic
 */
typedef enum {
    TERRAIN_GRASS = 0,   /**< 草地：安全區域，可能有樹木障礙 */
    TERRAIN_ROAD,        /**< 馬路：有汽車往來 */
    TERRAIN_RAIL,        /**< 鐵軌：有快速火車 */
    TERRAIN_RIVER,       /**< 河流：有漂浮原木可站立 */
    TERRAIN_GOAL         /**< 終點：抵達即勝利 */
} TerrainType;

/**
 * @brief 遊戲狀態列舉
 * @author GameLogic
 */
typedef enum {
    STATE_PLAYING = 0,   /**< 遊戲進行中 */
    STATE_WIN,           /**< 玩家抵達終點，勝利 */
    STATE_GAMEOVER       /**< 生命歸零，遊戲結束 */
} GameState;

/**
 * @brief 碰撞類型列舉
 * @author GameLogic
 */
typedef enum {
    COLLISION_NONE = 0,  /**< 無碰撞（安全） */
    COLLISION_CAR,       /**< 被汽車撞到 */
    COLLISION_TRAIN,     /**< 被火車撞到 */
    COLLISION_DROWN,     /**< 掉入水中（溺水） */
    COLLISION_OBSTACLE,  /**< 撞到障礙物（樹木） */
    COLLISION_GOAL       /**< 抵達終點 */
} CollisionType;

/* ==================== 結構體定義 ==================== */

/**
 * @brief 移動物體結構（汽車、火車、原木）
 * @author GameLogic
 */
typedef struct {
    float x;         /**< 目前 X 位置（格子座標，可為小數） */
    float speed;     /**< 移動速度（正=右，負=左，單位：格/秒） */
    int width;       /**< 物體寬度（佔幾個格子） */
} MovingObject;

/**
 * @brief 單一地形的資料結構
 * @author GameLogic
 */
typedef struct {
    TerrainType type;              /**< 地形類型 */
    int y;                         /**< 所在行（y 座標） */
    MovingObject objects[MAX_OBJECTS];   /**< 移動物體陣列 */
    int objectCount;               /**< 移動物體數量 */
    int obstacles[MAX_OBSTACLES];  /**< 靜態障礙物 X 座標 */
    int obstacleCount;             /**< 障礙物數量 */
} TerrainRow;

/**
 * @brief 玩家結構
 * @author GameLogic
 */
typedef struct {
    float x;             /**< X 格子座標（可為小數：站在原木上時精確跟隨移動） */
    int y;               /**< Y 格子座標（整數：每次移動一列） */
    int lives;           /**< 剩餘生命 */
    int score;           /**< 分數 */
    int isOnLog;         /**< 是否站在原木上 */
    int logIndex;        /**< 站在哪根原木上（索引） */
} Player;

/**
 * @brief 關卡結構
 * @author GameLogic
 */
typedef struct Level {
    TerrainRow rows[MAX_ROWS];  /**< 所有地形層 */
    int rowCount;               /**< 實際層數 */
} Level;

/**
 * @brief 遊戲完整狀態
 * @author GameLogic
 */
typedef struct {
    Player player;       /**< 玩家資料 */
    Level level;         /**< 關卡資料 */
    GameState state;     /**< 遊戲狀態 */
    int currentLevel;    /**< 目前關卡編號 */
    int maxRow;          /**< 玩家抵達的最高行（用於計分） */
    RewardSystem rewards; /**< 獎勵道具系統 */
} GameContext;

/* ==================== 遊戲主函式宣告 ==================== */

/**
 * @brief 初始化遊戲
 * @param ctx  遊戲上下文指標
 * @author GameLogic
 */
void GameInit(GameContext *ctx);

/**
 * @brief 執行遊戲主迴圈
 * @param ctx  遊戲上下文指標
 * @author GameLogic
 */
void GameRun(GameContext *ctx);

/**
 * @brief 重置遊戲（重新開始）
 * @param ctx  遊戲上下文指標
 * @author GameLogic
 */
void GameReset(GameContext *ctx);

#endif /* GAME_H */
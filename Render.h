/**
 * @file Render.h
 * @brief 繪圖模組介面 - 由 SkinAudio 實作
 * @author GameLogic（介面定義）
 *
 * 分工：
 * - SkinAudio：實作 2D 繪圖、角色外觀、UI 顯示
 *
 * 使用 raylib 函式庫進行繪圖。
 */

#ifndef RENDER_H
#define RENDER_H

#include "Game.h"

/**
 * @brief 初始化繪圖系統（建立視窗）
 * @param screenWidth   視窗寬度（像素）
 * @param screenHeight  視窗高度（像素）
 * @author SkinAudio
 */
void RenderInit(int screenWidth, int screenHeight);

/**
 * @brief 開始繪製（清除畫面）
 * @author SkinAudio
 */
void RenderBeginDraw(void);

/**
 * @brief 繪製整個關卡（所有地形層）
 * @param level  關卡資料
 * @author SkinAudio
 */
void RenderDrawLevel(const Level *level);

/**
 * @brief 繪製獎勵道具
 * @param rewards  道具系統資料
 * @author RewardItem
 */
void RenderDrawRewards(const RewardSystem *rewards);

/**
 * @brief 繪製玩家
 * @param player  玩家資料
 * @author SkinAudio
 */
void RenderDrawPlayer(const Player *player);

/**
 * @brief 繪製 UI（分數、生命、遊戲狀態）
 * @param ctx  遊戲上下文
 * @author SkinAudio
 */
void RenderDrawUI(const GameContext *ctx);

/**
 * @brief 結束繪製（顯示畫面）
 * @author SkinAudio
 */
void RenderEndDraw(void);

/**
 * @brief 關閉繪圖系統
 * @author SkinAudio
 */
void RenderShutdown(void);

#endif /* RENDER_H */
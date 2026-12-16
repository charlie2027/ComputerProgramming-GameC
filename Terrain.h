/**
 * @file Terrain.h
 * @brief 地形模組介面 - 由 TerrainModule1 / TerrainModule2 實作
 * @author GameLogic（介面定義）
 *
 * 分工：
 * - TerrainModule1：實作馬路+汽車、鐵軌+火車 的生成與移動
 * - TerrainModule2：實作河流+原木、草地+樹木、終點 的生成與移動
 *
 * 注意：目前 Level.c 已包含預設實作，
 * 整合時請將 Level.c 中的 Generate* 函式替換為本介面的實作。
 */

#ifndef TERRAIN_H
#define TERRAIN_H

#include "Game.h"

/**
 * @brief 初始化單一地形層（隨機生成移動物體與障礙物）
 * @param row   地形層指標
 * @param type  地形類型
 * @param y     所在行（y 座標）
 * @param seed  隨機種子
 * @author TerrainModule1 / TerrainModule2
 */
void TerrainInitRow(TerrainRow *row, TerrainType type, int y, int seed);

/**
 * @brief 更新單一地形層的移動物體位置（每幀呼叫）
 * @param row        地形層指標
 * @param deltaTime  幀時間（秒）
 * @author TerrainModule1 / TerrainModule2
 */
void TerrainUpdateRow(TerrainRow *row, float deltaTime);

#endif /* TERRAIN_H */
# 天天過馬路（Frogger 風格遊戲）

2D 過馬路小遊戲，使用 **C 語言 + raylib** 開發。

## 團隊分工

| 分支 | 負責內容 |
|------|----------|
| `feature/GameLogic` | 遊戲核心邏輯（玩家、碰撞、關卡、主迴圈）＋ 介面具頭檔 |
| `feature/TerrainModule1` | 地形：馬路＋汽車、鐵軌＋火車（實作 `Terrain.h` 介面） |
| `feature/TerrainModule2` | 地形：河流＋原木、草地＋樹木、終點（實作 `Terrain.h` 介面） |
| `feature/SkinAudio` | 繪圖與音效（實作 `Render.h`、`Audio.h` 介面）✅ 已完成並整合 |
| `main` | 整合各分支 |

> **整合進度**：`feature/GameLogic` 已合併 `feature/SkinAudio`（正式繪圖與音效已就緒）。
> 待整合：`feature/TerrainModule1`、`feature/TerrainModule2`。

## 檔案結構

```
Game.h          共用標頭：常數、列舉、結構體、GameInit/GameRun/GameReset 宣告
Player.h/.c     玩家邏輯：初始化、移動、死亡、重生
Input.h/.c      輸入處理：方向鍵（raylib IsKeyPressed）
Collision.h/.c  碰撞偵測：汽車、火車、溺水、原木、樹木
Level.h/.c      關卡：隨機地形生成＋移動物體更新（預設實作，整合時由 Terrain 模組替換）
Terrain.h       地形模組介面（給 TerrainModule1/2 實作）
Render.h        繪圖模組介面（SkinAudio 已實作）
Audio.h         音效模組介面（SkinAudio 已實作）
Render.c        正式繪圖：小雞角色、地形、UI、開始畫面（SkinAudio）
Audio.c         正式音效：程式內產生音效，不需外部檔案（SkinAudio）
Game.c          遊戲主迴圈：輸入→移動→更新→碰撞→繪製
main.c          程式進入點
Makefile        編譯腳本
```

## 座標系統

- `y = 0` 為最上方（終點 GOAL 行）
- `y = GRID_HEIGHT - 1` 為最下方（玩家起始草地）
- 玩家位置為整數格子座標；移動物體 `x` 為浮點數（平滑移動）
- 碰撞判斷：`px >= obj.x && px < obj.x + obj.width`

## 遊戲規則

- 方向鍵移動，每次按鍵移動一格
- 每抵達一新行 +1 分；抵達終點即勝利
- 3 條命；死亡後回到底部起始點；命歸零則 GAME OVER
- 河流行：站在原木上才安全，原木會帶著玩家移動；不在原木上則溺水，浮木速度為 1.25-3.25 格/秒
- 馬路/鐵軌：被汽車/火車撞到則死亡
- 火車：每排鐵軌生成一列或兩列的機率各 50%；若生成兩列，速度降低 10%
- 移動物件：汽車、火車與浮木皆向左移動；遊戲開始時已分布在畫面中並立即移動
- 草地：樹木為障礙，無法穿越
- 地圖生成：草地基礎機率約 30%，每張地圖有 7–12 排草地（包含起始草地）、最多連續兩排，且最多出現兩段連續兩排草地；馬路、鐵軌、河流最多連續四排
- 相鄰河流行的浮木速度不同；同一排浮木仍保持相同速度
- 相鄰馬路行的汽車速度不同；同一排汽車仍保持相同速度
- 遊戲結束或勝利後按 `R` 鍵重新開始

## 編譯方式

1. 安裝 MinGW-w64（GCC）：`winget install BrechtSanders.WinLibs.POSIX.UCRT`
2. 下載 raylib（Windows 版）：https://github.com/raysan5/raylib/releases
   - 解壓到 `lib/raylib/`（需含 `include/raylib.h` 與 `lib/libraylib.a`）
3. 執行 `make`

## 整合說明

- `Level.c` 內含地形預設實作，供 GameLogic 分支獨立測試。
- 整合時，TerrainModule1/2 實作 `Terrain.h` 的 `TerrainInitRow` / `TerrainUpdateRow`，
  並將其呼叫接入 `Level.c`（取代內部的 `Generate*` 函式）。
- SkinAudio 已實作 `Render.h` / `Audio.h`（`Render.c` / `Audio.c`），並已合併至此分支；舊的 `Render_Default.c` / `Audio_Default.c` 已移除。
- `Render.c` 在 `RenderInit()` 中顯示開始畫面（按 ENTER 開始），`Audio.c` 在無音效裝置時仍可正常執行游戏。
- Audio.c 使用 `sinf()` 產生音效波形，需注意編譯時連結 math 函式庫（MinGW 通常已內建，見 Makefile）。
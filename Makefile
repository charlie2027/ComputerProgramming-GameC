# ============================================
# 天天過馬路（Frogger 風格遊戲）- GameLogic 分支
# 編譯腳本（MinGW-w64 / GCC）
#
# 使用方式：
#   make                編譯遊戲
#   make test           編譯並執行無頭邏輯測試（不需要 raylib）
#   make clean          清除編譯產物
#   make RAYLIB_DIR=C:\path\to\raylib   指定 raylib 路徑
#
# raylib 下載：https://github.com/raysan5/raylib/releases
# 解壓後資料夾需包含 include\raylib.h 與 lib\libraylib.a
# ============================================

# 編譯器與選項
CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -I$(RAYLIB_DIR)/include
LDFLAGS = -L$(RAYLIB_DIR)/lib -lraylib -lopengl32 -lgdi32 -lwinmm

# raylib 路徑（可透過命令列覆蓋）
RAYLIB_DIR ?= lib/raylib

# 執行檔名稱
TARGET = frogger.exe

# 原始碼檔案
SRCS = main.c Game.c Player.c Input.c Collision.c Level.c Render.c Audio.c Terrain.c Re
wardItem.c

# 預設目標：編譯
all: $(TARGET)

$(TARGET): $(SRCS) Game.h Player.h Input.h Collision.h Level.h Render.h Audio.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS) $(LDFLAGS)

# ============================================
# 無頭邏輯測試
# 不需要 raylib：以 tests/headless/stub/raylib.h 取代真正的 raylib.h，
# 只編譯相關 .c 檔 + 測試檔，驗證各模組邏輯。
# GitHub Actions（.github/workflows/test.yml）會自動編譯並執行。
# ============================================
TEST_TERRAIN_BIN = test_terrain
TEST_REWARD_BIN = test_rewarditem
ifeq ($(OS),Windows_NT)
    TEST_TERRAIN_BIN := $(TEST_TERRAIN_BIN).exe
    TEST_REWARD_BIN := $(TEST_REWARD_BIN).exe
endif

test: test_terrain test_rewarditem

test_terrain: tests/headless/test_terrain.c Level.c Terrain.c Collision.c Collision.h
	$(CC) -Wall -Wextra -std=c99 -Itests/headless/stub -I. tests/headless/test_terrain.c Level.c Terrain.c Collision.c -lm -o $(TEST_TERRAIN_BIN)
	./$(TEST_TERRAIN_BIN)

test_rewarditem: tests/headless/test_rewarditem.c RewardItem.c
	$(CC) -Wall -Wextra -std=c99 -Itests/headless/stub -I. tests/headless/test_rewarditem.c RewardItem.c -lm -o $(TEST_REWARD_BIN)
	./$(TEST_REWARD_BIN)

# 清除編譯產物
clean:
	-rm -f $(TARGET) $(TEST_TERRAIN_BIN) $(TEST_REWARD_BIN)

.PHONY: all clean test
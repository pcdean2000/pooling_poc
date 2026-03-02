# ==========================================
# C++ Memory Pooling PoC Build Script
# ==========================================

CXX = g++
CXXFLAGS = -O3 -std=c++14 -Wall

TARGETS = trad_poc pool_poc

# 預設執行目標：編譯所有執行檔
all: $(TARGETS)

# 編譯傳統 OOP 版本
trad_poc: trad_poc.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

# 編譯 Memory Pool 版本
pool_poc: pool_poc.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

# 清除編譯出來的執行檔
clean:
	rm -f $(TARGETS)

# 宣告這些目標不是實體檔案名稱
.PHONY: all clean
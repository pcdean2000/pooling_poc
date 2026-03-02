#include <iostream>
#include <vector>
#include <chrono>
#include <random>

struct SatelliteNode {
    double x, y, z;
    double vx, vy, vz;
    int id;
    bool active;
    long long padding[4]; 
};

// ==========================================
// 干擾物件 (與 OOP 版本完全相同)
// ==========================================
struct DummySmall  { char data[16];   };
struct DummyMedium { char data[128];  };
struct DummyLarge  { char data[1024]; };

class SatellitePool {
private:
    std::vector<SatelliteNode> pool;
    std::vector<size_t> free_list;

public:
    SatellitePool(size_t capacity) {
        pool.resize(capacity);
        free_list.reserve(capacity);
        for (size_t i = 0; i < capacity; ++i) {
            free_list.push_back(capacity - 1 - i); 
        }
    }

    SatelliteNode* acquire() {
        if (free_list.empty()) return nullptr;
        size_t index = free_list.back();
        free_list.pop_back();
        pool[index].active = true;
        return &pool[index];
    }

    void release(SatelliteNode* node) {
        if (!node) return;
        node->active = false;
        size_t index = node - pool.data(); 
        free_list.push_back(index);
    }

    void simulate_step() {
        for (auto& node : pool) {
            if (node.active) {
                node.x += node.vx;
            }
        }
    }
};

int main(int argc, char* argv[]) {
    // 判斷是否只跑老化測試 (Baseline)
    bool aging_only = false;
    if (argc > 1 && std::string(argv[1]) == "--aging-only") {
        aging_only = true;
    }

    const int NUM_OBJECTS = 1000000; 
    const int SIM_STEPS = 10;

    if (aging_only) {
        std::cout << "--- 執行 Baseline (僅 Heap 老化) ---" << std::endl;
    } else {
        std::cout << "--- 執行 Data-Oriented Pool (真實 Heap 碎片化壓測) ---" << std::endl;
    }

    // ==========================================
    // 🔥 1. Heap 老化階段 (與 OOP 完全相同的公平條件)
    // ==========================================
    std::cout << "系統正在運行... 產生大量記憶體碎片..." << std::endl;
    std::mt19937 rng(42); // 相同的 Seed
    std::vector<void*> trash_bin;
    const int AGING_CYCLES = 2000000;
    trash_bin.reserve(AGING_CYCLES);

    for (int i = 0; i < AGING_CYCLES; ++i) {
        int r = rng() % 3;
        if (r == 0)      trash_bin.push_back(new DummySmall);
        else if (r == 1) trash_bin.push_back(new DummyMedium);
        else             trash_bin.push_back(new DummyLarge);
    }

    for (int i = 0; i < AGING_CYCLES; ++i) {
        if (rng() % 100 < 70) {
            ::operator delete(trash_bin[i]); 
            trash_bin[i] = nullptr;
        }
    }
    std::cout << "Heap 老化完成！開始測量..." << std::endl;

    // 如果參數是 --aging-only，到這裡就提早結束並清理記憶體
    if (aging_only) {
        for (auto p : trash_bin) { if (p) ::operator delete(p); }
        return 0; 
    }

    // ==========================================
    // ⏱️ 2. 效能測量階段 (Benchmark Phase)
    // ==========================================
    auto start = std::chrono::high_resolution_clock::now();
    
    // 【觀察重點】在充滿碎片的 Heap 中，Pool 宣告了一塊 40MB 的記憶體！
    SatellitePool my_pool(NUM_OBJECTS);
    std::vector<SatelliteNode*> temp_ptrs; 
    temp_ptrs.reserve(NUM_OBJECTS);

    // 1. O(1) 從 Pool 獲取
    for (int i = 0; i < NUM_OBJECTS; ++i) {
        SatelliteNode* node = my_pool.acquire();
        node->x = 0; node->vx = 1; node->id = i;
        temp_ptrs.push_back(node);
    }

    // 2. 循序模擬運算
    for (int step = 0; step < SIM_STEPS; ++step) {
        my_pool.simulate_step(); 
    }

    // 3. O(1) 回收
    for (auto node : temp_ptrs) {
        my_pool.release(node);
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff = end - start;
    std::cout << "Memory Pool 耗時: " << diff.count() << " 秒\n";

    // 清理殘留
    for (auto p : trash_bin) {
        if (p) ::operator delete(p);
    }

    return 0;
}
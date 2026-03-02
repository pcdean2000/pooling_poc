#include <iostream>
#include <vector>
#include <chrono>
#include <random>
#include <cstdlib>

struct SatelliteNode {
    double x, y, z;
    double vx, vy, vz;
    int id;
    bool active;
    long long padding[4]; 
};

// 準備幾種不同大小的干擾物件，用來把 Heap 炸出大小不一的坑洞
struct DummySmall  { char data[16];   };
struct DummyMedium { char data[128];  };
struct DummyLarge  { char data[1024]; };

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
        std::cout << "--- 執行傳統 OOP (真實 Heap 碎片化壓測) ---" << std::endl;
    }

    // ==========================================
    // 🔥 1. Heap 老化階段 (Aging Phase)
    // ==========================================
    std::cout << "系統正在運行... 產生大量記憶體碎片..." << std::endl;
    std::mt19937 rng(42);
    std::vector<void*> trash_bin;
    const int AGING_CYCLES = 2000000;
    trash_bin.reserve(AGING_CYCLES);

    // 隨機配置 200 萬個不同大小的物件
    for (int i = 0; i < AGING_CYCLES; ++i) {
        int r = rng() % 3;
        if (r == 0)      trash_bin.push_back(new DummySmall);
        else if (r == 1) trash_bin.push_back(new DummyMedium);
        else             trash_bin.push_back(new DummyLarge);
    }

    // 隨機釋放其中 70% 的物件，在 Heap 裡留下無數個零碎的「坑洞」
    for (int i = 0; i < AGING_CYCLES; ++i) {
        if (rng() % 100 < 70) {
            // 使用 ::operator delete 釋放 void*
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
    
    std::vector<SatelliteNode*> trad_list;
    trad_list.reserve(NUM_OBJECTS);
    
    // 【致命點】這些 new 會被迫去填補剛才打出的坑洞，導致實體位址極度分散！
    for (int i = 0; i < NUM_OBJECTS; ++i) {
        trad_list.push_back(new SatelliteNode{0,0,0, 1,1,1, i, true});
    }

    // 模擬運算 (這時即使是循序讀取 trad_list，底層的實體記憶體也早就四分五裂了)
    for (int step = 0; step < SIM_STEPS; ++step) {
        for (auto node : trad_list) {
            node->x += node->vx; 
        }
    }

    for (auto node : trad_list) {
        delete node;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff = end - start;
    std::cout << "碎片化 OOP 耗時: " << diff.count() << " 秒\n";

    // 清理殘留的垃圾
    for (auto p : trash_bin) {
        if (p) ::operator delete(p);
    }

    return 0;
}
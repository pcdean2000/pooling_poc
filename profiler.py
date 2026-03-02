import subprocess
import sys

# 要量測的硬體事件
EVENTS = "cache-misses,instructions,cycles"

def build_binaries():
    """自動呼叫 Makefile 進行編譯"""
    print("🔨 正在觸發編譯流程 (make all)...")
    # 執行 make all，擷取輸出
    result = subprocess.run(["make", "all"], capture_output=True, text=True)
    
    if result.returncode != 0:
        print("❌ 編譯失敗！請檢查程式碼或 Makefile：")
        print(result.stderr)
        sys.exit(1)
    print("✅ 編譯完成！")

def run_perf(executable, mode):
    """執行 perf 並回傳解析後的硬體數據字典"""
    cmd = ["sudo", "perf", "stat", "-x", ",", "-e", EVENTS, f"./{executable}"]
    if mode == "baseline":
        cmd.append("--aging-only")
    
    result = subprocess.run(cmd, stderr=subprocess.PIPE, text=True)
    
    metrics = {}
    for line in result.stderr.strip().split('\n'):
        parts = line.split(',')
        if len(parts) >= 3:
            value_str = parts[0].strip()
            event_name = parts[2].strip()
            if value_str.isdigit():
                metrics[event_name] = int(value_str)
    return metrics

def analyze(executable):
    print(f"\n[{executable.upper()} 效能差分分析]")
    print("⏳ 正在量測 Baseline (僅老化)...")
    base_metrics = run_perf(executable, "baseline")
    
    print("⏳ 正在量測 完整運作 (老化 + Benchmark)...")
    full_metrics = run_perf(executable, "full")
    
    print("-" * 50)
    print(f"{'Event (硬體事件)':<20} | {'Pure Benchmark Delta (純運算差值)':<25}")
    print("-" * 50)
    
    for event in base_metrics.keys():
        if event in full_metrics:
            # 差值 = 完整運作 - 僅老化
            delta = full_metrics[event] - base_metrics[event]
            print(f"{event:<20} | {delta:,}")

if __name__ == "__main__":
    print("==========================================")
    print("🚀 啟動高精度差分 Profiler 實驗室環境")
    print("==========================================")
    
    # 1. 確保程式是最新的
    build_binaries()
    
    # 2. 開始精準量測
    analyze("trad_poc")
    analyze("pool_poc")
    
    print("\n🎉 分析完成！")
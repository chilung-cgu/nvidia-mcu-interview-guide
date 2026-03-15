# Module 08：開發與除錯工具 (Programming & Tooling)

## 零基礎入口

### 先備知識

- 具備 MCU 與基本通訊協定概念（UART/I2C/SPI）。
- 知道「可重現」是 debug 成功的關鍵。

### 白話版

本模組教你把「直覺猜測」變成「可驗證的 debug 流程」。你會從 JTAG/SWD 到示波器/邏輯分析儀，建立由上到下的排查路徑。

### OpenBMC 對照

- OpenBMC log 先告訴你「出問題了」，硬體工具再告訴你「問題在哪層」。
- 兩者合起來才是完整 root cause 分析。

### 最小練習

- 練習把一個 timeout 事件拆成：軟體排查、通訊排查、硬體排查三條線。
- 每條線至少寫 2 個可執行檢查點。

### 常見卡點

- 沒有先定義觀測指標就開始 debug。
- 忽略實驗條件紀錄，造成結果不可重現。

### 零基礎閱讀順序

1. `01-jtag-debugging.md`（先建立 CPU/RTOS 層排查能力）
2. `02-instruments.md`（再補實體訊號與協定觀測）
3. `QA-notes.md`（整合成可面試的除錯敘事）

### 建議花法

- 第一輪：每篇只抓流程，不追所有工具細節。
- 第二輪：用自己的一個 bug 案例套進文中的排查模板。
- QA 練習：每題控制在 2 分鐘，重點放在「先做什麼、為什麼」。

> ⚠️ 進階補充：儀器設定與協定邊角案例可留到第二輪，先把排查架構講順最重要。


> **JD 對應**：*Capable of programming and debugging using various tools like Logic Analyzer and Oscilloscope.*
>
> 面試官會問你在 MCU 環境中如何除錯——這和 Linux 上的 printf/gdb 流程有明顯差異（但核心除錯思維可互通）。
> 你需要展示對 JTAG/SWD、示波器、邏輯分析儀等硬體除錯工具的基本認知。

---

## 本模組架構

| 檔案 | 主題 | 說明 |
|------|------|------|
| [01-jtag-debugging.md](01-jtag-debugging.md) | JTAG/SWD 除錯 | 連接方式、GDB Server、Hard Fault 分析 |
| [02-instruments.md](02-instruments.md) | 示波器與邏輯分析儀 | 通訊協定除錯、時序分析 |
| [QA-notes.md](QA-notes.md) | 綜合面試題庫 | 除錯場景題 |

---

## 核心知識點速覽

### OpenBMC 除錯 vs MCU 除錯

| 面向 | OpenBMC (Linux) | ERoT (MCU) |
|------|-----------------|------------|
| printf | `fprintf(stderr, ...)` / `journal` | UART (若有) / SWO trace |
| Debugger | `gdb` attach to process | `gdb` via JTAG/SWD (OpenOCD) |
| Core Dump | Linux 自動產生 | 手動讀取 Fault Registers |
| Memory Leak | Valgrind / ASan | 視專案而定（許多安全韌體避免動態配置） |
| Bus 問題 | `i2cdetect` / `dmesg` | 示波器 / 邏輯分析儀 |
| 效能分析 | `perf` / `strace` | Cycle Counter / GPIO Toggle + Oscilloscope |

---

> **下一模組**：[09-behavioral-interview](../09-behavioral-interview/README.md) — 行為與情境面試

# Module 08：開發與除錯工具 (Programming & Tooling)

> **JD 對應**：*Capable of programming and debugging using various tools like Logic Analyzer and Oscilloscope.*
>
> 面試官會問你在 MCU 環境中如何除錯——這跟 Linux 上的 printf/gdb 完全不同。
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
| Memory Leak | Valgrind / ASan | 不適用（通常無動態配置）|
| Bus 問題 | `i2cdetect` / `dmesg` | 示波器 / 邏輯分析儀 |
| 效能分析 | `perf` / `strace` | Cycle Counter / GPIO Toggle + Oscilloscope |

---

> **下一模組**：[09-behavioral-interview](../09-behavioral-interview/README.md) — 行為與情境面試

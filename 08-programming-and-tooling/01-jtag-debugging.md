# JTAG/SWD 除錯 — MCU 的「終極除錯工具」

## 零基礎入口

### 先備知識

- 知道 MCU 程式會跑在實體板子，不是只有 IDE。
- 了解 HardFault 是「執行到非法狀態」的結果，不是單一原因。
- 聽過 JTAG/SWD 任一名詞即可。

### 白話版

JTAG/SWD 就像幫 MCU 接上「手術監視器」：你可以停住 CPU、看暫存器、追呼叫堆疊。這篇重點是建立除錯流程，不是背探針腳位。面試時你要能說：故障發生後，第一步看哪裡、怎麼縮小範圍。

### OpenBMC 對照

- OpenBMC 端常用 journal/log 追問題；MCU 端用 JTAG/SWD 看更底層狀態，兩者互補。
- 若 BMC 收到 timeout，可往下對照 MCU task 卡住點與 fault register。

### 最小練習

1. 寫出 HardFault 排查 5 步驟（例如：讀 CFSR/HFSR、還原 PC/LR、定位函式）。
2. 練習口述一次：SPDM timeout 時，如何從 BMC log 追到 MCU 停在哪個 task。
3. 列出你手邊可用的 debug 工具與限制（量產板常無完整 JTAG）。

### 常見卡點

- 一開始就單步追太久，沒有先看 fault register 與 crash context。
- 沒把「可重現條件」記錄下來，導致 debug 無法收斂。
- 不知道 release build 與 debug build 行為差異。

> ⚠️ 進階補充：下方 HardFault 與量產限制段落技術密度高，初學先記住標準排查順序。


> JTAG (Joint Test Action Group) 和 SWD (Serial Wire Debug) 是 ARM Cortex-M 的
> 標準除錯介面。它們讓你直接存取 CPU 暫存器和記憶體——
> 這是 Linux 上 `gdb attach` 的 MCU 版本，但更底層、更強大。
> 面試重點在 Hard Fault 分析流程和量產後 Debug Access 的安全管控。

---

## 1. JTAG vs SWD

| 特性 | JTAG | SWD |
|------|------|-----|
| 線數 | 4-5 線 (TDI/TDO/TMS/TCK/TRST) | 2 線 (SWDIO/SWCLK) |
| 速度 | 中等 | 與 JTAG 相當 |
| 支援 | 所有 ARM + 其他架構 | ARM 專屬 |
| 多裝置 Daisy Chain | 支援 | 不支援 |
| Pin 節省 | — | **大幅節省 PCB 空間** |
| Cortex-M 上 | 支援 | **首選（更常用）** |

> **實務**：大多數 Cortex-M 開發都用 SWD，因為只需要 2 根線。
> JTAG 在多核或大型 SoC 上更常見。

---

## 2. 除錯工具鏈

```
┌─────────┐     USB      ┌──────────┐    SWD     ┌──────────┐
│  Host   │──────────────→│  Debug   │───────────→│  Target  │
│  PC     │              │  Probe   │            │  MCU     │
│         │              │          │            │          │
│  GDB    │←── TCP ─────→│ OpenOCD  │            │ Cortex-M │
│  VSCode │              │ J-Link   │            │          │
│  Ozone  │              │ ST-Link  │            │          │
└─────────┘              └──────────┘            └──────────┘

常見 Debug Probe：
  - Segger J-Link：業界常見高階選項，效能與功能通常較完整
  - ST-Link：STM32 開發板內建，價格低
  - OpenOCD：開源 Debug Server，支援多種 Probe
  - CMSIS-DAP：ARM 開源標準，如 DAPLink
```

---

## 3. Hard Fault 分析（面試高頻）

### 3.1 什麼是 Hard Fault

```
Cortex-M 的 Fault 階層：

  Hard Fault：最高優先的例外（Priority = -1）
    ├── BusFault：無效的記憶體存取（存取不存在的地址）
    ├── MemManage Fault：MPU 違規（存取受保護的區域）
    ├── UsageFault：
    │     ├── Undefined Instruction
    │     ├── Unaligned Access（如果禁止）
    │     └── Division by Zero（如果啟用）
    └── 如果 BusFault/MemManage/UsageFault 的 Handler 也失敗
        → 升級為 Hard Fault

  在 OpenBMC (Linux) 上，等效的就是 Segmentation Fault + Core Dump。
  差異：Linux 殺掉 Process，其他 Process 不受影響。
       MCU 上 Hard Fault → 整個系統停止（除非有 Handler）。
```

### 3.2 Hard Fault 分析步驟

```c
// Hard Fault Handler：抓取故障時的暫存器值

void HardFault_Handler(void) {
    // 1. 判斷發生 Fault 時使用的是 MSP 還是 PSP
    __asm volatile (
        "TST LR, #4       \n"  // 檢查 EXC_RETURN 的 bit 2
        "ITE EQ            \n"
        "MRSEQ R0, MSP     \n"  // 如果 bit 2 = 0 → 用 MSP
        "MRSNE R0, PSP     \n"  // 如果 bit 2 = 1 → 用 PSP
        "B hard_fault_handler_c \n"
    );
}

void hard_fault_handler_c(uint32_t *stack_frame) {
    // 2. 從 Stack Frame 讀取故障時的暫存器
    uint32_t r0  = stack_frame[0];
    uint32_t r1  = stack_frame[1];
    uint32_t r2  = stack_frame[2];
    uint32_t r3  = stack_frame[3];
    uint32_t r12 = stack_frame[4];
    uint32_t lr  = stack_frame[5];  // 返回地址（故障前要跳回的地方）
    uint32_t pc  = stack_frame[6];  // 故障發生的指令地址 ← 最重要！
    uint32_t psr = stack_frame[7];

    // 3. 讀取 Fault Status Registers
    uint32_t cfsr  = SCB->CFSR;   // Configurable Fault Status Register
    uint32_t hfsr  = SCB->HFSR;   // Hard Fault Status Register
    uint32_t mmfar = SCB->MMFAR;  // MemManage Fault Address Register
    uint32_t bfar  = SCB->BFAR;   // Bus Fault Address Register

    // 4. 記錄到 Security Log（如果 Flash 仍可寫）
    log_hard_fault(pc, lr, cfsr, hfsr, bfar);

    // 5. 系統重啟
    NVIC_SystemReset();
}

// 從 PC 值可以在 .map 檔案中找到故障發生的函式
// 從 CFSR 可以判斷故障類型：
//   CFSR[15] (BFARVALID) = 1 → BFAR 包含導致故障的記憶體位址
//   CFSR[7] (MMARVALID) = 1 → MMFAR 包含導致 MPU (MemManage) 違規的實體記憶體位址
//   CFSR[1] (DACCVIOL) = 1 → 資料存取 MPU 違規
//   CFSR[0] (IACCVIOL) = 1 → 指令提取 MPU 違規
//   CFSR[25] (DIVBYZERO) = 1 → 除以零
//   CFSR[24] (UNALIGNED) = 1 → 非對齊存取
```

### 3.3 常見 Hard Fault 原因

| 原因 | CFSR Flag | 典型情境 |
|------|-----------|---------|
| Stack Overflow | BusFault | Task Stack 太小 → 寫入無效記憶體 |
| NULL Pointer Dereference | BusFault | 存取 0x00000000 |
| Buffer Overflow | MemManage（如有 MPU）| 陣列越界寫入 |
| 用了未初始化的指標 | BusFault | 指標指向隨機位址 |
| 非對齊存取 | UsageFault | `uint32_t` 存取奇數位址 |
| 執行 Data 區段 | MemManage（如有 MPU）| Stack Overflow → 跳到 Stack 上的「指令」|

---

## 4. 量產後的除錯限制

```
開發階段：JTAG/SWD 通常開放 → 可單步執行、讀寫記憶體
量產之後：JTAG/SWD 通常會關閉或改為受控解鎖（Secure Debug）→ 降低金鑰外洩風險

量產後怎麼除錯：
  1. Security Log：ERoT 內部記錄的故障日誌
     → 透過 SPDM/PLDM 傳給 BMC → Redfish EventLog
  2. SWO Trace（如果硬體支援）：
     → 單向輸出的除錯訊息（不需要 JTAG 完全開啟）
  3. Watchdog Reset Count + Last PC：
     → 每次 Hard Fault 記錄 PC 值到 Backup Register
     → 重啟後可以讀取
  4. Secure Debug（Module 04）：
     → 需要 Debug Certificate 才能暫時解鎖 JTAG
```

---

## 5. 面試題與深度解析

### Q1：MCU 發生 Hard Fault 時，你的除錯步驟是什麼？

**面試官的意圖**：考察你是否有實際的 MCU 除錯經驗（或至少有系統性的分析方法）。

#### 及格回答 (60 分)

```
用 JTAG 連 GDB 看暫存器，找到 PC 值就知道出錯在哪裡。
```

#### 良好回答 (80 分)

```
Hard Fault 除錯五步驟：

1. 連接 JTAG/SWD，halt CPU
2. 讀取 Stack Frame 中的 PC 值 → 對照 .map 找到出錯函式
3. 讀取 LR（Link Register）→ 知道是誰呼叫的
4. 讀取 CFSR → 判斷故障類型（BusFault? MemManage? Usage?）
5. 如果 BFARVALID=1 → 讀取 BFAR → 知道存取了哪個無效位址

常見原因：
  - Stack Overflow：PC 指向一個看起來正常但不應該在那裡的函式
    → 檢查 Task Stack 大小是否足夠
  - NULL Pointer：BFAR = 0x00000000
  - Buffer Overflow：需要結合 MPU 配置分析
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上加入預防措施）

6. 預防性設計（比除錯更重要）：

   a) Stack Guard：
      在每個 Task Stack 的底部放置 Magic Pattern
      FreeRTOS configCHECK_FOR_STACK_OVERFLOW = 2
      → Stack Overflow 發生前就能偵測

   b) MPU 分區：
      將 Stack 區域下方設為不可存取（Guard Region）
      → Stack Overflow 觸發 MemManage Fault（而不是靜默覆蓋其他資料）

   c) Fault Handler 記錄到 NVM：
      Hard Fault Handler 中把 PC/LR/CFSR 寫入 Flash 的 Last Fault 區域
      → 即使之後 Watchdog Reset，重啟後仍能讀取故障資訊

   d) OpenBMC 對照：
      在 Linux 上，segfault 會自動產生 core dump。
      在 MCU 上，你需要自己實作所有的「crash 轉儲」邏輯 → 
      Hard Fault Handler 就是你的 core dump 機制。
```

---

> **下一篇**：[02-instruments.md](02-instruments.md) — 示波器與邏輯分析儀

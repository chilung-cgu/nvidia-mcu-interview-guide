# ARM Cortex-M 系統架構

> ARM Cortex-M 是 NVIDIA ERoT MCU 使用的處理器核心。
> 理解它的暫存器組、運行模式、例外處理機制，是所有 MCU 開發的地基。

---


## 零基礎入口

### 先備知識
CPU pipeline、stack、exception 基礎概念。

### 白話版
Cortex-M 架構是 MCU 思維的地圖：哪些事在硬體幫你做，哪些要你自己處理。

### OpenBMC 對照
在 OpenBMC 看不到這麼低層的 exception entry/exit；MCU 面試常要求你講出細節。

### 最小練習
畫出 reset 後到 `main()` 的流程，標出 vector table、stack pointer 初始化。

### 常見卡點
把 Cortex-A/Linux 的想法直接套到 Cortex-M。

## 1. Cortex-M 系列比較

| 特性 | Cortex-M0/M0+ | Cortex-M3 | Cortex-M4 | Cortex-M33 |
|------|--------------|-----------|-----------|------------|
| 架構版本 | ARMv6-M | ARMv7-M | ARMv7E-M | ARMv8-M |
| 指令集 | Thumb (16-bit 為主) | Thumb-2 (16/32-bit) | Thumb-2 | Thumb-2 |
| Pipeline | 2-stage | 3-stage | 3-stage | 3-stage（實作可能依廠商微調） |
| 硬體除法 | 無 | 有 (UDIV/SDIV) | 有 | 有 |
| FPU | 無 | 無 | 可選 (SP) | 可選 (通常 SP，依型號而定) |
| DSP 指令 | 無 | 無 | 有 (SIMD) | 有 |
| MPU | 可選 (8 region) | 可選 (8 region) | 可選 (8 region) | 可選 (16 region) |
| TrustZone | 無 | 無 | 無 | **有** |
| Unaligned Access | 多數情況不支援（常見為 Fault） | 多數可支援（可設定陷阱） | 多數可支援（可設定陷阱） | 多數可支援（可設定陷阱） |

> ⚠️ 推測：NVIDIA ERoT 可能使用 Cortex-M33（因為常見於具 TrustZone 的安全 MCU），
> 但公開產品實作仍以官方資料為準。面試回答可先用 Cortex-M4/M33 共同機制，再明確說明差異。
>
> ⚠️ 待查證：若要引用特定核心型號、FPU 規格、pipeline 細節，請查  
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
> ARM Cortex-M33 TRM（關鍵字：`pipeline`, `FP extension`, `unaligned access`）與目標 SoC 官方技術文件。

---

## 2. 暫存器組 (Register Set)

```
┌──────────────────────────────────┐
│  通用暫存器 (General Purpose)     │
│  R0  - R3    ← 函式參數/回傳值   │  AAPCS 規範：
│  R4  - R11   ← Callee-saved      │  R0-R3 = 參數 + 回傳值
│  R12 (IP)    ← Intra-Procedure   │  R4-R11 = 被呼叫者保存
│                                    │
│  特殊暫存器 (Special)             │
│  R13 (SP)    ← Stack Pointer      │  MSP (Main) / PSP (Process)
│  R14 (LR)    ← Link Register     │  函式返回位址
│  R15 (PC)    ← Program Counter   │  當前指令位址
│                                    │
│  程式狀態暫存器                    │
│  xPSR        ← 包含 APSR/IPSR/EPSR│
│  APSR: N,Z,C,V (條件碼旗標)      │
│  IPSR: 當前中斷/例外編號          │
│  EPSR: Thumb 狀態位元 (永遠=1)    │
│                                    │
│  特權暫存器                        │
│  PRIMASK     ← 全域中斷遮罩       │  =1 時禁止所有可遮罩中斷
│  BASEPRI     ← 優先級遮罩 (M3+)  │  只遮罩低於指定優先級的中斷
│  FAULTMASK   ← 故障遮罩 (M3+)    │  連 HardFault 都遮罩
│  CONTROL     ← 控制暫存器         │  選擇 MSP/PSP、特權等級
└──────────────────────────────────┘
```

### MSP vs PSP

```
RTOS 環境下的 Stack Pointer 使用方式：

┌─────────────────┐
│  ISR 執行        │  ← 使用 MSP (Main Stack Pointer)
├─────────────────┤
│  Task A 執行     │  ← 使用 PSP (Process Stack Pointer)
│  Task B 執行     │  ← 使用 PSP
│  Task C 執行     │  ← 使用 PSP
└─────────────────┘

好處：
- ISR 和 Task 的 Stack 完全分離
- 一個 Task 的 Stack Overflow 不會影響 ISR 的執行
- RTOS 的 Context Switch 只需要切換 PSP 的值
```

---

## 3. 運行模式 (Operation Modes)

```
┌─────────────────────────────────────────┐
│           Thread Mode (正常程式執行)      │
│  ┌─────────────┐  ┌─────────────────┐  │
│  │ Privileged  │  │ Unprivileged    │  │
│  │ (特權模式)   │  │ (非特權模式)     │  │
│  │ 可存取所有   │  │ 限制存取系統     │  │
│  │ 暫存器/記憶體│  │ 暫存器          │  │
│  └─────────────┘  └─────────────────┘  │
├─────────────────────────────────────────┤
│           Handler Mode (例外/中斷處理)   │
│  ┌─────────────────────────────────┐    │
│  │ 永遠是 Privileged               │    │
│  │ 永遠使用 MSP                    │    │
│  └─────────────────────────────────┘    │
└─────────────────────────────────────────┘
```

- **Thread Mode**：main() 和 RTOS Task 都在此模式執行。可以是特權或非特權。
- **Handler Mode**：ISR 執行時自動進入此模式。永遠是特權等級，永遠使用 MSP。
- **切換觸發**：中斷/例外發生時 Thread → Handler；ISR 完成後 Handler → Thread。

---

## 4. 例外與 Fault 處理

### Cortex-M 例外類型

| 例外編號 | 名稱 | 觸發原因 |
|----------|------|----------|
| 1 | Reset | 上電或軟體重啟 |
| 2 | NMI | Non-Maskable Interrupt（不可遮罩） |
| 3 | HardFault | 所有無法被其他 Fault 處理的錯誤 |
| 4 | MemManage | MPU 違規（M3+ 才有） |
| 5 | BusFault | 匯流排存取錯誤（M3+ 才有） |
| 6 | UsageFault | 不正確指令、除以零等（M3+ 才有） |
| 11 | SVCall | SVC 指令（RTOS 系統呼叫） |
| 14 | PendSV | Pendable Service（RTOS Context Switch） |
| 15 | SysTick | 系統計時器中斷 |
| 16+ | IRQ0~IRQn | 外部周邊中斷 |

### Hard Fault 除錯 — 從 Stacked Registers 找到出錯位置

```c
// Hard Fault Handler — 提取 stacked PC 找到出錯的指令
void HardFault_Handler(void) {
    __asm volatile (
        "TST    LR, #4          \n"  // 檢查 bit 2: 0 = MSP, 1 = PSP
        "ITE    EQ              \n"
        "MRSEQ  R0, MSP         \n"  // EQ: 使用 MSP
        "MRSNE  R0, PSP         \n"  // NE: 使用 PSP
        "B      hard_fault_handler_c \n"
    );
}

void hard_fault_handler_c(uint32_t *stack_frame) {
    // stack_frame 指向被中斷時自動壓入的暫存器
    uint32_t r0  = stack_frame[0];
    uint32_t r1  = stack_frame[1];
    uint32_t r2  = stack_frame[2];
    uint32_t r3  = stack_frame[3];
    uint32_t r12 = stack_frame[4];
    uint32_t lr  = stack_frame[5];   // 中斷前的返回位址
    uint32_t pc  = stack_frame[6];   // ← 出錯的指令位址！
    uint32_t psr = stack_frame[7];

    // 用 JTAG 在這裡設斷點，檢查 pc 的值
    // 然後用 addr2line 或 objdump 反查原始碼行號
    // arm-none-eabi-addr2line -e firmware.elf -f 0x08001234

    while (1) { /* 停在這裡等待 Debugger */ }
}
```

### 自動壓棧機制 (Exception Stacking)

```
中斷發生時，硬體自動將以下 8 個暫存器壓入 Stack：

Stack 頂 (低位址)
    ├── R0
    ├── R1
    ├── R2
    ├── R3
    ├── R12
    ├── LR (R14)
    ├── PC (R15)    ← 出錯時的指令位址
    └── xPSR
Stack 底 (高位址)

⚠️ 如果有 FPU 且在使用中，還會額外壓入 S0-S15 + FPSCR + 保留欄位
   稱為 Extended Frame（常見增加 18 words = 72 bytes，依核心與設定確認）
```

---

## 5. AAPCS — ARM 呼叫慣例

| 規則 | 說明 |
|------|------|
| R0-R3 | 傳遞函式參數（前 4 個），R0 也用作回傳值 |
| R4-R11 | Callee-saved：被呼叫者必須保存/恢復 |
| R12 (IP) | Intra-procedure call scratch register |
| R13 (SP) | Stack Pointer，必須 8-byte aligned at function entry |
| R14 (LR) | 函式返回位址 |
| R15 (PC) | 程式計數器 |

> **面試中的實用知識**：知道 AAPCS 可以解釋「為什麼 ISR 自動壓棧只存 R0-R3, R12, LR, PC, xPSR」——
> 因為 R4-R11 是 callee-saved，如果 ISR（作為一個 C 函式）使用了它們，編譯器會自動在 ISR prologue 中保存。

---

## 面試題

### Q1：Cortex-M 中，MSP 和 PSP 有什麼差別？在 RTOS 中怎麼使用？

#### 標準答案

> 「MSP (Main Stack Pointer) 是 Reset 後的預設 SP，用於 Handler Mode（即 ISR 執行時）。
> PSP (Process Stack Pointer) 用於 Thread Mode（即 RTOS Task 執行時）。
>
> 在 RTOS 環境中：
> - 每個 Task 有自己的 PSP，指向各自的 Stack 區域
> - ISR 執行時切換到 MSP，使用獨立的 ISR Stack
> - Context Switch 時，RTOS 只需要保存當前 Task 的 PSP，然後載入下一個 Task 的 PSP
> - 這樣一個 Task 的 Stack Overflow 不會影響 ISR 的正常執行」

### Q2：發生 Hard Fault 時，你如何找到出錯的程式碼位置？

#### 標準答案

> 「從 Stacked PC 回推：
> 1. 在 Hard Fault Handler 中，先判斷中斷前用的是 MSP 還是 PSP（檢查 LR 的 bit 2）
> 2. 從對應的 SP 中讀取 stacked frame — PC 值就是出錯的指令位址
> 3. 用 `arm-none-eabi-addr2line -e firmware.elf 0x<PC值>` 反查原始碼行號
> 4. 同時檢查 CFSR (Configurable Fault Status Register) 確認 Fault 類型
>    - MMFSR: MemManage Fault 詳情
>    - BFSR: Bus Fault 詳情
>    - UFSR: Usage Fault 詳情（如除以零、未對齊存取）」

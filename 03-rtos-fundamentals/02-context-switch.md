# Context Switch 原理

> Context Switch 是 RTOS 的核心機制。理解它在 Cortex-M 上的具體實作，
> 能讓你在面試中展現對 RTOS 內部運作的深度認知。

---


## 零基礎入口

### 先備知識
stack register 概念、ISR entry/exit 基礎。

### 白話版
Context switch 是 RTOS 的「換手成本」，太頻繁會吃掉即時性。

### OpenBMC 對照
OpenBMC process switch 成本較高但由 OS 管；MCU 需你親自評估切換頻率。

### 最小練習
量測（或估算）一次 context switch 週期數，換算最大可接受切換頻率。

### 常見卡點
建立太多細碎 task，讓切換成本大於工作本身。

## 1. Context Switch 的本質

```
Task A 正在執行                    Task B 即將執行
┌──────────────┐                  ┌──────────────┐
│ R0-R12       │                  │ R0-R12       │
│ SP (PSP_A)   │  ──── 保存 ───►  │ SP (PSP_B)   │  ◄── 恢復 ──
│ LR           │     Task A      │ LR           │     Task B
│ PC           │     暫存器      │ PC           │     暫存器
│ xPSR         │     到 Stack A  │ xPSR         │     從 Stack B
│ FPU regs     │                  │ FPU regs     │
└──────────────┘                  └──────────────┘
       │                                 ▲
       └─── TCB_A.pxTopOfStack ──────────┘
                                  TCB_B.pxTopOfStack
```

---

## 2. Cortex-M 上的 Context Switch 步驟

```
觸發 Context Switch 的流程：

1. SysTick 中斷觸發（每 1ms）
   │
2. SysTick ISR 檢查：是否有更高優先級 Task 就緒？
   │ 是
3. 設定 PendSV pending bit（SCB->ICSR |= PendSV_SET）
   │
4. SysTick ISR 返回
   │
5. 所有更高優先級的 ISR 處理完畢後
   │
6. PendSV ISR 被執行（最低優先級）
   │
   ├── a. 硬體自動保存 R0-R3, R12, LR, PC, xPSR 到當前 Task 的 Stack
   │
   ├── b. PendSV ISR 手動保存 R4-R11 到當前 Task 的 Stack
   │      （如果有 FPU：還保存 S16-S31）
   │
   ├── c. 將當前 PSP 存入 TCB_A.pxTopOfStack
   │
   ├── d. 呼叫 vTaskSwitchContext()：
   │      選出下一個要執行的 Task (TCB_B)
   │
   ├── e. 從 TCB_B.pxTopOfStack 取出 PSP
   │
   ├── f. 從 Task B 的 Stack 恢復 R4-R11
   │
   └── g. PendSV ISR 返回：
          硬體自動從 Stack 恢復 R0-R3, R12, LR, PC, xPSR
          → CPU 開始執行 Task B 的程式碼
```

---

## 3. FreeRTOS PendSV Handler（簡化版）

```asm
// port.c (ARM Cortex-M4 FreeRTOS port)
PendSV_Handler:
    // 1. 取得當前 Task 的 PSP
    MRS     R0, PSP
    ISB

    // 2. 取得當前 TCB 指標
    LDR     R3, =pxCurrentTCB
    LDR     R2, [R3]

    // 3. 檢查是否需要保存 FPU context
    TST     R14, #0x10          // EXC_RETURN bit 4: 0 = FPU 正在使用中 (反直覺！), 1 = 未使用 FPU
    IT      EQ
    VSTMDBEQ R0!, {S16-S31}    // 保存 FPU 暫存器 (如果使用中)

    // 4. 保存 R4-R11 到當前 Task 的 Stack
    STMDB   R0!, {R4-R11, R14}

    // 5. 將更新後的 SP 存入 TCB
    STR     R0, [R2]            // TCB->pxTopOfStack = R0

    // 6. 選出下一個 Task
    DSB
    ISB
    BL      vTaskSwitchContext  // ← 排程器核心：選出最高優先級 Ready Task

    // 7. 取得新 Task 的 TCB
    LDR     R3, =pxCurrentTCB
    LDR     R1, [R3]
    LDR     R0, [R1]            // R0 = 新 Task 的 pxTopOfStack

    // 8. 恢復 R4-R11
    LDMIA   R0!, {R4-R11, R14}

    // 9. 恢復 FPU context（如果需要）
    TST     R14, #0x10
    IT      EQ
    VLDMIAEQ R0!, {S16-S31}

    // 10. 設定 PSP 為新 Task 的 SP
    MSR     PSP, R0
    ISB

    // 11. 返回（硬體自動恢復 R0-R3, R12, LR, PC, xPSR）
    BX      R14
```

---

## 4. Context Switch 時間開銷

| 組成 | Cycles (Cortex-M4) | 時間 @168MHz |
|------|--------------------|----|
| 硬體壓棧 (R0-R3, R12, LR, PC, xPSR) | ~12 | ~71 ns |
| 軟體保存 R4-R11 | ~10 | ~60 ns |
| vTaskSwitchContext | ~20-50 | ~120-300 ns |
| 軟體恢復 R4-R11 | ~10 | ~60 ns |
| 硬體出棧 | ~12 | ~71 ns |
| **總計** | **~64-94** | **~380-560 ns** |
| 含 FPU context | **+~40** | **+~240 ns** |

> **對比 Linux**：Linux 的 Context Switch 通常需要 1-10 μs（含 TLB flush、Cache 影響）。
> 在特定 MCU/工作負載下，RTOS context switch 可能比 Linux 輕量許多；但是否達到 μs 級回應，仍取決於 ISR 長度、臨界區、快取與匯流排壅塞等條件。

> ⚠️ 待查證：上表 cycle/ns 與 Linux 對比屬估算值，會因 CPU、編譯器、是否開啟 FPU lazy stacking 而大幅變動。
> 待補來源：實機 benchmark（同一平台、同一編譯選項）

---

## 面試題

### Q1：描述 Cortex-M 上 FreeRTOS Context Switch 的完整步驟

#### 標準答案

見上方第 2 節的完整流程，面試時重點應涵蓋：
1. SysTick 觸發 → PendSV pending
2. PendSV 設為最低優先級的原因
3. 硬體自動保存 vs 軟體手動保存的暫存器區分
4. TCB 中 `pxTopOfStack` 的角色

### Q2：為什麼 PendSV 設為最低優先級？

#### 標準答案

> 「確保 Context Switch 不會打斷任何正在處理中的中斷。
> 如果在 ISR 中間做 Context Switch，可能導致：
> 1. ISR 對應的硬體事件沒有被完整處理
> 2. ISR 中修改到一半的共享資料處於不一致狀態
>
> PendSV 只在所有更高優先級 ISR 都處理完後才執行，確保系統一致性。」

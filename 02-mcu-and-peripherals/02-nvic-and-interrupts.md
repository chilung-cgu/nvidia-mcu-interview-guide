# NVIC 與中斷處理

> NVIC (Nested Vectored Interrupt Controller) 是 Cortex-M 的中斷管理核心。
> 在 MCU 開發中，你直接管理中斷向量、優先級分組、ISR 函式 — 這是與 Linux 最大的差異之一。

---


## 零基礎入口

### 先備知識
中斷概念、priority 數字大小語意。

### 白話版
NVIC 像硬體排程員，決定誰先中斷誰、何時可搶占。

### OpenBMC 對照
OpenBMC 事件多靠 kernel/user-space queue；MCU 用 NVIC 直接處理硬體即時事件。

### 最小練習
設定兩個模擬 IRQ（高低優先權），觀察 preemption 與 latency。

### 常見卡點
priority group 設定錯誤導致預期外搶占。

## 1. 中斷向量表 (Vector Table)

```
Flash 起始位址 (0x08000000)
    ├── 0x00: Initial MSP value          ← 上電後的 Stack Pointer
    ├── 0x04: Reset_Handler address      ← Reset 向量
    ├── 0x08: NMI_Handler
    ├── 0x0C: HardFault_Handler
    ├── 0x10: MemManage_Handler
    ├── 0x14: BusFault_Handler
    ├── 0x18: UsageFault_Handler
    ├── 0x1C-0x28: Reserved
    ├── 0x2C: SVCall_Handler             ← RTOS 系統呼叫
    ├── 0x30: DebugMon_Handler
    ├── 0x34: Reserved
    ├── 0x38: PendSV_Handler             ← RTOS Context Switch
    ├── 0x3C: SysTick_Handler            ← 系統時鐘 (通常 1ms)
    ├── 0x40: IRQ0_Handler (WWDG)        ← 外部中斷開始
    ├── 0x44: IRQ1_Handler (PVD)
    ├── ...
    └── IRQn_Handler
```

**向量表在 C 語言中的定義**：

```c
// startup_stm32f4xx.c (簡化)
extern uint32_t _estack;  // Linker Script 定義的 Stack 頂端

void Reset_Handler(void);
void NMI_Handler(void)       __attribute__((weak));
void HardFault_Handler(void) __attribute__((weak));
// ... 其他 Handler 宣告 ...

// 向量表放在 Flash 的 .isr_vector section
__attribute__((section(".isr_vector")))
const uint32_t vector_table[] = {
    (uint32_t)&_estack,           // Initial SP
    (uint32_t)&Reset_Handler,     // Reset
    (uint32_t)&NMI_Handler,       // NMI
    (uint32_t)&HardFault_Handler, // Hard Fault
    // ... 其他 Handler ...
};
```

> **`__attribute__((weak))` 的意義**：如果使用者沒有自己實作這些 Handler，
> Linker 會使用預設的 weak 版本（通常是無限迴圈）。使用者只需要定義同名函式即可覆蓋。

---

## 2. 中斷狀態與生命週期

在深入探討優先級與搶佔之前，必須先理解 ARM Cortex-M NVIC 中每個中斷在硬體層級的四種狀態。這是解釋中斷嵌套 (Preemption) 與 Tail-chaining 機制的關鍵基礎。

1. **Inactive (非活動)**
   - 中斷未發生，或者 ISR 已經執行完畢且沒有新的觸發信號。
2. **Pending (擱置 / 等待中)**
   - 硬體已經觸發了中斷請求，但 CPU 尚未開始執行對應的 ISR。
   - 發生原因通常是：CPU 正在處理更高或同等優先級的中斷，或是系統當前遮罩了中斷 (例如設定了 `PRIMASK` 關閉全域中斷)。
3. **Active (執行中)**
   - CPU 正在執行該中斷的 ISR，但尚未完成 (尚未執行 Return from Exception)。
   - **關鍵考點**：即使這個 ISR 被另一個**更高優先級**的中斷搶佔而暫停執行，它在 NVIC 中的狀態**仍然保持為 Active**。
4. **Active and Pending (執行中且又有新的觸發)**
   - CPU 正在處理該中斷 (狀態為 Active) 時，同一個中斷源**又**觸發了一次新的中斷信號。
   - NVIC 會將這個新的觸發記錄下來 (Pending)。當目前的 ISR 結束並清除 Active 狀態後，NVIC 發現它仍有 Pending 狀態，便會（若無更高優先級中斷）立刻再次進入該 ISR，這也是觸發 Tail-chaining 的典型場景之一。

---

## 3. 中斷優先級機制

### 優先級分組 (Priority Grouping)

Cortex-M 會以 `__NVIC_PRIO_BITS`（常見為 3~4 bits）實作中斷優先級，
可再透過 `PRIGROUP` 切分成 preemption priority 與 sub-priority：

```
┌─────────────────────────────────────┐
│  優先級欄位 (8 bits, 但僅高位 N bits 有效)  │
│                                       │
│  ┌──────────────┬──────────────┐    │
│  │ Preemption   │ Sub-priority │    │
│  │ Priority     │              │    │
│  │ (搶佔優先級)  │ (子優先級)    │    │
│  └──────────────┴──────────────┘    │
│                                       │
│  NVIC_PriorityGroupConfig 設定分割位置  │
│                                       │
│  PRIGROUP 決定切割方式                  │
│  （實際可用組合取決於 __NVIC_PRIO_BITS） │
└─────────────────────────────────────┘

⚠️ 數值越小 = 優先級越高！
   Priority 0 是最高優先級
   Priority 15 是最低優先級（假設 4-bit 實作）
```

### 搶佔規則

| 情境 | 行為 |
|------|------|
| 高搶佔優先級中斷打斷低搶佔優先級 ISR | **可以**搶佔（中斷嵌套） |
| 同搶佔優先級但不同子優先級 | **不能**搶佔，但子優先級決定同時 pending 時誰先執行 |
| 低搶佔優先級中斷打斷高搶佔優先級 ISR | **不可能** |

---

## 4. ISR 設計最佳實踐

### 黃金法則：ISR 越短越好

```c
// ❌ 錯誤：在 ISR 中做太多事
void USART1_IRQHandler(void) {
    uint8_t data = USART1->DR;
    parse_packet(data);           // ← 複雜解析邏輯
    update_database(data);        // ← 可能需要 Mutex
    printf("Got: %d\n", data);    // ← 致命！Blocking + 大量 Stack
    send_response();              // ← 可能觸發另一個中斷
}

// ✅ 正確：ISR 只做最小工作，其餘交給 Task
void USART1_IRQHandler(void) {
    uint8_t data = USART1->DR;            // 1. 讀取硬體（清除中斷旗標）
    ring_buf_push(&uart_rx_buf, data);     // 2. 放入 Ring Buffer
    
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    vTaskNotifyGiveFromISR(uart_task_handle, &xHigherPriorityTaskWoken);  // 3. 通知 Task
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);  // 4. 可能觸發 Context Switch
}
```

### ISR 中的禁忌清單

| 禁忌 | 原因 |
|------|------|
| `printf` / `sprintf` | Blocking、使用大量 Stack、可能內部有 mutex |
| `malloc` / `free` | 不確定執行時間、可能造成死結 |
| 浮點運算（無 Lazy Stacking） | 需要額外保存/恢復 FPU 暫存器 |
| Blocking API（如 `vTaskDelay`） | ISR 不是 Task，不能被排程 |
| 存取未保護的共享資料 | 需要 volatile + 必要時 atomic operation |
| 長時間迴圈 | 阻塞其他低優先級中斷 |

### FreeRTOS 的 ISR-safe API

| 普通 API | ISR 版本 | 差異 |
|----------|----------|------|
| `xQueueSend()` | `xQueueSendFromISR()` | ISR 版本不會 block |
| `xSemaphoreGive()` | `xSemaphoreGiveFromISR()` | ISR 版本不可 block，並透過 woken 旗標回報是否需切換 |
| `xTaskNotifyGive()` | `vTaskNotifyGiveFromISR()` | ISR 版本多一個 woken 參數 |

> **為什麼需要 ISR-safe 版本？** 普通版本可能會 block 或走 Task context 的路徑；
> ISR-safe API 保證不會 block，並以 `xHigherPriorityTaskWoken` / `portYIELD_FROM_ISR()`  
> 在 ISR 結尾安全地要求 context switch。

---

## 5. 中斷延遲 (Interrupt Latency)

```
中斷發生                ISR 開始執行
    │                       │
    ├── 硬體壓棧 (12 cycles) ─┤
    ├── 取得向量 (若 Flash wait state) ─┤
    ├── Pipeline flush ────────┤
    │                       │
    ◄───── Interrupt Latency ─────►
    
Cortex-M3/M4: 常見最短約 12 cycles（zero wait state）
Cortex-M0:    常見最短約 15~16 cycles（依實作）
```

> ⚠️ 待查證：實際 interrupt latency 受 Flash wait states、匯流排仲裁、FPU lazy stacking、
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
> 以及廠商實作影響。建議查閱 ARM TRM（關鍵字：`exception entry latency`, `tail-chaining`）
> 與目標 MCU reference manual 的 NVIC/SCB 章節。

### Tail-Chaining 優化

```
如果 ISR_A 執行完成時 ISR_B 已經 pending：

沒有 Tail-Chaining:
  ISR_A → 恢復暫存器 → 壓棧 → ISR_B  (浪費 ~24 cycles)

有 Tail-Chaining (Cortex-M 自動支援):
  ISR_A → 直接跳到 ISR_B  (只需 6 cycles)

好處：連續中斷處理時大幅減少延遲
```

---

## 面試題

### Q1：解釋 Cortex-M 的中斷優先級機制。數值越小代表什麼？

#### 標準答案

> 「數值越小 = 優先級越高。Priority 0 是最高的搶佔優先級。
> 優先級欄位可以分成 Preemption Priority 和 Sub-priority：
> - Preemption Priority 不同時，高的可以搶佔低的（中斷嵌套）
> - Preemption Priority 相同時，Sub-priority 決定同時 pending 時的執行順序，但不能搶佔
>
> 在 FreeRTOS 中，`configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY` 定義了
> 可以安全呼叫 FreeRTOS ISR-safe API 的最低優先級（數值最大值）。
> 優先級高於此值的中斷不能使用 FreeRTOS API，但它們的延遲更低。」

### Q2：為什麼 ISR 中不能呼叫 `xSemaphoreTake()`？

#### 標準答案

> 「`xSemaphoreTake()` 在 Semaphore 不可用時會 block 當前呼叫者。
> 但 ISR 不是 Task — 它沒有 TCB (Task Control Block)，不能被排程器暫停和恢復。
> 如果在 ISR 中 block，整個系統會卡死（因為沒有人能恢復 ISR 的執行）。
>
> 正確做法是使用 `xSemaphoreTakeFromISR()`，它不會 block — 如果 Semaphore 不可用，
> 它直接回傳 `pdFAIL`，讓 ISR 可以繼續執行。」

### Q3：設計一個 UART 接收的中斷處理架構

#### 標準答案

```
                  ISR                          Task
                   │                            │
  UART DR ──► 讀取一個 byte ──► Ring Buffer ──► 讀取 Ring Buffer
              清除中斷旗標      (Producer)      解析完整封包
              通知 Task                         處理業務邏輯
              (xTaskNotifyGiveFromISR)          回應
                   │                            │
         < 1μs 完成               可以花 ms 級處理
```

> 「這就是 Deferred Processing 模式（也叫 Bottom-Half / Top-Half）：
> ISR 是 Top-Half，只做最小的硬體操作；Task 是 Bottom-Half，做所有複雜的處理。
> 這個模式在 Linux Kernel 中也有——Linux 的 Softirq / Tasklet / Workqueue 就是同樣的思路。」

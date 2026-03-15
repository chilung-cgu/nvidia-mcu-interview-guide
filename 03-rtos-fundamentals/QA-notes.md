# Module 03：綜合面試題 — RTOS 實戰與系統設計

> 以下題目涵蓋 FreeRTOS API 實戰、RTOS 系統設計、以及 RTOS 與 Linux 的對比分析。

---


## 零基礎入口

### 先備知識
完成至少一個 RTOS 小專題或範例。

### 白話版
面試追問會看你是否能把排程、同步、錯誤處理串成完整故事。

### OpenBMC 對照
可用 OpenBMC incident 轉譯成 RTOS 語境：哪個 task、哪個 lock、哪個 deadline。

### 最小練習
針對「系統偶發卡頓」題，給出最小可重現與量測計畫。

### 常見卡點
只講 API 名稱，不講觀測指標（latency/jitter/queue depth）。

## Q1：設計一個 FreeRTOS 系統，處理以下需求

**情境**：你的 MCU 需要：
1. 每 100ms 讀取溫度 Sensor（I2C）
2. 接收 BMC 的 MCTP 命令（I2C Slave 中斷觸發）
3. 每 1 秒餵 Watchdog
4. 處理 Sensor 異常時的告警

**請規劃 Task 架構、優先級、IPC 機制。**

### 標準答案

```
┌─────────────────────────────────────────────────────┐
│                     FreeRTOS                         │
│                                                       │
│  ┌─────────────────┐  Priority: 4 (最高)             │
│  │  WDT Task        │  - 每 1 秒餵 Watchdog           │
│  │                  │  - 監控其他 Task 是否存活        │
│  └─────────────────┘  (vTaskDelayUntil, 1000ms)      │
│                                                       │
│  ┌─────────────────┐  Priority: 3                     │
│  │  Alert Task      │  - 等待 Queue 中的告警訊息       │
│  │                  │  - 透過 PLDM 通知 BMC            │
│  └─────────────────┘  (xQueueReceive, Block)          │
│                                                       │
│  ┌─────────────────┐  Priority: 2                     │
│  │  MCTP Task       │  - 等待 Binary Semaphore         │
│  │                  │  - 解析 MCTP/PLDM 封包           │
│  │                  │  - 派發命令 + 回應               │
│  └─────────────────┘  (Sem from I2C Slave ISR)        │
│                                                       │
│  ┌─────────────────┐  Priority: 1                     │
│  │  Sensor Task     │  - 每 100ms 讀取 I2C Sensor     │
│  │                  │  - 更新 Sensor DB (Mutex 保護)  │
│  │                  │  - 超閾值 → 發送 Alert Queue    │
│  └─────────────────┘  (vTaskDelayUntil, 100ms)        │
│                                                       │
│  ┌─────────────────┐  Priority: 0 (Idle)              │
│  │  Idle Task       │  - WFI (低功耗)                 │
│  │  (自動建立)       │  - CPU 使用率統計               │
│  └─────────────────┘                                  │
│                                                       │
│  IPC 機制：                                           │
│  - sensor_db_mutex: 保護 Sensor 資料庫                │
│  - mctp_rx_sem: I2C Slave ISR → MCTP Task 通知        │
│  - alert_queue: Sensor Task → Alert Task 告警訊息     │
└─────────────────────────────────────────────────────┘
```

**設計決策說明**：

| 決策 | 選擇 | 理由 |
|------|------|------|
| WDT Task 最高優先級 | Priority 4 | 確保即使其他 Task 卡住，WDT 仍能餵狗 |
| MCTP Task 用 Semaphore 觸發 | Binary Sem | ISR 不能用 Mutex，Sem 是 ISR→Task 通知的標準做法 |
| Sensor DB 用 Mutex 保護 | Mutex (非 Sem) | 需要 Priority Inheritance，因為 MCTP Task（高優先級）也需要讀 |
| Alert 用 Queue 傳遞 | Queue | 可能同時有多個告警，Queue 提供緩衝 |

---

## Q2：`xTaskNotify` vs `xSemaphoreGive` — 什麼時候用哪個？

### 標準答案

> 「Task Notification 是 FreeRTOS v8.2 引入的輕量級 IPC，直接操作 TCB 中的通知值。
>
> | 特性 | Task Notification | Binary Semaphore |
> |------|-------------------|-----------------|
> | 記憶體 | 0 bytes（內嵌在 TCB） | ~80 bytes（獨立物件） |
> | 速度 | 快 45% | 標準 |
> | 一對一 | 只能通知特定 Task | 任何 Task 都可以 Take |
> | 多對一 | **可能丟失通知**（如果 Task 還沒 Take 就被再次 Give） | Queue 有緩衝 |
> | 適用場景 | ISR→單一 Task 的簡單通知 | 需要多對一或通用場景 |
>
> 在 NVIDIA MCU 這種 RAM 緊張的環境中，如果是 1:1 的 ISR→Task 通知，
> 優先使用 Task Notification 節省 RAM。」

---

## Q3：FreeRTOS 和 Zephyr 有什麼差別？

### 面試官的意圖

NVIDIA JD 同時提到了 FreeRTOS 和 Zephyr，測試你對兩者的整體認知。

### 標準答案

| 特性 | FreeRTOS | Zephyr |
|------|----------|--------|
| **授權** | MIT | Apache 2.0 |
| **核心大小** | 極小（~10KB Flash） | 較大（~50KB+ Flash） |
| **生態** | AWS IoT 整合 | Linux Foundation 維護 |
| **驅動框架** | 無標準 HAL | Device Tree + 標準驅動模型 |
| **網路** | 需外掛（FreeRTOS+TCP） | 原生支援（Networking Stack） |
| **建置系統** | Makefile / CMake | **CMake + Kconfig + West** |
| **Shell / Log** | 自行實作 | 原生 Shell + 結構化 Logging |
| **安全認證** | 有 SAFERTOS（商用版） | PSA Certified |
| **學習曲線** | 低（API 簡單） | 高（類 Linux 架構） |

> 「FreeRTOS 更輕量、API 更簡單，適合資源極度受限的 MCU。
> Zephyr 更像『小型 Linux』——有 Device Tree、Kconfig、驅動模型。
> NVIDIA 可能在不同產品線上混用兩者：簡單的 ERoT 用 FreeRTOS，
> 複雜的管理 MCU 用 Zephyr。」

---

## Q4：你會怎麼實作一個 Software Timer？（不用 FreeRTOS 原生 Timer）

### 標準答案

```c
// 簡單的 Software Timer 實作（MCU 常見考題）

#define MAX_TIMERS  8

typedef void (*timer_callback_t)(void *param);

typedef struct {
    bool            active;
    uint32_t        period_ms;
    uint32_t        remaining_ms;
    bool            auto_reload;
    timer_callback_t callback;
    void            *param;
} soft_timer_t;

static soft_timer_t timers[MAX_TIMERS];

// 在 SysTick ISR 中每 1ms 呼叫一次
void soft_timer_tick(void) {
    for (int i = 0; i < MAX_TIMERS; i++) {
        if (!timers[i].active) continue;

        if (timers[i].remaining_ms > 0) {
            timers[i].remaining_ms--;
        }

        if (timers[i].remaining_ms == 0) {
            // ⚠️ 注意：callback 在 ISR context 中執行
            // 應該只做最小動作（設 flag、Give Semaphore）
            timers[i].callback(timers[i].param);

            if (timers[i].auto_reload) {
                timers[i].remaining_ms = timers[i].period_ms;
            } else {
                timers[i].active = false;
            }
        }
    }
}
```

> 「FreeRTOS 的 `xTimerCreate` 其實是透過一個專用的 Timer Service Task（也叫 Timer Daemon）
> 來執行 callback 的，所以 callback 跑在 Task context，不是 ISR context。
> 但自行實作的 Software Timer 通常在 SysTick ISR 中 tick，callback 就在 ISR 中。」

---

## Q5：解釋 FreeRTOS 中 `configTOTAL_HEAP_SIZE` 和 `configMINIMAL_STACK_SIZE` 的意義

### 標準答案

> 「`configTOTAL_HEAP_SIZE`：FreeRTOS 用於動態配置的總 Heap 大小。
> `xTaskCreate`、`xQueueCreate`、`xSemaphoreCreate` 都會從這個 Heap 中配置記憶體。
> 如果設太小，Task 建立會失敗；設太大，浪費 SRAM。
>
> 計算方式：
> - 每個 Task：TCB (~300 bytes) + Stack (自定義大小)
> - 每個 Queue：Header (~80 bytes) + Item Size × Item Count
> - 每個 Mutex/Semaphore：~80 bytes
> - 加上 20% 安全餘量
>
> `configMINIMAL_STACK_SIZE`：Idle Task 的 Stack 大小（單位：words）。
> 也常被用作其他簡單 Task 的 Stack 大小參考值。
> Cortex-M4 上通常設為 128 words (512 bytes)。」

---

## 面試準備 Checklist

- [ ] 能畫出 FreeRTOS Task 狀態機（Ready / Running / Blocked / Suspended）
- [ ] 能解釋 Preemptive vs Cooperative Scheduling 的差異及適用場景
- [ ] 能描述 Context Switch 的完整步驟（含 PendSV 的角色）
- [ ] 能清楚區分 Mutex vs Binary Semaphore（所有權、Priority Inheritance）
- [ ] 能畫出 Priority Inversion 的時序圖並解釋 Priority Inheritance 的修正
- [ ] 能說出 Deadlock 四大必要條件及至少兩種預防策略
- [ ] 能設計一個包含 4~5 個 Task 的 RTOS 系統架構

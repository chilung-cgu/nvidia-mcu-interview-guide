# Task 排程機制

> RTOS 的核心就是排程器 (Scheduler)。理解排程機制是回答所有 RTOS 面試題的基礎。

---


## 零基礎入口

### 先備知識
task/thread 概念、priority 基本觀念。

### 白話版
排程不只是輪流跑，而是讓關鍵任務在定義的期限內『有機會可預測地』完成。

### OpenBMC 對照
對照 OpenBMC service startup ordering：都是在安排「誰先做、誰可等待」。

### 最小練習
設計 3 個 task（sensor、comm、logger），給出 priority 與週期。

### 常見卡點
只看平均 CPU 使用率，不看 deadline miss。

## 1. Preemptive vs Cooperative Scheduling

| 特性 | Preemptive (搶佔式) | Cooperative (協同式) |
|------|---------------------|---------------------|
| **切換時機** | 排程器隨時可以搶佔正在執行的 Task | Task 主動讓出 CPU（`taskYIELD`） |
| **高優先級 Task** | 立即搶佔低優先級 Task 執行 | 必須等待當前 Task 讓出才能執行 |
| **即時性** | 高（高優先級 Task 的延遲可預測） | 低（取決於每個 Task 是否「配合」） |
| **Race Condition 風險** | 高（隨時可能被搶佔） | 低（只在明確讓出點才切換） |
| **實作複雜度** | 高（需要 Timer 中斷驅動排程） | 低 |
| **FreeRTOS 預設** | **Preemptive** (`configUSE_PREEMPTION = 1`) | 可選 |

> **NVIDIA 面試答題**：「FreeRTOS 預設使用 Priority-based Preemptive Scheduling。
> 同優先級的 Task 之間使用 Time Slicing（Round-Robin），每個 Tick 輪流執行。
> 這是常見的 Real-time 系統做法；在負載可控、臨界區設計合理時，可讓高優先級 Task 的 Response Time 較可預測。」

---

## 2. FreeRTOS Task 狀態機

```
                    xTaskCreate()
                         │
                         ▼
                    ┌─────────┐
                    │  Ready  │◄──────────────────────┐
                    │ (就緒)   │                       │
                    └────┬────┘                       │
                         │ Scheduler 選中              │
                         │ (最高優先級)                 │
                         ▼                             │
                    ┌─────────┐    vTaskDelay()    ┌───┴─────┐
                    │ Running │──────────────────►│ Blocked │
                    │ (執行中) │    xQueueReceive() │ (阻塞)   │
                    │         │    xSemaphoreTake() │         │
                    └────┬────┘                    └───┬─────┘
                         │                             │
                         │ 被更高優先級                  │ Delay 到期 /
                         │ Task 搶佔                    │ Semaphore 可用 /
                         │                             │ Queue 有資料
                         ▼                             │
                    ┌─────────┐                       │
                    │  Ready  │◄──────────────────────┘
                    └─────────┘

    vTaskSuspend()        │        vTaskResume()
         │                ▼             │
         │           ┌─────────┐        │
         └──────────►│Suspended│────────┘
                     │ (暫停)   │
                     └─────────┘
```

### 各狀態說明

| 狀態 | 說明 | 進入條件 |
|------|------|----------|
| **Ready** | 可以執行但正在等待 CPU | 剛建立、從 Blocked 恢復、被搶佔 |
| **Running** | 正在 CPU 上執行 | Scheduler 選中（Ready 中最高優先級） |
| **Blocked** | 等待某個事件（有超時限制） | `vTaskDelay`、`xQueueReceive`、`xSemaphoreTake` |
| **Suspended** | 被無限期暫停（不會被 Scheduler 考慮） | `vTaskSuspend()`，一般由 `vTaskResume()` 或 `xTaskResumeFromISR()` 恢復 |

---

## 3. Task 優先級與 Idle Task

```c
// FreeRTOS 優先級：數值越大 = 優先級越高
// ⚠️ 注意：這與 NVIC 的優先級相反！（NVIC 數值越小 = 越高）

#define PRIORITY_IDLE       0   // 最低（系統 Idle Task）
#define PRIORITY_LOW        1
#define PRIORITY_SENSOR     2   // Sensor 輪詢
#define PRIORITY_COMM       3   // 通訊處理 (MCTP/PLDM)
#define PRIORITY_MONITOR    4   // 系統監控 (Watchdog)
#define PRIORITY_CRITICAL   5   // 安全關鍵 (Secure Boot 驗證)

// Idle Task 是 FreeRTOS 自動建立的最低優先級 Task
// 它在沒有其他 Task 可執行時運行
// 常見用途：
// 1. 餵 Watchdog（確保系統沒有卡死）
// 2. 進入低功耗模式（WFI 指令）
// 3. 統計 CPU 使用率（計算 Idle Task 佔比）
void vApplicationIdleHook(void) {
    // 當 Idle Task 執行時會呼叫此 Hook
    __WFI();  // Wait For Interrupt — CPU 進入 Sleep 直到下一個中斷
}
```

---

## 4. Task 建立與 Stack 配置

```c
// FreeRTOS Task 建立
TaskHandle_t sensor_task_handle;

BaseType_t ret = xTaskCreate(
    sensor_task_func,           // Task 函式指標
    "SensorTask",               // Task 名稱（除錯用）
    256,                        // Stack 大小（單位：words，這裡是 256 × 4 = 1024 bytes）
    NULL,                       // 傳入 Task 的參數
    PRIORITY_SENSOR,            // 優先級
    &sensor_task_handle         // Task Handle（用於後續控制）
);

if (ret != pdPASS) {
    // Task 建立失敗 — 通常是記憶體不足
    error_handler();
}

// Task 函式的標準格式
void sensor_task_func(void *param) {
    // 初始化（只執行一次）
    sensor_init();

    // 常見寫法是無限迴圈（多數情境不建議直接 return）
    for (;;) {
        int32_t temp = read_temperature();
        update_sensor_db(temp);
        vTaskDelay(pdMS_TO_TICKS(100));  // 每 100ms 執行一次
    }

    // ⚠️ 不應該走到這裡。如果 Task 需要結束，用 vTaskDelete(NULL)
}
```

---

## 面試題

### Q1：FreeRTOS 中 `vTaskDelay(100)` 和 `vTaskDelayUntil()` 有什麼差別？

#### 標準答案

> 「`vTaskDelay(100)` 是從 **呼叫時刻** 開始計算 100 ticks。如果 Task 的處理邏輯花了 20 ticks，
> 實際週期是 20 + 100 = 120 ticks，週期不穩定。
>
> `vTaskDelayUntil(&xLastWakeTime, 100)` 是從 **上次喚醒時刻** 開始計算 100 ticks。
> 不管 Task 處理花了多久（只要 < 100 ticks），週期都是精確的 100 ticks。
>
> 在 MCU 上做 Sensor 定期輪詢時，應該用 `vTaskDelayUntil` 確保取樣間隔穩定。」

### Q2：Preemptive Scheduling 下，兩個同優先級的 Task 會怎麼排程？

#### 標準答案

> 「FreeRTOS 在 `configUSE_TIME_SLICING = 1`（預設）時，同優先級的 Ready Task 會
> 以 **Round-Robin** 方式輪流執行，每個 Tick 中斷切換一次。
>
> 如果禁用 Time Slicing，正在 Running 的 Task 會一直執行到它自己 block 或 yield，
> 同優先級的其他 Task 才有機會執行。」

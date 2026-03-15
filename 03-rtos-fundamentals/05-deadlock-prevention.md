# Deadlock 預防與分析

> Deadlock 是多 Task 系統中最難除錯的問題之一。
> 在 MCU 的 RTOS 環境中，Deadlock 可能讓系統長時間無進展；若缺少復原機制，常見做法是依賴 Watchdog Reset。

---


## 零基礎入口

### 先備知識
知道 deadlock 四條件、鎖順序概念。

### 白話版
預防 deadlock 最有效做法是設計期限制資源取得順序，不是事後抓 log。

### OpenBMC 對照
OpenBMC 跨 service 互鎖也有同型問題；RTOS 只是更容易在現場直接當機。

### 最小練習
定義兩把鎖的全域順序規範，改寫一段可能死鎖的流程。

### 常見卡點
缺少 timeout 與 rollback 路徑。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. Deadlock 定義

```
Deadlock：兩個或多個 Task 互相等待對方釋放資源，
導致相關 Task 在當前條件下持續等待，系統無法前進。
```

### 經典情境：兩個 Task，兩個 Mutex

```c
// Task A                           Task B
xSemaphoreTake(mutex_1, MAX);       xSemaphoreTake(mutex_2, MAX);
// ... 做一些事 ...                  // ... 做一些事 ...
xSemaphoreTake(mutex_2, MAX); ←→    xSemaphoreTake(mutex_1, MAX);
//        ↑                                   ↑
//  等待 Task B 釋放 mutex_2           等待 Task A 釋放 mutex_1
//  但 Task B 在等 mutex_1             但 Task A 在等 mutex_2
//        → DEADLOCK!
```

---

## 2. Deadlock 的四大必要條件 (Coffman Conditions)

| 條件 | 說明 | MCU 情境範例 |
|------|------|-------------|
| **Mutual Exclusion** | 資源一次只能被一個 Task 使用 | Mutex 保護的 I2C Bus |
| **Hold and Wait** | Task 持有資源的同時還在等待其他資源 | 持有 mutex_1 又 Take mutex_2 |
| **No Preemption** | 資源不能被強制奪走，只能自願釋放 | Mutex 只能由持有者 Give |
| **Circular Wait** | 形成循環等待鏈 | A 等 B，B 等 A |

> **面試關鍵**：「打破任何一個條件就能防止 Deadlock。」

---

## 3. Deadlock 預防策略

### 策略一：打破 Circular Wait — Lock Ordering

```c
// 規定所有 Task 必須按照相同的順序取得 Mutex
// 例：規範一律先取 mutex_1，再取 mutex_2

// Task A（正確）
xSemaphoreTake(mutex_1, MAX);
xSemaphoreTake(mutex_2, MAX);
// ... 操作 ...
xSemaphoreGive(mutex_2);
xSemaphoreGive(mutex_1);

// Task B（正確 — 相同順序）
xSemaphoreTake(mutex_1, MAX);
xSemaphoreTake(mutex_2, MAX);
// ... 操作 ...
xSemaphoreGive(mutex_2);
xSemaphoreGive(mutex_1);

// → 在所有路徑都遵守規範時，可大幅降低 Circular Wait 風險
```

> **最實用的防止方法**：在整個系統中定義一個全域的 Mutex 取得順序（Lock Hierarchy），
> 所有 Task 都應遵守，並搭配 code review / 靜態檢查。

### 策略二：打破 Hold and Wait — 超時機制

```c
// 使用 Timeout 而非無限等待
if (xSemaphoreTake(mutex_2, pdMS_TO_TICKS(100)) != pdTRUE) {
    // 100ms 內沒取到 → 釋放已持有的 mutex_1，稍後重試
    xSemaphoreGive(mutex_1);
    vTaskDelay(pdMS_TO_TICKS(10));  // Back-off
    continue;  // 重新嘗試
}
```

### 策略三：打破 Hold and Wait — 一次取得所有資源

```c
// 用一個「管理 Mutex」保護取得多個資源的操作
xSemaphoreTake(resource_manager_mutex, MAX);
xSemaphoreTake(mutex_1, MAX);   // 先取得第一把鎖，再嘗試第二把鎖
xSemaphoreTake(mutex_2, MAX);
xSemaphoreGive(resource_manager_mutex);

// ... 操作 ...

xSemaphoreGive(mutex_2);
xSemaphoreGive(mutex_1);
```

### 策略四：減少 Mutex 的使用

```c
// 很多時候可以用 Queue 替代 Mutex
// 把共享資源的操作集中到一個 Task 中，其他 Task 透過 Queue 發送請求

void resource_manager_task(void *param) {
    request_t req;
    for (;;) {
        xQueueReceive(request_queue, &req, portMAX_DELAY);
        // 單一 Task 擁有資源，不需要 Mutex
        process_request(&req);
    }
}
// → 不存在多個 Task 競爭同一資源的情況
// → 可從架構上降低 Deadlock 風險（仍需驗證例外路徑）
```

---

## 4. Deadlock 偵測

在 MCU 上，Deadlock 的症狀通常是 **系統掛死** 或 **Watchdog Reset**。

### FreeRTOS 除錯方式

```c
// 1. 使用 vTaskList() 列出所有 Task 的狀態
// 如果看到多個 Task 都在 Blocked 且 Block 時間是 MAX_DELAY → 可能是 Deadlock
char task_list[512];
vTaskList(task_list);
// 透過 UART 或 SWO 輸出 task_list

// 2. 使用 Mutex 的超時版本（而非 portMAX_DELAY）
// 超時後記錄 Log，幫助定位問題
if (xSemaphoreTake(mutex, pdMS_TO_TICKS(5000)) != pdTRUE) {
    // 5 秒還沒取到 Mutex → 可能是 Deadlock
    log_error("Potential deadlock on mutex_%s", mutex_name);
    // 可以選擇：
    // a. 列出所有 Task 狀態
    // b. 觸發 Watchdog Reset
    // c. 記錄診斷資訊到 Non-volatile 記憶體
}
```

---

## 面試題

### Q1：Deadlock 的四大必要條件是什麼？如何預防？

#### 標準答案

> 「Coffman 提出四個必要條件：
> 1. **Mutual Exclusion**：資源不可共享
> 2. **Hold and Wait**：持有資源同時等待其他資源
> 3. **No Preemption**：不可強制奪走資源
> 4. **Circular Wait**：形成循環等待鏈
>
> 只要打破任一條件就能防止 Deadlock。在 RTOS 實務中最常用的方法是
> **Lock Ordering（打破 Circular Wait）**：定義全域的 Mutex 取得順序，所有 Task 遵守。」

### Q2：你的 MCU 系統突然掛死，Watchdog 不斷 Reset，你怎麼判斷是不是 Deadlock？

#### 標準答案

> 「排查步驟：
> 1. **在 Watchdog Reset 前 dump Task 狀態**：在 WDT ISR 中呼叫 `vTaskList()`，
>    透過 UART 或寫入 Backup SRAM 記錄所有 Task 的狀態。
> 2. **檢查 Blocked Task 的等待目標**：如果發現兩個以上 Task 互相等待對方的 Mutex，
>    就是 Deadlock。
> 3. **加入 Mutex 超時**：將所有 `portMAX_DELAY` 改為有限超時，超時後記錄 Log。
> 4. **審查 Mutex 取得順序**：檢查是否有 Task 違反 Lock Ordering。
> 5. **考慮用 Queue 替代 Mutex**：將共享資源集中管理，從架構上消除 Deadlock 風險。」

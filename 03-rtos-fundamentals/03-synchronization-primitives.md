# 同步原語 — Mutex, Semaphore, Spinlock, Queue

> 這是 RTOS 面試的 **必考題**。面試官會問「Mutex 和 Semaphore 有什麼差別」，
> 你的回答深度直接決定面試結果。

---


## 零基礎入口

### 先備知識
race condition、critical section 概念。

### 白話版
mutex/semaphore/queue 各有場景，重點是限制共享狀態的同時不把系統鎖死。

### OpenBMC 對照
OpenBMC 多執行緒 daemon 也會用 lock；RTOS 差別在錯誤更快變成即時故障。

### 最小練習
把同一需求各用 mutex 與 queue 實作一次，比較可維護性。

### 常見卡點
ISR 裡誤用會阻塞的 primitive。

## 1. 完整比較表

| 特性 | Mutex | Binary Semaphore | Counting Semaphore | Spinlock | Queue |
|------|-------|------------------|--------------------|----|-------|
| **用途** | 互斥（保護共享資源） | 同步（通知事件） | 資源計數 | 極短期互斥 | Task 間資料傳遞 |
| **所有權** | **有**（誰 Take 誰 Give） | **無** | **無** | **無** | 不適用 |
| **Priority Inheritance** | **支援** | **不支援** | **不支援** | 不適用 | 不適用 |
| **可在 ISR 中使用** | **不可** | **可**（Give only） | **可**（Give only） | **可** | **可**（FromISR） |
| **初始值** | 1（可用） | 0（不可用） | N（資源數量） | 不適用 | 空 |
| **遞迴持有** | Recursive Mutex 可以 | 不可 | 不適用 | 不適用 | 不適用 |

---

## 2. Mutex — 互斥鎖

```c
// Mutex 用於保護共享資源，確保同一時間只有一個 Task 存取
SemaphoreHandle_t db_mutex = xSemaphoreCreateMutex();

void task_a(void *param) {
    for (;;) {
        // 嘗試取得 Mutex（等待最多 100ms）
        if (xSemaphoreTake(db_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            // ===== Critical Section 開始 =====
            update_sensor_database(new_value);
            // ===== Critical Section 結束 =====
            xSemaphoreGive(db_mutex);   // ← 必須由同一個 Task 釋放
        } else {
            // 超時 — Mutex 被其他 Task 持有超過 100ms
            handle_timeout();
        }
    }
}
```

### Mutex 的關鍵特性：所有權

> 「Mutex 有 **所有權 (Ownership)** 概念：只有 Take 的 Task 才能 Give。
> 這個特性讓 Mutex 可以實作 **Priority Inheritance**（詳見下一篇）。
> 如果 Task A 持有 Mutex，Task B 不能 Give 它 — 這防止了誤用。」

---

## 3. Semaphore — 信號量

### Binary Semaphore（事件通知）

```c
// Binary Semaphore 用於 ISR → Task 的事件通知
SemaphoreHandle_t uart_sem = xSemaphoreCreateBinary();

void UART_IRQHandler(void) {
    uint8_t data = UART->DR;
    ring_buf_push(&rx_buf, data);

    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(uart_sem, &woken);  // ← ISR 中 Give
    portYIELD_FROM_ISR(woken);
}

void uart_task(void *param) {
    for (;;) {
        // 等待 ISR 通知（無限等待）
        xSemaphoreTake(uart_sem, portMAX_DELAY);  // ← Task 中 Take
        process_uart_data(&rx_buf);
    }
}
```

### Counting Semaphore（資源計數）

```c
// 例：DMA Channel Pool，共有 4 個可用
SemaphoreHandle_t dma_sem = xSemaphoreCreateCounting(4, 4);
//                                                    ^  ^
//                                              最大值  初始值

void transfer_data(void) {
    if (xSemaphoreTake(dma_sem, pdMS_TO_TICKS(50)) == pdTRUE) {
        // 取得一個 DMA Channel
        int ch = allocate_dma_channel();
        start_dma_transfer(ch, src, dst, len);
        // DMA 完成後的 callback 中 Give 回來
    }
}

void dma_complete_callback(int ch) {
    release_dma_channel(ch);
    xSemaphoreGive(dma_sem);   // 歸還資源
}
```

---

## 4. Spinlock — 忙等鎖

```c
// Spinlock 在 MCU 上通常用 Disable/Enable Interrupt 實作
// 只適合極短期的 Critical Section（幾條指令）

// FreeRTOS 的 Critical Section 就是 Spinlock 的概念
taskENTER_CRITICAL();    // 關閉中斷（PRIMASK = 1）
// ===== 極短的操作（< 1μs）=====
shared_counter++;
// ==================================
taskEXIT_CRITICAL();     // 恢復中斷

// ⚠️ 注意：關中斷會影響所有中斷的回應時間
// 如果 Critical Section 太長，可能導致中斷丟失
// 一般規則：Critical Section 不超過幾 μs
```

### Critical Section vs Mutex 的選擇

| 場景 | 適合 | 原因 |
|------|------|------|
| 保護 1-2 行簡單操作 | `taskENTER_CRITICAL` | 開銷最小（只需設一個 bit） |
| ISR 和 Task 共享的變數 | `taskENTER_CRITICAL` | Mutex 不能在 ISR 中 Take |
| 保護複雜操作（I2C 讀寫） | Mutex | Critical Section 太長會影響中斷 |
| 保護可能需要等待的操作 | Mutex | Critical Section 不能等待 |

---

## 5. Queue — 任務間資料傳遞

```c
// Queue 是 FreeRTOS 中最通用的 IPC 機制
// 它是 Thread-safe 的 FIFO，支援 Block/Timeout

QueueHandle_t cmd_queue = xQueueCreate(10, sizeof(command_t));

// 生產者（可以是 ISR 或 Task）
void send_command(command_t *cmd) {
    if (xQueueSend(cmd_queue, cmd, pdMS_TO_TICKS(10)) != pdPASS) {
        // Queue 已滿，命令丟棄
    }
}

// 消費者 Task
void cmd_handler_task(void *param) {
    command_t cmd;
    for (;;) {
        if (xQueueReceive(cmd_queue, &cmd, portMAX_DELAY) == pdPASS) {
            dispatch_command(&cmd);
        }
    }
}
```

> **Queue vs 共享變數 + Mutex**：Queue 在發送時會 **複製資料** 到 Queue 內部 buffer，
> 所以不存在 Race Condition。缺點是複製有額外的時間和記憶體開銷。
> 對於大型資料（如 MCTP 封包），通常傳遞 **指標** 而非完整資料。

---

## 面試題

### Q1：Mutex 和 Binary Semaphore 有什麼差別？（幾乎必考）

#### 標準答案

> 「雖然兩者都是二元狀態（可用/不可用），但有三個關鍵差異：
>
> 1. **所有權 (Ownership)**：Mutex 有所有權——只有 Take 的 Task 才能 Give。
>    Binary Semaphore 沒有所有權——任何 Task 或 ISR 都可以 Give。
>
> 2. **Priority Inheritance**：Mutex 支援 Priority Inheritance，可以防止 Priority Inversion。
>    Binary Semaphore 不支援。
>
> 3. **適用場景**：Mutex 用於 **互斥**（保護共享資源）。
>    Binary Semaphore 用於 **同步**（ISR 通知 Task 有事件發生）。
>
> 簡單記法：Mutex = 鎖（保護資源），Semaphore = 信號燈（通知事件）。」

### Q2：什麼時候用 `taskENTER_CRITICAL` 而不是 Mutex？

#### 標準答案

> 「三種情況應該用 Critical Section 而非 Mutex：
> 1. **ISR 和 Task 共享資料時**：Mutex 不能在 ISR 中 Take
> 2. **保護極短的操作（< 1μs）**：Mutex 的 Take/Give 本身有開銷
> 3. **不能容忍任何等待時間時**：Critical Section 是立即生效的，Mutex 可能需要等待
>
> 但 Critical Section 會關閉中斷，所以必須盡快結束，否則影響系統即時性。」

# Priority Inversion — 優先權反轉

> Priority Inversion 是 RTOS 面試的 **幾乎必考題**。
> 你必須能解釋成因、畫出時序圖、說出解法、並提到 Mars Pathfinder 的經典案例。

---


## 零基礎入口

### 先備知識
priority scheduling、mutex 基本操作。

### 白話版
優先權反轉是高優先任務被低優先任務間接拖住；常被忽略但很致命。

### OpenBMC 對照
可對照 OpenBMC：關鍵 watchdog 路徑被低優先背景工作拖慢的風險。

### 最小練習
畫出三任務（H/M/L）時間線，示範 inversion 與 priority inheritance 前後差異。

### 常見卡點
以為調高高優先任務就能解決所有延遲。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. 問題定義

```
Priority Inversion：高優先級 Task 被低優先級 Task 間接阻塞。
這會破壞 Priority-based Scheduling 對延遲可預測性的前提。
```

---

## 2. 經典場景：三個 Task

```
Task H (高優先級)：需要使用 Mutex 保護的共享資源
Task M (中優先級)：不需要 Mutex，做計算密集的工作
Task L (低優先級)：持有 Mutex

時序圖：

時間 →
Task H: .............[嘗試 Take Mutex]====BLOCKED=========[終於取得 Mutex]→
Task M: .........[搶佔 L][===== 長時間執行 =====][完成].....................
Task L: [Take Mutex][==]                              [Give Mutex]........

                    ↑                                     ↑
              L 被 M 搶佔                          L 恢復執行並釋放 Mutex
              M 雖然不需要 Mutex,                   H 才能取得 Mutex
              但它的優先級比 L 高,
              L 無法執行 → 無法釋放 Mutex
              → H 被 M 間接阻塞！

問題：H 等待 L 釋放 Mutex，但 L 被 M 搶佔而無法執行。
     H（最高優先級）反而要等 M（中優先級）執行完畢才能繼續。
     → 優先級反轉！
```

---

## 3. 解法一：Priority Inheritance Protocol

```
Priority Inheritance：當高優先級 Task 被 Mutex 阻塞時，
持有 Mutex 的低優先級 Task 「繼承」高優先級 Task 的優先級。

修正後的時序圖：

時間 →
Task H: .............[Take Mutex → BLOCKED].........[取得 Mutex]→
Task M: ..........[想搶佔 L → 失敗！L 已升級為 H 的優先級]........
Task L: [Take Mutex][繼承 H 優先級][Give Mutex → 恢復原優先級]....

                     ↑
              L 被提升為與 H 相同的優先級
              M 無法搶佔 L
              L 快速完成 → 釋放 Mutex
              H 立即取得 Mutex → 問題解決
```

**FreeRTOS 的 Mutex 自動支援 Priority Inheritance！**

```c
// FreeRTOS 的 Mutex 內建 Priority Inheritance
SemaphoreHandle_t mutex = xSemaphoreCreateMutex();  // ← 支援 PI

// Binary Semaphore 不支援 Priority Inheritance
SemaphoreHandle_t sem = xSemaphoreCreateBinary();   // ← 不支援 PI

// 這就是為什麼「保護共享資源」必須用 Mutex，不能用 Binary Semaphore
```

---

## 4. 解法二：Priority Ceiling Protocol

```
Priority Ceiling：每個 Mutex 預先設定一個「天花板優先級」，
等於所有可能使用該 Mutex 的 Task 中的最高優先級。
任何 Task 一旦 Take 該 Mutex，立即提升到天花板優先級。

好處：比 Priority Inheritance 更簡單、時間更確定
缺點：可能過度提升優先級（即使沒有高優先級 Task 在等）

FreeRTOS 不直接支援 Priority Ceiling，但可以手動實作：
```

```c
#define MUTEX_CEILING_PRIORITY  (PRIORITY_HIGH)

void task_with_ceiling(void *param) {
    UBaseType_t original_priority = uxTaskPriorityGet(NULL);

    if (xSemaphoreTake(mutex, portMAX_DELAY) == pdTRUE) {
        // 手動提升優先級到天花板
        vTaskPrioritySet(NULL, MUTEX_CEILING_PRIORITY);

        // Critical Section
        access_shared_resource();

        // 恢復原始優先級
        vTaskPrioritySet(NULL, original_priority);
        xSemaphoreGive(mutex);
    }
}
```

---

## 5. 經典案例：Mars Pathfinder (1997)

> **背景**：NASA 的 Mars Pathfinder 太空船在火星表面運行時，出現系統反覆重啟。
>
> **根因**：VxWorks RTOS 上的 Priority Inversion。
> - 低優先級的 Meteorological Task 持有一個共享的 Bus Mutex
> - 高優先級的 Bus Distribution Task 嘗試 Take 同一個 Mutex → Blocked
> - 中優先級的 Communication Task 搶佔 Meteorological Task
> - Bus Distribution Task 長時間無法執行 → Watchdog Timer 觸發 → 系統重啟
>
> **修復**：NASA 工程師透過遠端上傳修補程式，在 VxWorks 的 Mutex 上啟用 Priority Inheritance。
>
> **面試中的引用**：「這就是為什麼在嵌入式系統中，保護共享資源 **必須** 使用帶有 Priority Inheritance 的 Mutex，
> 而不能使用 Binary Semaphore。」

---

## 面試題

### Q1：解釋 Priority Inversion，以及如何防止？（幾乎必考）

#### 標準答案

見上方第 2~4 節。面試時必須涵蓋：
1. 三個 Task 的場景圖
2. Priority Inheritance 的修正方式
3. 提到 Mars Pathfinder 加分

### Q2：為什麼 FreeRTOS 的 Binary Semaphore 不支援 Priority Inheritance？

#### 標準答案

> 「因為 Binary Semaphore 沒有 **所有權** 概念。
> ISR 可以 Give，任何 Task 都可以 Give。RTOS 不知道『誰持有它』，
> 自然無法提升持有者的優先級。
>
> Mutex 有明確的所有權：只有 Take 的 Task 才能 Give。
> RTOS 知道 Mutex 被哪個 Task 持有，所以可以在該 Task 上執行 Priority Inheritance。」

# 五大認知轉換

> 從 Linux 轉到 MCU，最危險的不是「技術不會」，而是「用錯誤的思維模型去理解新世界」。
> 以下五個面向是你必須徹底重建的認知框架。

---


## 零基礎入口

### 先備知識
熟悉 function call、global state、基本除錯流程。

### 白話版
五個轉換可以想成：從「可用」到「可預測」、從「平均」到「最壞情況」、從「功能導向」到「風險導向」。

### OpenBMC 對照
OpenBMC 常看 journalctl 追問題；MCU 要先能在無完整 log 下，用狀態機與事件碼還原現場。

### 最小練習
針對五個轉換各寫一個你過去專案中的反例與修正作法。

### 常見卡點
只記口號不落地，無法在白板題說出具體 trade-off。

## 1. 從「資源充足」到「每個 Byte 都珍貴」

**Linux 思維**：需要 buffer？`malloc(4096)` 就好，不夠再加。String 用 `std::string`，容器用 `std::vector`。

**MCU 思維**：

```c
// 錯誤：在 MCU 上動態配置記憶體
char *buf = malloc(256);  // ← 高風險：碎片化 + 執行時間不可預測（許多韌體團隊會禁用）

// 正確：所有 buffer 預先靜態配置
static uint8_t rx_buffer[64];  // ← 編譯期就確定大小
static uint8_t tx_buffer[64];
```

**關鍵原則**：
- 所有記憶體在 **編譯期** 靜態分配（`static` 或全域變數）
- Stack 大小固定且有限（通常 1KB ~ 4KB per task），遞迴深度必須嚴格控制
- 多數韌體/安全關鍵規範會避免或禁止 `malloc`/`free`（MISRA C:2012 Rule 21.3 為 Required；若需使用，必須有明確的 allocation 策略與可證明的上界）
- 每個資料結構都要計算其精確的 RAM 佔用量

---

## 2. 從「Process 隔離」到「共享一切」

**Linux 思維**：每個 Process 有自己的 Address Space，一個 Process 掛了不影響其他 Process。

**MCU 思維**：

```
┌─────────────────────────────────────┐
│           Flash (Code + RO Data)    │  ← 所有 Task 共享同一份 Code
├─────────────────────────────────────┤
│           SRAM                      │
│  ┌─────────────────────────────┐    │
│  │  .data (已初始化全域變數)    │    │  ← 所有 Task 共用
│  ├─────────────────────────────┤    │
│  │  .bss  (未初始化全域變數)    │    │  ← 所有 Task 共用
│  ├─────────────────────────────┤    │
│  │  Heap  (通常不使用或極小)    │    │
│  ├─────────────────────────────┤    │
│  │  Task A Stack ↓             │    │  ← 每個 Task 獨立 Stack
│  │  Task B Stack ↓             │    │
│  │  Task C Stack ↓             │    │
│  │  Main/ISR Stack ↓           │    │
│  └─────────────────────────────┘    │
└─────────────────────────────────────┘
```

**危險含義**：
- Task A 的 Stack Overflow 會直接 **覆蓋** Task B 的資料 → 症狀極難追蹤
- 任何一個 wild pointer 都可能破壞 **整個系統** 的記憶體
- Race condition 不會像 Linux 那樣出現 Segfault 提醒你，而是 **靜默損毀資料**

---

## 3. 從「Kernel 幫你管中斷」到「你就是中斷的主人」

**Linux 思維**：中斷？那是 Kernel Driver 的事。我用 `poll()`/`select()` 等事件就好。

**MCU 思維**：

```c
// 你必須直接管理中斷向量、優先級、ISR 函式
void USART1_IRQHandler(void) {
    // ⚠️ ISR 中的禁忌清單：
    // 1. 不可呼叫 printf / malloc / free
    // 2. 不可使用浮點運算（除非確認 FPU context 有被保存）
    // 3. 不可做任何 blocking 操作
    // 4. 必須盡快完成（< 幾 μs）

    if (USART1->SR & USART_SR_RXNE) {
        uint8_t data = USART1->DR;        // 讀取資料（同時清除中斷旗標）
        ring_buffer_push(&rx_buf, data);   // 放入 Ring Buffer
        // 通知 Task 來處理（不在 ISR 中處理業務邏輯）
    }
}
```

**設計模式**：ISR 只做「最小必要動作」（收資料、設 flag），真正的處理交給 Task（Deferred Processing）。

---

## 4. 從「時間是彈性的」到「時間是硬性約束」

**Linux 思維**：Response time 慢一點？用戶多等 100ms，沒什麼大不了。排程延遲？Kernel 會處理。

**MCU 思維**：

| 場景 | 時間約束 | 違反後果 |
|------|----------|----------|
| I2C Clock Stretching 超時 | < 25ms (SMBus 規範) | Master 判定 Slave 故障 |
| Watchdog 餵狗週期 | 通常 1~5 秒 | 系統被強制 Reset |
| ISR 執行時間 | < 10μs (經驗法則) | 中斷延遲 (Latency) 累積 → 漏掉事件 |
| I3C IBI 回應 | 數 μs 內 | In-Band Interrupt 失敗 |
| SPDM 挑戰-回應 | 規範定義的超時 | 認證失敗 → 裝置被拒絕 |

**關鍵差異**：在 MCU 世界，時間約束不是「效能優化問題」，而是 **功能正確性問題**。超時 = Bug。

---

## 5. 從「Rich OS 除錯」到「原始工具除錯」

**Linux 思維**：

```bash
# 舒適的除錯體驗
journalctl -u my-service -f
gdb -p $(pidof my-daemon)
strace -p 1234
valgrind ./my-program
```

**MCU 思維**：

| 除錯手段 | 適用場景 | 限制 |
|----------|----------|------|
| **JTAG/SWD + GDB** | 斷點、單步、記憶體檢視 | 中斷相關的 bug 無法用斷點重現 |
| **SWO/ITM Trace** | 低侵入性 printf 替代方案 | 需要特定硬體支援 |
| **示波器** | 量測時序、觀察訊號品質 | 只能看物理層 |
| **邏輯分析儀** | 擷取 I2C/SPI/UART 通訊封包 | 需要了解協定才能解讀 |
| **GPIO Toggle** | 量測 ISR/函式執行時間 | 最原始但最可靠的方法 |
| **Watchdog Reset Count** | 追蹤系統不穩定頻率 | 只知道「掛了」，不知道「為什麼掛」 |

**最重要的觀念轉換**：在 MCU 世界，你最強的 debug 朋友不是 `printf`，而是 **示波器和邏輯分析儀**。

---

## 面試題

### Q1：如果你的 MCU 程式在運行中突然出現資料損毀（Data Corruption），你會怎麼除錯？

#### 面試官的意圖

這是經驗題，測試你是否有 **Bare-metal 除錯思維**。很多從 Linux 轉來的人會本能地想要 `printf` 或 `valgrind`。

#### 標準答案

> 「在 MCU 上遇到 Data Corruption，不能用 printf debug，因為 printf 本身可能改變時序和記憶體佈局，導致 Heisenbug。我的除錯步驟是：」

**Step 1：分類問題**

| 症狀 | 可能成因 | 排查方式 |
|------|----------|----------|
| 某個全域變數被神秘修改 | Stack Overflow 覆蓋 | 檢查每個 Task 的 Stack 使用量（FreeRTOS: `uxTaskGetStackHighWaterMark`） |
| 資料偶發性錯誤 | Race Condition (Critical Section 保護不足) | 審查所有 ISR 和 Task 共享的變數 |
| 寫入特定 Register 後異常 | 暫存器存取順序錯誤 / volatile 遺漏 | 查看 Datasheet，確認存取規則 |
| 通訊資料偶爾錯誤 | 電氣雜訊 / 時序問題 | 用示波器看訊號品質，邏輯分析儀抓封包 |

**Step 2：使用硬體工具**

> - 用 **JTAG Watchpoint** 監控被損毀的記憶體位址：`watch *(uint32_t*)0x20001234`。當該位址被寫入時，GDB 會自動中斷，直接抓到兇手。
> - 部分 Cortex-M 支援 **DWT (Data Watchpoint and Trace)**，可以在不中斷 CPU 的情況下記錄記憶體存取。

**Step 3：MPU 防護**

> - 如果 MCU 有 **MPU (Memory Protection Unit)**，可以設定被損毀區域為 Read-only，故意讓寫入操作觸發 MemManage Fault，從 Fault Handler 中取得 stacked PC 找到出錯的程式碼行。

#### 常見陷阱

- **不要第一反應就說 printf**：面試官會直接扣分
- **不要忘記硬體面**：MCU 的 data corruption 有一半可能是電氣問題，不是軟體 bug

---

### Q2：你如何估算一個 RTOS Task 需要多少 Stack？

#### 面試官的意圖

實務經驗題。如果你回答「隨便給個大數字」，面試官會知道你沒有在資源受限環境工作過。

#### 標準答案

> 「Stack 大小的估算需要考量：」

**靜態分析（編譯期）**：

1. 局部變數（auto variables）的總大小
2. 函式呼叫深度 × 每層的 Stack Frame 大小
3. ISR 嵌套時 CPU Register 保存的開銷（Cortex-M: 8 個 Register × 4 bytes = 32 bytes per 嵌套層）

**動態驗證（運行期）**：

1. 在 Task 建立時，用特定 Pattern（如 `0xDEADBEEF`）填充整個 Stack 區域
2. 運行一段時間後，檢查 Pattern 被覆蓋了多少 → 得出 **Stack High Water Mark**
3. FreeRTOS 提供 `uxTaskGetStackHighWaterMark()` API 直接查詢
4. 最終 Stack 大小 = High Water Mark × 1.5 ~ 2.0（安全餘量）

**常見經驗值（Cortex-M4）**：

| Task 類型 | 建議 Stack 大小 |
|-----------|-----------------|
| 簡單 I/O Task（LED 閃爍） | 128 ~ 256 bytes |
| 通訊處理 Task（I2C/SPI） | 256 ~ 512 bytes |
| 複雜業務邏輯 Task | 512 ~ 1024 bytes |
| 使用 printf 的 Task | 1024 ~ 2048 bytes（printf 非常吃 Stack） |
| 涉及加密運算的 Task | 2048+ bytes（RSA/ECC 運算需要大量暫存空間） |

#### 常見陷阱

- **不要說「給 4KB 就好」**：在只有 128KB SRAM 的 MCU 上，4KB stack × 8 個 Task = 32KB，已經佔掉 1/4 的 RAM
- **不要忘記 ISR Stack**：Cortex-M 的 ISR 使用 MSP (Main Stack Pointer)，和 Task Stack 分開，但也需要足夠空間

---

### Q3：解釋 `volatile` 在 MCU 開發中的重要性，並舉出三個必須使用的場景。

#### 面試官的意圖

經典 C 語言考題，但在 MCU 情境下有更豐富的答案空間。

#### 標準答案

> 「`volatile` 告訴編譯器：這個變數的值可能在編譯器看不到的地方被改變，
> 因此 **每次存取都必須從記憶體重新讀取**，禁止將其暫存在 Register 中進行優化。」

**場景 1：Hardware Register 存取**

```c
// 錯誤：編譯器可能優化掉「看起來多餘的讀取」
uint32_t *status_reg = (uint32_t *)0x40021000;
while (*status_reg & 0x01 == 0);    // 編譯器可能只讀一次就進入無窮迴圈

// 正確：volatile 確保每次都從硬體重新讀取
volatile uint32_t *status_reg = (volatile uint32_t *)0x40021000;
while (*status_reg & 0x01 == 0);    // 每次迴圈都會真正讀取暫存器
```

**場景 2：ISR 與主程式共享的變數**

```c
volatile bool data_ready = false;

void USART1_IRQHandler(void) {
    data_ready = true;    // ISR 中設定 flag
}

void main_task(void) {
    // 沒有 volatile 的話，編譯器可能認為
    // data_ready 永遠是 false（因為它看不到 ISR 會修改它）
    while (!data_ready) { /* 等待 */ }
    process_data();
}
```

**場景 3：多個 RTOS Task 共享的變數**

```c
volatile uint32_t shared_counter = 0;

void task_a(void *param) {
    shared_counter++;    // 但注意：volatile 只保證讀取是最新的
                         // 不保證 read-modify-write 是原子的！
                         // 仍需搭配 Mutex 或 Critical Section
}
```

#### 延伸追問：`volatile` 能解決 Race Condition 嗎？

> 「**不能**。`volatile` 只保證『每次都從記憶體讀取最新值』，
> 但不保證操作的 **原子性 (Atomicity)**。
>
> 例如 `shared_counter++` 實際上是三步：Read → Modify → Write。
> 如果在 Read 和 Write 之間發生中斷或 Task 切換，結果仍然是錯的。
>
> 要解決 Race Condition，必須使用：
> - **Critical Section**（暫時關閉中斷）
> - **Mutex / Semaphore**（RTOS 環境）
> - **Atomic Operations**（`__LDREX` / `__STREX` on Cortex-M）」

# 關鍵字深度解析 — `volatile`, `const`, `static`, `inline`

> 這四個關鍵字在 MCU 情境下有比一般 Application 開發更豐富的含義。
> 面試官會從你對這些關鍵字的理解深度，判斷你是否真正做過底層開發。

---


## 零基礎入口

### 先備知識
知道 compiler optimization 的基本概念。

### 白話版
`volatile` 是告訴編譯器「這值可能被硬體/ISR 改變」；`const/static/inline` 則是控制可見性與成本。

### OpenBMC 對照
OpenBMC user-space 少用 `volatile`；MCU 讀寫 memory-mapped register 時若不用會出大事。

### 最小練習
建立一個模擬 register 變數，比較有無 `volatile` 時迴圈讀值行為。

### 常見卡點
把 `volatile` 當 thread-safe 保證（它不是）。

## 1. `volatile` — 禁止編譯器優化

```c
// 沒有 volatile — 編譯器可能的優化結果
uint32_t *reg = (uint32_t *)0x40021000;
while (((*reg) & 0x01U) == 0U);
// 編譯器可能優化為：
//   tmp = *reg;              ← 只讀一次
//   while (tmp & 0x01 == 0); ← 變成死迴圈

// 有 volatile — 每次都從記憶體重新讀取
volatile uint32_t *reg = (volatile uint32_t *)0x40021000;
while (((*reg) & 0x01U) == 0U);    // 每次迭代都會產生 LDR 指令
```

**反直覺知識點：`volatile` 是雙向的**

```c
volatile uint32_t *ctrl_reg = (volatile uint32_t *)0x40020000;

// 不只是「讀的時候不能暫存」
// 「寫的時候也不能省略」
*ctrl_reg = 0x01;   // ← 必須真的寫入硬體
*ctrl_reg = 0x02;   // ← volatile write 對另一個 volatile write 的順序必須保留
```

> **⚠️ 進階硬體警告：Memory Barrier (記憶體屏障)**
> `volatile` 只能防止**編譯器優化**（確保產生 Load/Store 指令），但它不是跨核心/跨匯流排同步機制。
> 對單核 Cortex-M 來說，重點通常是「編譯器重排」與「周邊寫入何時對外可見」；
> 當你在設定 DMA、快取、或需要嚴格裝置存取順序時，仍應搭配 Memory Barrier。
> 在多核系統（SMP）或設定 DMA、硬體周邊時，如果指令執行的硬體順序至關重要，必須配合 ARM 的 Memory Barrier 指令：
> - `DMB()` (Data Memory Barrier)：確保前面的記憶體存取都完成後，才執行後面的記憶體存取。
> - `DSB()` (Data Synchronization Barrier)：比 DMB 更嚴格，確保前面的記憶體存取完成後，才執行後續的**任何指令**。
> - `ISB()` (Instruction Synchronization Barrier)：清洗管線 (Flush Pipeline)，確保之後的指令能看到最新的 Context。


---

## 2. `const` — 唯讀保護與記憶體節省

```c
// 在 MCU 開發中，const 的另一層意義：存放位置
// 沒有 const 的全域變數 → 存在 SRAM 的 .data 段
int config_value = 42;              // ← 佔 SRAM

// 有 const 的全域變數 → 存在 Flash 的 .rodata 段
const int config_value_ro = 42;     // ← 佔 Flash，不佔 SRAM

// 當 SRAM 只有 64KB 但 Flash 有 512KB 時，
// 所有唯讀資料都應該用 const 修飾，把 SRAM 留給真正需要修改的變數

// 常見的 lookup table 放在 Flash 中
static const uint16_t crc16_table[256] = {
    0x0000, 0xC0C1, 0xC181, 0x0140, /* ... */
};
// 這 512 bytes 的表格存在 Flash，不佔用寶貴的 SRAM
```

---

## 3. `static` — 三種用途

```c
// 用途 1：限制全域變數/函式的可見範圍（File Scope）
static uint32_t module_internal_counter = 0;  // 只有本 .c 檔看得到
static void helper_function(void) { /* ... */ }  // 只有本 .c 檔能呼叫

// 用途 2：函式內的持久化變數
uint32_t get_uptime_seconds(void) {
    static uint32_t last_tick = 0;  // ← 只初始化一次，之後值持續保留
    uint32_t now = HAL_GetTick();
    uint32_t elapsed = now - last_tick;
    last_tick = now;
    return elapsed / 1000;
}

// 用途 3：在區塊內宣告靜態陣列（避免佔用 Stack）
void process_packet(const uint8_t *data, size_t len) {
    // 不良：大陣列放 Stack → Stack 可能溢位
    // uint8_t buffer[1024];

    // 較好：用 static 放在 .bss 段（但注意：非 re-entrant）
    static uint8_t buffer[1024];

    // ⚠️ 陷阱：static 局部變數讓函式變成 non-reentrant
    // 如果有多個 Task 同時呼叫此函式，會有 Race Condition
}
```

---

## 4. `inline` — 消除函式呼叫開銷

```c
// MCU 場景：ISR 中呼叫的小函式，用 inline 消除 function call overhead
static inline uint32_t read_status(volatile uint32_t *base) {
    return *(base + 0x04);
}

// ⚠️ 注意事項：
// 1. inline 只是「建議」，編譯器可以忽略
// 2. inline 函式應該定義在 .h 檔中（否則其他 .c 檔看不到定義）
// 3. 過度 inline 會增加 Code Size（Flash 使用量增加）
// 4. 在 -O0（debug build）時 inline 通常不生效
```

---

## 面試題

### Q1：以下 `volatile` 使用是否正確？

```c
volatile uint32_t counter = 0;
counter++;  // 安全嗎？
```

#### 標準答案

> 「`counter++` 展開為三步：Read → Modify → Write。volatile 保證每次都從記憶體讀寫，
> 但不保證這三步是原子的。如果在 Read 和 Write 之間發生中斷，ISR 的修改會被覆蓋。
> 需要搭配 Critical Section 或 LDREX/STREX 原子操作。」

### Q2：`const` 為什麼能省 SRAM？

#### 標準答案

> 「MCU 的 Linker Script 會將 `const` 修飾的全域變數放在 Flash 的 `.rodata` 段。
> 沒有 `const` 的則需要從 Flash 複製到 SRAM 的 `.data` 段（因為可能被修改）。
> 在 SRAM 只有幾十 KB 的 MCU 上，一個 256-entry lookup table 用 `const` 就能省下 512 bytes SRAM。」

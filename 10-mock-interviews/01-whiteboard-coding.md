# 白板 Coding 題 — C 語言手寫程式碼

## 零基礎入口

### 先備知識

- 熟悉 C 基本語法與函式介面設計。
- 知道白板題重點是思路與邊界處理，不是背最短解。
- 了解常見資料結構：array、queue/ring buffer。

### 白話版

白板 coding 是在看你如何在有限時間做工程取捨：先定義需求，再寫可測試版本，最後處理 edge cases。這篇題目都可對應 firmware 常見場景。

### OpenBMC 對照

- 可連到實務：constant-time 比對對應安全路徑；ring buffer 對應 log/telemetry 緩衝。
- 回答時可補「若在 BMC/MCU 韌體環境，如何考量記憶體與即時性」。

### 最小練習

1. 針對每題先用 2 分鐘講解介面與限制，再開始寫。
2. 每題至少寫出 3 個測試案例（正常、邊界、錯誤輸入）。
3. 練習在 15 分鐘內完成一題可編譯版本。

### 常見卡點

- 一開始就寫 code，沒先確認需求與假設。
- 沒處理邊界條件（NULL、長度 0、buffer 滿）。
- 講不出時間/空間複雜度與安全性考量。

> ⚠️ 進階補充：下方完整題解含優化與防 side-channel 討論，初學先確保正確性與可測試性。


> MCU 面試白板題通常較重視嵌入式 C 基本功（指標、記憶體、邊界處理、硬體語意），  
> 但是否包含演算法題仍依職缺調整。  
> ⚠️ **待查證**：請以該職缺面試說明為準。

---

## 題目 1：實作 Constant-time 的 memcmp（15 分鐘）

### 題目

```
請實作一個安全的記憶體比對函式，用於 ERoT 的 Hash 比對。
要求：
  1. Constant-time（不因比對內容不同而改變執行時間）
  2. 正確處理零長度輸入
  3. 遵循 MISRA C 風格
```

### 評分標準

| 等級 | 標準 |
|------|------|
| 及格 | 用 XOR 累加實作，不提前退出 |
| 良好 | 加上 NULL 檢查 + volatile 防編譯器最佳化 |
| 優秀 | 解釋 volatile 的必要性 + 提到 memcmp 非 constant-time |

### 參考答案

```c
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

bool secure_memcmp(const void *a, const void *b, size_t len) {
    /* 引數檢查 */
    if (a == NULL || b == NULL) {
        return false;
    }

    if (len == 0U) {
        return true;
    }

    const uint8_t *pa = (const uint8_t *)a;
    const uint8_t *pb = (const uint8_t *)b;
    volatile uint8_t result = 0U;   /* volatile 防止編譯器最佳化 */

    for (size_t i = 0U; i < len; i++) {
        result |= pa[i] ^ pb[i];
    }

    return (result == 0U);
}
```

---

## 題目 2：實作 Ring Buffer（20 分鐘）

### 題目

```
請實作一個 byte-level 的 Ring Buffer（Circular Buffer），
用於 ERoT 的 UART 接收緩衝區。
要求：
  1. 固定大小、靜態配置（不用 malloc）
  2. 支援 put / get / is_empty / is_full
  3. 考慮 ISR 和 Task 之間的並行存取安全
```

### 參考答案

```c
#include <stdint.h>
#include <stdbool.h>

#define RING_BUF_SIZE  256U  /* 必須是 2 的冪 */

typedef struct {
    uint8_t  buffer[RING_BUF_SIZE];
    volatile uint32_t head;  /* 寫入位置（ISR 修改）*/
    volatile uint32_t tail;  /* 讀取位置（Task 修改）*/
} ring_buf_t;

void ring_buf_init(ring_buf_t *rb) {
    rb->head = 0U;
    rb->tail = 0U;
}

bool ring_buf_is_empty(const ring_buf_t *rb) {
    return (rb->head == rb->tail);
}

bool ring_buf_is_full(const ring_buf_t *rb) {
    return (((rb->head + 1U) & (RING_BUF_SIZE - 1U)) == rb->tail);
}

/* ISR 中呼叫：放入一個 byte */
bool ring_buf_put(ring_buf_t *rb, uint8_t data) {
    if (ring_buf_is_full(rb)) {
        return false;
    }
    rb->buffer[rb->head] = data;
    rb->head = (rb->head + 1U) & (RING_BUF_SIZE - 1U);
    return true;
}

/* Task 中呼叫：取出一個 byte */
bool ring_buf_get(ring_buf_t *rb, uint8_t *data) {
    if (ring_buf_is_empty(rb)) {
        return false;
    }
    *data = rb->buffer[rb->tail];
    rb->tail = (rb->tail + 1U) & (RING_BUF_SIZE - 1U);
    return true;
}

/*
 * 並行安全說明（簡化版）：
 *   在 Single Producer (ISR) + Single Consumer (Task) 且
 *   head/tail 具備原子讀寫保證的前提下，通常可無鎖運作。
 *   但實務上仍需依 MCU 架構確認：
 *   - 讀寫寬度是否原子
 *   - 是否需要 memory barrier / critical section
 *   - ISR 與 Task 之間是否可能發生重排序問題
 *
 *   如果是 Multi-Producer 或 Multi-Consumer，通常需要額外同步機制。
 */
```

---

## 題目 3：Bit Field 操作（10 分鐘）

### 題目

```
給定一個 32-bit 暫存器 REG，請實作以下巨集：
  1. SET_BIT(reg, n)      — 設定第 n 個 bit
  2. CLEAR_BIT(reg, n)    — 清除第 n 個 bit
  3. TOGGLE_BIT(reg, n)   — 翻轉第 n 個 bit
  4. CHECK_BIT(reg, n)    — 檢查第 n 個 bit 是否為 1
  5. SET_FIELD(reg, mask, shift, val) — 設定某個 bit field
```

### 參考答案

```c
#define SET_BIT(reg, n)       ((reg) |= (1U << (n)))
#define CLEAR_BIT(reg, n)     ((reg) &= ~(1U << (n)))
#define TOGGLE_BIT(reg, n)    ((reg) ^= (1U << (n)))
#define CHECK_BIT(reg, n)     (((reg) >> (n)) & 1U)

#define SET_FIELD(reg, mask, shift, val)  \
    ((reg) = ((reg) & ~((mask) << (shift))) | (((val) & (mask)) << (shift)))

/* 使用範例：SPI Control Register
 * Bit[7:6] = SPI Mode (CPOL, CPHA)
 * Bit[5:3] = Clock Divider
 * Bit[0]   = Enable
 */
#define SPI_MODE_MASK   0x03U
#define SPI_MODE_SHIFT  6U
#define SPI_EN_BIT      0U

uint32_t spi_cr = 0U;
SET_FIELD(spi_cr, SPI_MODE_MASK, SPI_MODE_SHIFT, 0x03U);  /* Mode 3 */
SET_BIT(spi_cr, SPI_EN_BIT);                                /* Enable */
```

> ⚠️ **簡化說明**：上述 bit 巨集未示範參數範圍檢查與副作用防護，正式專案建議改為 `static inline` 函式並增加邊界驗證。

---

> **下一篇**：[02-system-design.md](02-system-design.md) — 系統設計題

---

## 可執行練習與評估標準

### 練習流程（單題 20 分鐘）

1. 2 分鐘：重述需求與假設（輸入範圍、失敗行為）。
2. 12 分鐘：手寫程式碼。
3. 3 分鐘：走測試案例（正常/邊界/錯誤）。
4. 3 分鐘：回答「在 MCU 環境要改什麼」。

### 評估標準（每項 0-2 分，滿分 10）

| 項目 | 2 分標準 |
|------|----------|
| 需求澄清 | 有主動確認介面與限制 |
| 正確性 | 主要路徑與邊界皆正確 |
| 安全性 | 有提到 side-channel、溢位、未定義行為 |
| 可測試性 | 有明確測試案例與預期結果 |
| 口語表達 | 邏輯清楚，可被追問 |

**進入下一階段門檻**：連續 3 題平均 >= 7/10。

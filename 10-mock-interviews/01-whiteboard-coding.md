# 白板 Coding 題 — C 語言手寫程式碼

> MCU 面試的白板題跟一般軟體面試不同：不考 LeetCode 式的演算法，
> 而是考「嵌入式 C 的基本功」——指標操作、位元運算、記憶體安全。
> 以下題目按難度排序，每題附有時間限制和評分標準。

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
 * 並行安全說明：
 *   Single Producer (ISR) + Single Consumer (Task) 模式下，
 *   只要 head 和 tail 是 volatile，且 RING_BUF_SIZE 是 2 的冪，
 *   不需要額外的 Mutex 或 Critical Section。
 *
 *   原因：head 只被 ISR 寫入，tail 只被 Task 寫入。
 *   兩者不會同時修改同一個變數。
 *   volatile 確保每次讀取都從記憶體中取得最新值。
 *
 *   如果是 Multi-Producer 或 Multi-Consumer → 需要 Mutex。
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

---

> **下一篇**：[02-system-design.md](02-system-design.md) — 系統設計題

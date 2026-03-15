# 資料結構實作 — Ring Buffer、記憶體池、侵入式鏈結串列

> 這些是 MCU 開發中最常用的資料結構。面試官期望你能在白板上手寫完整且無 bug 的實作。

---


## 零基礎入口

### 先備知識
陣列索引、modulo、producer/consumer 概念。

### 白話版
Ring buffer 是固定記憶體下的高效佇列，特別適合 UART RX、log queue。

### OpenBMC 對照
OpenBMC serial console/buffered logging 可對照 ring buffer 的 backpressure 思維。

### 最小練習
用長度 8 陣列實作單生產者單消費者 ring buffer，加入 full/empty 判斷。

### 常見卡點
head/tail 更新順序錯誤，造成覆寫未讀資料。

## 1. Ring Buffer (Circular Buffer)

Ring Buffer 是 MCU 開發中 **最重要的資料結構**，用於 ISR 和 Task 之間的資料傳遞。

```c
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#define RING_BUF_SIZE   256U    // 必須是 2 的冪次！

typedef struct {
    uint8_t  buffer[RING_BUF_SIZE];
    volatile uint32_t head;    // 寫入位置（ISR 寫入）
    volatile uint32_t tail;    // 讀取位置（Task 讀取）
} ring_buf_t;

void ring_buf_init(ring_buf_t *rb) {
    rb->head = 0;
    rb->tail = 0;
}

bool ring_buf_is_empty(const ring_buf_t *rb) {
    return (rb->head == rb->tail);
}

bool ring_buf_is_full(const ring_buf_t *rb) {
    return (((rb->head + 1) & (RING_BUF_SIZE - 1)) == rb->tail);
    //       ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
    //       利用 2 的冪次特性，用 & 取代 % 運算（更快）
}

// 寫入一個 byte（通常由 ISR 呼叫）
bool ring_buf_push(ring_buf_t *rb, uint8_t data) {
    if (ring_buf_is_full(rb)) {
        return false;   // Buffer 滿，丟棄資料
    }
    rb->buffer[rb->head] = data;
    rb->head = (rb->head + 1) & (RING_BUF_SIZE - 1);
    return true;
}

// 讀取一個 byte（通常由 Task 呼叫）
bool ring_buf_pop(ring_buf_t *rb, uint8_t *data) {
    if (ring_buf_is_empty(rb)) {
        return false;
    }
    *data = rb->buffer[rb->tail];
    rb->tail = (rb->tail + 1) & (RING_BUF_SIZE - 1);
    return true;
}

uint32_t ring_buf_count(const ring_buf_t *rb) {
    return (rb->head - rb->tail) & (RING_BUF_SIZE - 1);
}
```

**為什麼 Ring Buffer 在 MCU 上如此重要？**

> 當 ISR 收到 UART 資料時，它必須在 μs 內完成處理。ISR 把資料丟進 Ring Buffer，
> 然後 Task 在自己的時間從 Ring Buffer 讀取並處理。
> 這就是 **Producer-Consumer Pattern** 在 MCU 上的經典實現。

**為什麼 Buffer 大小必須是 2 的冪次？**

> 為了用 `& (SIZE - 1)` 取代 `% SIZE`。在沒有硬體除法器的 Cortex-M0 上，
> `%` 運算需要呼叫 software division routine，非常慢。`&` 運算只需要一條指令。

---

## 2. 靜態記憶體池 (Static Memory Pool)

```c
#define POOL_BLOCK_SIZE     64U
#define POOL_BLOCK_COUNT    16U

typedef struct {
    uint8_t memory[POOL_BLOCK_COUNT][POOL_BLOCK_SIZE];
    bool    used[POOL_BLOCK_COUNT];
} mem_pool_t;

static mem_pool_t pool;

void pool_init(void) {
    memset(pool.used, 0, sizeof(pool.used));
}

void *pool_alloc(void) {
    for (uint32_t i = 0; i < POOL_BLOCK_COUNT; i++) {
        if (!pool.used[i]) {
            pool.used[i] = true;
            return pool.memory[i];
        }
    }
    return NULL;    // Pool 耗盡
}

void pool_free(void *ptr) {
    for (uint32_t i = 0; i < POOL_BLOCK_COUNT; i++) {
        if (pool.memory[i] == ptr) {
            pool.used[i] = false;
            return;
        }
    }
    // ⚠️ 走到這裡代表 free 了一個不屬於 pool 的指標 — 嚴重 bug
}
```

---

## 3. 侵入式鏈結串列 (Intrusive Linked List)

Linux Kernel 風格的 `list_head`，在 MCU 上也很常用，因為 **不需要額外配置記憶體給節點**。

```c
typedef struct list_node {
    struct list_node *next;
    struct list_node *prev;
} list_node_t;

// 從 list_node 取得外層結構體的指標
#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

// 使用範例
typedef struct {
    uint8_t     sensor_id;
    int32_t     value;
    list_node_t node;       // ← 嵌入的鏈結串列節點
} sensor_entry_t;

// 靜態配置 Sensor 陣列
static sensor_entry_t sensors[8];
static list_node_t active_list = { &active_list, &active_list };

void iterate_sensors(void) {
    list_node_t *pos;
    for (pos = active_list.next; pos != &active_list; pos = pos->next) {
        sensor_entry_t *entry = container_of(pos, sensor_entry_t, node);
        // 使用 entry->sensor_id, entry->value
    }
}
```

---

## 面試題

### Q1：手寫 Ring Buffer 的 push 和 pop 函式

**難度**：中等 | **出現率**：高 | **時間限制**：5 分鐘

見上方第 1 節完整實作。面試官特別關注：
1. `head` 和 `tail` 是否用 `volatile`
2. 是否用 `& (SIZE - 1)` 取代 `%`
3. full 和 empty 的判斷是否正確

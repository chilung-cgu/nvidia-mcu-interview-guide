# 指標與函式指標 — MCU 工程師的手術刀

> 指標操作是 MCU 面試的核心考點。Function Pointer 更是實現 HAL 抽象層和 Callback 機制的關鍵。

---


## 零基礎入口

### 先備知識
記憶體位址概念、函式宣告語法。

### 白話版
指標是 MCU 的日常工具；函式指標常用於 callback table/state machine dispatch。

### OpenBMC 對照
OpenBMC event callback 與 sdbusplus handler 可對照函式指標設計思路。

### 最小練習
寫一個 `ops` 結構，含 2 個函式指標（init/read），在 main 中動態切換實作。

### 常見卡點
宣告讀不懂導致型別不匹配，或忘記檢查 NULL callback。

## 1. 指標的本質

```
┌────────────────────────────────────────────────────┐
│                     SRAM 記憶體                      │
│                                                      │
│  位址        內容           說明                      │
│  0x20000000  0x00000042     int x = 0x42;            │
│  0x20000004  0x20000000     int *p = &x;  ← p 存 x 的位址 │
│  0x20000008  0x20000004     int **pp = &p; ← pp 存 p 的位址 │
│                                                      │
│  *p   → 讀取 0x20000000 的內容 → 0x42                │
│  **pp → 讀取 0x20000004 的內容(得到 0x20000000)       │
│       → 再讀取 0x20000000 的內容 → 0x42               │
└────────────────────────────────────────────────────┘
```

---

## 2. Double Pointer (指標的指標)

**用途一：在函式中修改指標本身的值**

```c
// 錯誤：只修改了 local copy 的指標
void wrong_init(sensor_t *dev) {
    dev = malloc(sizeof(sensor_t));  // ← 修改的是 dev 這個 local 變數
}

// 正確：透過 double pointer 修改呼叫端的指標
void correct_init(sensor_t **dev) {
    *dev = malloc(sizeof(sensor_t)); // ← 修改呼叫端指標指向的位址
}

// 但在 MCU 上，更正確的做法是避免 malloc：
int init_sensor(sensor_t *dev, const sensor_config_t *cfg) {
    dev->type = cfg->type;
    dev->i2c_addr = cfg->addr;
    dev->read = cfg->read_fn;    // Function Pointer
    return 0;
}
```

**用途二：遍歷 Linked List 並刪除節點（經典面試題）**

```c
// 使用 double pointer 的優雅寫法 — 不需要特殊處理 head 節點
void list_remove(node_t **head, int value) {
    node_t **current = head;
    while (*current != NULL) {
        if ((*current)->data == value) {
            node_t *to_delete = *current;
            *current = (*current)->next;
            free(to_delete);             // MCU 上通常用 pool_free()
            return;
        }
        current = &((*current)->next);
    }
}
```

> **為什麼這個寫法比傳統寫法好？**
> 傳統寫法需要 `if (node == *head)` 特殊處理刪除 head 的情況。
> Double pointer 寫法統一了邏輯：`current` 永遠指向「存放目標節點指標的變數」。

---

## 3. Function Pointer (函式指標)

**MCU 中 Function Pointer 極度重要**。它是實現 **硬體抽象層 (HAL)** 和 **Callback 機制** 的核心。

```c
/* ===== 定義 HAL 介面 ===== */

typedef int (*i2c_read_fn)(uint8_t addr, uint8_t reg, uint8_t *buf, size_t len);
typedef int (*i2c_write_fn)(uint8_t addr, uint8_t reg, const uint8_t *buf, size_t len);

// Sensor 裝置結構體 — 使用 Function Pointer 實現多態
typedef struct {
    uint8_t      i2c_addr;
    i2c_read_fn  read;
    i2c_write_fn write;
    int          (*init)(void *self);
    int          (*get_temp)(void *self, int32_t *temp_mC);
} sensor_ops_t;

/* ===== 具體實作 ===== */

static int tmp117_get_temp(void *self, int32_t *temp_mC) {
    sensor_ops_t *dev = (sensor_ops_t *)self;
    uint8_t raw[2];
    int ret = dev->read(dev->i2c_addr, 0x00, raw, 2);
    if (ret != 0) return ret;

    int16_t raw_temp = (int16_t)((raw[0] << 8) | raw[1]);
    *temp_mC = (int32_t)raw_temp * 78125 / 10000;
    return 0;
}

/* ===== 靜態配置（MCU 的正確方式） ===== */

static sensor_ops_t temp_sensors[] = {
    { .i2c_addr = 0x48, .read = hal_i2c1_read, .write = hal_i2c1_write,
      .init = tmp117_init, .get_temp = tmp117_get_temp },
    { .i2c_addr = 0x49, .read = hal_i2c1_read, .write = hal_i2c1_write,
      .init = tmp117_init, .get_temp = tmp117_get_temp },
};

void poll_all_sensors(void) {
    for (size_t i = 0; i < ARRAY_SIZE(temp_sensors); i++) {
        int32_t temp;
        if (temp_sensors[i].get_temp(&temp_sensors[i], &temp) == 0) {
            // 處理溫度值
        }
    }
}
```

> **白話總結**：Function Pointer 就是 C 語言版本的「多態 (Polymorphism)」。
> 在 C++ 中你用 virtual function，在 C 中你用 Function Pointer 搭配 struct。

---

## 4. 常見指標陷阱

```c
// 陷阱 1：sizeof 對指標和陣列的差異
void func(int arr[]) {
    printf("%zu\n", sizeof(arr));   // 輸出 4 或 8（指標大小）— 不是陣列大小！
}

int main(void) {
    int arr[10];
    printf("%zu\n", sizeof(arr));   // 輸出 40 (10 × 4 bytes)
    func(arr);                      // ← 傳入時退化 (decay) 為 int*
}

// 陷阱 2：const 修飾的位置
const int *p1;             // 不能透過 p1 修改值
int *const p2 = &x;        // 不能修改 p2 指向的位址
const int *const p3 = &x;  // 都不能改
// 記憶口訣：const 在 * 左邊 → 值不能改；const 在 * 右邊 → 指標不能改

// 陷阱 3：void* 的正確使用
void *generic_ptr = &some_data;
int value = *(int *)generic_ptr;  // 必須先轉型才能 dereference
// generic_ptr++ ← 這是 GCC extension，不是標準 C
```

---

## 面試題

### Q1：以下程式碼的輸出是什麼？

**難度**：中等 | **出現率**：非常高 | **時間限制**：2 分鐘

```c
int arr[] = {10, 20, 30, 40, 50};
int *p = arr;
int *q = arr + 3;

printf("*p = %d\n", *p);
printf("*(p+2) = %d\n", *(p + 2));
printf("q - p = %td\n", q - p);
printf("*(q-1) = %d\n", *(q - 1));
p++;
printf("*p = %d\n", *p);
```

#### 標準答案

```
*p = 10          // p 指向 arr[0]
*(p+2) = 30      // p+2 指向 arr[2]
q - p = 3        // 指標相減結果是「元素數量」，不是 byte 差
*(q-1) = 30      // q 指向 arr[3]，q-1 指向 arr[2]
*p = 20          // p++ 後，p 指向 arr[1]
```

> 「指標算術是以 **指向的型別大小** 為單位的。`p + 1` 不是位址加 1，
> 而是位址加 `sizeof(*p)` 個 bytes。」

---

### Q2：解釋以下宣告的含義

**難度**：中高 | **出現率**：中高

```c
int (*fp)(int, int);           // fp 是指向函式的指標
int *(*fp)(int);               // fp 是指向「回傳 int* 的函式」的指標
int (*arr)[10];                // arr 是指向「含 10 個 int 的陣列」的指標
int *arr[10];                  // arr 是含 10 個 int* 的陣列（指標陣列）
```

**解讀技巧（Right-Left Rule）**：從變數名開始，先往右看，再往左看，遇到括號就跳出。

---

### Q3：手寫反轉 Singly Linked List

**難度**：中等 | **出現率**：高 | **時間限制**：5 分鐘

#### 標準答案（迭代法）

```c
typedef struct node {
    int data;
    struct node *next;
} node_t;

node_t *list_reverse(node_t *head) {
    node_t *prev = NULL;
    node_t *curr = head;
    node_t *next = NULL;

    while (curr != NULL) {
        next = curr->next;    // 先保存下一個節點
        curr->next = prev;    // 反轉指標方向
        prev = curr;          // prev 前進
        curr = next;          // curr 前進
    }

    return prev;    // prev 現在指向新的 head
}
```

> **MCU 注意**：遞迴版本的 Stack 使用量 = 串列長度 × Stack Frame 大小。
> 在 Stack 只有 1KB 的 Task 上，100 個節點就會 Stack Overflow。
> MCU 上永遠優先使用迭代版本。

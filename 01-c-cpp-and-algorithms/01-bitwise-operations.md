# Bitwise 操作 — MCU 工程師的母語

> 在 MCU 開發中，幾乎所有硬體暫存器操作都是 Bitwise 操作。這不是「演算法題」，而是 **日常工作**。

---


## 零基礎入口

### 先備知識
二進位/十六進位轉換、AND/OR/XOR 基本語意。

### 白話版
位元操作就是用最便宜的 CPU 指令直接改旗標與欄位，常比算術更快更可控。

### OpenBMC 對照
OpenBMC 也常用 bit mask 解 GPIO/狀態寄存器；MCU 則更頻繁直接操作 register bits。

### 最小練習
實作 `set_bit/clear_bit/test_bit` 三個 inline 函式，並用 0xA5 驗證輸出。

### 常見卡點
mask 寫錯位移方向，或把 `|` 與 `||` 混用。

## 1. 四大基本巨集

```c
/* ===== 標準 Bitwise 操作巨集 ===== */

// 設定第 n 個 bit 為 1
#define BIT_SET(reg, n)     ((reg) |=  (1U << (n)))

// 清除第 n 個 bit 為 0
#define BIT_CLEAR(reg, n)   ((reg) &= ~(1U << (n)))

// 翻轉第 n 個 bit
#define BIT_TOGGLE(reg, n)  ((reg) ^=  (1U << (n)))

// 檢查第 n 個 bit 是否為 1（回傳非零值表示 1）
#define BIT_CHECK(reg, n)   ((reg) &   (1U << (n)))
```

**為什麼用 `1U` 而不是 `1`？**

```c
// 危險：1 是 signed int，左移到 bit 31 時觸發 Undefined Behavior
#define BAD_SET(reg, n)  ((reg) |= (1 << (n)))   // ← UB when n == 31

// 安全：1U 是 unsigned int，左移 31 位是明確定義的行為
#define GOOD_SET(reg, n) ((reg) |= (1U << (n)))   // ← Well-defined
```

> **MISRA C Rule 12.2**：移位運算的右運算元不得大於或等於左運算元的位元寬度。
> **MISRA C Rule 10.1**：不應對有號整數進行位元運算。

---

## 2. 多位元欄位操作巨集（Bit Field 操作）

硬體暫存器中，一個功能欄位通常佔據多個 bit（例如 bit[7:4] 控制波特率）。

```c
/* ===== 多位元欄位操作 ===== */

// 在 reg 中，從 bit pos 開始，取 width 個 bit 的遮罩
// 例：BITMASK(4, 3) → 生成 0b01110000 (bit 6:4 都是 1)
#define BITMASK(pos, width) \
    ((uint32_t)(((width) >= 32U) ? 0xFFFFFFFFUL : ((1UL << (width)) - 1UL)) << (pos))

// 從 reg 中擷取 bit field 的值
// 例：FIELD_GET(0xA5, 4, 4) → 取 bit[7:4] → 結果 0x0A
#define FIELD_GET(reg, pos, width) \
    (((reg) & BITMASK(pos, width)) >> (pos))

// 將 val 寫入 reg 中的 bit field（保留其他 bit 不變）
// 例：FIELD_SET(reg, 4, 4, 0x0B) → 把 bit[7:4] 設為 0x0B
#define FIELD_SET(reg, pos, width, val) \
    ((reg) = ((reg) & ~BITMASK(pos, width)) | ((((uint32_t)(val)) << (pos)) & BITMASK(pos, width)))

> ⚠️ **進階補充**：`BITMASK(pos, width)` 在 `width == 0` 或 `width >= 32` 時最容易踩到 shift UB。
> 實務上建議搭配 `static_assert(width <= 32)`（若 width 為常數）或在執行期檢查參數範圍。
```

---

## 3. 常用 Bitwise 技巧

```c
// 1. 判斷一個數是否為 2 的冪次
//    原理：2 的冪次只有一個 bit 為 1，n-1 會讓那個 bit 變 0、以下全變 1
bool is_power_of_2(uint32_t n) {
    return (n != 0) && ((n & (n - 1)) == 0);
}

// 2. 計算 set bits 數量 (Population Count / Hamming Weight)
//    Brian Kernighan's Algorithm — 每次清除最低位的 set bit
uint32_t count_set_bits(uint32_t n) {
    uint32_t count = 0;
    while (n) {
        n &= (n - 1);  // 清除最低位的 1
        count++;
    }
    return count;
}

// 3. 取得最低位的 set bit（Isolate Lowest Set Bit）
//    常用於 NVIC pending interrupt 掃描
uint32_t lowest_set_bit(uint32_t n) {
    return n & (-n);  // 利用二補數的特性
}

> ⚠️ **進階補充**：若 `n` 是 signed 型別，`-n` 可能觸發 signed overflow UB。
> 這個技巧請固定使用 unsigned 型別（例如 `uint32_t`）。

// 4. 不用臨時變數交換兩個值（XOR Swap）
//    ⚠️ 面試常考，但實務中不推薦（可讀性差、且 a == b 時失效）
void xor_swap(int *a, int *b) {
    if (a != b) {       // ← 防禦：a 和 b 指向同一位址時會歸零
        *a ^= *b;
        *b ^= *a;
        *a ^= *b;
    }
}

// 5. 將 n 向上對齊到最近的 alignment 倍數
//    ⚠️ 注意：alignment 必須是 2 的冪次 (如 4, 8, 16)
//    原理：當 alignment 是 2 的冪次時，(alignment) - 1 會產生一個低位全為 1 的 Mask (例如 alignment=4，則 3 也就是二進位的 ...0011)。
//          將這個 Mask 反轉 `~` 會變成 ...1100，這樣做 Bitwise AND 就能強制清除最低幾位，實現對齊。
//    常用於 DMA buffer 對齊或 Cache line 對齊
#define ALIGN_UP(n, alignment) \
    (((n) + (alignment) - 1U) & ~((alignment) - 1U))
// 例：ALIGN_UP(13, 4) → 16
// 例：ALIGN_UP(16, 4) → 16
```

---

## 4. 實際硬體暫存器操作範例

```c
// 假設 GPIO 暫存器基址 (以 STM32F4 為例)
#define GPIOA_BASE      0x40020000U
#define GPIO_MODER      (*(volatile uint32_t *)(GPIOA_BASE + 0x00))
#define GPIO_ODR        (*(volatile uint32_t *)(GPIOA_BASE + 0x14))
#define GPIO_BSRR       (*(volatile uint32_t *)(GPIOA_BASE + 0x18))

// 設定 PA5 為 General Purpose Output (MODER bit[11:10] = 01)
void gpio_init_pa5_output(void) {
    // Step 1: 清除 MODER5 欄位 (bit[11:10])
    GPIO_MODER &= ~(0x3U << 10);
    // Step 2: 設定為 Output Mode (01)
    GPIO_MODER |=  (0x1U << 10);
}

// 使用 BSRR（Bit Set/Reset Register）原子性操作 — 推薦方式
void gpio_set_pa5(void) {
    GPIO_BSRR = (1U << 5);      // 寫 bit[5] 設定 PA5 為 High
}

void gpio_reset_pa5(void) {
    GPIO_BSRR = (1U << (5 + 16)); // 寫 bit[21] 設定 PA5 為 Low
}
```

> **為什麼用 BSRR 而不是直接寫 ODR？**
> 直接寫 `ODR |= (1U << 5)` 是 Read-Modify-Write 操作，在 ISR 和 Task 同時操作 GPIO 時會有 Race Condition。
> BSRR 是 **Write-only、硬體保證原子性** 的，一條指令完成，不需要 Critical Section。

---

## 面試題

### Q1：請寫出 Set / Clear / Toggle / Check 一個 bit 的巨集

**難度**：基礎 | **出現率**：幾乎必考 | **時間限制**：30 秒內完成

#### 面試官的意圖

這是 warm-up 題，但細節可以暴露你的功力。面試官會看：
1. 你是否用 `1U` 而不是 `1`
2. 你是否對每個參數加上 `()` 防止巨集展開問題
3. 你能不能解釋為什麼要這樣做

#### 標準答案

見上方第 1 節。

#### 常見陷阱

| 錯誤寫法 | 問題 |
|----------|------|
| `1 << n` 而非 `1U << n` | `n = 31` 時，signed left shift 是 UB |
| `reg |= 1 << n` 而非 `(reg) |= (1U << (n))` | 巨集展開時運算子優先權可能出錯 |
| `BIT_CHECK` 回傳 `bool` | 原始版本回傳非零值（可能不是 1），如需要 0/1 可用 `!!` |

#### 延伸追問：如何寫一個設定多個連續 bit 的巨集？

```c
#define FIELD_SET(reg, pos, width, val)                           \
    do {                                                          \
        (reg) &= ~(((1U << (width)) - 1U) << (pos));             \
        (reg) |=  (((val) & ((1U << (width)) - 1U)) << (pos));   \
    } while (0)
```

**Q：為什麼 `do { ... } while(0)` 不用 `{ }` 就好？**

> 「如果只用 `{ }`，遇到 `if (x) MACRO(); else ...` 時，
> 展開後 `}` 和 `;` 之間會多出一個空語句，導致 `else` 無法匹配 `if`。
> `do { ... } while(0)` 吃掉了尾部的 `;`，行為和單一語句完全一致。」

---

### Q2：不使用臨時變數和算術運算，交換兩個整數的值

**難度**：基礎 | **出現率**：高 | **時間限制**：1 分鐘

#### 標準答案

```c
void swap(int *a, int *b) {
    if (a == b) return;     // ← 防禦！a 和 b 指向同一位址時 XOR 會歸零
    *a ^= *b;
    *b ^= *a;
    *a ^= *b;
}
```

#### 必須主動提出的陷阱

> 「這個技巧有一個危險的 edge case：如果 `a` 和 `b` 指向同一個記憶體位址，
> 第一步 `*a ^= *b` 會讓該位址變成 0，然後整個值就丟失了。
> 所以實務上我更推薦用臨時變數，因為現代編譯器對臨時變數的 swap 會優化得非常好。」

---

### Q3：寫一個函式，計算一個 32-bit 整數中有多少個 bit 是 1

**難度**：中等 | **出現率**：高 | **時間限制**：3 分鐘

#### 層級一（及格）：逐 bit 檢查

```c
uint32_t popcount_naive(uint32_t n) {
    uint32_t count = 0;
    for (int i = 0; i < 32; i++) {
        if (n & (1U << i)) count++;
    }
    return count;
}
```

#### 層級二（良好）：Brian Kernighan's Algorithm

```c
uint32_t popcount_kernighan(uint32_t n) {
    uint32_t count = 0;
    while (n) {
        n &= (n - 1);  // 清除最低位的 1
        count++;
    }
    return count;
}
```

#### 層級三（優秀）：使用編譯器內建 / 硬體指令

```c
uint32_t popcount_builtin(uint32_t n) {
    return __builtin_popcount(n);   // GCC/Clang 內建
}
```

---

### Q4：寫一個巨集，將 32-bit 值的 byte order 反轉 (Big Endian ↔ Little Endian)

**難度**：中等 | **出現率**：高（通訊協定相關） | **時間限制**：3 分鐘

#### 標準答案

```c
#define BYTE_SWAP_32(x) \
    (((x) & 0xFF000000U) >> 24 | \
     ((x) & 0x00FF0000U) >> 8  | \
     ((x) & 0x0000FF00U) << 8  | \
     ((x) & 0x000000FFU) << 24)

#define BYTE_SWAP_16(x) \
    (((x) & 0xFF00U) >> 8 | \
     ((x) & 0x00FFU) << 8)
```

#### 進階答案：使用 ARM 指令

```c
static inline uint32_t byte_swap_32(uint32_t x) {
    return __builtin_bswap32(x);    // 編譯器會生成 REV 指令
}
```

#### 延伸追問：收到 Big Endian 的 MCTP 封包欄位怎麼讀取？

```c
typedef struct __attribute__((packed)) {
    uint8_t  msg_type;
    uint8_t  flags;
    uint16_t payload_length_be;  // Big Endian!
} mctp_header_t;

uint16_t get_payload_length(const mctp_header_t *hdr) {
    uint16_t raw;
    memcpy(&raw, &hdr->payload_length_be, sizeof(raw));  // 避免 unaligned access
    return BYTE_SWAP_16(raw);
}
```

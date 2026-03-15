# Module 01：綜合面試題 — 跨主題情境題

> 以下題目涵蓋多個 C 語言知識點的綜合應用，
> 包含 Bug 獵殺、ISR 除錯、以及 Function Pointer Table 設計等 MCU 實戰情境。

---


## 零基礎入口

### 先備知識
先完成本章 01~07 的最小練習。

### 白話版
QA 筆記用來練「解題過程」而非背答案，尤其是你如何驗證假設。

### OpenBMC 對照
可對照 OpenBMC code review：不只要能寫，還要能說明為何這樣寫更安全。

### 最小練習
挑兩題，先口頭說解法再寫 code，最後補上測試案例。

### 常見卡點
只講理想情境，沒提 edge case 與失敗處理。

## Q1：找出以下程式碼中的所有 bug

**難度**：高 | **出現率**：中 | **時間限制**：5 分鐘

```c
#define BUFFER_SIZE 10

void process_data(void) {
    int buffer[BUFFER_SIZE];
    int i;

    // Bug 1（請指出）：這個迴圈條件會造成什麼邊界錯誤？
    for (i = 0; i <= BUFFER_SIZE; i++) {
        buffer[i] = i * 2;
    }

    // Bug 2（請指出）：這段在韌體/MCU 情境下有哪些風險與缺陷？
    char *msg = malloc(64);
    strcpy(msg, "Hello");
    printf("%s\n", msg);

    // Bug 3（請指出）：這個條件式在 ptr==NULL 時會發生什麼？
    int *ptr = NULL;
    if (ptr != NULL || *ptr == 0) {
        printf("ptr is valid\n");
    }

    // Bug 4（請指出）：unsigned 計算會導致什麼反直覺結果？
    unsigned int x = 5;
    if (x - 10 > 0) {
        printf("This should not print\n");
    }
}
```

### 標準答案

| Bug | 位置 | 問題 | 修正 |
|-----|------|------|------|
| **Bug 1** | `i <= BUFFER_SIZE` | Off-by-one：存取 `buffer[10]` 但陣列只有 index 0~9 | 改為 `i < BUFFER_SIZE` |
| **Bug 2** | `malloc` 無檢查 | 1. 未檢查 NULL 2. MCU 上不應該用 `malloc` 3. 沒有 `free` | 使用靜態 buffer |
| **Bug 3** | `\|\|` 短路求值方向錯誤 | `ptr == NULL` 時第二個條件 `*ptr == 0` 仍會被求值 → NULL dereference | 改為 `&&` |
| **Bug 4** | Unsigned 減法下溢 | `5 - 10` 在 unsigned 下溢為巨大正數，永遠 `> 0` | 改為 `if (x > 10)` |

---

## Q2：這段 ISR 程式碼有什麼問題？

**難度**：高 | **出現率**：高（MCU 專屬） | **時間限制**：3 分鐘

```c
volatile bool data_ready = false;
uint8_t rx_data[256];
uint32_t rx_index = 0;

void UART_IRQHandler(void) {
    uint8_t byte = UART->DR;

    rx_data[rx_index] = byte;
    rx_index++;

    if (rx_index >= 256) {
        rx_index = 0;
    }

    if (byte == '\n') {
        data_ready = true;
        printf("Received: %s\n", rx_data);  // ← 請指出：為何在 ISR 內 printf 是高風險/常被禁止？
    }
}
```

### 標準答案

| 問題 | 嚴重性 | 說明 |
|------|--------|------|
| **ISR 中呼叫 printf** | **致命** | printf 常是 blocking、使用大量 Stack、可能有 mutex → 強烈不建議（多數韌體政策視為禁止） |
| **rx_index 沒有 volatile** | 高 | ISR 修改，main 也可能讀取 → 需要 volatile |
| **rx_data 沒有保護** | 高 | ISR 寫入同時 main 可能讀取 → Race Condition |
| **沒有 Ring Buffer** | 中 | 線性 buffer 溢位時重置為 0，可能覆蓋未處理資料 |
| **沒有 null-terminate** | 中 | 當字串印出時沒有 `\0` 結尾 |

**修正後的版本**：

```c
static volatile bool data_ready = false;
static volatile uint8_t rx_byte;

void UART_IRQHandler(void) {
    rx_byte = UART->DR;
    if (rx_byte == '\n') {
        data_ready = true;
    }
    ring_buf_push(&uart_rx_buf, rx_byte);
    // 不做任何 printf、不做任何複雜處理
}

void uart_task(void *param) {
    while (1) {
        if (data_ready) {
            data_ready = false;
            process_received_line(&uart_rx_buf);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
```

---

## Q3：寫一個 Function Pointer Table（跳轉表）來處理不同的命令

**難度**：中等 | **出現率**：中高 | **時間限制**：5 分鐘

### 面試官的意圖

Function Pointer Table 是 MCU 開發的核心設計模式。MCTP/PLDM 的 Message Handler 就是用這種模式。

### 標準答案

```c
typedef enum {
    CMD_GET_VERSION     = 0x00,
    CMD_GET_TEMPERATURE = 0x01,
    CMD_SET_CONFIG      = 0x02,
    CMD_RESET           = 0x03,
    CMD_MAX
} cmd_id_t;

typedef int (*cmd_handler_t)(const uint8_t *req, size_t req_len,
                              uint8_t *resp, size_t *resp_len);

static int handle_get_version(const uint8_t *req, size_t req_len,
                               uint8_t *resp, size_t *resp_len) {
    resp[0] = 1; resp[1] = 0; resp[2] = 3;
    *resp_len = 3;
    return 0;
}

static int handle_get_temperature(const uint8_t *req, size_t req_len,
                                   uint8_t *resp, size_t *resp_len) {
    int32_t temp = read_temperature_sensor();
    memcpy(resp, &temp, sizeof(temp));
    *resp_len = sizeof(temp);
    return 0;
}

// ... 其他 handler ...

static const cmd_handler_t cmd_handlers[CMD_MAX] = {
    [CMD_GET_VERSION]     = handle_get_version,
    [CMD_GET_TEMPERATURE] = handle_get_temperature,
    [CMD_SET_CONFIG]      = handle_set_config,
    [CMD_RESET]           = handle_reset,
};

int dispatch_command(cmd_id_t cmd, const uint8_t *req, size_t req_len,
                     uint8_t *resp, size_t *resp_len) {
    if (cmd >= CMD_MAX) return -1;
    if (cmd_handlers[cmd] == NULL) return -2;
    return cmd_handlers[cmd](req, req_len, resp, resp_len);
}
```

**為什麼不用 `switch-case`？**

> 「跳轉表的 dispatch 是 **O(1)**，switch-case 可能是 **O(n)**。
> 更重要的是可擴展性：PLDM 定義了幾十種 Command Type，用 switch-case 嵌套會變成維護地獄。」

---

## Q4：以下程式碼有什麼問題？

**難度**：中高 | **出現率**：高 | **時間限制**：2 分鐘

```c
char *get_greeting(void) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "Hello, World!");
    return buffer;
}
```

### 標準答案

> 「`buffer` 是區域變數，存在 Stack 上。函式返回後 Stack Frame 被回收，
> 回傳的指標指向已回收的 Stack 區域 — 這是 **Dangling Pointer**。」

**修正方法（依 MCU 情境排序）**：

```c
// 方法 1（最推薦）：呼叫端提供 buffer
void get_greeting(char *buf, size_t buf_size) {
    snprintf(buf, buf_size, "Hello, World!");
}

// 方法 2：使用 static（注意：非 re-entrant）
const char *get_greeting(void) {
    static char buffer[32];
    snprintf(buffer, sizeof(buffer), "Hello, World!");
    return buffer;
}

// 方法 3：回傳字串常量（如果內容固定）
const char *get_greeting(void) {
    return "Hello, World!";  // ← 存在 Flash .rodata，永遠有效
}
```

---

## Q5：實作一個 Type-safe 的 `MAX` 巨集

**難度**：中高 | **出現率**：中

### 簡單版本的問題

```c
#define MAX(a, b)   ((a) > (b) ? (a) : (b))
// 問題：double evaluation — MAX(i++, j) 會讓 i 被 increment 兩次
```

### GCC Extension 版本（MCU 常用）

```c
#define MAX(a, b) ({            \
    typeof(a) _a = (a);         \
    typeof(b) _b = (b);         \
    _a > _b ? _a : _b;          \
})
// a 和 b 各只被求值一次
```

---

## Q6：寫一個簡單的 CRC-8 計算函式

**難度**：中等 | **出現率**：中（通訊協定相關）

### 基本版本（Bit-by-bit）

```c
// SMBus PEC 使用的 CRC-8-ATM (polynomial 0x07)
uint8_t crc8(const uint8_t *data, size_t len) {
    uint8_t crc = 0x00;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x07;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}
```

### 優化版本（Lookup Table）

```c
static const uint8_t crc8_table[256] = { /* 預先計算 */ };

uint8_t crc8_fast(const uint8_t *data, size_t len) {
    uint8_t crc = 0x00;
    for (size_t i = 0; i < len; i++) {
        crc = crc8_table[crc ^ data[i]];
    }
    return crc;
}
// Lookup table 佔 256 bytes Flash，但速度快 8 倍
```

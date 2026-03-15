# 白板題：記憶體操作實作

> 手寫 `memcpy`、`memmove`、`strlen`、`strcmp` 是 MCU 面試的經典白板題。
> 面試官看的是你的防禦性程式設計、邊界處理、以及對 C 標準的理解。

---


## 零基礎入口

### 先備知識
會用 memcpy/memset，理解 byte-level copy。

### 白話版
白板題常考你是否知道 memory API 邊界：overlap、alignment、undefined 行為。

### OpenBMC 對照
OpenBMC 韌體更新或封包處理同樣仰賴安全的 memory 操作，錯誤會變成安全漏洞。

### 最小練習
手寫一版安全 `memmove`（處理重疊），再與 libc 行為比對。

### 常見卡點
把 `memcpy` 用在重疊區塊，測試一時過但實際執行不穩。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. `my_memcpy` — 基本版

```c
#include <stdint.h>   // uintptr_t

void *my_memcpy(void *dest, const void *src, size_t n) {
    if (dest == NULL || src == NULL) {
        return NULL;
    }

    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;

    while (n--) {
        *d++ = *s++;
    }

    return dest;    // 回傳 dest 以支援鏈式呼叫
}
```

---

## 2. `my_memcpy` — Word-aligned 優化版

```c
void *my_memcpy(void *dest, const void *src, size_t n) {
    if (dest == NULL || src == NULL) return NULL;
    if (n == 0) return dest;

    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;

    // Phase 1: 逐 byte 複製，直到 dest 對齊到 4-byte 邊界
    while (n > 0 && ((uintptr_t)d & 3)) {
        *d++ = *s++;
        n--;
    }

    // Phase 2: 以 4 bytes (word) 為單位複製
    if (((uintptr_t)s & 3) == 0) {
        uint32_t *d32 = (uint32_t *)d;
        const uint32_t *s32 = (const uint32_t *)s;
        while (n >= 4) {
            *d32++ = *s32++;
            n -= 4;
        }
        d = (uint8_t *)d32;
        s = (const uint8_t *)s32;
    }

    // Phase 3: 複製剩餘的 bytes
    while (n--) {
        *d++ = *s++;
    }

    return dest;
}
```

> ⚠️ **進階補充**：上面是「面試教學版」。標準函式 `memcpy` 不會在 `dest/src == NULL` 時回傳錯誤碼；
> 只要呼叫端傳入無效指標且 `n > 0`，行為就是 UB。產品程式可另外封裝 `safe_memcpy()` 做參數檢查。

---

## 3. `my_memmove` — 處理重疊區域

```c
void *my_memmove(void *dest, const void *src, size_t n) {
    if (dest == NULL || src == NULL || n == 0) {
        return dest;
    }

    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;

    if (d < s || d >= s + n) {
        // 不重疊或 dest 在 src 前面 → 從前往後複製
        while (n--) {
            *d++ = *s++;
        }
    } else {
        // 重疊且 dest 在 src 後面 → 必須從後往前複製
        d += n;
        s += n;
        while (n--) {
            *(--d) = *(--s);
        }
    }

    return dest;
}
```

**面試追問：為什麼 `memcpy` 不處理重疊？**

> 「依照 C 標準 (C11 7.24.2.1)，`memcpy` 在 source 和 destination 重疊時是 Undefined Behavior。
> 這個設計是故意的：不檢查重疊讓 `memcpy` 可以用更高效的方式實作（例如 DMA）。
> `memmove` 才是安全處理重疊的版本。」

---

## 4. `my_strlen` / `my_strcmp`

```c
size_t my_strlen(const char *str) {
    if (str == NULL) return 0;
    const char *p = str;
    while (*p != '\0') {
        p++;
    }
    return (size_t)(p - str);
}

int my_strcmp(const char *s1, const char *s2) {
    if (s1 == NULL || s2 == NULL) {
        return (s1 == s2) ? 0 : (s1 ? 1 : -1);
    }
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return (unsigned char)*s1 - (unsigned char)*s2;
    //     ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
    //     ⚠️ 必須轉為 unsigned char 比較！
    //     否則 char 是 signed 時，0x80 以上的字元會被當成負數
}
```

---

## 面試題

### Q1：手寫 `memcpy`，要求處理所有邊界條件

**難度**：中高 | **出現率**：非常高 | **時間限制**：5 分鐘

面試官看的不是逐 byte 複製（人人都會），而是：
1. 是否處理了 NULL 指標
2. 是否處理了 n = 0
3. 是否知道 `memcpy` 不處理重疊
4. 能不能寫出 word-aligned 的優化版本

### Q2：手寫反轉字串 (In-place String Reverse)

**難度**：基礎 | **出現率**：高 | **時間限制**：3 分鐘

```c
void str_reverse(char *str) {
    if (str == NULL) return;
    size_t len = strlen(str);
    if (len <= 1) return;

    char *left = str;
    char *right = str + len - 1;

    while (left < right) {
        char tmp = *left;
        *left = *right;
        *right = tmp;
        left++;
        right--;
    }
}
```

#### 延伸：反轉句子中的單字順序 ("hello world" → "world hello")

```c
// 經典兩步反轉法：
// Step 1: 反轉整個字串 → "dlrow olleh"
// Step 2: 反轉每個單字 → "world hello"
// 時間 O(n)，空間 O(1) — 完全 in-place，MCU 友善
```

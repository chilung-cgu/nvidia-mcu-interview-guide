# 未定義行為 (Undefined Behavior) — MCU 的頭號敵人

> 在 MCU 開發中，Undefined Behavior (UB) 是你的頭號敵人。
> Linux 上 UB 可能只是程式崩潰，MCU 上 UB 可能讓硬體處於不安全狀態。

---

## 1. 常見的 UB 類型

| UB 類型 | 範例 | MCU 上的後果 |
|---------|------|-------------|
| Signed Integer Overflow | `INT_MAX + 1` | 編譯器可能優化掉你的溢位檢查 |
| Shift 超過位元寬度 | `1 << 32` (32-bit int) | 結果不可預測 |
| Null Pointer Dereference | `*(int*)NULL` | Hard Fault（但 Cortex-M 位址 0 可能是合法的！） |
| 使用未初始化的變數 | `int x; return x;` | 值取決於 Stack 上的殘留 |
| Strict Aliasing Violation | `*(float*)&int_val` | 編譯器可能產生錯誤的優化 |
| 存取超出陣列邊界 | `arr[10]` (size 10) | 覆蓋相鄰記憶體 — 靜默損毀 |

---

## 2. Strict Aliasing 與 `memcpy` 的正確用法

```c
// 錯誤：Strict Aliasing Violation (UB)
uint32_t reg_val = *(uint32_t *)&float_val;

// 正確：使用 memcpy（編譯器會優化成一條指令）
uint32_t reg_val;
memcpy(&reg_val, &float_val, sizeof(reg_val));

// 正確：使用 union (C11 允許，但 C++ 中是 UB！)
union {
    float f;
    uint32_t u;
} converter;
converter.f = float_val;
uint32_t reg_val = converter.u; 
// ⚠️ 面試陷阱：在此場景下使用 `union` 進行 Type Punning，在 C99/C11 語言標準中是合法的 (Well-defined)。
// 但是在 **C++ 標準**中，讀取非最近寫入的 union 成員是明確的 **Undefined Behavior (UB)**！
// 因此在 C/C++ 混用的專案或編譯器中，一律推薦使用 `memcpy`，或者 C++20 的 `std::bit_cast`。
```

---

## 面試題

### Q1：以下程式碼中有什麼 Undefined Behavior？

```c
unsigned int x = 5;
if (x - 10 > 0) {
    printf("This should not print\n");
}
```

#### 標準答案

> 「嚴格來說這不是 UB，但是一個常見的邏輯 bug。
> `5 - 10` 在 unsigned 下溢為 4294967291（一個巨大的正數），
> 所以條件永遠為 true。安全做法是 `if (x > 10)` 直接避免減法。」

### Q2：為什麼 `*(float *)&int_val` 是 UB？正確做法是什麼？

#### 標準答案

> 「C 標準的 Strict Aliasing Rule 規定：不能透過不同型別的指標存取同一塊記憶體
> （例外：`char*` 和 `unsigned char*`）。違反此規則時，
> 編譯器可能因為優化而產生錯誤的程式碼。正確做法是用 `memcpy` 或 `union`。」

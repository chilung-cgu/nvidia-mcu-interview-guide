# 未定義行為 (Undefined Behavior) — MCU 的頭號敵人

> 在 MCU 開發中，Undefined Behavior (UB) 是你的頭號敵人。
> Linux 上 UB 可能只是程式崩潰，MCU 上 UB 可能讓硬體處於不安全狀態。

---


## 零基礎入口

### 先備知識
知道 C 標準不保證所有行為、會看 compiler warning。

### 白話版
UB 不是「偶爾錯」，而是「編譯器可任意處理」。面試重點是你能否主動避開。

### OpenBMC 對照
OpenBMC 長壽命服務也怕 UB，因為不同 toolchain/optimization 會放大隱患。

### 最小練習
收集 3 個常見 UB（越界、signed overflow、use-after-free），各寫 10 行最小重現。

### 常見卡點
把目前平台上看似正常當作 UB 無害證據。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. 常見的 UB 類型

| UB 類型 | 範例 | MCU 上的後果 |
|---------|------|-------------|
| Signed Integer Overflow | `INT_MAX + 1` | 編譯器可能優化掉你的溢位檢查 |
| Shift 超過位元寬度 | `1 << 32` (32-bit int) | 結果不可預測 |
| Null Pointer Dereference | `*(int*)NULL` | 這是 UB；有些 MCU 可能直接 Fault，也可能讀到位址 0 映射內容而形成「靜默錯誤」 |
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

// 可行但需謹慎：union type punning（不同編譯器規則差異較大）
union {
    float f;
    uint32_t u;
} converter;
converter.f = float_val;
uint32_t reg_val = converter.u; 
// ⚠️ 待查證：union type punning 在 C 的不同標準與編譯器文件中有實作定義差異，
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
// 某些情況能運作但可攜性不如 memcpy。C++ 中也有別名規則限制與 active member 議題。
// 在跨編譯器/跨語言專案，建議優先使用 memcpy（或 C++20 的 std::bit_cast）。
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

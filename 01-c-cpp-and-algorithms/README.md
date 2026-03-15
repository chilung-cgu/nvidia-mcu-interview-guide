# Module 01：C/C++ 與資料結構演算法核心特訓

> **JD 對應**：*Strong programming skills in C/C++, algorithms, and data structures.*
>
> 這是 NVIDIA MCU Firmware Engineer 面試的 **第一道關卡**。面試官會要求你在白板上
> 手寫沒有漏洞的 C 程式碼，考的不是你能不能「寫出來」，而是你能不能「寫對、寫完整、考慮所有邊界」。

---


## 零基礎入口

### 先備知識
C pointer、array、function 基礎；可編譯執行簡單程式。

### 白話版
此模組是 MCU 面試「硬實力區」。核心是：你是否能在受限資源下寫出可預測、可除錯的 C/C++。

### OpenBMC 對照
OpenBMC 裡 driver 或 low-level utility 同樣依賴這些基礎；MCU 面試只是把限制條件更嚴格。

### 最小練習
每天一題 bitwise + 一題 pointer trace，手算後再用編譯器驗證。

### 常見卡點
只靠 IDE 自動補全，不手推記憶體與位元變化。

### 零基礎閱讀順序
1. [01-bitwise-operations.md](01-bitwise-operations.md)
2. [02-pointers-and-function-pointers.md](02-pointers-and-function-pointers.md)
3. [03-volatile-const-static-inline.md](03-volatile-const-static-inline.md)
4. [04-memory-layout-and-alignment.md](04-memory-layout-and-alignment.md)
5. [05-data-structures-ringbuffer.md](05-data-structures-ringbuffer.md)
6. [06-memory-operations-whiteboard.md](06-memory-operations-whiteboard.md)
7. [07-undefined-behavior.md](07-undefined-behavior.md)
8. [QA-notes.md](QA-notes.md)

### 建議花法
- 先把 01~03 讀懂（約 2 小時），這三篇是後面所有題目的地基
- 04/06/07 屬於進階排錯向，可在第一輪先看「常見卡點」後再回來深讀
- 每日 20 分鐘白板練習：位元題 + 指標題各 1 題

## 本模組架構

| 檔案 | 主題 | 說明 |
|------|------|------|
| [01-bitwise-operations.md](01-bitwise-operations.md) | Bitwise 操作 | 四大巨集、多位元欄位操作、常用技巧、硬體暫存器實戰 |
| [02-pointers-and-function-pointers.md](02-pointers-and-function-pointers.md) | 指標大全 | Double Pointer、Function Pointer、HAL 實作、常見陷阱 |
| [03-volatile-const-static-inline.md](03-volatile-const-static-inline.md) | 關鍵字深度解析 | 每個關鍵字在 MCU 情境下的特殊意義 |
| [04-memory-layout-and-alignment.md](04-memory-layout-and-alignment.md) | 記憶體佈局與對齊 | Cortex-M 記憶體映射、Startup Code、Struct Padding |
| [05-data-structures-ringbuffer.md](05-data-structures-ringbuffer.md) | 資料結構實作 | Ring Buffer、靜態記憶體池、侵入式鏈結串列 |
| [06-memory-operations-whiteboard.md](06-memory-operations-whiteboard.md) | 白板題：記憶體操作 | memcpy、memmove、strlen、strcmp 手寫實作 |
| [07-undefined-behavior.md](07-undefined-behavior.md) | 未定義行為 | 常見 UB 類型、Strict Aliasing、MCU 上的後果 |
| [QA-notes.md](QA-notes.md) | 綜合面試題庫 | 跨主題的 Bug 獵殺題、ISR 除錯題、命令分派器設計 |

---

## 面試高頻考點排序

| 排名 | 考點 | 出現率 |
|------|------|--------|
| 1 | Bitwise 巨集操作 (Set/Clear/Toggle/Check) | 幾乎必考 |
| 2 | `volatile` 的三大使用場景 | 幾乎必考 |
| 3 | 手寫 `memcpy` / `memmove` | 非常高 |
| 4 | struct padding 計算 | 非常高 |
| 5 | Function Pointer 的應用 | 高 |
| 6 | Ring Buffer 實作 | 高 |
| 7 | `const`, `static` 在 MCU 情境的意義 | 高 |
| 8 | Double Pointer 刪除 Linked List 節點 | 中高 |
| 9 | `inline` 的限制與注意事項 | 中 |
| 10 | Undefined Behavior 辨識 | 中 |

---

## 自我檢測

在進入面試前，你應該能夠：
- [ ] 30 秒內寫出 `BIT_SET` / `BIT_CLEAR` / `BIT_TOGGLE` / `BIT_CHECK` 巨集
- [ ] 解釋 `1U` vs `1` 的差異以及 MISRA C 的規定
- [ ] 手寫完整的 Ring Buffer（含 push/pop/full/empty），沒有 bug
- [ ] 畫出任意 struct 的記憶體佈局（含 padding）
- [ ] 解釋 `volatile` 為什麼不能解決 Race Condition

---

> **下一模組**：[02-mcu-and-peripherals](../02-mcu-and-peripherals/README.md) — 微控制器與底層硬體介面

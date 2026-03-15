# 記憶體佈局與對齊 (Memory Layout & Alignment)

> 理解 MCU 的記憶體佈局是寫出正確 Firmware 的前提。面試中 struct padding 計算幾乎必考。

---


## 零基礎入口

### 先備知識
struct、padding 基本概念；知道 sizeof。

### 白話版
記憶體佈局決定效能與 ABI，相同欄位順序不同就可能影響傳輸封包與 DMA。

### OpenBMC 對照
OpenBMC 與 BMC firmware 溝通時也要注意 packed/alignment，否則資料解碼錯位。

### 最小練習
寫兩個 struct（不同欄位排序），比較 `sizeof` 與 offset。

### 常見卡點
誤用 `__attribute__((packed))` 導致未對齊存取成本上升或 fault。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. Cortex-M 典型記憶體映射

```
┌──────────────────────────────────────────┐  0xFFFFFFFF
│  System (Private Peripheral Bus)          │
│  NVIC, SysTick, SCB, Debug               │  0xE0000000
├──────────────────────────────────────────┤
│  External Device                          │
│  (外部記憶體/裝置)                        │  0xA0000000
├──────────────────────────────────────────┤
│  External RAM                             │
│  (外擴 SRAM/SDRAM)                       │  0x60000000
├──────────────────────────────────────────┤
│  Peripheral                               │
│  GPIO, UART, SPI, I2C, TIM...            │  0x40000000
├──────────────────────────────────────────┤
│  SRAM                                     │
│  ┌──────────────────────────────────┐    │
│  │  .data (已初始化全域/static 變數)  │    │  ← 從 Flash 複製來
│  │  .bss  (未初始化全域/static 變數)  │    │  ← startup code 清零
│  │  Heap  ↓ (向上生長，通常不用)       │    │
│  │  ...                               │    │
│  │  Stack ↑ (向下生長)                 │    │  ← MSP/PSP
│  └──────────────────────────────────┘    │  0x20000000
├──────────────────────────────────────────┤
│  Flash (Code)                             │
│  ┌──────────────────────────────────┐    │
│  │  Vector Table (中斷向量表)         │    │  0x08000000
│  │  .text (程式碼)                    │    │
│  │  .rodata (const 資料, 字串常數)    │    │
│  │  .data 初始值 (LMA)               │    │  ← 供 startup code 複製
│  └──────────────────────────────────┘    │  0x08000000
├──────────────────────────────────────────┤
│  Boot area / Alias                        │  0x00000000
└──────────────────────────────────────────┘
```

---

## 2. 各 Section 詳細說明

| Section | 存放位置 | 內容 | 範例 |
|---------|----------|------|------|
| `.text` | Flash | 機器碼（程式指令） | 所有函式的編譯結果 |
| `.rodata` | Flash | 唯讀常數資料 | `const` 全域變數、字串常量 |
| `.data` | SRAM (LMA 在 Flash) | 已初始化的全域/static 變數 | `int g_count = 42;` |
| `.bss` | SRAM | 未初始化的全域/static 變數（清零） | `static int counter;` |
| Stack | SRAM | 區域變數、函式參數、返回位址 | `int local_var;` |
| Heap | SRAM | 動態配置的記憶體（MCU 通常不用） | `malloc()` |

---

## 3. Startup Code 做了什麼？

```c
// 簡化版 startup code（實際是組合語言）
void Reset_Handler(void) {
    // 1. 從 Flash 複製 .data 段的初始值到 SRAM
    extern uint32_t _sdata, _edata, _sidata;
    uint32_t *src = &_sidata;  // Flash 中的 .data 初始值
    uint32_t *dst = &_sdata;   // SRAM 中的 .data 段起始
    while (dst < &_edata) {
        *dst++ = *src++;
    }

    // 2. 將 .bss 段清零
    extern uint32_t _sbss, _ebss;
    dst = &_sbss;
    while (dst < &_ebss) {
        *dst++ = 0;
    }

    // 3. 呼叫 C Runtime 初始化（C++ constructor 等）
    __libc_init_array();

    // 4. 跳轉到使用者的 main()
    main();
}
```

---

## 4. 對齊規則

ARM Cortex-M 對「不對齊存取」的容忍度會因核心版本與設定而異，基礎原則仍是盡量維持 **自然對齊 (Naturally Aligned)**：
- `uint8_t` → 任何位址都可以
- `uint16_t` → 位址必須是 2 的倍數
- `uint32_t` → 位址必須是 4 的倍數

在 Cortex-M0/M0+ 上，未對齊 halfword/word 存取通常會觸發 Fault；在 Cortex-M3/M4/M33 上多數情況可由硬體處理，
但可能造成額外週期，且若設定 `UNALIGN_TRP=1` 仍可能觸發 UsageFault。

> ⚠️ 待查證：不同廠商 MCU 對未對齊存取的實際行為可能受 AHB/APB bridge、匯流排寬度與 `CCR.UNALIGN_TRP` 設定影響。  
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
> 建議查閱：ARMv6-M/ARMv7-M/ARMv8-M Architecture Reference Manual，關鍵字 `unaligned access`, `UNALIGN_TRP`；
> 以及目標晶片 Reference Manual 的「System Control Block / Configuration and Control Register」章節。

---

## 5. 結構體填充 (Struct Padding)

```c
// 問題：以下 struct 佔多少 bytes？
struct Bad {
    uint8_t  a;    // 1 byte  → offset 0
                   // 3 bytes padding（對齊 b 到 4 的倍數）
    uint32_t b;    // 4 bytes → offset 4
    uint8_t  c;    // 1 byte  → offset 8
                   // 3 bytes padding（整個 struct 對齊到最大成員的倍數）
};
// 答案：sizeof(struct Bad) = 12 bytes（但實際資料只有 6 bytes）

// 優化：重新排列成員順序，按大小降序排列
struct Good {
    uint32_t b;    // 4 bytes → offset 0
    uint8_t  a;    // 1 byte  → offset 4
    uint8_t  c;    // 1 byte  → offset 5
                   // 2 bytes padding
};
// 答案：sizeof(struct Good) = 8 bytes（省了 4 bytes）

// 在 MCU 上，如果有 1000 個這樣的 struct，差異是 4KB RAM
// 在只有 64KB SRAM 的 MCU 上，這是 6.25% 的記憶體！
```

---

## 6. `__attribute__((packed))` — 取消填充

```c
// 用於與外部系統交換的封包結構（如 MCTP, PLDM, SPDM 封包）
typedef struct __attribute__((packed)) {
    uint8_t  msg_type;      // offset 0
    uint16_t payload_len;   // offset 1（不對齊！）
    uint32_t sequence_num;  // offset 3（不對齊！）
} protocol_header_t;
// sizeof = 7 bytes（沒有任何 padding）

// ⚠️ 陷阱：packed struct 的成員存取可能觸發 unaligned access
// 在部分 Cortex-M 與匯流排配置下可能 Fault，或至少造成效能下降
// 安全做法：使用 memcpy 來讀寫不對齊的欄位
uint32_t get_seq(const protocol_header_t *hdr) {
    uint32_t seq;
    memcpy(&seq, &hdr->sequence_num, sizeof(seq));
    return seq;
}
```

---

## 面試題

### Q1：以下 struct 的 sizeof 是多少？請畫出記憶體佈局。

**難度**：中等 | **出現率**：非常高 | **時間限制**：2 分鐘

```c
struct Example {
    char    a;
    int     b;
    char    c;
    short   d;
};
```

#### 標準答案（假設 32-bit ARM，自然對齊）

```
Offset  Size    Member      Padding 原因
──────  ──────  ──────      ────────────
0       1       a           -
1-3     3       (padding)   b 需要 4-byte 對齊
4-7     4       b           -
8       1       c           -
9       1       (padding)   d 需要 2-byte 對齊
10-11   2       d           -
12-15   4       (padding)   整個 struct 對齊到最大成員(int=4)的倍數

sizeof = 16 bytes（實際資料只有 1+4+1+2 = 8 bytes）
```

#### 延伸追問：如何優化到最小？

```c
struct OptimizedExample {
    int     b;      // offset 0,  4 bytes
    short   d;      // offset 4,  2 bytes
    char    a;      // offset 6,  1 byte
    char    c;      // offset 7,  1 byte
};
// sizeof = 8 bytes — 省了 50%!
```

**Q：用 `__attribute__((packed))` 可以嗎？**

> 「可以，但要付出代價：存取不對齊欄位在某些核心/設定會觸發 Fault，
> 在可容忍未對齊的平台也常有效能代價。**最佳做法通常是重新排列成員順序**，
> 只有協定 wire-format 必須逐 byte 對齊時才使用 `packed`。」

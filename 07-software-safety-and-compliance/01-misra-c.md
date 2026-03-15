# MISRA C — 安全關鍵系統的 C 語言規範

## 零基礎入口

### 先備知識

- 會讀基本 C 語法（pointer、if/for、struct）。
- 知道 embedded code 失誤可能造成安全風險，不只是程式 crash。
- 理解 static analysis 是「先找風險再上板」。

### 白話版

MISRA C 可以想成「在高風險環境寫 C 的交通規則」。不是要你寫得最短，而是讓 code 在團隊中可審查、可預測、可驗證。面試重點是你是否能把規則連到風險：例如隱式轉型可能造成控制邏輯偏差。

### OpenBMC 對照

- OpenBMC 雖不全面強制 MISRA，但很多規則精神一致：明確型別、錯誤處理、邊界檢查。
- 若你做過 firmware/driver，可舉例如何在 CI 加入 clang-tidy/cppcheck 近似 MISRA 的檢查策略。

### 最小練習

1. 找一段你自己的 C 程式（30-50 行），列出 3 個可能違反 MISRA 精神的寫法。
2. 針對每一點補上「風險→修正」對照。
3. 練習口述：為什麼這是 safety 問題而不只是 coding style。

### 常見卡點

- 把 MISRA 當背誦題，不會連到實際 bug 風險。
- 只說「工具會抓」，但答不出人工 review 要看什麼。
- 忽略 deviation process（何時可例外、如何記錄）。

> ⚠️ 進階補充：下方規則細項與題解屬於進階審查能力，初學可先掌握「規則背後的風險模型」。


> MISRA C 是汽車與安全關鍵產業的 C 語言 Coding Standard。
> 雖然 ERoT 不是汽車產品，但 NVIDIA 對安全韌體的品質要求同等嚴格。
> 面試不會考你背規則編號，但會考你 MISRA C 的**核心精神**和**影響你寫程式的方式**。

---

## 1. MISRA C 概述

### 1.1 什麼是 MISRA C

```
MISRA = Motor Industry Software Reliability Association
MISRA C = 一套針對 C 語言的程式碼規範，目的是：
  1. 避免 C 語言中的 Undefined Behavior
  2. 減少容易出錯的程式碼模式
  3. 提高程式碼的可讀性和可維護性
  4. 讓 Static Analysis 工具能有效檢查

版本：
  MISRA C:2004 → 舊版，142 條規則
  MISRA C:2012 → 現行版本，143 條 Guidelines
  MISRA C:2023 → 最新修訂（Amendment 3 + 4）
```

### 1.2 規則分類

| 類別 | 說明 | 範例 |
|------|------|------|
| **Mandatory** | 必須遵守，不可偏差 | 例如：不得違反語言層級限制（依版本規則定義） |
| **Required** | 應遵守，可申請偏差 (Deviation) | 例如：限制動態記憶體配置函式（如 Rule 21.3） |
| **Advisory** | 建議遵守，可依情境調整 | 例如：`goto` 不建議使用（如 Rule 15.1） |

---

## 2. 與 ERoT 開發最相關的 MISRA C 規則

### 2.1 記憶體安全

```c
// Rule 21.3: 不得使用 <stdlib.h> 的記憶體配置函式
// 理由：malloc/free 可能導致 Heap Fragmentation、Memory Leak、Use-after-free

// ❌ 違反 MISRA
void *buf = malloc(256);
// ... 使用 buf ...
free(buf);

// ✅ 符合 MISRA — 靜態配置
static uint8_t buf[256];

// ✅ 符合 MISRA — FreeRTOS 的 Static Allocation
static StaticTask_t task_tcb;
static StackType_t task_stack[256];
xTaskCreateStatic(task_func, "name", 256, NULL, 1, task_stack, &task_tcb);
```

### 2.2 控制流安全

```c
// Rule 16.4: switch 的每個 case 必須有 break 或 return
// 理由：Fall-through 是 C 語言最常見的 Bug 來源之一

// ❌ 違反 MISRA — 缺少 break（Fall-through）
switch (state) {
    case STATE_IDLE:
        init();
        // 忘記 break → 掉入下一個 case！
    case STATE_RUNNING:
        process();
        break;
}

// ✅ 符合 MISRA
switch (state) {
    case STATE_IDLE:
        init();
        break;  // 明確的 break
    case STATE_RUNNING:
        process();
        break;
    default:
        error_handler();  // 必須有 default
        break;
}

// Rule 15.1: 不得使用 goto
// 理由：goto 破壞結構化程式設計，難以做 Static Analysis
// ⚠️ 偏差：在某些 error cleanup 場景中，goto 可能比深度巢狀 if 更安全
//     需要正式的 Deviation Record
```

### 2.3 型別安全

```c
// Rule 10.3: 不得隱式窄化轉換
// 理由：資料可能被截斷而不被察覺

// ❌ 違反 MISRA
uint32_t big = 0x12345678;
uint16_t small = big;  // 隱式窄化 → 值變成 0x5678

// ✅ 符合 MISRA — 明確轉換
uint16_t small = (uint16_t)(big & 0xFFFFU); // 明確遮罩 + 轉換

// Rule 11.3: 不得在指標類型之間做 cast（少數例外）
// ERoT 中的例外：硬體暫存器存取
volatile uint32_t *reg = (volatile uint32_t *)0x40020000U;
// → 這是 MISRA 允許的 Deviation（需要文件記錄）
```

### 2.4 副作用與順序

```c
// Rule 13.2: 不得在運算式中使用有副作用的子運算式
// 理由：C 語言的求值順序在某些情況下是 Undefined

// ❌ 違反 MISRA
int x = a++ + a++;  // Undefined Behavior！

// ❌ 違反 MISRA
if (read_sensor(&val1) && read_sensor(&val2)) { ... }
// read_sensor 有副作用（修改硬體狀態），
// && 的短路評估可能不執行第二個 read_sensor

// ✅ 符合 MISRA
bool ok1 = read_sensor(&val1);
bool ok2 = read_sensor(&val2);
if (ok1 && ok2) { ... }
```

---

## 3. Static Analysis 工具

| 工具 | 類型 | MISRA 支援 | 常見場景 |
|------|------|-----------|---------|
| **Coverity** | 商用 | 完整 | 大型企業常見選項 |
| **Polyspace** | 商用 (MathWorks) | 完整 | 汽車/航太產業 |
| **PC-lint Plus** | 商用 | 完整 | 嵌入式產業廣泛使用 |
| **cppcheck** | 開源 | 部分 | CI/CD 整合 |
| **clang-tidy** | 開源 | 部分 | LLVM 生態整合 |
| **GCC -Wall -Wextra -Wpedantic** | 開源 | 間接 | 基本的編譯器警告 |

> **面試要點**：至少知道 Coverity 和 cppcheck。
> 如果你在 OpenBMC 中用過 clang-tidy 或 Coverity scan，建議主動提及具體案例。

---

## 4. 面試題與深度解析

### Q1：MISRA C 的核心精神是什麼？在 ERoT 開發中，你認為哪些規則最重要？

**面試官的意圖**：不是考你背規則，而是考你是否理解「為什麼要限制 C 語言的用法」。

#### 及格回答 (60 分)

```
MISRA C 是一套 Coding Standard，目的是寫出更安全的 C 程式碼。
不用 malloc，不用 goto，所有 switch 要有 default。
```

#### 良好回答 (80 分)

```
MISRA C 的核心精神：
  C 語言非常自由，但自由 = 容易犯錯。
  MISRA C 的目的是「限制 C 語言中已知會導致問題的用法」，
  讓 Static Analysis 工具能有效檢查，並減少人為失誤。

在 ERoT 開發中最重要的規則：

1. 禁止動態記憶體（Rule 21.3）→ 避免 Heap Fragmentation 和 Memory Leak
   MCU 的 SRAM 只有幾百 KB，一次 malloc 失敗就可能 Hard Fault。

2. 禁止 Undefined Behavior（多條規則）→ UB 在 MCU 上可能導致安全漏洞
   特別是 Buffer Overflow → 攻擊者可能取得程式控制權。

3. 型別安全（Rule 10.x 系列）→ 隱式轉換在暫存器操作中極危險
   例如將 32-bit 暫存器值賦給 16-bit 變數 → 高位被截斷。
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充 MISRA 的實務面）

MISRA C 在實務中的挑戰：

1. Deviation 管理：
   不是所有規則都能 100% 遵守。例如：
   - 硬體暫存器存取需要 pointer cast（Rule 11.3）
   - 某些 RTOS API 使用 void* 回傳（Rule 11.5）
   - 與硬體相關的 Inline Assembly（如 Cortex-M 的 __WFI(), __DSB() 等）通常會違反 MISRA 對組語的限制，必須透過 deviation 文件將其封裝在特定的 HAL 巨集中。
   每個 Deviation 需要正式的文件：
   「哪條規則、為什麼偏離、風險評估、替代的安全措施」

2. 與開源程式碼的衝突：
   如果 ERoT 使用 mbedTLS、FreeRTOS 等開源元件，
   這些程式碼不符合 MISRA → 需要 Wrapping 或獨立的 MISRA 掃描範圍
   → 「你的程式碼 MISRA，第三方的不一定」

3. OpenBMC 對照：
   OpenBMC 的 C++ 程式碼一般不遵循 MISRA（Linux 生態不適用）。
   但 OpenBMC 有自己的 Coding Style（Google C++ Style Guide）和 CI 檢查。
   從「有 Coding Standard」到「更嚴格的 Coding Standard」——概念可遷移。
```

**常見陷阱**：
1. 說「MISRA 就是不能用指標」→ 錯，MISRA 限制的是危險的指標用法，不是禁止指標
2. 認為 MISRA = 完美安全 → MISRA 是降低風險，不是消除所有 Bug
3. 不知道 Deviation 概念 → MISRA 是實務標準，允許有正當理由地偏離

---

> **下一篇**：[02-ada-spark.md](02-ada-spark.md) — Ada/Spark 與高可靠度系統

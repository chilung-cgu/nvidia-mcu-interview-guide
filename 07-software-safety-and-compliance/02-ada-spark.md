# Ada/Spark — 為什麼 JD 提到這個語言？

## 零基礎入口

### 先備知識

- 知道 C 的常見風險：未定義行為、記憶體安全、型別轉換錯誤。
- 聽過「形式驗證」即可，不需先懂證明語法。
- 了解 safety-critical 專案重視可證明性。

### 白話版

Ada/SPARK 是把「不要犯錯」前移到語言與工具層。你可以把它理解成：在寫 code 前，就先設計能被機器證明的約束。就算實務仍用 C，這篇要你學的是思維：如何把高風險路徑做成可分析、可驗證。

### OpenBMC 對照

- OpenBMC 常見是 C/C++，但可借鏡 SPARK 的做法：明確前置條件、減少共享可變狀態、強化邊界檢查。
- 面試可講：即便不用 Ada，也能把「可證明」思維套進 secure boot/attestation 關鍵路徑。

### 最小練習

1. 選一個 C 函式（例如 buffer copy），寫出前置條件與後置條件各 2 條。
2. 列出一個「若不滿足條件就立即 fail」的防護點。
3. 用 1 分鐘說明：這跟 SPARK 強調的 assurance 有何關聯。

### 常見卡點

- 以為面試在考 Ada 語法，其實在考你的安全工程方法。
- 說「我們不用 Ada 所以無關」，錯失展示思維深度的機會。
- 無法指出哪些模組值得投入形式方法（例如 boot chain/crypto path）。

> ⚠️ 進階補充：下方對比與題解包含形式方法的工程折衷，建議先讀概念再讀細節。


> JD 中提到 *Ada/Spark*，這不代表你需要會寫 Ada。
> 面試官問這個問題，是在考察你是否理解「高可靠度軟體工程」的理念。
> Ada/Spark 代表的是一種**語言層級的安全保證**哲學，
> 而你需要展示的是：即使用 C 語言，你也追求同等的安全標準。

---

## 1. 為什麼 NVIDIA JD 提到 Ada/Spark

### 1.1 背景脈絡

```
Ada 和 Spark 的應用領域：
  - 航太：飛行控制系統（Boeing、Airbus）
  - 國防：武器系統、通訊系統
  - 鐵路：列車控制系統
  - 核能：核電廠控制系統
  - 醫療：心臟節律器、MRI 控制

共同特徵：這些系統的 Bug = 人命損失

NVIDIA 的 ERoT 不是在控制飛機，但：
  - ERoT Bug → 安全漏洞 → 資料中心被入侵
  - ERoT Bug → 整個 DGX 叢集不可用 → 巨額損失
  - ERoT 的 Boot ROM 若有重大缺陷，修復成本可能非常高（取決於是否有補救機制）

→ 一種合理解讀是：JD 想強調高可靠度與可驗證性的工程文化
```

> ⚠️ **待查證**：上述對 NVIDIA JD 背後意圖的解讀屬推論，不代表官方政策。  
> 待補來源：職缺說明會內容、官方工程技術分享、面試官公開敘述。

### 1.2 NVIDIA 期望的三種可能解讀

| 解讀 | 可能性 | 你應該準備的回答 |
|------|--------|----------------|
| NVIDIA 正在評估用 Ada/Spark 寫部分 ERoT | 低 | 「我了解 Ada/Spark 的安全特性，如果團隊決定採用，我願意學習」|
| NVIDIA 使用 Spark 的形式驗證來驗證 Boot ROM | 中 | 「形式驗證對不可修改的 Boot ROM 特別有價值」|
| JD 表達的是品質標準，不是語言要求 | 高 | 「即使用 C 語言，我也會追求 MISRA C + 靜態分析 + 形式驗證等級的品質」|

---

## 2. Ada/Spark vs C 的安全特性對比

### 2.1 語言層級的安全保護

| 安全特性 | C | Ada | Spark (Ada subset) |
|---------|---|-----|------|
| 陣列邊界檢查 | ❌ 預設無自動檢查 | ✅ 可做運行時範圍檢查 | ✅ 可在可證條件下做靜態證明 |
| 整數溢位檢查 | ❌ 視型別與編譯器而定（可能 UB） | ✅ 可做範圍/約束檢查 | ✅ 可在可證條件下做靜態證明 |
| Null 指標檢查 | ❌ 需靠程式員與工具 | ✅ 型別系統可降低風險 | ✅ 可透過契約與資料流分析降低風險 |
| 型別安全 | ❌ 弱（隱式轉換）| ✅ 強型別（禁止隱式轉換）| ✅ 更強 |
| 記憶體安全 | ❌ 手動管理 | ⚠️ 可選 GC 或 Pool | ✅ 可做零動態配置 |
| 並行安全 | ❌ 手動 Mutex | ✅ 語言內建 Task/Protected Object | ✅ 形式驗證並行正確性 |
| 形式驗證 | ❌ 需外部工具 | ⚠️ 部分支援 | ✅ GNATprove 內建 |

### 2.2 程式碼對比範例

```ada
-- Ada/Spark：陣列存取自動邊界檢查
procedure Read_Sensor(Index : Sensor_Index) is
   type Sensor_Index is range 0 .. 7;  -- 編譯時限制範圍
   Sensors : array(Sensor_Index) of Float;
begin
   Value := Sensors(Index);
   -- 如果 Index 超出 0..7 → Constraint_Error（不是 Buffer Overflow）
end Read_Sensor;
```

```c
// C 語言：需要手動檢查
#define NUM_SENSORS 8
float sensors[NUM_SENSORS];

float read_sensor(int index) {
    // ✅ 手動檢查（MISRA 與防禦式程式設計常見做法）
    if (index >= 0 && index < NUM_SENSORS) {
        return sensors[index];
    }
    return 0.0f;  // 或 error handling
}
```

### 2.3 Spark 的形式驗證

```ada
-- Spark：用 Contract 做形式驗證
function Add (A, B : Integer) return Integer
   with Pre  => A >= 0 and B >= 0 and A + B <= Integer'Last,
        Post => Add'Result = A + B
is
begin
   return A + B;
end Add;

-- GNATprove 工具可在可建模前提下做數學證明：
--   1. 所有可能的 A, B 值都不會溢位
--   2. 結果一定等於 A + B
-- → 可大幅補強測試，但通常不取代系統/整合測試
```

---

## 3. 即使用 C，如何追求 Ada/Spark 等級的品質

```
你不需要會 Ada/Spark，但需要知道如何在 C 中實現等效的安全保證：

Ada/Spark 特性              C 語言中的等效做法
──────────────────────────────────────────────────────
陣列邊界檢查              → 每次存取前手動檢查 + assert()
整數溢位檢查              → 使用 Safe Integer Library 或預檢查
Null 指標檢查             → 函式入口檢查所有指標參數
強型別                    → typedef + 明確 cast + MISRA Rule 10.x
零動態配置                → MISRA Rule 21.3 + 靜態配置
形式驗證                  → CBMC / Frama-C / KLEE (Symbolic Execution)
靜態分析                  → Coverity / Polyspace / PC-lint
編碼規範                  → MISRA C:2012
```

---

## 4. 面試題與深度解析

### Q1：為什麼 NVIDIA 的 JD 提到 Ada/Spark？你雖然不會 Ada，但你會怎麼回答？

**面試官的意圖**：這是最常被問到的 Module 07 問題。面試官想看你是否理解「品質標準」而非只是「語言能力」。

#### 及格回答 (60 分)

```
Ada/Spark 是安全關鍵系統用的語言。
JD 提到是因為 ERoT 需要高可靠度的韌體。
```

#### 良好回答 (80 分)

```
Ada/Spark 在航太和國防領域被用來開發關鍵系統，
因為它在語言層級就提供了陣列邊界檢查、整數溢位檢查、
強型別和形式驗證等安全保證。

JD 提到 Ada/Spark 有三層含義：
1. ERoT 的 Boot ROM 是不可修改的 → Bug = 永久缺陷
   → 形式驗證（Spark 的 GNATprove）可以數學證明正確性
2. NVIDIA 的韌體品質標準向航太等級看齊
3. 團隊可能正在評估混合使用 Ada/Spark 和 C

我雖然不會 Ada，但我理解它要解決的問題：
C 語言的 Undefined Behavior、Buffer Overflow、Integer Overflow。
在 C 中，我會透過 MISRA C 規範 + Coverity 靜態分析 +
嚴格的 Input Validation 來追求同等的安全品質。
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上加入實例和自我定位）

具體的對應措施：

在 ERoT 的 C 程式碼中，我會：
1. 每個函式的入口做 assert(ptr != NULL) + 長度檢查
   → 模擬 Ada 的 Constraint_Check
2. 所有算術操作前做溢位預檢查
   → 模擬 Ada 的 Integer Overflow Check
3. 使用 _Static_assert 做編譯時型別大小驗證
   → 模擬 Spark 的 Contract
4. 對 Boot ROM 的核心邏輯使用 CBMC 符號執行驗證
   → 模擬 Spark 的 GNATprove

如果 NVIDIA 團隊決定在未來採用 Spark 做 Boot ROM 的形式驗證，
我非常願意學習。從 C + MISRA 的嚴謹態度出發，
過渡到 Spark 的形式驗證，思維是相通的。

OpenBMC 經驗：
  我在 OpenBMC 中使用 C++ 的 std::optional / std::variant
  來避免 null pointer，使用 std::span 來避免 buffer overflow。
  這些 C++ 的安全機制在精神上與 Ada 的型別安全一致。
  在 ERoT 的純 C 環境中，需要改用手動檢查來等效實現。
```

**常見陷阱**：
1. 說「我不會 Ada 所以不適合這個職位」→ 完全錯誤的結論
2. 不知道 Spark 是什麼 → 至少知道它是 Ada 的子集，支援形式驗證
3. 不理解「形式驗證」的概念 → 至少知道它是用數學證明程式正確性

---

> **下一篇**：[QA-notes.md](QA-notes.md) — 綜合面試題庫

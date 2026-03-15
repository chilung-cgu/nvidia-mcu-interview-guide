# Module 07：軟體安全與規範 (Software Safety & Compliance)

## 零基礎入口

### 先備知識

- C 語言基礎（型別、指標、函式）。
- 對軟體品質流程（code review、測試、CI）有基本概念。

### 白話版

本模組重點是把「寫得動」提升到「可證明安全」。你會學到規範（MISRA）與方法（Ada/SPARK 思維）如何一起降低失效風險。

### OpenBMC 對照

- 將規範思維映射到 OpenBMC 的 CI/Lint/Review 流程。
- 把安全關鍵路徑（boot、attestation、crypto）作為高保證對象。

### 最小練習

- 每讀完一篇，寫一段 5 行「規範如何影響實作」摘要。
- 嘗試用一個你熟悉的模組做風險分級（高/中/低）。

### 常見卡點

- 覺得規範只會拖慢開發，忽略量產維運的收益。
- 把 compliance 當文書作業，而非設計與驗證策略。

### 零基礎閱讀順序

1. `01-misra-c.md`（先理解規範與常見風險）
2. `02-ada-spark.md`（再理解可證明性思維）
3. `QA-notes.md`（整合成面試可說的答題框架）

### 建議花法

- 第一輪先抓概念，不追所有規則編號。
- 第二輪針對高風險規則做實例演練（可用自己舊 code）。
- QA 練習時優先準備「如何落地到團隊流程」這一段。

> ⚠️ 進階補充：若你想往 safety lead 方向，建議再延伸閱讀 formal method 與 tool qualification。


> **JD 對應**：*Strong programming skills in C/C++, Ada/Spark.* 以及 ERoT 韌體對高可靠度的要求。
>
> 面試官不會要求你用 Ada 寫程式，但會問「為什麼 JD 提到 Ada/Spark？」
> 這個問題的答案揭示了 NVIDIA 對安全關鍵韌體的品質標準。
> MISRA C 則是在安全關鍵 C 韌體專案中常見的 Coding Standard（實際採用範圍依團隊流程而定）。

---

## 本模組架構

| 檔案 | 主題 | 說明 |
|------|------|------|
| [01-misra-c.md](01-misra-c.md) | MISRA C 規範 | 核心精神、常見規則、在 ERoT 中的應用 |
| [02-ada-spark.md](02-ada-spark.md) | Ada/Spark 與高可靠度 | 為什麼 JD 提到 Ada/Spark、語言安全特性對比 |
| [QA-notes.md](QA-notes.md) | 綜合面試題庫 | Memory Safety、Coding Standard 實務題 |

---

## 核心知識點速覽

### 面試必考排名

| 排名 | 考點 | 出現率 |
|------|------|--------|
| 1 | 為什麼 JD 提到 Ada/Spark | 高（幾乎必問）|
| 2 | MISRA C 的核心精神是什麼 | 高 |
| 3 | C 語言的 Memory Safety 問題 | 中高 |
| 4 | Static Analysis 工具有哪些 | 中 |

---

> **下一模組**：[08-programming-and-tooling](../08-programming-and-tooling/README.md) — 開發與除錯工具

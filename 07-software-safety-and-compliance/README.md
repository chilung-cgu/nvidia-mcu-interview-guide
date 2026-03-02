# Module 07：軟體安全與規範 (Software Safety & Compliance)

> **JD 對應**：*Strong programming skills in C/C++, Ada/Spark.* 以及 ERoT 韌體對高可靠度的要求。
>
> 面試官不會要求你用 Ada 寫程式，但會問「為什麼 JD 提到 Ada/Spark？」
> 這個問題的答案揭示了 NVIDIA 對安全關鍵韌體的品質標準。
> MISRA C 則是你在 ERoT 開發中每天都會面對的 Coding Standard。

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

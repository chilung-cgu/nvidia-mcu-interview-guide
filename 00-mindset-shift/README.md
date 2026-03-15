# Module 00：思維轉換 — 從 OpenBMC (Linux) 到 MCU (RTOS/Bare-metal)

> 本模組是整份面試準備指南的「認知地基」。在你深入 C 語言白板題或 RTOS 排程機制之前，
> 必須先徹底理解：**你即將進入的世界，和你過去熟悉的世界，在本質上有哪些根本性差異。**

---


## 零基礎入口

### 先備知識
Linux 基本指令、C 語言基礎、對 BMC 職責有概念。

### 白話版
這個模組是在把「會寫程式」轉成「會用 MCU 思維解系統問題」。重點不是背名詞，而是知道資源有限時怎麼取捨。

### OpenBMC 對照
OpenBMC 開發常碰到 systemd/service 觀點；轉到 MCU 面試時，要改用中斷延遲、記憶體上限、啟動路徑來敘事。

### 最小練習
用 3 句話寫下：你過去在 OpenBMC 做過的一件事，若搬到 MCU 要改哪三個設計決策。

### 常見卡點
常把「功能完成」當唯一目標，忽略 worst-case latency 與 recovery path。

### 零基礎閱讀順序
1. [01-why-paradigm-shift.md](01-why-paradigm-shift.md) — 先建立「為何 MCU 思維不同」直覺
2. [02-five-cognitive-shifts.md](02-five-cognitive-shifts.md) — 建立 5 個面試回答框架
3. [03-openbmc-to-mcu-advantage.md](03-openbmc-to-mcu-advantage.md) — 把既有 OpenBMC 經驗轉成優勢
4. [QA-notes.md](QA-notes.md) — 最後做口說演練與自評

### 建議花法
- 第一輪 45 分鐘：只看白話版 + OpenBMC 對照
- 第二輪 60 分鐘：補完整章節中的例子與術語
- 若時間緊：可先略讀 QA-notes 的追問題，先確保主線答案完整

## 本模組架構

| 檔案 | 主題 | 說明 |
|------|------|------|
| [01-why-paradigm-shift.md](01-why-paradigm-shift.md) | 為什麼需要思維轉換 | Linux vs MCU 核心典範差異對照表 |
| [02-five-cognitive-shifts.md](02-five-cognitive-shifts.md) | 五大認知轉換 | 資源觀、隔離觀、中斷觀、時間觀、除錯觀 |
| [03-openbmc-to-mcu-advantage.md](03-openbmc-to-mcu-advantage.md) | OpenBMC 經驗轉化 | 可遷移優勢、NVIDIA MCU 技術棧全景圖、學習路徑 |
| [QA-notes.md](QA-notes.md) | 綜合面試題庫 | MCU 啟動流程、Watchdog、System Design 等跨主題情境題 |

---

## 你必須帶走的三個核心認知

1. **MCU 世界的安全網較少**：常見情境下沒有 MMU、缺乏 process isolation、也不一定有 core dump。錯誤更難被隔離、觀測與復原，因此你需要更嚴謹的邊界條件與失效設計（而不是追求「完美」）。

2. **時間不是效能問題，是正確性問題**：在 Linux 上，你可以接受「偶爾慢一點」。在 MCU 上，Deadline Miss = Bug。

3. **你的 OpenBMC 經驗是轉型的跳板，不是包袱**：你對平台管理架構的全局理解，是多數純 MCU 工程師缺乏的。善用這個優勢。

---

> **下一模組**：[01-c-cpp-and-algorithms](../01-c-cpp-and-algorithms/README.md) — C/C++ 與資料結構演算法核心特訓

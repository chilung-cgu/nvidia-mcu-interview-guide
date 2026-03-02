# Module 00：思維轉換 — 從 OpenBMC (Linux) 到 MCU (RTOS/Bare-metal)

> 本模組是整份面試準備指南的「認知地基」。在你深入 C 語言白板題或 RTOS 排程機制之前，
> 必須先徹底理解：**你即將進入的世界，和你過去熟悉的世界，在本質上有哪些根本性差異。**

---

## 本模組架構

| 檔案 | 主題 | 說明 |
|------|------|------|
| [01-why-paradigm-shift.md](01-why-paradigm-shift.md) | 為什麼需要思維轉換 | Linux vs MCU 核心典範差異對照表 |
| [02-five-cognitive-shifts.md](02-five-cognitive-shifts.md) | 五大認知轉換 | 資源觀、隔離觀、中斷觀、時間觀、除錯觀 |
| [03-openbmc-to-mcu-advantage.md](03-openbmc-to-mcu-advantage.md) | OpenBMC 經驗轉化 | 可遷移優勢、NVIDIA MCU 技術棧全景圖、學習路徑 |
| [QA-notes.md](QA-notes.md) | 綜合面試題庫 | MCU 啟動流程、Watchdog、System Design 等跨主題情境題 |

---

## 你必須帶走的三個核心認知

1. **MCU 世界沒有安全網**：沒有 MMU、沒有 Process Isolation、沒有 Core Dump。你寫的每一行程式碼都必須完美，因為錯誤的代價是「整台機器不可預測地掛掉」。

2. **時間不是效能問題，是正確性問題**：在 Linux 上，你可以接受「偶爾慢一點」。在 MCU 上，Deadline Miss = Bug。

3. **你的 OpenBMC 經驗是轉型的跳板，不是包袱**：你對平台管理架構的全局理解，是多數純 MCU 工程師缺乏的。善用這個優勢。

---

> **下一模組**：[01-c-cpp-and-algorithms](../01-c-cpp-and-algorithms/README.md) — C/C++ 與資料結構演算法核心特訓

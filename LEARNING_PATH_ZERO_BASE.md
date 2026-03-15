# 零基礎分階段學習路線圖

本路線圖給「想進 MCU/ERoT，但目前底層基礎不穩」的學習者。
每階段都包含：**輸出物、常見卡點、過關標準、失敗情境回退**。

---

## 進入前檢核（前置條件）

- 每週可投入至少 6 小時（低於此時數請把時程拉長 1.5~2 倍）。
- 願意以「輸出物」驗證學習，而非只看懂文字。
- 遇到高風險敘述（版本、速率、欄位、SoC 細節）會主動加「待查證標記」（格式與範本見 [fact_check_walkthrough.md](fact_check_walkthrough.md)）。
> 待補來源方向：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。

---

## Stage -1：真正零基礎補底（可選，但很重要）

- 適用：你**不只是沒有 MCU 背景**，連以下也不熟：二進位/十六進位換算、基本 bitwise、編譯/連結、stack vs heap、`pointer` 基本操作。
- 目標：把「看不懂底層名詞」變成「至少能跟得上 Stage 0~1」。

### 輸出物
- 一頁速查表：binary/hex、endian、bit mask（Set/Clear/Toggle/Check）。
- 一個最小 C 專案：能用 `-Wall -Wextra` 編譯通過，並寫 3 個小函式：bit 操作、`memcpy`（簡化版）、指標走訪。
- 一張圖：stack/heap/.data/.bss 的概念對照（不用背數字，但要說得出差異）。

### 常見卡點
- 看得懂程式，但一談到「位元/記憶體/對齊」就失去直覺。
- 不知道 warning 該怎麼解讀（面試時很吃虧）。

### 過關標準
- 給你一個 32-bit 暫存器值，你能用 bit mask 解出指定欄位。
- 你能解釋：為什麼 `volatile` 不是 thread-safe、為什麼 `uint32_t` 減法會 underflow。

### 失敗情境與回退
- 若這階段做不完，先不要硬上 Stage 2~4：請把 Stage 1 的白板題（bitwise/pointer/memory）當成每日練習。

---

## Stage 0：定位與心智切換（對應 00）

- 對應章節：[00-mindset-shift](00-mindset-shift/)
- 目標：知道自己為什麼要先學「限制條件」，不是先衝規格。

### 輸出物
- 一頁筆記：Linux user-space vs MCU/RTOS 差異（排程、記憶體、除錯、失效模式）。

### 常見卡點
- 以為 MCU 只是「縮小版 Linux」。
- 無法理解為何韌體常優先考慮 determinism。

### 過關標準
- 能在 2 分鐘內清楚解釋「資源受限」如何影響設計決策。

### 失敗情境與回退
- 若無法說出 3 個「Linux 與 MCU 的實作差異」，先停在 Stage 0，不進 Stage 1。
- 回退文件：[TROUBLESHOOTING_LEARNING.md](TROUBLESHOOTING_LEARNING.md)

---

## Stage 1：C/C++ 與記憶體基本功（對應 01）

- 對應章節：[01-c-cpp-and-algorithms](01-c-cpp-and-algorithms/)
- 目標：把 pointer、bitwise、記憶體模型練到不會慌。

### 輸出物
- 一份可重用白板題筆記（bitwise 巨集、`volatile` 使用時機、常見 UB）。
- 手寫至少 3 題：位元運算、記憶體拷貝、簡單 linked list。

### 常見卡點
- `volatile` 與 thread-safe 概念混淆。
- 對 alignment、strict aliasing 缺直覺。

### 過關標準
- 能現場手寫無明顯 bug 的 bitwise 與 `memcpy` 範例，並說出邊界條件。

### 失敗情境與回退
- 若手寫題 3 題中有 2 題無法在 30 分鐘內完成，回退補 [GLOSSARY.md](GLOSSARY.md) 與 01 章節基礎題。
- 若卡在術語，先做 10 張名詞卡再回題目。

---

## Stage 2：RTOS 核心先行（對應 03）

- 對應章節：[03-rtos-fundamentals](03-rtos-fundamentals/)
- 目標：先懂 task/scheduler/sync，再進入中斷與外設。

### 輸出物
- 一張任務互動圖（producer/consumer + mutex/semaphore）。
- 一段 1~3 分鐘口述稿：priority inversion 成因與解法。

### 常見卡點
- 把 mutex/semaphore 用途混為一談。
- 不理解 deadlock 是「設計問題」不是「語法問題」。

### 過關標準
- 能說明 2 種以上同步原語的使用場景與錯誤用法。

### 失敗情境與回退
- 若無法說明 priority inversion 的觸發條件與解法，暫停進入 Stage 3。
- 回退路徑：03 主章節 → [TROUBLESHOOTING_LEARNING.md](TROUBLESHOOTING_LEARNING.md) → 再測一次口述。

---

## Stage 3：MCU 外設與中斷（對應 02）

- 對應章節：[02-mcu-and-peripherals](02-mcu-and-peripherals/)
- 目標：建立「中斷 + 外設 + 時序」整合視角。

### 輸出物
- 一張中斷生命週期圖（Inactive/Pending/Active/Active+Pending）。
- 一張 I2C/I3C/SPI/UART 比較表（用途、優缺點、風險點）。

### 常見卡點
- ISR 裡做太多事（blocking、複雜邏輯、動態配置）。
- 看不懂時序問題，除錯無從下手。

### 過關標準
- 可口頭說明 ISR 最小化原則，並設計「ISR + deferred work」方案。

### 失敗情境與回退
- 若比較表無法涵蓋「至少 1 個失敗情境 + 1 個替代方案」，回退 Stage 2 複習同步與排程。
- 若遇到速率/版本爭議，請依 [fact_check_walkthrough.md](fact_check_walkthrough.md) 的格式加「待查證標記」，並在同段落寫下待補來源方向。
> 待補來源方向：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。

---

## Stage 4：安全與規格（對應 04、05）

- 對應章節：[04-hardware-security-erot](04-hardware-security-erot/)、[05-dmtf-standards](05-dmtf-standards/)
- 目標：把 security 與 protocol 從名詞變成可推演的流程。

### 輸出物
- 一張 secure boot / chain of trust 圖。
- 一張 SPDM 或 PLDM 的簡化狀態流程圖。

### 常見卡點
- 把 hash、MAC、簽章用途混淆。
- 規格讀太細導致迷失，忘了先抓主流程。

### 過關標準
- 可在白板畫出最小可信啟動流程，並說出攻擊面與防禦點。

### 失敗情境與回退
- 若無法解釋「攻擊面 → 防禦點 → 殘餘風險」，先回 04 再看 05。
- 若涉及版本欄位細節但無證據，請直接套用 [fact_check_walkthrough.md](fact_check_walkthrough.md) 的標記格式（同段落附上待補來源方向），並把該條目納入 `FACT_BACKLOG.md` 追蹤。

---

## Stage 5：系統整合與面試輸出（對應 06~10）

- 對應章節：[06-dgx-gpu-architecture](06-dgx-gpu-architecture/)、[07-software-safety-and-compliance](07-software-safety-and-compliance/)、[08-programming-and-tooling](08-programming-and-tooling/)、[09-behavioral-interview](09-behavioral-interview/)、[10-mock-interviews](10-mock-interviews/)
- 目標：把知識整理成「可被追問也站得住腳」的回答。

### 輸出物
- 3 份技術故事卡（問題、取捨、結果、反思）。
- 2 回完整模擬面試紀錄（技術 + 行為）。

### 常見卡點
- 懂技術但講不出結構。
- 回答缺乏數據與驗證路徑。

### 過關標準
- 能在 45~60 分鐘模擬面試中維持邏輯一致，並能承受追問。

### 失敗情境與回退
- 若模擬面試被追問 3 次以上即失焦，回退到 [PROGRESS.md](PROGRESS.md) 先補口述欄位。
- 若回應出現互相矛盾，回退到對應章節重建「定義 → 流程 → 邊界」。

---

## 建議節奏（可調整）

- Stage 0~1：1~2 週
- Stage 2~3：2~3 週
- Stage 4：1~2 週
- Stage 5：1~2 週

若中途卡住，請先看 [TROUBLESHOOTING_LEARNING.md](TROUBLESHOOTING_LEARNING.md)。

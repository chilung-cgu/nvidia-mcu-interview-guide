# NVIDIA MCU Firmware Engineer 面試準備指南

本專案定位為：**零基礎可讀 + 保留進階內容** 的雙軌學習地圖。

如果你是從 OpenBMC、Linux 應用層或系統整合轉職到 MCU/ERoT 韌體，本專案會先幫你建立底層直覺，再帶你走到可面試輸出的實戰深度。

---

## 使用前提與邊界條件（先看）

- 目標：準備「MCU/ERoT 韌體工程」面試，不是取代完整本科課程。
- 預期投入：每週至少 6~8 小時，連續 6~10 週。
- 建議背景：具備基本 C 語言與 Linux 開發經驗更佳；若你連二進位/十六進位、編譯/連結、stack/heap 都不熟，請先走 [LEARNING_PATH_ZERO_BASE.md](LEARNING_PATH_ZERO_BASE.md) 的 Stage -1，再進 Stage 0~1。
- 邊界條件：本專案重視「可解釋 + 可推理 + 可驗證」，不保證覆蓋所有 vendor 私有實作細節。

> 若你要回答版本號、欄位定義、速率、SoC 特例等高風險題，請先參考 [fact_check_walkthrough.md](fact_check_walkthrough.md)。

---

## 🧭 雙軌學習模式

- **零基礎主線（建議先走）**：先建立觀念骨架，降低挫折感。
- **進階補充支線（隨時插入）**：針對面試高壓題、細節陷阱、規格爭議點做深挖。

> 📌 本專案保留所有進階內容，並以 `⚠️ 進階補充` 標記提示你「這段可以先略讀，卡關再回來」。

---

## 🌱 零基礎入口（建議閱讀順序）

請先依照以下順序走一輪：

1. [00-mindset-shift](00-mindset-shift/)：先建立心智模型，理解「為什麼 MCU 世界跟 Linux user-space 不一樣」。
2. [01-c-cpp-and-algorithms](01-c-cpp-and-algorithms/)：把 C/C++、位元運算、記憶體觀念打穩。
3. [03-rtos-fundamentals](03-rtos-fundamentals/)：先懂排程與同步，再看硬體中斷會更清楚。
4. [02-mcu-and-peripherals](02-mcu-and-peripherals/)：帶著 RTOS 概念回頭看 MCU 外設與中斷。
5. [04-hardware-security-erot](04-hardware-security-erot/)：建立 Secure Boot / Chain of Trust 基礎。
6. [05-dmtf-standards](05-dmtf-standards/)：進入 MCTP / PLDM / SPDM。
7. [06-dgx-gpu-architecture](06-dgx-gpu-architecture/)：把前面知識放進 DGX/GPU 系統場景。
8. [07-software-safety-and-compliance](07-software-safety-and-compliance/)：補上 MISRA C、可靠度與流程思維。
9. [08-programming-and-tooling](08-programming-and-tooling/)：除錯工具與診斷方法。
10. [09-behavioral-interview](09-behavioral-interview/)：整理可講述的故事。
11. [10-mock-interviews](10-mock-interviews/)：進入模擬面試與壓力測試。

---

## 🎯 JD 對齊矩陣（NVIDIA MCU / ERoT）

> 目的：把 JD 的「能力點」對齊到你可以產出的證據（你在哪一章學、要能講什麼、能跑什麼）。

| JD 能力點 | 你要能說/做什麼（最小） | 本 repo 對應 | Runnable labs（無硬體主路徑） |
| --- | --- | --- | --- |
| C / C++ 基礎、低階除錯直覺 | UB/記憶體模型/對齊/bitwise 可口述 + 白板題可寫 | [01-c-cpp-and-algorithms/](01-c-cpp-and-algorithms/) | Lab 1（log）+ Lab 4（assert/觀測） |
| RTOS（FreeRTOS/Zephyr 等） | task/sync/優先權/死鎖 可講出 trade-off | [03-rtos-fundamentals/](03-rtos-fundamentals/) | Lab 2（defer）+ Lab 3（sync） |
| 中斷/例外/時序敏感思維 | 什麼能在 ISR 做、什麼不能；怎麼 defer | [02-mcu-and-peripherals/](02-mcu-and-peripherals/) + [03-rtos-fundamentals/](03-rtos-fundamentals/) | Lab 2（觀測 `k_is_in_isr()`） |
| I2C / I3C / SPI / USB | 能講 bus 的基本時序/錯誤診斷與 driver 介面抽象 | [02-mcu-and-peripherals/](02-mcu-and-peripherals/) | 目前先用 `native_sim` 的 I2C/SPI/USB emulation 打底（後續可擴充周邊 labs） |
| 安全（Secure Boot / attestation / threat modeling） | 能畫出 chain of trust 與威脅模型（邊界/資產/攻擊面） | [04-hardware-security-erot/](04-hardware-security-erot/) | （以推演/設計題為主；之後再補 runnable demo） |
| DMTF（MCTP/PLDM/SPDM） | 能講出分層、state flow、與 BMC/MCU 邊界 | [05-dmtf-standards/](05-dmtf-standards/) | （以推演/封包/狀態機練習為主） |
| Linux/工具鏈/除錯工具 | 能描述 build/run/debug 的流程與常見卡點 | [08-programming-and-tooling/](08-programming-and-tooling/) | Lab 0（環境）+ `native_sim` 可直接用 gdb/valgrind 的思路 |
| Safety / MISRA / 流程 | 能說 deviation/驗證策略與風險思維 | [07-software-safety-and-compliance/](07-software-safety-and-compliance/) | （以流程與規範落地為主） |

---

## 🧪 Runnable Labs（可跑起來的路徑）

- 入口：[`labs/README.md`](labs/README.md)
- 推薦順序：Lab 0 → 1 → 2 → 3 → 4
- 無硬體主路徑：`native_sim`（Zephyr app 會變成 `./build/zephyr/zephyr.exe` 可直接跑）
- 想練 Cortex-M 仿真：`qemu_cortex_m3`（QEMU runner）

---

## 🧾 待補來源清單（FACT_BACKLOG）

當文件內出現「待查證標記」（格式見 [fact_check_walkthrough.md](fact_check_walkthrough.md)），代表這段內容仍缺可追溯證據；請用「官方規範 / datasheet / 原始碼 / 實測」落版後移除標記。

- 彙整入口：`FACT_BACKLOG.md`（執行 `python3 tools/generate_fact_backlog.py` 重新生成）

---

## 📚 模組索引（含進階提示）

- [00-mindset-shift](00-mindset-shift/)
- [01-c-cpp-and-algorithms](01-c-cpp-and-algorithms/)
  - ⚠️ 進階補充：Undefined Behavior、嚴格別名（Strict Aliasing）、記憶體屏障（Memory Barrier）
- [02-mcu-and-peripherals](02-mcu-and-peripherals/)
  - ⚠️ 進階補充：NVIC 細部狀態、I3C 細節時序與錯誤診斷
- [03-rtos-fundamentals](03-rtos-fundamentals/)
  - ⚠️ 進階補充：Priority Inversion 深水區、Context Switch 與 FPU 例外陷阱
- [04-hardware-security-erot](04-hardware-security-erot/)
  - ⚠️ 進階補充：DICE/UDS、攻擊模型量化與硬體金鑰保護策略
- [05-dmtf-standards](05-dmtf-standards/)
  - ⚠️ 進階補充：SPDM 交握細節、PLDM 更新抗斷電策略
- [06-dgx-gpu-architecture](06-dgx-gpu-architecture/)
  - ⚠️ 進階補充：跨板卡控制平面與資安邊界
- [07-software-safety-and-compliance](07-software-safety-and-compliance/)
  - ⚠️ 進階補充：MISRA Deviation 實務與安全關鍵軟體流程
- [08-programming-and-tooling](08-programming-and-tooling/)
  - ⚠️ 進階補充：Hard Fault 精準定位、邏輯分析儀/示波器聯合判讀
- [09-behavioral-interview](09-behavioral-interview/)
- [10-mock-interviews](10-mock-interviews/)

---

## 🧩 卡關時回退地圖

### 情境 A：讀到一半發現術語太多、看不懂
- 先回到 [LEARNING_PATH_ZERO_BASE.md](LEARNING_PATH_ZERO_BASE.md) 看你目前屬於哪一階段。
- 同步開 [GLOSSARY.md](GLOSSARY.md) 查術語。
- 再回到你原本章節，優先讀「定義、流程圖、範例」，先跳過 `⚠️ 進階補充`。

### 情境 B：概念懂了，但講不出來
- 先用 [PROGRESS.md](PROGRESS.md) 的「可口頭解釋」欄位練 60 秒版本。
- 回到 [09-behavioral-interview](09-behavioral-interview/) 把技術點轉成 STAR 故事。

### 情境 C：知道理論，但手寫/實作卡住
- 回到 [01-c-cpp-and-algorithms](01-c-cpp-and-algorithms/) 與 [03-rtos-fundamentals](03-rtos-fundamentals/) 補底。
- 參考 [TROUBLESHOOTING_LEARNING.md](TROUBLESHOOTING_LEARNING.md) 的排除流程逐步拆問題。

### 情境 D：規格看了很多，怕自己記錯
- 先看 [fact_check_walkthrough.md](fact_check_walkthrough.md) 的查核原則。
- 對版本、速率、欄位定義、硬體細節先加「待查證標記」（見 [fact_check_walkthrough.md](fact_check_walkthrough.md)），並在同段落寫下你要補的證據方向；補齊後再移除。
> 待補來源方向：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。

### 情境 E：連續兩週進度停滯
- 暫停新章節輸入，先補「上一階段過關標準」未完成項目。
- 將每個章節輸出物縮小成最小可交付版本（1 張圖 + 60 秒口述 + 1 個手寫題）。
- 若仍無法前進，回到 [TROUBLESHOOTING_LEARNING.md](TROUBLESHOOTING_LEARNING.md) 走完整排除流程。

---

## 🧠 你目前背景（OpenBMC 經驗）如何利用優勢

若你有 OpenBMC / BMC / 系統整合經驗，可優先放大以下可轉移能力：

1. **服務相依與狀態機觀念**：可直接轉用到 RTOS Task 狀態、SPDM/PLDM state flow。
2. **除錯習慣**：你熟悉 log 與事件追蹤，可升級成「中斷/時序/暫存器」三層除錯。
3. **協定理解能力**：你看過 D-Bus/IPMI/Redfish 的抽象層，學 MCTP/PLDM/SPDM 會更快抓到邊界與責任分層。
4. **跨團隊溝通**：面試時可強調你如何在硬體、韌體、平台團隊間對齊需求與風險。

建議策略：
- 用零基礎路線補「裸機與即時性硬底子」。
- 用進階補充強化「面試高壓追問下的細節準確度」。

---

## 🗂️ 根目錄文件索引

- [LEARNING_PATH_ZERO_BASE.md](LEARNING_PATH_ZERO_BASE.md)
- [GLOSSARY.md](GLOSSARY.md)
- [TROUBLESHOOTING_LEARNING.md](TROUBLESHOOTING_LEARNING.md)
- [PROGRESS.md](PROGRESS.md)
- [fact_check_walkthrough.md](fact_check_walkthrough.md)
- [labs/README.md](labs/README.md)
- [FACT_BACKLOG.md](FACT_BACKLOG.md)

---

## 🚀 建議執行方式（每週節奏）

- 週一到週三：主線學習（新觀念輸入）
- 週四：用 [PROGRESS.md](PROGRESS.md) 做口頭解釋與手寫驗收
- 週五：做 1 回模擬面試（技術 + 行為）
- 週末：依 [TROUBLESHOOTING_LEARNING.md](TROUBLESHOOTING_LEARNING.md) 回補弱點

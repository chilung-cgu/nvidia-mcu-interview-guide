# NVIDIA MCU Firmware Engineer - 能力導向進度追蹤

本表採用**能力層級追蹤**，不是「看過就勾選」。

---

## 使用規則（避免假進度）

- 「基礎理解」：能用自己的話解釋，不可逐字背誦。
- 「可口頭解釋」：能在 1~3 分鐘內講清楚機制、邊界、失敗情境。
- 「可手寫/可實作」：可在 20~40 分鐘內完成最小可行範例。
- 「模擬面試」：可承受追問，且回答前後不矛盾。

> 若同一能力連續兩週無進展，先停止新增章節，回到 [TROUBLESHOOTING_LEARNING.md](TROUBLESHOOTING_LEARNING.md)。

---

## 能力層級定義

- **基礎理解**：看得懂核心名詞與流程。
- **可口頭解釋**：可在 1~3 分鐘內清楚解釋概念與取捨。
- **可手寫/可實作**：可白板寫出核心程式或完成最小可行實作。
- **模擬面試**：可承受追問，答題有結構且能舉實例。

---

## 00-mindset-shift

- [ ] 基礎理解：能說明 Linux user-space 與 MCU/RTOS 的本質差異。
- [ ] 可口頭解釋：能解釋「資源受限」如何影響設計。
- [ ] 可手寫/可實作：可列出一個模組從 Linux 風格改寫成 MCU 風格的重構要點。
- [ ] 模擬面試：可回答「為何你適合從 OpenBMC 轉到 MCU 韌體」。

## 01-c-cpp-and-algorithms

- [ ] 基礎理解：理解 pointer、memory layout、bitwise 基礎。
- [ ] 可口頭解釋：能解釋 `volatile`/`const`/`static` 在韌體中的差異。
- [ ] 可手寫/可實作：可手寫 Set/Clear/Toggle/Check 巨集與安全版本 `memcpy`。
- [ ] 模擬面試：可應對 UB、alignment、strict aliasing 追問。

## 02-mcu-and-peripherals

- [ ] 基礎理解：理解 NVIC、中斷流程、I2C/SPI/UART/I3C 基本差異。
- [ ] 可口頭解釋：可解釋 ISR 內為何避免 blocking 與長耗時操作。
- [ ] 可手寫/可實作：可畫出中斷處理流程並寫出最小 ISR + queue 通知範例。
- [ ] 模擬面試：可比較 I2C 與 I3C 在實務上的取捨。

## 03-rtos-fundamentals

- [ ] 基礎理解：理解 task、scheduler、mutex、semaphore。
- [ ] 可口頭解釋：可解釋 priority inversion 與常見解法。
- [ ] 可手寫/可實作：可手寫 producer-consumer 任務同步範例。
- [ ] 模擬面試：可分析 deadlock 情境並提出修復策略。

## 04-hardware-security-erot

- [ ] 基礎理解：理解 secure boot、chain of trust、attestation。
- [ ] 可口頭解釋：可說明 hash、MAC、簽章在系統中的角色。
- [ ] 可手寫/可實作：可畫出最小 secure boot 驗證流程圖。
- [ ] 模擬面試：可回答 threat model 與防護分層（硬體/韌體/流程）。

## 05-dmtf-standards

- [ ] 基礎理解：理解 MCTP、PLDM、SPDM 的定位。
- [ ] 可口頭解釋：可描述 SPDM 基本交握流程與安全目的。
- [ ] 可手寫/可實作：可畫出一段 PLDM 更新流程（含錯誤處理節點）。
- [ ] 模擬面試：可應對版本差異與欄位意義的追問。

## 06-dgx-gpu-architecture

- [ ] 基礎理解：理解 DGX 內 MCU/BMC/GPU 模組關係。
- [ ] 可口頭解釋：可解釋控制平面與資料平面的差異。
- [ ] 可手寫/可實作：可畫出一個簡化管理拓樸圖。
- [ ] 模擬面試：可回答「為何要把安全根放在獨立硬體邊界」。

## 07-software-safety-and-compliance

- [ ] 基礎理解：理解 MISRA C 與安全關鍵開發目的。
- [ ] 可口頭解釋：可說明 Deviation 為何必要、如何審查。
- [ ] 可手寫/可實作：可列出一份簡化 coding rule checklist。
- [ ] 模擬面試：可回答 Ada/SPARK 與 C 在安全場景的取捨。

## 08-programming-and-tooling

- [ ] 基礎理解：理解 JTAG/GDB/邏輯分析儀/示波器基本用途。
- [ ] 可口頭解釋：可說明 Hard Fault 排查順序（PC/LR/CFSR/MMFAR）。
- [ ] 可手寫/可實作：可設計一個通訊異常的除錯步驟表。
- [ ] 模擬面試：可在白板上重建一次「症狀到根因」的分析路徑。

## 09-behavioral-interview

- [ ] 基礎理解：理解 STAR 回答框架。
- [ ] 可口頭解釋：可在 2 分鐘內完整講一個高壓協作案例。
- [ ] 可手寫/可實作：可事先整理至少 5 則可重用故事卡。
- [ ] 模擬面試：可面對追問不失焦，並把技術深度講清楚。

## 10-mock-interviews

- [ ] 基礎理解：理解 mock interview 評分面向。
- [ ] 可口頭解釋：可自我診斷答題弱點並提出改善計畫。
- [ ] 可手寫/可實作：完成至少 3 次技術 mock（含白板）。
- [ ] 模擬面試：完成至少 2 次完整端到端模擬（技術 + 行為）。

---

## 本週聚焦（自行填寫）

- 本週主軸：
- 預計完成模組：
- 目前最大卡點：
- 本週預計完成的模擬面試次數：

## 阻塞與回退紀錄（建議每週更新）

- 阻塞症狀：
- 可能根因：
- 已嘗試補救：
- 下一步回退路徑（章節/文件）：
- 預計下次檢查日期：

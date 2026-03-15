# Module 02：綜合面試題 — 跨協定比較與除錯情境

> 以下題目涵蓋跨協定的比較分析、匯流排選型決策、以及硬體除錯情境。
> 這些是面試中「系統思維」層面的考題，測試你能否站在架構高度做技術決策。

---


## 零基礎入口

### 先備知識
已讀完 Cortex-M、NVIC、I2C/I3C/SPI/UART。

### 白話版
QA 重點是把協定細節講成決策邏輯：為什麼此場景選這個 bus。

### OpenBMC 對照
可對照 OpenBMC bring-up：同一顆 sensor 在不同 bus 上的驅動與除錯成本差異。

### 最小練習
回答一題「為何選 I3C 而非 I2C」，必須同時提效能與風險。

### 常見卡點
只給結論不給約束條件（pin 數、功耗、延遲）。

## Q1：你的 MCU 需要連接 8 個溫度 Sensor 和 1 個 SPI Flash，你怎麼選擇通訊介面？

### 面試官的意圖

測試你的 **匯流排選型思維** — 不是死背哪個協定好，而是能根據實際需求做取捨。

### 標準答案

> 「我的選型如下：
>
> **溫度 Sensor → I3C（首選）或 I2C**：
> - 8 個 Sensor 只需要 2 條線（SCL + SDA）
> - 如果使用 I3C，支援 IBI：Sensor 溫度超過閾值時主動通知 MCU，不需要輪詢
> - 如果使用 I3C DAA，即使 8 個 Sensor 是同一型號，也不會位址衝突
> - 速率方面，溫度資料量很小（2 bytes），I2C 400kHz 就綽綽有餘
>
> **SPI Flash → SPI**：
> - Firmware Image 可能有幾百 KB，需要高速傳輸
> - SPI 可以達到 50+ MHz，讀取 256KB 只需幾十 ms
> - SPI Flash 有標準的命令集（JEDEC），生態成熟
> - 只需要額外一條 CS# 線（不是 I2C 的匯流排共享問題）
>
> **GPIO 使用量**：
> - I3C：SCL + SDA = 2 pins
> - SPI：SCLK + MOSI + MISO + CS# = 4 pins
> - 總計 6 pins — 對 Cortex-M 的 GPIO 數量來說完全可行」

---

## Q2：用示波器看到 I2C 波形，SCL 的上升沿比預期慢（圓弧形），可能是什麼原因？

### 面試官的意圖

測試你是否有 **硬體除錯經驗**，能從波形異常推理出根因。

### 標準答案

> 「SCL 上升沿變慢（呈現 RC 充電曲線而非方波），最可能的原因是 **上拉電阻值太大**。
>
> I2C 是 Open-Drain 輸出，SCL/SDA 的上升沿靠外部上拉電阻將線拉回 VDD。
> 上升時間 t_r ≈ RC，其中 R 是上拉電阻，C 是匯流排總電容（線路 + 每個設備的輸入電容）。
>
> 排查方式：
> 1. **檢查上拉電阻值**：先依目標頻率與匯流排電容計算，再和實測波形比對
> 2. **計算匯流排電容**：每個設備約 10pF 輸入電容 × 設備數量 + PCB 走線電容
> 3. **縮小上拉電阻**：但不能太小，否則 Low 電平時灌電流可能超過裝置 sink 能力
>
> 如果上升沿太慢，可能導致：
> - 通訊速率無法達到期望值
> - 接近閾值電壓時的不確定狀態
> - 間歇性通訊錯誤」

> 上拉阻值沒有「固定通用值」：需要同時滿足 **rise time**（由匯流排電容 + 上拉決定）與 **Low 電平灌電流能力**（由裝置 IOL/VOL 能力決定）。
> 參考（可公開）：NXP UM10204（I2C-bus specification and user manual）第 7.1 節 Pull-up resistor sizing（含 Rp(max) 與 bus capacitance 的推導與圖表）：<https://www.nxp.com/docs/en/user-guide/UM10204.pdf>
> 實作上再對照目標裝置 datasheet 的 IOL/VOL 與匯流排電壓，算出可行的 Rp 範圍。

---

## Q3：你在除錯 SPI Flash 讀取時，讀回來的資料都是 0xFF，可能原因有哪些？

### 標準答案

> 「SPI Flash 讀取全是 0xFF 的可能原因（依排查順序）：
>
> 1. **CS# 沒有正確拉低**：Flash 沒有被選中，MISO 維持在高阻態（上拉到 VDD = 0xFF）
>    → 用示波器確認 CS# 在通訊期間確實為 Low
>
> 2. **SPI Mode 設錯**：CPOL/CPHA 與 Flash 的要求不匹配，取樣時機錯誤
>    → 查 Flash Datasheet 確認支援的 Mode（大多數是 Mode 0 或 Mode 3）
>
> 3. **SPI Clock 太快**：超過 Flash 的最大支援頻率
>    → 降低 SPI Clock 試試
>
> 4. **Flash 真的是空的**：未寫入過的 Flash 預設值就是 0xFF（NAND/NOR 特性）
>    → 先嘗試寫入已知資料再讀取
>
> 5. **MOSI/MISO 接反**：PCB 佈線錯誤
>    → 用示波器確認 MOSI 上有命令波形輸出
>
> 6. **電源問題**：Flash 沒有正確供電
>    → 量測 Flash 的 VCC pin」

---

## Q4：你的 MCU 系統中有一個 I2C Sensor 偶爾回傳錯誤的資料（例如溫度跳到 -40°C），但大部分時候正常。你怎麼除錯？

### 面試官的意圖

測試你對 **間歇性硬體問題** 的除錯方法論。

### 標準答案

> 「間歇性 I2C 錯誤的排查步驟：
>
> **Step 1：確認是通訊錯誤還是 Sensor 本身的問題**
> - 在讀取時檢查 I2C ACK/NACK 狀態。如果 Sensor 回了 NACK，是通訊問題。
> - 如果 ACK 正常但數據異常，可能是 Sensor 故障或暫存器讀取時序問題。
>
> **Step 2：用邏輯分析儀抓取出錯時的完整波形**
> - 設定觸發條件：當讀取值 < -20°C 時觸發擷取
> - 檢查 ACK/NACK、Clock Stretching、Repeated Start 的時序
>
> **Step 3：檢查電氣問題**
> - 用示波器看 SCL/SDA 的訊號品質（是否有 ringing、undershoot、上升沿過慢）
> - 檢查是否有其他設備同時在使用匯流排造成干擾
> - 檢查接地是否良好（Ground bounce 可能導致資料位元翻轉）
>
> **Step 4：加入 SMBus PEC (CRC-8) 校驗**
> - 如果 Sensor 支援 PEC，啟用它。每次讀取後驗證 CRC，不通過就重試。
> - 即使 Sensor 不支援 PEC，也可以在 MCU 端做多次讀取取中位數。
>
> **Step 5：軟體層面防禦**
> - 加入 Sanity Check：溫度變化率 > 10°C/s 時標記為異常
> - 使用滑動視窗平均濾波器
> - 異常時自動 retry 2~3 次」

---

## Q5：解釋 PendSV 和 SysTick 在 RTOS Context Switch 中的角色

### 面試官的意圖

這是 RTOS 和中斷的交叉考點，測試你對 Cortex-M 上 RTOS 實作機制的理解。

### 標準答案

> 「在 Cortex-M 上的 RTOS（如 FreeRTOS）中：
>
> **SysTick**：系統計時器，通常設為 1ms 中斷。它的 ISR 負責：
> - 累加 Tick Count（xTaskGetTickCount 的來源）
> - 檢查是否有 Task 的 Delay 到期
> - 如果需要 Context Switch，設定 PendSV 的 pending bit
>
> **PendSV**：可懸起的系統服務，優先級設為 **最低**。它的 ISR 實際執行 Context Switch：
> - 保存當前 Task 的暫存器（R4-R11）到它的 Stack
> - 把當前 Task 的 PSP 存入 TCB
> - 從新 Task 的 TCB 取出 PSP
> - 從新 Task 的 Stack 恢復 R4-R11
> - ISR 返回時硬體自動恢復 R0-R3, R12, LR, PC, xPSR
>
> **為什麼 PendSV 要設最低優先級？**
> 確保 Context Switch 不會打斷任何「正在處理中的中斷」。
> 只有當所有高優先級 ISR 都處理完畢後，PendSV 才會執行。
> 這避免了在 ISR 中間做 Context Switch 導致的不一致狀態。
>
> ```
> SysTick (高優先級)     PendSV (最低優先級)
>     │                       │
>     ├── Tick++               ├── 保存 R4-R11
>     ├── 檢查 Delay           ├── 切換 PSP
>     ├── 設定 PendSV pending  ├── 恢復 R4-R11
>     └── 返回                 └── 返回（到新 Task）
> ```」

---

## 面試準備建議

1. **能畫出 I2C 的完整讀寫時序**（Start → Address → ACK → Data → Stop）
2. **能解釋 I3C 的三大創新**（IBI, DAA, CCC）以及為什麼 NVIDIA 需要 I3C
3. **能說出 SPI Mode 0 的定義**（CPOL=0, CPHA=0，上升沿取樣）
4. **能描述 Hard Fault 的除錯流程**（stacked PC → addr2line → CFSR）
5. **能畫出 NVIC 優先級分組的概念**並解釋搶佔規則

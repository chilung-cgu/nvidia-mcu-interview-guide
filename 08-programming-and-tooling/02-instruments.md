# 示波器與邏輯分析儀 — 通訊協定的「眼睛」

## 零基礎入口

### 先備知識

- 知道 UART/I2C/SPI 是常見硬體通訊。
- 分得清「類比波形」與「數位邏輯」觀測差異。
- 了解 timing 問題常是間歇性，不一定在 log 看得到。

### 白話版

示波器看的是「訊號長什麼樣」，邏輯分析儀看的是「資料與時序是否符合協定」。它們是你在板上 debug 時的眼睛。面試關鍵是你能否選對工具、提出可驗證步驟。

### OpenBMC 對照

- 當 OpenBMC 端只看到 bus error/timeout，實體訊號工具能幫你確認是電氣問題、時序問題還是協定解析問題。
- 可用來補齊「上層 log 無法觀測」的盲區。

### 最小練習

1. 列一張對照表：I2C 問題時先用示波器還是邏輯分析儀，為什麼。
2. 設計一個 10 分鐘排查流程：BMC 有 timeout，但偶發。
3. 練習說明一個你會量測的指標（例如 clock stretching、ACK/NACK）。

### 常見卡點

- 把兩種儀器功能混在一起，回答缺乏判斷依據。
- 只看資料內容，不看時序與訊號品質。
- 沒有定義 pass/fail 標準，debug 結論不具說服力。

> ⚠️ 進階補充：下方協定層解碼與案例題偏進階，第一次閱讀可先專注「工具選擇邏輯」。


> 在 Linux 上用 `i2cdetect` 就能確認 I2C 設備是否正常。
> 在 MCU 上，如果 I2C 通訊失敗，你只知道「回傳 NAK」——
> 但不知道是 Timing 問題、Clock Stretching 問題、還是線路斷了。
> 這時候你需要示波器或邏輯分析儀「看」實際的波形。

---

## 1. 示波器 vs 邏輯分析儀

| 特性 | 示波器 (Oscilloscope) | 邏輯分析儀 (Logic Analyzer) |
|------|----------------------|---------------------------|
| 顯示 | 類比波形（電壓 vs 時間）| 數位邏輯（High/Low vs 時間）|
| 通道數 | 2-4 通道 | 8-32+ 通道 |
| 取樣率 | 極高（GHz 級）| 中等（MHz 級）|
| 適用場景 | 訊號品質分析（上升時間、過衝、雜訊）| 協定解析（I2C 資料內容、SPI 時序）|
| 協定解碼 | 部分型號支援 | 常見支援 I2C/SPI/UART，I3C 常需特定設備或外掛 |
| 價格 | 價格帶寬（入門到高階差異大）| 價格帶寬（入門到商用差異大）|
| 代表產品 | Keysight, Tektronix, Rigol | Saleae Logic, Sigrok |

### 什麼時候用哪個？

```
使用示波器的場景：
  - I2C/SPI 通訊間歇性失敗 → 檢查波形品質
  - 上拉電阻不對 → SCL/SDA 的 High Level 不夠高
  - Clock Stretching timeout → 看 SCL 被拉低多久
  - 電源雜訊 → ERoT 的供電是否穩定

使用邏輯分析儀的場景：
  - I2C 通訊的封包內容解析 → 看到每個 byte、ACK/NAK
  - SPI Flash 讀寫操作 → 確認 Command / Address / Data
  - MCTP over I3C 的封包 → 解碼 MCTP Header
  - 多訊號的時序關係 → 例如 ERoT 的 Reset line vs SPI Mux vs GPIO
```

---

## 2. 常見除錯場景

### 2.1 I2C 通訊失敗

```
症狀：MCU 向 Sensor 發送 I2C Read，一直收到 NAK。

示波器分析：
  1. 接 CH1 到 SCL，CH2 到 SDA
  2. 設定觸發條件：SDA 的下降沿（Start Condition）
  3. 觀察波形：

  正常的 I2C 波形：
  SCL: ‾‾|__|‾‾|__|‾‾|__|‾‾|__|‾‾  (方波)
  SDA: ‾\_________Address+W___ACK____  (資料變化在 SCL Low 期間)

  常見問題：
  a) SDA 的 High Level 只有 2.0V（而非 3.3V）
     → 上拉電阻太大或缺失 → 更換為 2.2KΩ
  b) SCL 被 Slave 一直拉低（Clock Stretching 過長）
     → Slave 忙碌或卡死 → 檢查 SCL Low 持續時間
  c) 波形上升沿太慢（圓弧形而非方波）
     → Bus 電容過大（線太長或掛太多設備）→ 降低上拉電阻
```

### 2.2 SPI Flash 讀取資料錯誤

```
症狀：ERoT 讀取 SPI Flash 的韌體 Image，Hash 不匹配。

邏輯分析儀分析：
  1. 接 CS#、SCLK、MOSI、MISO 四條線
  2. 啟動 SPI 協定解碼
  3. 觀察：

  正常的 SPI Flash Read Sequence：
  CS#:  ‾‾\________________________________/‾‾
  SCLK: ____|‾|_|‾|_|‾|_|‾|_|‾|_|‾|_|‾|___
  MOSI: ___[0x03][Address MSB][Addr][Addr LSB]___  (Read Command + Address)
  MISO: ___________________________[Data0][Data1]...  (Flash 回傳資料)

  常見問題：
  a) CS# 在資料中間意外彈起 → 檢查 GPIO 配置或是否有中斷打斷了操作
  b) MISO 資料全是 0xFF → Flash 可能處於 Write Protection 狀態
  c) 第一個 byte 正確但後續不對 → SPI Mode (CPOL/CPHA) 設定錯誤
```

### 2.3 ERoT 效能量測

```
方法：用 GPIO Toggle + 示波器量測程式碼段的執行時間

// 在程式碼中插入 GPIO Toggle
gpio_set(DEBUG_PIN, GPIO_HIGH);    // 拉高
verify_firmware_signature(image);   // 要量測的程式碼
gpio_set(DEBUG_PIN, GPIO_LOW);     // 拉低

// 示波器量測 DEBUG_PIN 的 High 脈寬 = verify 的執行時間
// 例如：量測到 32ms → ECDSA 驗簽耗時 32ms

// 優點：不需要 JTAG，對時序影響通常可控（但仍需評估 GPIO 操作開銷）
// 量產後也可以保留 Debug GPIO 用於效能監控
```

---

## 3. 面試題與深度解析

### Q1：你會怎麼除錯一個間歇性的 I2C 通訊失敗問題？

**面試官的意圖**：考察你是否有系統性的硬體除錯方法論。

#### 及格回答 (60 分)

```
用示波器看波形，檢查 SDA/SCL 的訊號品質。
```

#### 良好回答 (80 分)

```
間歇性問題的系統性分析方法：

1. 資訊收集：
   - 失敗率是多少？（1/100? 1/1000?）
   - 失敗時回傳什麼 Error？（NAK? Timeout? 資料錯誤?）
   - 環境條件：溫度高時更容易失敗嗎？

2. 示波器觀察（持續觸發模式）：
   - 觸發條件設為 NAK（SDA 在 ACK 位元時為 High）
   - 使用 Persistence 模式（累積波形）→ 看是否有異常形態
   - 檢查：上升沿時間、High/Low 電壓準位、是否有 Glitch

3. 軟體層面：
   - I2C 驅動是否有正確的 Retry 機制？
   - 是否有其他 ISR 在 I2C 操作過程中禁用了中斷太久？
     → I2C Clock Stretching timeout
   - 是否有多個 Task 同時存取 I2C Bus 但沒有 Mutex 保護？

4. 硬體層面：
   - 上拉電阻值是否適當？（計算 Bus 電容 → 選擇正確電阻值）
   - 接線長度與總線電容是否過大？（可接受距離依速率、上拉電阻、佈線而異）
   - 電源是否穩定？（用示波器量 VCC 是否有瞬間壓降）
```

> ⚠️ **待查證**：儀器價格、是否原生支援 I3C decode、與最佳量測設定均依型號/版本快速變動。  
> 待補來源：儀器官方 datasheet、最新產品頁與 release note。

#### 優秀回答 (95 分)

```
（在良好回答基礎上加入 ERoT 特定考量）

5. ERoT 環境的特殊因素：
   - SPI Mux 切換造成的 Bus 干擾：
     ERoT 切換 SPI Mux 時可能造成 I3C Bus 上的 Glitch
   - Power Sequencing 的 Timing 問題：
     如果 Sensor 還沒完成上電就被存取 → NAK
   - RTOS Task 的 Timing 衝突：
     SPDM Crypto 運算佔了太長時間 → I2C ISR Latency 增加

6. OpenBMC 對照：
   在 OpenBMC 上用 i2cdetect 或 dmesg 就能看到 I2C 錯誤。
   但 MCU 上你沒有這些工具 — 只有波形。
   這是從軟體工程師轉到韌體工程師最大的工具差異。
```

---

> **下一篇**：[QA-notes.md](QA-notes.md) — 綜合面試題庫

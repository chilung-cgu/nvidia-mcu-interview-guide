# Module 08：綜合面試題 — 除錯與工具實務

> 以下題目模擬面試中的除錯場景題。

---

## Q1：ERoT 的 SPDM 回應偶爾逾時（BMC 端收到 Timeout），你怎麼排查？

**面試官的意圖**：綜合考察你的 RTOS 除錯、通訊協定除錯、和硬體除錯能力。

### 標準答案

```
分層排查策略（從軟體到硬體）：

Layer 1 — RTOS 層：
  - 檢查 SPDM Task 是否因為 Priority Inversion 被阻塞
  - 用 vTaskGetRunTimeStats() 看各 Task 的 CPU 佔用率
  - 檢查是否有高優先級 Task 長時間佔用 CPU（如 Flash Erase）
  - 用 GPIO Toggle 量測 SPDM Handler 的執行時間
    → 如果某些回應特別慢（如 CHALLENGE_AUTH 需要 ECDSA Sign）
    → 是否因為沒用 Hardware Crypto 加速？

Layer 2 — MCTP 層：
  - 碎片重組是否正確？是否有 Fragment 被丟棄？
  - 是否因為同時有 PLDM 和 SPDM 請求 → Queue 滿了？
  - MCTP Reassembly Timeout 是否設定正確？

Layer 3 — 通訊層：
  - 用邏輯分析儀抓 I3C Bus → 確認封包確實有送到 ERoT
  - 確認 IBI 有正確發出（ERoT Response 需要 IBI 觸發 BMC Read）
  - I3C Private Read 的 Timing 是否正常？

Layer 4 — 硬體層：
  - I3C Bus 訊號品質是否正常（示波器）
  - ERoT 的 Clock 是否穩定（如果用外部 Crystal）
  - 是否有電源瞬間壓降導致 MCU Reset

預防措施：
  - SPDM Responder 設定合理的 CTExponent
    （告訴 Requester 自己最大需要多少時間回應）
  - 韌體中加入效能監控：
    記錄每次 SPDM 回應的耗時
    超過閾值 → 記錄到 Security Log
```

---

## Q2：你從未用過示波器，面試官問你會怎麼學？

**面試官的意圖**：考察你的學習態度和自我認知的誠實度。

### 標準答案

```
誠實回答 + 展示學習計畫：

「我在 OpenBMC 開發中主要使用軟體除錯工具（gdb、strace、 
i2ctools、dmesg），沒有使用示波器的實戰經驗。

但我理解示波器在 MCU 開發中的必要性：
  - I2C/SPI 通訊問題需要看實際波形
  - 電源問題需要量測電壓穩定性
  - Timing 問題（如 ERoT Pre-boot Verification 的耗時）
    用 GPIO Toggle + 示波器是最準確的量測方式

我的學習計畫：
  1. 購入一台入門示波器（如 Rigol DS1054Z ~$350）
  2. 用 STM32 開發板產生 I2C/SPI 訊號 → 練習觸發和解碼
  3. 刻意製造問題（如錯誤的上拉電阻、錯誤的 SPI Mode）
     → 學習識別波形異常
  4. 閱讀示波器操作手冊中的 Math 功能（FFT、Protocol Decode）

我認為這不是一個阻礙性的知識缺口 — 
示波器的操作可以在幾週內上手，
而我對通訊協定的深入理解（知道 I2C/SPI/I3C 的時序規範）
讓我在看到波形後能快速診斷問題。」
```

---

## 面試準備 Checklist

- [ ] 知道 JTAG 和 SWD 的差異（線數、適用場景）
- [ ] 能描述 Hard Fault 發生時的分析步驟（PC → LR → CFSR → BFAR）
- [ ] 知道 Hard Fault Handler 中應該做什麼（記錄暫存器 + Reset）
- [ ] 知道示波器和邏輯分析儀的差異與各自適用場景
- [ ] 能描述至少一個用示波器/邏輯分析儀分析通訊問題的流程
- [ ] 能解釋量產後 ERoT 如何除錯（Security Log、Secure Debug）
- [ ] 知道 GPIO Toggle + 示波器的效能量測技巧

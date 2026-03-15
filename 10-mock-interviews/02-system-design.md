# 系統設計題 — ERoT 架構設計模擬

## 零基礎入口

### 先備知識

- 了解 secure boot、RTOS task、通訊協定的基本概念。
- 知道系統設計題在考「分層、介面、失效策略」。
- 能畫基本方塊圖與資料/控制流。

### 白話版

這類題目不是要你畫完美架構，而是看你能否把複雜需求拆成可實作模組，並說清楚風險與取捨。先從 threat model 和 boot chain 開始，通常最穩。

### OpenBMC 對照

- 可對照 OpenBMC 的服務分層思維：state manager、inventory、event/logging。
- 在 ERoT 題目中，建議明確說出「BMC policy 與裝置端驗證」的邊界責任。

### 最小練習

1. 針對 Secure Boot 題，先畫 6 個方塊：ROM、驗證器、金鑰儲存、映像、事件記錄、回復機制。
2. 列 3 個 failure mode（驗證失敗、更新中斷、金鑰輪替異常）與對策。
3. 用 3 分鐘口述「正常流程 + 失敗流程」。

### 常見卡點

- 架構圖漂亮但缺少失敗處置與可觀測性。
- 混淆 trust boundary，誰能決策不清楚。
- 沒有版本升級與 rollback 策略。

> ⚠️ 進階補充：下方設計題細節涉及高密度安全工程權衡，初學先把模組責任與失效策略講清楚。


> 系統設計題常見於 45-60 分鐘面試中的中後段。  
> ⚠️ **待查證**：實際時長與比重會依職缺層級、面試輪次而變動。

---

## 題目 1：設計一個完整的 ERoT Secure Boot 系統（30 分鐘）

### 題目

```
「請設計一個 ERoT 的 Secure Boot 系統。
要求：
  1. 支援 Boot ROM → Bootloader → Application 三階段驗證
  2. 支援韌體更新（A/B Image）
  3. 支援 Anti-Rollback
  4. 如果更新失敗，系統不能變磚

請在白板上畫出架構圖，並說明你的設計決策。」
```

### 答題策略（時間分配）

```
0-5 分鐘：確認需求 + 提問
  「請問 MCU 的 Flash 大小是多少？」
  「Boot ROM 是 Mask ROM 還是 OTP 可改？」
  「需要支援多少種被保護元件的韌體？」

5-15 分鐘：畫 Flash Layout + Boot Flow（以下位址僅為示例）
  ┌─────────────────────────────────────┐
  │           MCU Flash Layout           │
  │                                      │
  │  0x00000000 ┌──────────────┐        │
  │             │  Boot ROM     │ 16KB   │
  │             │  (Mask ROM)   │ 不可改 │
  │  0x00004000 ├──────────────┤        │
  │             │  OTP Area     │ 4KB    │
  │             │  Root Key Hash│        │
  │             │  Rollback Ctr │        │
  │  0x00005000 ├──────────────┤        │
  │             │  Bootloader   │ 64KB   │
  │             │  (Slot A)     │        │
  │  0x00015000 ├──────────────┤        │
  │             │  Bootloader   │ 64KB   │
  │             │  (Slot B)     │        │
  │  0x00025000 ├──────────────┤        │
  │             │  Application  │ 256KB  │
  │             │  (Slot A)     │        │
  │  0x00065000 ├──────────────┤        │
  │             │  Application  │ 256KB  │
  │             │  (Slot B)     │        │
  │  0x000A5000 ├──────────────┤        │
  │             │  Config Data  │ 16KB   │
  │  0x000A9000 ├──────────────┤        │
  │             │  Security Log │ 16KB   │
  │  0x000AD000 ├──────────────┤        │
  │             │  Staging Area │ 256KB  │
  │             │  (FW Update)  │        │
  │  0x000ED000 └──────────────┘        │
  └─────────────────────────────────────┘

15-25 分鐘：解釋 Boot Flow + 決策
  1. ROM 驗 Bootloader（不可更新 → 極簡）
     ⚠️ 待查證：是否有形式驗證需依公司流程與安全要求決定
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
  2. Bootloader 驗 App（可更新 → 可含更複雜邏輯）
  3. A/B Scheme + Boot Try Counter → 防止 Bricking
  4. OTP/安全計數器 → Anti-Rollback（寫入時機需依失敗復原策略設計）

25-30 分鐘：回應追問
  - 「Staging Area 是否需要簽章保護？」
  - 「如果攻擊者替換了兩個 Slot 的 Image 怎麼辦？」
  - 「Boot ROM 有 Bug 怎麼辦？」
```

---

## 題目 2：設計 ERoT 的 RTOS Task 架構（30 分鐘）

### 題目

```
「一個 ERoT 需要同時處理以下功能：
  1. SPDM Responder（回應 BMC 的認證請求）
  2. PLDM FW Update（接收韌體更新）
  3. Runtime Integrity Monitoring（定期掃描 SPI Flash）
  4. Sensor 讀取（I2C 溫度 Sensor）
  5. Watchdog 餵狗
  6. Security Event Logging

請設計 RTOS Task 架構，包含優先級、IPC 機制、記憶體分配。」
```

### 參考答案

```
┌──────────────────────────────────────────────────────────┐
│                 ERoT FreeRTOS Task Architecture           │
│                                                           │
│  Task              Priority  Stack   IPC                  │
│  ────────────────  ────────  ─────  ──────────────────── │
│  Watchdog Task     5 (最高)  256B   Timer (1s)            │
│  MCTP Rx Task      4         512B   Sem (from I3C ISR)    │
│  SPDM/PLDM Task   3         2KB    Queue (from MCTP Rx)  │
│  Alert Task        3         512B   Queue (from Sensor)   │
│  Sensor Task       2         512B   Timer (100ms)         │
│  Integrity Task    1         1KB    Timer (60s)           │
│  Log Task          1         512B   Queue (from all)      │
│  Idle Task         0         256B   WFI                   │
│                                                           │
│  Total SRAM Usage:                                        │
│    Tasks:    ~5.5KB (Stack)                               │
│    TCBs:     ~2.4KB (8 × ~300B)                          │
│    Queues:   ~1KB (3 Queues × ~340B)                     │
│    Buffers:  ~8KB (MCTP Reassembly + SPDM Session)       │
│    Heap:     ~4KB (FreeRTOS Heap)                        │
│    ──────                                                 │
│    Total:    ~21KB（估算值）                              │
│             ⚠️ 待查證：是否可行取決於實際 MCU/RTOS 配置   │
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
│                                                           │
│  Key Design Decisions:                                    │
│  1. Watchdog 最高優先級 → 即使其他 Task 卡死也能 Reset   │
│  2. MCTP Rx 高優先級 → 防止 I3C FIFO 溢出              │
│  3. SPDM/PLDM 同一 Task → 共用 MCTP Session 狀態        │
│  4. Integrity 最低優先級 → 不影響即時回應                │
│  5. 所有 Stack 靜態配置 → 有助降低動態記憶體風險          │
│     ⚠️ 待查證：是否符合 MISRA C 仍需完整規則檢查          │
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
└──────────────────────────────────────────────────────────┘
```

---

## 題目 3：快速設計題（15 分鐘）

### 題目

```
「ERoT 需要支援 Secure Debug：
  量產後 JTAG 預設鎖定，但授權工程師可以暫時解鎖除錯。
  請簡述你的設計方案。」
```

### 參考答案

```
Secure Debug 三步驟：

1. 工程師向安全伺服器申請 Debug Certificate
   → 伺服器驗證工程師身分 + 目標設備 Serial Number
   → 簽發限時 Certificate（例如 24 小時有效）

2. 工程師透過 JTAG/UART 將 Certificate 送入 ERoT
   → ERoT 的 Boot ROM 有 Secure Debug Handler
   → 驗證 Certificate 簽章（用 OTP 中的 Debug Root Key）
   → 檢查有效期限和目標設備是否匹配

3. 驗證通過 → ERoT 暫時開啟 JTAG Debug Access
   → Debug Access Level 由 Certificate 中的欄位控制
     （Full Access / Read-only / Breakpoint Only）
   → 設備重啟後自動鎖定（Certificate 不持久化）

安全考量：
  - Certificate 不包含 Private Key → 被截獲也無法 Replay（有 Nonce）
  - 限時限設備 → 被偷的 Certificate 不能用於其他設備
  - Debug Log → 所有 Debug Session 記錄到 Security Log
```

---

> **下一篇**：[QA-notes.md](QA-notes.md) — 模擬面試執行指南

---

## 可執行練習與評估標準

### 練習：15 分鐘架構口述 + 5 分鐘失效演練

1. 15 分鐘內完成方塊圖（模組、資料流、信任邊界）。
2. 5 分鐘說明 2 個 failure mode 與回復策略。
3. 回答 3 個追問：
   - 為什麼不用方案 B？
   - 最脆弱點在哪？
   - 如何驗證保護機制真的有效？

### 評估標準（每項 0-2 分，滿分 10）

| 項目 | 2 分標準 |
|------|----------|
| 需求釐清 | 開始前有問限制與假設 |
| 架構完整性 | 有分層、介面、信任邊界 |
| 失效策略 | 有明確 fallback / rollback |
| 可驗證性 | 有測試與觀測指標（log、counter、告警） |
| 權衡能力 | 能比較兩方案並說明取捨 |

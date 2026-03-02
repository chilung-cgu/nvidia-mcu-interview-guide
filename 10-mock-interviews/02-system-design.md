# 系統設計題 — ERoT 架構設計模擬

> 系統設計題通常在 45-60 分鐘的面試中佔 30 分鐘。
> 面試官會給你一個開放性的需求，你需要在白板上畫出架構、
> 解釋設計決策、並回應追問。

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

5-15 分鐘：畫 Flash Layout + Boot Flow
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
  1. ROM 驗 Bootloader（不可更新 → 極簡 → 形式驗證）
  2. Bootloader 驗 App（可更新 → 可含更複雜邏輯）
  3. A/B Scheme + Boot Try Counter → 防止 Bricking
  4. OTP Counter → Anti-Rollback（寫入時機：confirm_boot 後）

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
│    Total:    ~21KB → 在 64-256KB SRAM 的 MCU 上可行      │
│                                                           │
│  Key Design Decisions:                                    │
│  1. Watchdog 最高優先級 → 即使其他 Task 卡死也能 Reset   │
│  2. MCTP Rx 高優先級 → 防止 I3C FIFO 溢出              │
│  3. SPDM/PLDM 同一 Task → 共用 MCTP Session 狀態        │
│  4. Integrity 最低優先級 → 不影響即時回應                │
│  5. 所有 Stack 靜態配置 → 符合 MISRA C                  │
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

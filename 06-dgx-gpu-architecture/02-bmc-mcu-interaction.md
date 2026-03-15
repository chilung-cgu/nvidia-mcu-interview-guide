# BMC ↔ MCU 互動架構

## 零基礎入口

### 先備知識

- 先分清角色：BMC 是平台管理者，MCU/ERoT 是裝置端控制與信任根。
- 知道 I2C/MCTP/SPDM 至少各自是「匯流排 / 傳輸 / 安全協定」其中之一。
- 了解開機流程包含：上電、驗證、初始化、回報狀態。

### 白話版

這篇在講「管理端怎麼跟安全端合作」。BMC 像總控台，MCU/ERoT 像門禁＋值班工程師：BMC 發命令、ERoT 做驗證並回報是否可信。重點不是背協定欄位，而是說明一條完整互動鏈：請求 → 驗證 → 狀態回報 → 例外處理。

### OpenBMC 對照

- 可對照 OpenBMC 的 inventory/sensor/event log 機制：BMC 根據裝置回報更新系統狀態。
- 若你熟悉 phosphor-logging，可把 attestation fail 映射為事件記錄與告警。
- 若做過 MCTP daemon，這篇的互動流程可直接對應到 message routing 與 endpoint 健康檢查。

### 最小練習

1. 列出 4 個步驟：BMC 開機時如何確認某 GPU 板的 ERoT 狀態。
2. 寫出一段 5-7 句口述：attestation fail 時，系統是 fail-close 還是 degraded mode。
3. 用表格整理「正常回應 / Timeout / 驗證失敗」三種 case 的處置。

### 常見卡點

- 只談安全，不談可用性（或反過來），看起來缺乏系統觀。
- 把 SPDM 說成「任意安全通訊」，但講不出它在流程裡的位置。
- 忽略 timeout/retry/policy，導致設計看起來無法量產落地。

> ⚠️ 進階補充：下方協定互動與失效策略討論屬於系統設計深水區，初學先掌握角色分工與失敗處置框架。


> 你從 OpenBMC 轉型到 ERoT，最獨特的優勢就是理解「BMC 端怎麼運作」。
> 本篇從管理架構的角度，描述 BMC 和 ERoT 之間的互動模式。

---

## 1. 管理層級架構

### 1.1 三層管理鏈

```
┌──────────────────────────────────────────────────┐
│              管理層級架構                          │
│                                                   │
│  Layer 3: 資料中心管理                            │
│  ┌─────────────────────────────────────────┐     │
│  │  Fleet Manager / Redfish Aggregator     │     │
│  │  (管理數千台 DGX)                        │     │
│  └───────────────┬─────────────────────────┘     │
│                  │ HTTPS / Redfish                │
│  Layer 2: 伺服器管理                              │
│  ┌───────────────┴─────────────────────────┐     │
│  │  BMC (OpenBMC)                           │     │
│  │  - Redfish / IPMI 對外介面               │     │
│  │  - MCTP/PLDM/SPDM 對內介面              │     │
│  └───────────────┬─────────────────────────┘     │
│                  │ I3C / MCTP                     │
│  Layer 1: 元件管理                                │
│  ┌───────────────┴─────────────────────────┐     │
│  │  ERoT / MCU (多個)                       │     │
│  │  - 保護特定元件的韌體                     │     │
│  │  - 回應 SPDM/PLDM 請求                   │     │
│  │  - 控制 Power Sequencing                  │     │
│  └─────────────────────────────────────────┘     │
└──────────────────────────────────────────────────┘
```

### 1.2 BMC 對 ERoT 的管理操作

| 操作類別 | 具體動作 | 使用協定 |
|---------|---------|---------|
| **身分驗證** | 確認 ERoT 身分是否為原廠正品 | SPDM Authentication |
| **韌體度量** | 取得 ERoT 保護的所有韌體 Hash | SPDM GET_MEASUREMENTS |
| **韌體更新** | 推送新版韌體到 ERoT/被保護元件 | PLDM Type 5 (FW Update) |
| **Sensor 監控** | 讀取 ERoT 板載溫度/電壓 | PLDM Type 2 (Monitoring) |
| **事件接收** | ERoT 偵測到安全事件主動通報 | PLDM Event（傳輸路徑依平台，常見為 I3C/I2C） |
| **日誌收集** | 取得 ERoT 的安全事件日誌 | PLDM OEM / Vendor Defined |
| **電源控制** | 指示 ERoT 重啟被保護元件 | PLDM Effecter |

---

## 2. 開機流程中的 BMC ↔ ERoT 互動

```
Timeline:

t=0s     Server 上電
         ├── BMC 開始啟動（U-Boot → Linux）
         └── ERoT 同時開始啟動（Boot ROM → RTOS）

t=0.2s   ERoT 完成 Secure Boot + Pre-boot 驗證（示意）
         └── 釋放 GPU/NIC Reset → 被保護元件開始啟動

t=5-10s  BMC Linux 完成開機（示意）
         └── mctpd 啟動 → MCTP Discovery
         └── spdm-requester 啟動

t=10-15s BMC 開始對可管理的 ERoT 做 SPDM Attestation（示意）
         ├── ERoT 0: SPDM Auth → OK, Measurement → Match
         ├── ERoT 1: SPDM Auth → OK, Measurement → Match
         ├── ...
         └── ERoT N: SPDM Auth → OK, Measurement → Match

t=15-20s Attestation 流程完成（示意）
         └── BMC 更新 Platform Attestation Status → Redfish

t=20s+   Host OS 開始載入（GPU 已可用）
         └── BMC 持續定期 Re-attestation
```

> ⚠️ **待查證**：上述時間軸與「是否對所有裝置做 SPDM」會依平台設計、開機策略、網域分區而異。  
> 待補來源：NVIDIA 平台啟動流程文件、BMC service 設計文件、實機 boot trace。

> **關鍵時間差**：ERoT 在 ~0.2 秒就完成啟動，
> 但 BMC 需要 ~10 秒才能完成 Linux 開機。
> 這段時間 ERoT 已經在運作但還沒被 BMC 驗證。
> → 這是為什麼 ERoT 需要自己做 Pre-boot Verification，不能依賴 BMC。

---

## 3. 面試題與深度解析

### Q1：BMC 和 ERoT 的開機時間不同步，這對安全有什麼影響？

**面試官的意圖**：考察你對異步系統啟動的安全含義的理解。

#### 及格回答 (60 分)

```
ERoT 啟動比 BMC 快，所以 ERoT 先自己做驗證，不等 BMC。
```

#### 良好回答 (80 分)

```
時間差帶來的安全考量：

1. ERoT 必須自主安全（Self-sovereign）：
   - ERoT 在 BMC 之前完成啟動 → 不能依賴 BMC 做任何安全決策
   - Secure Boot、Pre-boot Verification 都是 ERoT 自己完成的
   - 即使 BMC 被攻破，ERoT 仍可在其信任邊界內執行既定保護策略
     （是否可完全獨立運作，取決於平台金鑰佈署與政策設計）

2. BMC 的 Attestation 是「第二層驗證」：
   - ERoT 自己驗了「韌體簽章正確」→ 第一層保證
   - BMC 後續做 SPDM Attestation → 第二層保證（外部獨立驗證）
   - 雙層驗證提供 Defense in Depth

3. 安全隱患：ERoT 啟動後到 BMC Attestation 之間的「信任空窗」：
   - 如果 ERoT 本身被攻破（例如 ROM bug），它可能錯誤地驗證了惡意韌體
   - BMC Attestation 是偵測／降低此風險的常見第二道防線之一（仍取決於平台設計與可觀測性）
   - → 這就是 SPDM + DICE 類機制的價值所在

4. 與 OpenBMC 的對比：
   在某些傳統 OpenBMC 架構裡，BMC 往往被視為主要信任錨點之一（視平台信任邊界而定）。
   有了 ERoT，安全責任被分散到多個元件 → 可更強健。
   但也增加了管理複雜度（例如 BMC 需要管理多個 ERoT）。
```

---

> **下一篇**：[QA-notes.md](QA-notes.md) — 綜合面試題庫

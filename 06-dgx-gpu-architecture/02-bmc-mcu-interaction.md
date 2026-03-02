# BMC ↔ MCU 互動架構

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
| **事件接收** | ERoT 偵測到安全事件主動通報 | PLDM Event + I3C IBI |
| **日誌收集** | 取得 ERoT 的安全事件日誌 | PLDM OEM / Vendor Defined |
| **電源控制** | 指示 ERoT 重啟被保護元件 | PLDM Effecter |

---

## 2. 開機流程中的 BMC ↔ ERoT 互動

```
Timeline:

t=0s     Server 上電
         ├── BMC 開始啟動（U-Boot → Linux）
         └── ERoT 同時開始啟動（Boot ROM → RTOS）

t=0.2s   ERoT 完成 Secure Boot + Pre-boot 驗證
         └── 釋放 GPU/NIC Reset → 被保護元件開始啟動

t=5-10s  BMC Linux 完成開機
         └── mctpd 啟動 → MCTP Discovery
         └── spdm-requester 啟動

t=10-15s BMC 開始對所有 ERoT 做 SPDM Attestation
         ├── ERoT 0: SPDM Auth → OK, Measurement → Match
         ├── ERoT 1: SPDM Auth → OK, Measurement → Match
         ├── ...
         └── ERoT N: SPDM Auth → OK, Measurement → Match

t=15-20s 所有 ERoT Attestation 完成
         └── BMC 更新 Platform Attestation Status → Redfish

t=20s+   Host OS 開始載入（GPU 已可用）
         └── BMC 持續定期 Re-attestation
```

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
   - 即使 BMC 被攻破（甚至完全移除），ERoT 仍然保護被保護元件

2. BMC 的 Attestation 是「第二層驗證」：
   - ERoT 自己驗了「韌體簽章正確」→ 第一層保證
   - BMC 後續做 SPDM Attestation → 第二層保證（外部獨立驗證）
   - 雙層驗證提供 Defense in Depth

3. 安全隱患：ERoT 啟動後到 BMC Attestation 之間的「信任空窗」：
   - 如果 ERoT 本身被攻破（ROM bug），它可能錯誤地驗證了惡意韌體
   - BMC Attestation 是偵測此情況的唯一手段
   - → 這就是 SPDM + DICE 的價值所在

4. 與 OpenBMC 的對比：
   在傳統 OpenBMC 架構中，BMC 是唯一的信任點。
   有了 ERoT，安全責任被分散到每個元件 → 更強健。
   但也增加了管理複雜度（BMC 需要管理十幾個 ERoT）。
```

---

> **下一篇**：[QA-notes.md](QA-notes.md) — 綜合面試題庫

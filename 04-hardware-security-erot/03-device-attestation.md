# Device Attestation — 裝置認證機制

> Secure Boot 保證「啟動時」韌體合法，但外部怎麼知道這台設備是可信的？
> Device Attestation（裝置認證）解決的是：**讓遠端驗證者確認設備的身分與狀態**。
> 在 NVIDIA 的架構中，SPDM 協定是 Attestation 的核心載體（詳見 Module 05）。

---


## 零基礎入口

### 先備知識
PCR/measurement 概念、nonce/challenge-response。

### 白話版
Attestation 是對外證明「我目前狀態可信」，是運行期證明，不只開機時檢查。

### OpenBMC 對照
可對照 OpenBMC remote health reporting：把量測值送到管理端做 policy 判斷。

### 最小練習
設計一個最小 attestation 流程：verifier challenge、device quote、verifier verify。

### 常見卡點
重放攻擊防護不足（忘記 nonce/時間界線）。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. 為什麼需要 Device Attestation

```
問題場景：
  一台 DGX 伺服器裝了 8 張 GPU，每張 GPU 上有一顆 ERoT。
  BMC 開機後想知道：
  1. 這些 GPU 是不是「真的 NVIDIA GPU」？（而不是偽造的硬體）
  2. 每張 GPU 上跑的韌體版本是不是原廠授權的？
  3. 有沒有任何 ERoT 回報韌體被竄改？

  如果不做 Attestation：
  - 攻擊者可以替換成被竄改的 GPU 卡 → 竊取 AI 模型或訓練資料
  - 供應鏈攻擊：在運輸途中替換元件
  - 韌體降級到含有後門的版本
```

---

## 2. Attestation 的三個核心問題

| 問題 | 英文 | 目的 | 驗證方式 |
|------|------|------|---------|
| **你是誰？** | Identity | 確認設備身分 | DeviceID Certificate (X.509) |
| **你的狀態如何？** | Integrity | 確認韌體完整性 | Measurement (Hash) Report |
| **我怎麼相信你？** | Authenticity | 防止偽造回應 | 數位簽章 (ECDSA) |

---

## 3. DICE 架構 (Device Identifier Composition Engine)

### 3.1 DICE 是什麼

DICE 是 TCG (Trusted Computing Group) 定義的輕量級裝置身分架構，
專為資源受限的 MCU 設計（相比 TPM 更簡單）。

```
DICE 的核心理念：
  設備的「身分」不是固定的硬體 Serial Number，
  而是由「硬體金鑰 + 韌體 Hash」共同決定。
  → 如果韌體被竄改，身分就會改變 → 自動失去信任。
```

### 3.2 DICE 金鑰推導流程

```
┌──────────────────────────────────────────────────────────┐
│                    DICE Key Derivation                    │
│                                                          │
│  ┌─────────────┐                                        │
│  │ UDS          │  Unique Device Secret                  │
│  │ (eFuse 中)   │  每個晶片唯一，出廠後不可讀取          │
│  └──────┬──────┘                                        │
│         │                                                │
│         │  CDI = KDF(UDS, Hash(Layer 0 Code))           │
│         │                                                │
│  ┌──────┴──────┐                                        │
│  │ CDI          │  Compound Device Identifier            │
│  │              │  = f(硬體秘密, 韌體 Hash)              │
│  └──────┬──────┘                                        │
│         │                                                │
│    ┌────┴────┐                                          │
│    │ DeviceID │  推導出的非對稱金鑰對                    │
│    │ Key Pair │  Private Key: 用於簽章                   │
│    │          │  Public Key:  製作 Certificate            │
│    └────┬────┘                                          │
│         │                                                │
│    ┌────┴────┐                                          │
│    │ Alias   │  進一步推導，用於運行時認證               │
│    │ Key Pair│  每次啟動都會重新推導                      │
│    └─────────┘  （韌體不同 → Key 不同 → Cert 不同）      │
└──────────────────────────────────────────────────────────┘
```

> **關鍵安全屬性**：
> - UDS 只在 DICE 硬體引擎內部可見，韌體無法直接讀取
> - CDI 在推導完 DeviceID Key 後被清除
> - 如果韌體被竄改（Layer 0 Code 的 Hash 改變）→ CDI 改變 → DeviceID 改變 → 舊的 Certificate 失效

### 3.3 DICE 分層架構

```
Layer -1:  DICE 硬體引擎     ← 隱藏 UDS
             │
Layer 0:   ROM / Immutable   ← 產生 CDI → DeviceID Key
             │
Layer 1:   Bootloader        ← 收到 CDI，推導 Alias Key
             │
Layer 2:   Application       ← 收到 Alias Key，用於 SPDM Attestation
             │
             ↓
         每層完成後「抹除」上一層的秘密
         → Layer 2 不知道 CDI 或 UDS
         → 即使 Application 被攻破，也無法偽造 DeviceID
```

> **⚠️ 面試防禦重點：Application 真的讀不到 UDS 嗎？**
> 面試官常故意挑戰：「如果 App (Layer 2) 拿到 100% 軟體特權（例如提權漏洞），難道不能回頭去讀 UDS 嗎？」
> 這裡的關鍵字是：**硬體暫存器的 Lock-down (Write-Once 或 Read-Lock) 機制**。
> 當 Layer 0 完成 `CDI` 推導後，控制 UDS 讀取權限的硬體暫存器就會被立刻設定為「Lock」狀態。這種 Lock 是在**實體硬體層面**生效的，一旦鎖定，直到下次硬體 Reset 前都無法解開。因此，後續執行的 Bootloader 和 Application 即使擁有最高軟體特權，在正確啟用硬體 lock 的前提下，後續軟體層通常無法再讀取 UDS。

> **平台相依提醒**：是否存在（以及如何實作）UDS 的讀取封鎖/鎖定（lock-down）機制，取決於 SoC 的安全控制器與 fuse/寄存器設計。
> 面試回答建議用「原理 + 查核點」：指出你會去查目標晶片的 Security Reference Manual/SoC TRM（例如 key ladder、access control、write-once lock、secure world gating），並說明若沒有硬體鎖定，僅靠軟體特權隔離通常不夠。

---

## 4. Attestation 流程（使用 SPDM）

```
          Verifier (BMC)                    Attester (ERoT)
              │                                 │
              │  ── GET_DIGESTS ──────────────→  │
              │                                 │
              │  ←── DIGESTS (Certificate       │
              │       chain 的 Hash) ──────────  │
              │                                 │
              │  ── GET_CERTIFICATE ──────────→  │
              │                                 │
              │  ←── CERTIFICATE (完整憑證鏈)─── │
              │                                 │
              │   [BMC 驗證憑證鏈是否可信]       │
              │                                 │
              │  ── CHALLENGE (Nonce) ────────→  │
              │                                 │
              │  ←── CHALLENGE_AUTH ────────────  │
              │       包含：                     │
              │       - Measurement Hash         │
              │       - Nonce Echo               │
              │       - Signature (用 Alias Key)  │
              │                                 │
              │   [BMC 驗證：                    │
              │    1. Signature 有效             │
              │    2. Nonce 匹配（防 Replay）    │
              │    3. Measurement 符合預期]      │
              │                                 │
              │  ── GET_MEASUREMENTS ─────────→  │
              │       (可選：取得詳細度量值)      │
              │                                 │
              │  ←── MEASUREMENTS ──────────────  │
              │       包含每個韌體元件的 Hash     │
```

> **白話總結**：Attestation 就像「驗明正身」——
> BMC 問 ERoT「你是誰、你的韌體狀況如何？」，
> ERoT 出示身分證（Certificate）、健康報告（Measurements）、
> 並用私鑰簽名（Signature）證明這些資料確實是自己提供的。

---

## 5. Certificate Chain（憑證鏈）

### 5.1 ERoT 的憑證鏈結構

```
┌───────────────────────────────────────────┐
│          Certificate Chain                 │
│                                           │
│  ┌──────────────────────┐                 │
│  │  NVIDIA Root CA Cert │  ← 預先安裝於   │
│  │  (Self-signed)       │     BMC 的信任   │
│  └──────────┬───────────┘     清單中       │
│             │ 簽發                         │
│  ┌──────────┴───────────┐                 │
│  │  Intermediate CA     │  ← 產品線級別   │
│  │  Cert                │     (如 H100)   │
│  └──────────┬───────────┘                 │
│             │ 簽發                         │
│  ┌──────────┴───────────┐                 │
│  │  DeviceID Cert       │  ← 設備級別     │
│  │  (從 DICE 推導)      │     每台唯一    │
│  └──────────┬───────────┘                 │
│             │ 簽發                         │
│  ┌──────────┴───────────┐                 │
│  │  Alias Cert          │  ← 每次啟動     │
│  │  (運行時使用)         │     重新推導    │
│  └──────────────────────┘                 │
│                                           │
│  驗證方向：由下往上逐層驗證               │
│  Alias Cert → DeviceID → Intermediate     │
│  → Root CA (BMC 信任的錨點)               │
└───────────────────────────────────────────┘
```

### 5.2 關鍵概念：Certificate ≠ Key

```
常見混淆：
  ❌ 「ERoT 把 Private Key 給 BMC 驗證」
  ✅ 「ERoT 把 Certificate（含 Public Key）給 BMC，
      然後用 Private Key 簽署 Challenge Response 來證明自己擁有該 Key」

  Certificate 只包含 Public Key + 身分資訊 + 上級 CA 的簽章
  Private Key 設計上不應離開 ERoT 的安全邊界。
```

---

## 6. Measurements（度量值）

### 6.1 Measurement 的定義

```
Measurement = 韌體或配置的密碼學摘要（Hash）

ERoT 在啟動過程中記錄每個階段的 Measurement：

Index  Description          Value
──────────────────────────────────────────────
  0    Immutable ROM        SHA-256(ROM code)
  1    Mutable Bootloader   SHA-256(Bootloader image)
  2    Application FW       SHA-256(Application image)
  3    Configuration Data   SHA-256(Security policy config)
  4    Protected FW (GPU)   SHA-256(GPU BIOS)        ← ERoT 保護的外部韌體
  5    Protected FW (CPLD)  SHA-256(CPLD firmware)   ← ERoT 保護的外部韌體
```

### 6.2 Golden Measurement

```
Golden Measurement = 已知安全的韌體 Hash 值（由 OEM 提供）

Attestation 驗證流程：
  BMC 取得 ERoT 回報的 Measurements
  → 與 Golden Measurement Database 比對
  → 任何不匹配 → 表示韌體被竄改或降級

  Golden Measurement 的管理是 DevOps/SecOps 的重要工作：
  每次發布新韌體版本，都要更新 Golden Measurement Database
```

---

## 7. 面試題與深度解析

### Q1：請解釋 Device Attestation 的目的和流程，DICE 架構的金鑰推導如何保證安全性？

**面試官的意圖**：考察你對「設備信任」這個概念的完整理解，以及 DICE 的分層安全設計。

#### 及格回答 (60 分)

```
Device Attestation 讓遠端驗證者確認設備是否可信。
ERoT 用 Certificate 證明身分，用 Measurement 報告韌體狀態。
DICE 從硬體秘密推導出設備金鑰。
```

#### 良好回答 (80 分)

```
Attestation 回答三個問題：
1. Identity — 你是誰？ → DeviceID Certificate
2. Integrity — 你的韌體正常嗎？ → Measurement Report
3. Authenticity — 我怎麼信你？ → 數位簽章

DICE 的安全性來自分層金鑰推導：
- UDS (eFuse) 通常是起點，並以裝置唯一值與硬體讀取限制作為信任根。
- CDI = KDF(UDS, Hash(Layer 0 Code))
  → 韌體 Hash 參與推導 → 韌體被改 → CDI 改變 → Key 改變
- 上層完成推導後抹除下層秘密 → Application 被攻破也拿不到 UDS

流程：BMC 透過 SPDM 協定取得 Certificate Chain 和 Measurements，
     驗證 Certificate 是否可信，Measurement 是否符合預期。
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

DICE 相比 TPM 的設計選擇：
- TPM 是獨立晶片，有自己的 CPU 和安全儲存 → 成本高、面積大
- DICE 可以用純硬體邏輯實作 → 適合嵌入在 MCU 中，零額外成本
- DICE 的 Alias Key 每次啟動重新推導 → 天然的前向安全性
  如果某次啟動的 Alias Key 被攻破，不影響之前或之後的 Key

「韌體改變 → 身分改變」的安全含義：
- 攻擊者竄改韌體後，ERoT 仍能啟動（如果不做 Secure Boot 的話）
- 但它推導出的 CDI 和 Key 全部改變
- 它出示的 Certificate 和之前的不匹配 → BMC 立即偵測到異常
- 即使攻擊者想「偽裝正常」，也無法在沒有 UDS 的情況下計算出正確的 CDI

NVIDIA 的特殊需求：
- DGX 系統有多達 8+ 個 ERoT → BMC 需要對每個都做 Attestation
- SPDM 協定支援 Multi-Device Attestation
- Golden Measurement 管理是 Fleet Management 的一部分
  → 需要在整個資料中心層級追蹤每個設備的韌體版本和度量值

OpenBMC 經驗轉移：
- 如果在 OpenBMC 上做過 TPM 2.0 的 PCR (Platform Configuration Register) 讀取
  → DICE Measurement 的概念完全相同，只是更輕量
- BMC 上的 Certificate 管理（D-Bus Certificate.Manager）
  → 與 ERoT Certificate Chain 管理在概念上類似
```

**常見陷阱**：
1. 混淆 Attestation 和 Authentication → Authentication 是「證明你是誰」，Attestation 還包含「報告你的狀態」
2. 認為 DICE 需要 TPM → DICE 是比 TPM 更輕量的替代方案
3. 忽略 Nonce 的作用 → Nonce 防止 Replay Attack（攻擊者不能重播舊的合法回應）

**延伸追問**：
- 「如果攻擊者替換了整個 ERoT 晶片呢？」→ 新晶片有不同的 UDS → 推導出不同的 DeviceID → Certificate 不在信任鏈中 → 被偵測到
- 「DICE 的 UDS 在量產時如何安全注入？」→ 通常在晶片封裝廠（Fab）注入，或由 HSM 在安全環境中寫入 OTP

---

### Q2：Attestation 中的 Measurement 如果不匹配預期值，系統應該怎麼處理？

**面試官的意圖**：考察你對安全事件處理的實務理解，以及在「安全性 vs 可用性」之間的權衡。

#### 及格回答 (60 分)

```
如果 Measurement 不匹配，表示韌體被竄改，應該告警。
```

#### 良好回答 (80 分)

```
Measurement 不匹配有多種可能原因，需要分級處理：

1. 韌體已合法更新但 Golden Measurement 尚未同步更新
   → 不應直接阻斷 → 應與版本管理系統交叉比對

2. 韌體降級到已知有漏洞的版本
   → 高嚴重性告警 → 可能阻止設備加入池塘

3. Measurement 與任何已知版本都不匹配
   → 最嚴重：可能是竄改 → 隔離設備、通知安全團隊

處理流程：
  Log event → Evaluate severity → Alert / Quarantine → Remediate
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

在大規模資料中心（如 NVIDIA DGX SuperPOD）中的考量：

1. 可用性 vs 安全性的決策矩陣：
   | 場景            | 安全性優先              | 可用性優先              |
   |-----------------|------------------------|------------------------|
   | 金融/國防       | Measurement 不匹配→停機 | N/A                    |
   | AI Training     | 記錄+告警,繼續運行      | 排程維護時處理          |
   | Cloud Service   | 從資源池移除,不分配     | 備援機接手             |

2. 自動修復 (Auto-Remediation)：
   - BMC 偵測到 Measurement 不匹配
   → 透過 PLDM FW Update 自動推送正確版本的韌體
   → 重新啟動 ERoT → 再次做 Attestation
   → 如果仍然不匹配 → Escalate to human operator

3. Audit Trail（稽核軌跡）：
   - 所有 Attestation 結果都必須記錄到安全日誌
   - 包含時間戳、Device ID、Expected vs Actual Measurement
   - 這些記錄本身也需要防竄改（签章或写入 Append-only 儲存）
```

**延伸追問**：
- 「如何防止攻擊者在 Attestation 時回報正確的 Hash，但實際運行被竄改的程式碼？」→ 這是 TOCTOU (Time of Check / Time of Use) 問題，需要 Runtime Integrity Monitoring

---

> **下一篇**：[04-platform-firmware-resilience.md](04-platform-firmware-resilience.md) — 平台韌體防禦

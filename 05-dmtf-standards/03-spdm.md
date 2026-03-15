# SPDM — Security Protocol and Data Model

> SPDM 是 DMTF DSP0274 定義的安全協定，建構在 MCTP 之上（Message Type = 0x05）。
> 它是 NVIDIA ERoT 架構中**最關鍵的安全協定** — 負責設備認證、金鑰交換、通訊加密。
> JD 明確提到 SPDM。如果 Module 04 是「為什麼需要安全」，SPDM 就是「安全怎麼落地」。
> 這也是你從 OpenBMC 轉型到 ERoT 最需要深入學習的新技能。

---


## 零基礎入口

### 先備知識
TLS 握手概念、憑證鏈、nonce。

### 白話版
SPDM 是裝置管理平面的安全握手，先建立信任再交換敏感管理資料。

### OpenBMC 對照
OpenBMC 在 CXL/PCIe 裝置安全管理場景會用到 SPDM 類似流程。

### 最小練習
畫出 GET_VERSION→NEGOTIATE_ALGORITHMS→CHALLENGE 的最小握手序列。

### 常見卡點
忽略 transcript 綁定，導致協商降級或重放風險。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. SPDM 概述

### 1.1 SPDM 解決什麼問題

```
問題：BMC 和 ERoT 之間用 MCTP 通訊，但 MCTP 本身沒有安全保護。

如果不用 SPDM：
  - 攻擊者可以冒充 BMC 對 ERoT 發送惡意的 FW Update → Spoofing
  - 攻擊者可以在 I3C Bus 上竄改 PLDM 封包內容 → Tampering
  - 攻擊者可以偷聽 MCTP 通訊取得敏感資訊 → Information Disclosure
  - ERoT 無法證明自己是真的（Attestation）

SPDM 提供的主要安全能力（需配合正確實作與金鑰管理）：
  1. Authentication：雙方驗證身分（Certificate + Challenge-Response）
  2. Measurement：ERoT 報告韌體完整性
  3. Key Exchange：安全地建立 Session Key
  4. Secured Messages：用 Session Key 加密後續通訊
```

### 1.2 SPDM vs TLS（面試高頻比較）

| 特性 | SPDM | TLS |
|------|------|-----|
| **設計目標** | 硬體元件間的安全通訊 | 網路應用間的安全通訊 |
| **傳輸層** | MCTP（非 TCP/IP）| TCP |
| **認證方式** | Certificate + Attestation | Certificate（可選 Client Auth）|
| **Measurement** | 內建（GET_MEASUREMENTS）| 無（需外掛 Remote Attestation）|
| **金鑰交換** | ECDHE（DHE PSK 在 1.2+）| ECDHE / RSA / PSK |
| **Session 加密** | AES-GCM-256 | AES-GCM-128/256 / ChaCha20 |
| **握手延遲** | 視硬體而定（常見數百 ms 等級）| 低（常見 ~100ms over TCP，視網路而定）|
| **資源需求** | 為 MCU 設計（低 RAM）| 為伺服器/瀏覽器設計 |
| **版本** | 1.0, 1.1, 1.2, 1.3（依裝置支援） | 1.2, 1.3 |

> **面試關鍵句**：「SPDM 可以看作是為 MCTP 世界量身打造的 TLS，
> 但多了 Attestation (Measurement) 功能 — 這是 TLS 做不到的。」

---

## 2. SPDM 協定流程

### 2.1 三大階段

```
SPDM 的完整流程分為三個階段：

┌─────────────────────────────────────────────────────────┐
│                    SPDM 協定流程                          │
│                                                          │
│  Phase 1: Capability Negotiation（能力協商）              │
│  ├── GET_VERSION / VERSION                               │
│  ├── GET_CAPABILITIES / CAPABILITIES                     │
│  └── NEGOTIATE_ALGORITHMS / ALGORITHMS                   │
│                                                          │
│  Phase 2: Authentication & Attestation（認證與度量）      │
│  ├── GET_DIGESTS / DIGESTS                               │
│  ├── GET_CERTIFICATE / CERTIFICATE                       │
│  ├── CHALLENGE / CHALLENGE_AUTH                           │
│  └── GET_MEASUREMENTS / MEASUREMENTS  (可選)             │
│                                                          │
│  Phase 3: Session Establishment（安全通道建立）           │
│  ├── KEY_EXCHANGE / KEY_EXCHANGE_RSP                     │
│  ├── (可選) PSK_EXCHANGE                                 │
│  └── FINISH / FINISH_RSP                                 │
│                                                          │
│  → 之後所有 PLDM 通訊都在 SPDM Secured Session 中進行   │
└─────────────────────────────────────────────────────────┘
```

### 2.2 Phase 1: Capability Negotiation

```
Requester (BMC)                    Responder (ERoT)
     │                                  │
     │── GET_VERSION ─────────────────→│
     │←── VERSION ────────────────────│
     │    {entries: [1.0, 1.1, 1.2]}  │ ← 支援的版本列表
     │                                 │
     │    [雙方選擇最高共同版本]       │
     │                                 │
     │── GET_CAPABILITIES ───────────→│
     │←── CAPABILITIES ──────────────│
     │    {flags:                      │
     │      CERT_CAP=1,       // 支援 Certificate
     │      CHAL_CAP=1,       // 支援 Challenge
     │      MEAS_CAP=0b10,    // 支援 Measurement (帶簽章)
     │      KEY_EX_CAP=1,     // 支援 Key Exchange
     │      ENCRYPT_CAP=1,    // 支援 Encrypted Session
     │      MAC_CAP=1,        // 支援 MAC
     │      MUT_AUTH=1,       // 支援 Mutual Authentication
     │     CTExponent=14}     │ ← CT = 2^14 μs 逾時
     │                                 │
     │── NEGOTIATE_ALGORITHMS ───────→│
     │    {MeasurementSpec=DMTF,       │
     │     BaseAsymAlgo=ECDSA_P256,    │
     │     BaseHashAlgo=SHA_256,       │
     │     DHE=ECDHE_P256,             │
     │     AEAD=AES_256_GCM}           │
     │←── ALGORITHMS ────────────────│
     │    {選定的演算法組合}            │
```

### 2.3 Phase 2: Authentication & Attestation

```
Requester (BMC)                    Responder (ERoT)
     │                                  │
     │── GET_DIGESTS ─────────────────→│
     │←── DIGESTS ────────────────────│
     │    {Slot 0 Digest: SHA-256 of   │
     │     Certificate Chain in Slot 0} │
     │                                  │
     │── GET_CERTIFICATE ────────────→│
     │    {Slot=0, Offset=0,            │
     │     Length=0xFFFF}               │
     │←── CERTIFICATE ───────────────│
     │    {Certificate Chain:           │
     │      Root CA Cert → Intermediate │
     │      → DeviceID Cert → Alias}   │
     │                                  │
     │    [BMC 驗證 Certificate Chain:  │
     │     1. Root CA 在信任清單中？    │
     │     2. 每級簽章有效？            │
     │     3. 未過期？]                 │
     │                                  │
     │── CHALLENGE ──────────────────→│
     │    {Slot=0, MeasurementSummary   │
     │     =AllMeasurements,            │
     │     Nonce=<random 32 bytes>}     │
     │                                  │
     │                                  │── 計算 Response：
     │                                  │   1. 收集所有 Measurement Hash
     │                                  │   2. 加入 BMC 的 Nonce
     │                                  │   3. 用 Alias Private Key 簽章
     │                                  │
     │←── CHALLENGE_AUTH ─────────────│
     │    {CertChainHash,               │
     │     MeasurementSummaryHash,      │
     │     Nonce Echo,                  │
     │     OpaqueData,                  │
     │     Signature (ECDSA P-256)}     │
     │                                  │
     │    [BMC 驗證：                   │
     │     1. Signature 有效            │
     │     2. Nonce 匹配（防 Replay）   │
     │     3. MeasurementSummary 正確]  │
```

> **關鍵安全設計**：Nonce 的作用是防止 Replay Attack。
> 如果沒有 Nonce，攻擊者可以錄下一次合法的 CHALLENGE_AUTH 回應，
> 之後替換掉 ERoT 的韌體，但重播舊的回應 — BMC 無法偵測。
> Nonce 每次隨機 → 每次 Response 都不同 → 重播無效。但這仰賴 ERoT 必須擁有真正的亂數產生器 (TRNG)。如果 ERoT 使用偽亂數 (PRNG) 導致 Nonce 可被預測，攻擊者就可以預先計算並快取對應的 Signature，進而發動預先計算重播攻擊 (Pre-computation Replay)。

### 2.4 Phase 3: Key Exchange（建立加密 Session）

```
Requester (BMC)                    Responder (ERoT)
     │                                  │
     │── KEY_EXCHANGE ───────────────→│
     │    {SessionID_Req,               │
     │     RandomData,                  │
     │     ExchangeData (ECDHE PubKey), │
     │     OpaqueData,                  │
     │     RequesterVerifyData (HMAC)}  │
     │                                  │
     │                                  │── ECDHE 金鑰推導：
     │                                  │   SharedSecret = ECDH(PubKey_Req, PrivKey_Resp)
     │                                  │   推導出：
     │                                  │   - Handshake Secret
     │                                  │   - Request Data Key (BMC→ERoT 加密用)
     │                                  │   - Response Data Key (ERoT→BMC 加密用)
     │                                  │
     │←── KEY_EXCHANGE_RSP ──────────│
     │    {SessionID_Resp,              │
     │     MutAuthRequested,            │
     │     ExchangeData (ECDHE PubKey), │
     │     MeasurementSummaryHash,      │
     │     ResponderVerifyData (HMAC),  │
     │     Signature (ECDSA)}           │
     │                                  │
     │── FINISH ─────────────────────→│
     │    {RequesterVerifyData (HMAC),  │
     │     Signature (如 Mutual Auth)} │
     │                                  │
     │←── FINISH_RSP ────────────────│
     │    {ResponderVerifyData (HMAC)} │
     │                                  │
     │    [Secure Session 已建立]       │
     │    [後續訊息用 SPDM Secured     │
     │     Message 格式封裝]            │

金鑰推導過程 (KDF)：
  MasterSecret = KDF(ECDH SharedSecret, "spdm master secret")
  HandshakeKeys = KDF(MasterSecret, "spdm handshake key")
  DataKeys = KDF(MasterSecret, "spdm data key")

  每個方向（Request/Response）有獨立的 Key 和 IV，
  類似 TLS 1.3 的金鑰推導結構。
```

### 2.5 Secured Messages（加密通訊）

```
Session 建立後，後續的 PLDM 封包用 SPDM Secured Message 格式封裝：

┌────────────────────────────────────────────┐
│  SPDM Secured Message                      │
│                                            │
│  ┌──────────────────┐                     │
│  │ Session ID (4B)  │  ← 識別 Session     │
│  ├──────────────────┤                     │
│  │ Sequence Number  │  ← 防 Replay (8B)   │
│  │ (遞增計數器)     │                     │
│  ├──────────────────┤                     │
│  │ Length (2B)      │                     │
│  ├──────────────────┤                     │
│  │  Encrypted Data  │  ← AES-GCM 加密     │
│  │  ┌────────────┐ │                     │
│  │  │ PLDM Msg   │ │  ← 原始 PLDM 封包   │
│  │  │ (明文)     │ │                     │
│  │  └────────────┘ │                     │
│  ├──────────────────┤                     │
│  │ AEAD Tag (16B)  │  ← GCM MAC           │
│  └──────────────────┘                     │
└────────────────────────────────────────────┘

安全保證：
  - Confidentiality：AES-GCM 加密 → 竊聽者看不到 PLDM 內容
  - Integrity：GCM Tag → 封包被竄改會被偵測
  - Replay Protection：Sequence Number 遞增 → 重播舊封包被拒絕
```

---

## 3. SPDM Measurement（度量詳解）

### 3.1 Measurement Index

```
ERoT 在 Secure Boot 過程中建立 Measurement 表：

Index  MeasurementSpec  Description              Hash Value
──────────────────────────────────────────────────────────────
  1    DMTF             Immutable ROM             SHA-256(ROM code)
  2    DMTF             Mutable Bootloader        SHA-256(BL image)
  3    DMTF             Application FW            SHA-256(App image)
  4    DMTF             Configuration Data        SHA-256(Security config)
  5    DMTF             Protected FW: GPU BIOS    SHA-256(GPU BIOS image)
  6    DMTF             Protected FW: CPLD FW     SHA-256(CPLD image)

BMC 用 GET_MEASUREMENTS 取得部分或全部 Index 的值。
```

### 3.2 GET_MEASUREMENTS 的操作模式

```c
// SPDM GET_MEASUREMENTS 有兩種模式（由 RequestAttribute 欄位控制）：

// 模式 1：取得 Summary Hash（快速概覽）
//   Request: MeasurementOperation = TotalNumberOfMeasurements
//   Response: 只回傳 Measurement 總數
//
// 模式 2：取得特定 Index 的完整值
//   Request: MeasurementOperation = Index (1-N)
//   Response: 該 Index 的 DMTFSpecMeasurementValue
//
// 模式 3：取得所有 Measurements + Signature
//   Request: MeasurementOperation = AllMeasurements, Nonce=<random>
//   Response: 所有 Measurement 值 + ECDSA Signature
//   → 這是 Attestation 的核心操作

// 面試要知道：帶 Signature 的 GET_MEASUREMENTS 更安全但更慢，
// 不帶 Signature 的可以在 Secured Session 中使用（Session 本身已認證）。
```

---

## 4. ERoT 端 SPDM Responder 的實作考量

### 4.1 RTOS Task 架構

```
┌──────────────────────────────────────────────────┐
│  SPDM Responder in ERoT RTOS                     │
│                                                   │
│  ┌────────────────┐   Priority: 3 (高)           │
│  │ MCTP Rx Task   │   接收 MCTP Fragment         │
│  │                │   → 重組完整訊息              │
│  │                │   → 根據 MsgType 分派        │
│  └───────┬────────┘                              │
│          │ MsgType=0x05                          │
│          ↓                                        │
│  ┌────────────────┐   Priority: 2 (中高)         │
│  │ SPDM Task      │   處理所有 SPDM 命令          │
│  │                │   - Version/Capabilities     │
│  │                │   - Certificate/Challenge    │
│  │                │   - KeyExchange/Finish        │
│  │                │   - Measurements             │
│  └───────┬────────┘                              │
│          │ 需要 Crypto 運算時                     │
│          ↓                                        │
│  ┌────────────────┐   Priority: 1 (中)           │
│  │ Crypto Task    │   ECDSA Sign/Verify          │
│  │                │   ECDH Compute               │
│  │                │   AES-GCM Encrypt/Decrypt    │
│  │                │   SHA-256 Hash               │
│  └────────────────┘   (可能使用 Hardware Accel)   │
│                                                   │
│  IPC：                                            │
│  - MCTP→SPDM: Message Queue                     │
│  - SPDM→Crypto: Function Call (同步) 或         │
│                  Task Notification (非同步)       │
└──────────────────────────────────────────────────┘
```

### 4.2 Session 管理

```c
// ERoT 需要管理 SPDM Session 狀態

#define MAX_SPDM_SESSIONS  2  // MCU 上通常只支援 1-2 個同時 Session

typedef struct {
    uint32_t session_id;
    uint64_t sequence_number_req;    // 接收方向的 Seq
    uint64_t sequence_number_rsp;    // 發送方向的 Seq
    uint8_t  request_data_key[32];   // BMC→ERoT 解密用
    uint8_t  response_data_key[32];  // ERoT→BMC 加密用
    uint8_t  request_data_iv[12];    // AES-GCM IV
    uint8_t  response_data_iv[12];
    bool     established;
    uint32_t timeout_tick;           // Session 逾時
} spdm_session_t;

// ⚠️ Session Key 必須存在 Secure RAM 中（不可被 DMA 存取）
// ⚠️ Session 結束後必須安全清除金鑰（memset_s 或 volatile 寫入）
```

### 4.3 效能考量

```
SPDM 完整握手在 Cortex-M4 上的耗時『示意估算』：

> ⚠️ 待查證：以下時間受憑證長度、I/O MTU、硬體加速與 RTOS 負載影響，僅供容量規劃參考。
> 待補來源：目標平台實測報告（含測試條件）

操作                           時間（approx）
──────────────────────────────────────────────
GET_VERSION + CAPABILITIES      ~5 ms
NEGOTIATE_ALGORITHMS            ~5 ms
GET_CERTIFICATE (4KB chain)     ~50 ms（I3C 傳輸）
CHALLENGE (含 ECDSA Sign)       ~40 ms（硬體加速）
                                ~200 ms（純軟體）
KEY_EXCHANGE (含 ECDH + Sign)   ~80 ms（硬體加速）
                                ~500 ms（純軟體）
FINISH (含 HMAC)                ~10 ms
──────────────────────────────────────────────
Total                           ~190 ms（硬體加速）
                                ~770 ms（純軟體）

→ 硬體 Crypto 加速器對 SPDM 效能的影響是巨大的。
→ 如果 DGX 有 8 個 ERoT 要循序 Attest → ~1.5s（硬體加速）
```

---

## 5. Mutual Authentication（雙向認證）

### 5.1 為什麼需要 Mutual Authentication

```
單向認證（基本 SPDM）：
  BMC 驗證 ERoT 的身分 → ERoT 被確認是真的
  但 ERoT 不驗證 BMC → 攻擊者可以冒充 BMC

雙向認證（SPDM with MUT_AUTH）：
  BMC 驗證 ERoT ✓
  ERoT 也驗證 BMC ✓
  → 雙方都確認對方身分

在 ERoT FW Update 場景中特別重要：
  如果 ERoT 不驗證 BMC → 攻擊者冒充 BMC → 推送惡意韌體
  （即使韌體需要簽章驗證，攻擊者仍能發起 DoS：不停發送無效更新請求）
```

### 5.2 Mutual Auth 流程

```
在 KEY_EXCHANGE_RSP 中，如果 MutAuthRequested = WithEncapsulatedRequest：

Requester (BMC)                    Responder (ERoT)
     │                                  │
     │── KEY_EXCHANGE ───────────────→│
     │←── KEY_EXCHANGE_RSP ──────────│
     │    {MutAuthRequested=          │
     │     BasicMutAuth}              │
     │                                │
     │── GET_ENCAPSULATED_REQUEST ──→│ ← BMC 向 ERoT 要求
     │                                │   ERoT 給出它要驗 BMC 的請求
     │←── ENCAPSULATED_REQUEST ─────│
     │    {GET_DIGESTS for Requester} │
     │                                │
     │── DELIVER_ENCAPSULATED_RSP ──→│ ← BMC 回覆自己的 Certificate
     │    {DIGESTS of BMC's Cert}     │
     │                                │
     │   ... (可能再要 CERTIFICATE)   │
     │                                │
     │── FINISH ─────────────────────→│
     │    {RequesterVerifyData,        │
     │     Signature (BMC's Key)}     │ ← BMC 也用自己的 Key 簽
     │                                │
     │←── FINISH_RSP ────────────────│
     │    {ResponderVerifyData}        │
     │                                │
     │    [雙方都已驗證對方身分]       │
```

---

## 6. 面試題與深度解析

### Q1：請描述 SPDM 的完整認證流程，以及 SPDM 和 TLS 的核心差異

**面試官的意圖**：直接考察你對 SPDM 協定的理解程度。這是 ERoT 面試的招牌題之一。

#### 及格回答 (60 分)

```
SPDM 用 Certificate 驗證設備身分，用 Key Exchange 建立加密 Session。
跟 TLS 類似，但 SPDM 多了 Measurement 功能。
```

#### 良好回答 (80 分)

```
SPDM 有三個階段：

1. Negotiation：交換版本、能力、演算法
2. Authentication：驗 Certificate + Challenge-Response + Measurements
3. Session：ECDHE Key Exchange + AES-GCM Encrypted Communication

與 TLS 的三個核心差異：
1. 傳輸層不同：SPDM 跑在 MCTP 上（不是 TCP/IP）
2. 多了 Measurement：SPDM 可以報告設備的韌體 Hash
   → 這讓 BMC 不只知道「對方是誰」，還知道「對方跑什麼韌體」
   → TLS 做不到這一點（需要外掛 Remote Attestation）
3. 設計目標：SPDM 為 MCU 優化 → 低 RAM、簡單握手、少 Round-trip
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

深入的協定細節：

1. Nonce 和 Replay Protection 是雙層的：
   - Phase 2 的 CHALLENGE 有 Nonce → 防止 Attestation 重播
   - Phase 3 的 Secured Message 有 Sequence Number → 防止通訊重播
   
2. 金鑰推導結構類似 TLS 1.3：
   - ECDH SharedSecret → MasterSecret → Handshake Keys → Data Keys
   - 每個方向有獨立的 Key + IV
   - 但 SPDM 沒有 0-RTT（TLS 1.3 有）→ 簡單性優先

3. Certificate Slot 的設計：
   - SPDM 支援最多 8 個 Certificate Slot
   - Slot 0 通常是 Device Identity Certificate（DICE 推導）
   - 其他 Slot 可以是 OEM Certificate、Debug Certificate 等
   - 面試時提到 Slot 概念可以展示對規範的深度了解

4. SPDM 版本演進：
   - 1.0: 基本 Authentication + Measurement
   - 1.1: 加入 Key Exchange + Secured Message
   - 1.2: Chunk 傳輸（大 Certificate 分段）+ Multi-key support
   - 1.3: Event notification + Sub-device support
   → NVIDIA 產品可能使用 1.2 或 1.3

5. ERoT 的 SPDM 實作考量：
   - ECDSA Sign 是最耗時的操作 → 影響 CHALLENGE_AUTH 回應時間
   - Session Key 必須在 Secure RAM 中 → DMA 不可觸及
   - Session 數量有限（MCU RAM 限制）→ 通常只支援 1-2 個

OpenBMC 對照：
   目前 OpenBMC 社群正在開發 SPDM Requester 支援。
   如果你追蹤過 openbmc/spdm 或 libspdm 的整合進度，
   可以展示你對生態系統的了解。
   在 ERoT 端，你會用到 DMTF 的 libspdm 或 NVIDIA 自己的實作。
```

**常見陷阱**：
1. 說「SPDM 跟 TLS 一樣」→ 必須說出差異（Measurement、MCTP、MCU 優化）
2. 混淆 Authentication 和 Key Exchange → 它們是分開的階段，可以只做 Auth 不做 Session
3. 不知道 SPDM 的版本差異 → 至少知道 1.0 vs 1.1（1.1 加了 Session）

---

### Q2：在 ERoT 上實作 SPDM Responder，最大的技術挑戰是什麼？

**面試官的意圖**：考察你對 MCU 環境限制的理解，以及工程權衡的思維。

#### 及格回答 (60 分)

```
MCU 的 RAM 和 CPU 效能有限，做密碼學運算比較慢。
```

#### 良好回答 (80 分)

```
三大技術挑戰：

1. 密碼學效能：
   - ECDSA Sign (CHALLENGE_AUTH) 在純軟體下 ~200ms
   - ECDH Compute (KEY_EXCHANGE) 在純軟體下 ~300ms
   - 對策：優先評估 Hardware Crypto Accelerator（是否必須取決於時序需求）
   - 沒有硬體加速 → SPDM 握手可能需要 ~1 秒 → 影響 Boot Time

2. 記憶體管理：
   - Certificate Chain 可能有 2-4KB → 要在 RAM 中暫存或 streaming 處理
   - Session Key 需要 ~200 bytes/session → 要放在 Secure RAM
   - MCTP Reassembly Buffer + SPDM Context 同時並存 → RAM 壓力大
   - 對策：Certificate 直接從 Flash 讀取（不全載入 RAM）

3. 並行處理：
   - SPDM 握手期間，ERoT 的其他功能不能停（Watchdog、PFR 掃描）
   - SPDM Task 必須可被高優先級 Task 搶佔
   - ECDSA Sign 如果是阻塞式 → 其他 Task 也被阻塞
   - 對策：密碼學操作用 DMA + 硬體引擎非同步執行
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

4. 安全性挑戰（超越效能問題）：
   - SPDM Parser 是攻擊面（接收來自 Bus 的不可信資料）
     → 必須嚴格 Input Validation + Fuzzing 測試
   - ECDSA 簽章的 Side-channel 防護
     → 必須使用 constant-time 實作（Module 04 Q2）
   - Session Key 的生命週期管理：
     → Session 結束或逾時後必須安全清除（不只 free，要 zeroize）
     → memset 可能被編譯器優化掉 → 用 volatile 或 memset_s

5. 規範合規性：
   - SPDM 規範非常精確地定義了每個 Error Code 和行為
   - 例如：收到版本不支援的 GET_VERSION → 必須回 VERSION_MISMATCH
   - 如果實作與規範不一致 → SPDM 互通測試（Conformance Test）會失敗
   - DMTF 有 SPDM Conformance Test Suite → ERoT 必須通過

6. 與 OpenBMC 的互通測試：
   OpenBMC 端的 SPDM Requester + ERoT 端的 SPDM Responder
   需要端到端互通。你在 BMC 端的經驗幫助你理解 Requester 的期望，
   從而能設計更好的 Responder 實作。
```

**延伸追問**：
- 「SPDM 的 Certificate Chain 如果超過 MCTP MTU 怎麼辦？」
  → SPDM 1.2 引入了 Chunk 機制，允許大訊息分段傳輸（在 SPDM 層而非 MCTP 層分段）
- 「如何測試 SPDM Responder？」
  → 使用 openspdm/libspdm 的 Requester Emulator 做端到端測試；
  使用 DMTF SPDM Conformance Test Suite 做規範合規測試

---

> **下一篇**：[QA-notes.md](QA-notes.md) — 綜合面試題庫

# 密碼學基礎 — Cryptography Fundamentals

> 密碼學是整個硬體安全的數學基礎。面試不會考你推導 RSA 的數論，
> 但你**必須**精確區分 Hash / MAC / Digital Signature 的差異與適用場景，
> 以及對稱 vs 非對稱加密在 MCU 上的取捨。

---


## 零基礎入口

### 先備知識
理解 hash、MAC、signature 的差別。

### 白話版
密碼學在韌體裡的任務是驗證完整性與身份，不是追求理論最強。

### OpenBMC 對照
OpenBMC 映像驗證與憑證鏈檢查就是實務版 cryptography fundamentals。

### 最小練習
比較同一段資料用 hash 與 signature 的用途差異。

### 常見卡點
把加密(confidentiality)與簽章(authenticity)混淆。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. 三大密碼學原語 (Cryptographic Primitives)

### 1.1 對稱加密 (Symmetric Encryption)

```
加密方與解密方使用「同一把鑰匙」。

           同一把 Key
              │
    ┌─────────┼──────────┐
    │         │          │
Plaintext → [加密] → Ciphertext → [解密] → Plaintext
```

| 演算法 | 金鑰長度 | 特性 | MCU 適用性 |
|--------|----------|------|-----------|
| AES-128 | 128 bits | 目前標準，NIST 認可 | 極高（多數 MCU 有 AES 硬體加速器）|
| AES-256 | 256 bits | 更高安全性，量子抗性較好 | 高（但運算時間稍長）|
| ChaCha20 | 256 bits | 軟體實作效率高 | 適合無 AES 硬體加速的 MCU |
| ~~DES/3DES~~ | 56/168 bits | 已淘汰 | 不建議使用 |

**AES 的工作模式（面試常考）**：

| 模式 | 全名 | 特性 | 適用場景 |
|------|------|------|---------|
| ECB | Electronic Codebook | 相同明文→相同密文（不安全！）| **不應使用**（面試陷阱）|
| CBC | Cipher Block Chaining | 需要 IV，序列化處理 | 韌體儲存加密 |
| CTR | Counter | 可平行處理，像 stream cipher | 通訊加密 |
| GCM | Galois/Counter Mode | CTR + GMAC（同時加密+認證）| **最推薦**：SPDM Secured Messages |

> **常見陷阱**：「AES 是安全的」→ 不完整！AES-ECB 模式是不安全的。
> 面試時提到 AES 必須附帶模式（AES-GCM、AES-CBC 等）。

### 1.2 非對稱加密 (Asymmetric Encryption)

```
加密方與解密方使用「不同的鑰匙」：Public Key 加密，Private Key 解密。

    Public Key (公開)        Private Key (保密)
        │                        │
Plaintext → [加密] → Ciphertext → [解密] → Plaintext
```

| 演算法 | 金鑰長度 | 特性 | MCU 適用性 |
|--------|----------|------|-----------|
| RSA-2048 | 2048 bits | 歷史悠久，廣泛支援 | 低（運算非常慢，需大量 RAM）|
| RSA-4096 | 4096 bits | 更高安全性 | 極低（MCU 上幾乎不可行）|
| ECDSA (P-256) | 256 bits | 等效 RSA-3072 安全性，金鑰小 | **高（MCU 首選）** |
| ECDSA (P-384) | 384 bits | 等效 RSA-7680 安全性 | 高 |
| Ed25519 | 256 bits | 速度快、API 簡潔 | 高（但部分 MCU 缺硬體支援）|

> **關鍵認知**：MCU 上非對稱加密**極昂貴**。
> Cortex-M4 上一次 RSA-2048 簽章驗證可能需要 **幾百毫秒到幾秒**，
> 而 ECDSA P-256 只需 **幾十毫秒**。
> 這也是許多 ERoT/RoT 設計偏好 **ECC (ECDSA)** 的主要原因之一。

> ⚠️ 待查證：上述 RSA/ECDSA 延遲數字為經驗值，受硬體加速器、曲線實作、編譯優化影響很大。
> 待補來源：目標 SoC benchmark 報告（mbedTLS/PSA 或廠商 SDK 測試數據）

### 1.3 雜湊函數 (Hash Function)

```
任意長度的輸入 → 固定長度的輸出（不可逆）

"Hello" → SHA-256 → e3b0c44298fc1c149afbf4c8996fb924...  (256 bits = 32 bytes)
"hello" → SHA-256 → 2cf24dba5fb0a30e26e83b2ac5b9e29e...  (完全不同！)
```

| 演算法 | 輸出長度 | 安全性 | MCU 適用性 |
|--------|----------|--------|-----------|
| ~~MD5~~ | 128 bits | 已破解（碰撞攻擊）| **禁止用於安全場景** |
| ~~SHA-1~~ | 160 bits | 已破解 | **禁止用於安全場景** |
| SHA-256 | 256 bits | 目前標準 | **高（MCU 首選）** |
| SHA-384 | 384 bits | 更高安全性 | 高 |
| SHA-512 | 512 bits | 最高安全性 | 中（32-bit MCU 效率較低）|

**Hash 的核心特性（面試必答）**：

1. **抗碰撞性 (Collision Resistance)**：找不到兩個不同輸入產生相同 Hash
2. **單向性 (Pre-image Resistance)**：無法從 Hash 值反推輸入
3. **雪崩效應 (Avalanche Effect)**：輸入改變極小時，輸出通常會大幅改變

---

## 2. 區分 Hash / MAC / Digital Signature（高頻面試題）

這是面試最常考的區分題。三者都用於「驗證完整性」，但安全保證不同：

| 特性 | Hash | MAC | Digital Signature |
|------|------|-----|-------------------|
| **需要金鑰？** | 否 | 是（對稱金鑰）| 是（非對稱金鑰對）|
| **完整性 (Integrity)** | ✅ | ✅ | ✅ |
| **認證 (Authentication)** | ❌ | ✅ | ✅ |
| **不可否認性 (Non-repudiation)** | ❌ | ❌ | ✅ |
| **典型演算法** | SHA-256 | HMAC-SHA256 | ECDSA, RSA-PSS |
| **在 ERoT 中的角色** | 韌體 Image 完整性檢查 | Secure Session 訊息認證 | 韌體簽章驗證 |

```
Hash:
  Input  → [SHA-256] → Digest
  任何人都能計算，只保證「資料沒被竄改」（前提是 Digest 本身可信）

MAC (Message Authentication Code):
  Input + Shared Key → [HMAC-SHA256] → Tag
  只有擁有 Key 的雙方能驗證，保證「資料來自正確的對方」

Digital Signature:
  Input → [SHA-256] → Digest → [ECDSA Sign with Private Key] → Signature
  只有 Private Key 持有者能簽，任何人用 Public Key 驗證
  保證「這一定是某人簽的，且他無法否認」
```

---

## 3. MCU 上的密碼學實務

### 3.1 Hardware Crypto Engine

現代 MCU（如 NVIDIA 用的 Cortex-M 系列）通常內建硬體加密引擎：

```c
// 概念：使用硬體加速器 vs 純軟體的差異

// 軟體 SHA-256（使用 mbedTLS）
mbedtls_sha256_context ctx;
mbedtls_sha256_starts(&ctx, 0);
mbedtls_sha256_update(&ctx, data, len);
mbedtls_sha256_finish(&ctx, hash);
// 1MB 資料：~100ms on Cortex-M4 @ 168MHz

// 硬體加速 SHA-256（使用 MCU 的 HASH 外設）
HAL_HASH_SHA256_Start(&hhash, data, len, hash, timeout);
// 1MB 資料：~10ms（快 10 倍以上）
```

### 3.2 金鑰儲存 (Key Storage)

```
┌─────────────────────────────────────────┐
│            MCU Key Storage              │
│                                         │
│  ┌──────────────────┐  安全等級最高     │
│  │  OTP / eFuse     │  ← Root Key      │
│  │  (一次性寫入)     │    (寫入後不可讀) │
│  └──────────────────┘                   │
│                                         │
│  ┌──────────────────┐  安全等級高       │
│  │  Secure Key Store│  ← Session Keys   │
│  │  (硬體保護區域)   │    (DMA 不可存取) │
│  └──────────────────┘                   │
│                                         │
│  ┌──────────────────┐  安全等級一般     │
│  │  Internal Flash  │  ← Certificates   │
│  │  (可讀可寫)       │    (公開資訊)     │
│  └──────────────────┘                   │
└─────────────────────────────────────────┘
```

**面試要點**：
- **Root of Trust Key 必須存在 OTP/eFuse 中**，不可存在 Flash（Flash 可被外部讀取）
- 金鑰一旦寫入 OTP 後，即使透過 JTAG Debug 也無法讀取（Fuse lock）
- 這是「零信任」架構的基礎：信任從不可竄改的硬體金鑰開始

### 3.3 隨機數產生 (True Random Number Generator)

```c
// ERoT 中需要 TRNG 的場景：
// 1. 產生 Session Key（SPDM 金鑰交換）
// 2. 產生 Nonce（防止 Replay Attack）
// 3. ECDSA 簽章中的 k 值（k 值若可預測 → Private Key 洩漏！）

// 使用 MCU 內建 TRNG
uint32_t random_value;
HAL_RNG_GenerateRandomNumber(&hrng, &random_value);

// ⚠️ 絕對不能用偽隨機數（PRNG）取代 TRNG 用於安全場景
// rand() / srand() 是可預測的 → 致命漏洞
```

---

## 4. 面試題與深度解析

### Q1：請解釋 Hash、MAC、Digital Signature 的差異，以及在 Secure Boot 中各自的角色

**面試官的意圖**：考察你是否只會背名詞，還是真正理解三者的安全保證差異，以及為什麼 Secure Boot 選擇 Digital Signature。

#### 及格回答 (60 分)

```
Hash 不需要金鑰，MAC 需要共享金鑰，Digital Signature 需要公私鑰對。
Secure Boot 使用 Digital Signature 來驗證韌體。
```

#### 良好回答 (80 分)

```
三者的核心差異在於安全保證的層級：
- Hash 只保證 Integrity（完整性），任何人都能計算。
- MAC 保證 Integrity + Authentication，但雙方需要預先共享金鑰。
- Digital Signature 保證 Integrity + Authentication + Non-repudiation。

在 Secure Boot 中，我們使用 Digital Signature（通常是 ECDSA）：
1. OEM 用 Private Key 對韌體 Image 簽章
2. MCU ROM 中燒入對應的 Public Key Hash
3. 開機時 ROM 用 Public Key 驗證韌體的 Signature

選擇 Digital Signature 而非 MAC 的原因：
- MAC 需要 MCU 和 OEM 共享相同的 Key → 如果 MCU 被拆解，Key 洩漏，攻擊者可以偽造韌體
- Digital Signature 只需要在 MCU 存放 Public Key → 即使被讀取也無法偽造簽章
```

#### 優秀回答 (95 分)

```
（在良好回答的基礎上補充）

但實際上，Secure Boot 中三者都有用到，角色不同：

1. Digital Signature (ECDSA P-256)：
   - 用於驗證韌體 Image 的真實性
   - Private Key 僅存在 OEM 的 HSM (Hardware Security Module) 中
   - Public Key 的 Hash 燒入 MCU 的 OTP

2. Hash (SHA-256)：
   - Boot ROM 先計算 Flash 中 Public Key 的 Hash
   - 與 OTP 中燒入的 Hash 比對 → 確認 Public Key 本身沒被替換
   - 對韌體 Image 做 Hash 後再驗簽（signature 是對 digest 做的）

3. MAC (HMAC-SHA256)：
   - 在後續的 Secure Session 中使用（如 SPDM Secured Messages）
   - 用 Session Key 保護通訊 → 比每筆訊息都做 ECDSA 快得多

這就形成了一個效能階梯：
- OTP Hash 驗證 → 最底層（微秒級）
- ECDSA 簽章驗證 → 啟動時做一次（毫秒級）
- HMAC 訊息認證 → 運行時每筆訊息都做（微秒級）

OpenBMC 對照：在 OpenBMC 中，phosphor-image-signing 使用 OpenSSL 
做 RSA-2048 驗簽。差異在於 MCU 上受限於運算能力，所以改用 ECDSA，
且驗簽邏輯不在 Linux user-space，而是在 ROM code 中——Bug 無法修補。
```

**常見陷阱**：
1. 混淆 Hash 和 MAC → Hash 不需要金鑰，MAC 需要
2. 說「Secure Boot 用 AES 加密韌體」→ Secure Boot 是**驗證**不是**加密**
3. 忘記提 Non-repudiation → Digital Signature 的獨有特性

**延伸追問**：
- 「如果 ECDSA 中的 k 值（隨機數）重複使用，會發生什麼？」→ Private Key 可透過數學推導洩漏（Sony PS3 破解事件）
- 「Post-quantum cryptography 對 ERoT 有什麼影響？」→ ECDSA 會被量子電腦破解，需要遷移到 PQC（如 CRYSTALS-Dilithium）

---

### Q2：為什麼 MCU 上優先使用 ECDSA 而不是 RSA？如果面試官問你「那為什麼不全用對稱加密？」你怎麼回答？

**面試官的意圖**：考察你對 MCU 資源限制的認知，以及密碼學選型的工程思維。

#### 及格回答 (60 分)

```
ECDSA 金鑰比 RSA 短，所以在 MCU 上比較快。
不用對稱加密是因為金鑰分發問題。
```

#### 良好回答 (80 分)

```
ECDSA vs RSA 在 MCU 上的差異：

| 指標 | ECDSA P-256 | RSA-2048 |
|------|-------------|----------|
| 金鑰長度 | 256 bits | 2048 bits |
| 同等安全性 | 128 bits | 112 bits |
| 簽章驗證速度 (Cortex-M4) | ~30ms | ~500ms |
| RAM 使用 | ~2KB | ~8KB |
| Flash 使用 (Public Key) | 64 bytes | 256 bytes |

在 MCU 上，RAM 和 Flash 都是稀缺資源。
ECDSA 用 1/4 的金鑰長度提供更高的安全性，運算速度快 10 倍以上。

**⚠️ 面試關鍵補充：Hardware vs Software 加速的數量級對比**
面試官非常看重你是否理解「純軟體」與「硬體加速」在 Boot Time 上的巨大落差。
如果沒有 Hardware Crypto Engine，純軟體（如 mbedTLS）在 Cortex-M4 跑 RSA-2048 驗證可能需要 **>1000ms**，這會造成嚴重的 Boot 延遲，甚至觸發看門狗重置 (Watchdog Reset) 導致無法開機。相對地，ECDSA P-256 若配合硬體加速 (Hardware Crypto Accelerator)，驗證時間可驟降至 **<10ms**。在多數有 Boot Time 限制的 ERoT 專案中，硬體加速通常是務實選項。

> ⚠️ 待查證：`>1000ms` 與 `<10ms` 屬示意級數值，不可直接當成規格承諾。
> 待補來源：目標平台啟動量測記錄（含金鑰長度、影像大小、是否使用 DMA/crypto engine）

不用對稱加密做簽章驗證的原因：
如果用 HMAC，MCU 必須存放 Shared Secret。
量產時每台設備要燒入不同的 Key → 產線管理複雜。
更關鍵的是：如果攻擊者拆解一台設備取得 Key，就能偽造所有設備的韌體。
非對稱驗簽流程通常只需在裝置端保存 Public Key；就機密性而言風險較低，但仍需保護完整性（避免被替換成惡意公鑰）。
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

但實際系統設計中，我們不是「二選一」，而是「混合使用」：

1. 非對稱加密（ECDSA）：用在「低頻、高安全」的場景
   - Secure Boot 簽章驗證（開機時做一次）
   - SPDM 認證（連線建立時做一次）
   - Firmware Update 驗簽（更新時做一次）

2. 對稱加密（AES-GCM）：用在「高頻、需效能」的場景
   - SPDM Secured Messages（每個封包都加密）
   - 感測器資料加密傳輸

3. 橋接機制（ECDH Key Exchange）：
   - 先用 ECDH 做金鑰交換，推導出 Session Key
   - 後續通訊改用 AES-GCM 搭配 Session Key
   - 這就是 TLS/SPDM 的標準流程

這個「非對稱協商 → 對稱通訊」的模式在 OpenBMC 中也很常見：
BMC 上的 HTTPS (nginx/lighttpd) 就是 TLS 握手用 ECDHE，
通訊用 AES-GCM。ERoT 的 SPDM 協定本質上也是同樣的架構。
```

**常見陷阱**：
1. 說「ECDSA 比 RSA 安全」→ 不是更安全，是在同等安全性下更高效
2. 忽略 ECC 的專利問題已過期 → 這曾是 RSA 比較普及的原因之一
3. 不知道 MCU 上的具體效能數據 → 至少要能說出數量級差異

**延伸追問**：
- 「ECDSA 簽章驗證和簽章產生哪個比較快？」→ 在 ECC 中兩者速度接近；在 RSA 中驗證（Small Public Exponent）遠快於簽章
- 「MCU 沒有硬體加速器時怎麼辦？」→ 使用 mbedTLS 或 wolfSSL 的純軟體實作，但要注意 Side-channel 防護

---

> **下一篇**：[02-secure-boot.md](02-secure-boot.md) — Secure Boot 與 Chain of Trust

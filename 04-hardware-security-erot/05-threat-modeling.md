# 威脅建模 — Threat Modeling & Attack Surface Analysis

> 面試官可能會給你一個系統架構圖，要求你「找出潛在的攻擊面」。
> 這不是背答案的考題，而是考察你的**安全思維方式**。
> STRIDE 模型和 Attack Surface 分析是結構化回答的利器。

---


## 零基礎入口

### 先備知識
資產/攻擊面/信任邊界基本概念。

### 白話版
Threat modeling 是先畫地圖再談防禦，避免「看到漏洞才補」。

### OpenBMC 對照
OpenBMC 可用 STRIDE 分析 DBus API、update channel、host-BMC 通道風險。

### 最小練習
挑一個元件做最小 STRIDE 表（每類至少 1 個威脅與緩解）。

### 常見卡點
把威脅列表當 checklist，沒連到實際架構與資產價值。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. STRIDE 威脅模型

### 1.1 六大威脅類型

| 威脅 | 全名 | 意義 | ERoT 相關範例 |
|------|------|------|-------------|
| **S** | Spoofing | 冒充身分 | 偽造 SPDM Certificate、冒充 BMC 發指令 |
| **T** | Tampering | 竄改資料 | 竄改 SPI Flash 中的韌體、修改 MCTP 封包 |
| **R** | Repudiation | 否認行為 | 否認曾送出惡意韌體更新指令 |
| **I** | Information Disclosure | 資訊洩漏 | 透過 Side-channel 洩漏金鑰、Debug port 洩漏機密 |
| **D** | Denial of Service | 阻斷服務 | 洪水攻擊 I3C Bus、耗盡 RTOS Task 記憶體 |
| **E** | Elevation of Privilege | 提權 | Buffer overflow 取得 ERoT 控制權、從 App 跳到 Bootloader |

### 1.2 STRIDE 應用範例：ERoT 系統

```
以 ERoT 的 SPDM 認證介面為例，逐一分析：

┌─────────────────────────────────────────┐
│             BMC ←── MCTP/I3C ──→ ERoT   │
│                                         │
│  S: 攻擊者冒充 BMC 對 ERoT 發送         │
│     惡意的 FW Update 指令               │
│     對策：SPDM Mutual Authentication    │
│                                         │
│  T: 攻擊者在 I3C Bus 上攔截並           │
│     篡改 SPDM 封包內容                  │
│     對策：SPDM Secured Messages (加密)  │
│                                         │
│  R: 韌體更新後出問題，無法追溯          │
│     是誰下達了更新指令                  │
│     對策：Security Event Log + 簽章     │
│                                         │
│  I: 透過分析 I3C Bus 時序              │
│     推測 ERoT 內部處理邏輯             │
│     對策：恆定時間運算、Bus 加密       │
│                                         │
│  D: 大量無效 SPDM 請求佔滿 ERoT       │
│     的處理能力                          │
│     對策：Rate Limiting、優先級排程     │
│                                         │
│  E: SPDM 解析器的 Buffer Overflow      │
│     讓攻擊者執行任意程式碼             │
│     對策：Input Validation、MISRA C    │
│           Stack Canary、MPU            │
└─────────────────────────────────────────┘
```

---

## 2. Attack Surface Analysis（攻擊面分析）

### 2.1 ERoT 的攻擊面

```
┌───────────────────────────────────────────────────────┐
│                ERoT Attack Surface                     │
│                                                       │
│  ┌─────────────────┐                                 │
│  │ 物理攻擊面      │                                 │
│  │  - JTAG/SWD port│ ← 出貨前必須永久禁用           │
│  │  - SPI Flash    │ ← 可被探針直接讀取              │
│  │  - Side-channel │ ← 電磁/功耗分析                 │
│  │  - Fault inject │ ← 電壓/時脈毛刺                 │
│  │  - Decapping    │ ← 晶片開蓋讀取內部線路          │
│  └─────────────────┘                                 │
│                                                       │
│  ┌─────────────────┐                                 │
│  │ 通訊攻擊面      │                                 │
│  │  - I3C Bus      │ ← MCTP 封包注入/竄改            │
│  │  - SPI Bus      │ ← Flash 內容竄改/重播           │
│  │  - I2C Bus      │ ← 感測器資料偽造                │
│  │  - UART Debug   │ ← 資訊洩漏                      │
│  └─────────────────┘                                 │
│                                                       │
│  ┌─────────────────┐                                 │
│  │ 軟體攻擊面      │                                 │
│  │  - SPDM Parser  │ ← 惡意封包造成 Buffer Overflow  │
│  │  - PLDM Parser  │ ← 惡意 FW Update 封包           │
│  │  - MCTP Handler │ ← 碎片重組漏洞                   │
│  │  - Crypto Engine│ ← Side-channel + Fault injection│
│  │  - RTOS Kernel  │ ← Task 溢出、優先級反轉         │
│  └─────────────────┘                                 │
│                                                       │
│  ┌─────────────────┐                                 │
│  │ 供應鏈攻擊面    │                                 │
│  │  - 偽造晶片      │ ← 非原廠 ERoT 晶片             │
│  │  - 預裝後門      │ ← 出廠前植入惡意韌體            │
│  │  - 中間人替換    │ ← 運輸途中替換元件              │
│  └─────────────────┘                                 │
└───────────────────────────────────────────────────────┘
```

### 2.2 風險評估矩陣

| 攻擊向量 | 可能性 | 影響 | 風險等級 | 優先對策 |
|---------|--------|------|---------|---------|
| SPDM 封包 Buffer Overflow | 中 | 極高（RCE） | **Critical** | Input Validation + MPU |
| SPI Flash 直接讀取 | 低（需物理接觸）| 高（金鑰洩漏）| **High** | 金鑰不存 Flash，用 OTP |
| I3C Bus 封包注入 | 中 | 高（偽造指令）| **High** | SPDM 加密 Session |
| Power Analysis Side-channel | 低（需設備）| 極高（金鑰推算）| **High** | 恆定時間演算法 |
| JTAG Debug 存取 | 極低（需禁用）| 極高（完全控制）| **Medium** | 出貨前 Fuse lock |
| RTOS DoS（記憶體耗盡） | 中 | 中（暫時不可用）| **Medium** | 靜態記憶體分配 |
| 供應鏈偽造 | 低 | 極高 | **Medium** | DICE Attestation |

---

## 3. Side-Channel Attacks（旁道攻擊）

### 3.1 常見旁道攻擊類型

| 攻擊類型 | 原理 | 對 ERoT 的威脅 |
|---------|------|---------------|
| **Timing Attack** | 不同輸入導致不同執行時間 | 密碼比對、簽章驗證的早期退出 |
| **Power Analysis (SPA/DPA)** | 不同運算消耗不同電力 | 推導 AES/ECC 金鑰 |
| **Electromagnetic (EM) Analysis** | 晶片發出的電磁輻射 | 類似 Power Analysis |
| **Fault Injection** | 電壓毛刺、時脈毛刺 | 跳過簽章驗證步驟 |

### 3.2 Timing Attack 防護（面試高頻）

```c
// ❌ 不安全的比對：Early Exit（提前退出）
bool insecure_compare(const uint8_t *a, const uint8_t *b, size_t len) {
    for (size_t i = 0; i < len; i++) {
        if (a[i] != b[i]) {
            return false;  // ← 第一個不同的 byte 就退出
            // 攻擊者可以逐 byte 猜測：
            // 如果第 1 byte 猜對 → 回應時間稍長（多比了一個 byte）
            // 最終：O(256 * N) 次嘗試即可猜出完整的值
        }
    }
    return true;
}

// ✅ 安全的比對：Constant-time（恆定時間）
bool secure_compare(const uint8_t *a, const uint8_t *b, size_t len) {
    volatile uint8_t result = 0;
    for (size_t i = 0; i < len; i++) {
        result |= a[i] ^ b[i];  // 每個 byte 都比，不提前退出
    }
    return result == 0;
    // 無論哪個 byte 不同，執行時間都一樣
    // 攻擊者無法從時序推斷任何資訊
}
```

> **面試要點**：面試官問「如何比對兩個 Hash 值」時，如果你直接用 `memcmp`，
> 會被追問「memcmp 是 constant-time 嗎？」→ 答案是**否**（標準 C 的 memcmp 不保證 constant-time）。

### 3.3 Fault Injection 防護

```c
// Fault Injection 攻擊：電壓毛刺跳過驗證

// ❌ 容易被 Glitch 攻擊的寫法
void boot_verify(void) {
    if (verify_signature(image)) {  // ← 如果此處被 Glitch，條件可能被跳過
        jump_to_image();
    } else {
        halt();
    }
}

// ✅ 防禦 Glitch 的寫法：Double-check
void boot_verify(void) {
    int result1 = verify_signature(image);
    // ... 一些其他操作 ...
    int result2 = verify_signature(image);  // 再驗一次

    if (result1 == VERIFY_OK && result2 == VERIFY_OK) {
        // 兩次都通過才跳轉
        if (result1 == result2) {
            jump_to_image();
        }
    }
    // 任何不一致 → 安全停止
    secure_halt();  // 不可返回
}

// 更進階的防護：
// - 使用 Flow Integrity Counter（每個檢查點遞增一個計數器）
// - 在跳轉前驗證計數器值是否符合預期
// - 使用 Hardware Tamper Detection（偵測異常電壓/時脈）
```

---

## 4. Secure Debug（安全除錯）

### 4.1 Debug Port 的安全挑戰

```
JTAG/SWD Debug Port 是最強大的攻擊面：
  - 可以讀取所有記憶體（包含金鑰）
  - 可以暫停 CPU、單步執行
  - 可以修改暫存器和記憶體
  - 可以跳過 Secure Boot

因此，量產設備必須禁用 Debug Port。

但完全禁用帶來的問題：
  - 售後品管問題 (RMA) → 無法診斷
  - 開發階段需要 Debug → 不能一開始就鎖死
```

### 4.2 Secure Debug 架構

```
  ┌────────────────────────────────────────────────┐
  │         Secure Debug 分級機制                   │
  │                                                │
  │  Level 0: 完全開放（開發板，未啟用 Secure Boot）│
  │     ↓  燒入 Secure Boot Key + Fuse             │
  │  Level 1: 認證除錯（需要 Debug Certificate）   │
  │     ↓  OEM 決定鎖定                            │
  │  Level 2: 僅限安全日誌（No JTAG，可讀 Log）    │
  │     ↓  永久鎖定                                │
  │  Level 3: 完全鎖死（不可逆，量產出貨）         │
  └────────────────────────────────────────────────┘

Level 1 的認證除錯流程：
  1. 工程師向安全伺服器申請 Debug Certificate
  2. 安全伺服器驗證工程師身分 + 設備 Serial Number
  3. 簽發限時、限設備的 Debug Certificate
  4. 工程師將 Certificate 透過 JTAG 送入 ERoT
  5. ERoT 驗證 Certificate → 暫時解鎖 Debug Port
  6. Certificate 過期後，Debug 自動鎖定
```

---

## 5. 面試題與深度解析

### Q1：給你一個 ERoT 系統架構圖，請用 STRIDE 模型分析潛在威脅

**面試官的意圖**：考察你的系統性安全分析能力，以及是否能將方法論應用到具體場景。此題沒有標準答案，面試官看的是你的思考過程。

#### 及格回答 (60 分)

```
（只列舉 2-3 個威脅，缺乏系統性）
可能有 Buffer Overflow，也可能有人竄改 Flash。要做好 Input Validation。
```

#### 良好回答 (80 分)

```
我會按照 STRIDE 六個維度逐一分析每個介面：

以 ERoT ↔ BMC 的 I3C/MCTP 介面為例：

S (Spoofing): 攻擊者冒充 BMC 發送指令
  → 對策：SPDM Mutual Authentication
T (Tampering): I3C Bus 上的資料被竄改
  → 對策：SPDM Secured Messages (AES-GCM)
R (Repudiation): 韌體更新操作缺乏稽核記錄
  → 對策：所有安全操作寫入 Append-only Log
I (Info Disclosure): SPDM 回應中不小心洩漏內部狀態
  → 對策：最小化回應資訊、錯誤訊息不包含內部細節
D (DoS): 大量 MCTP 封包佔滿 ERoT 的 Rx Buffer
  → 對策：Rate Limiting、Task 優先級管理
E (Elevation of Privilege): MCTP 碎片重組的 Buffer Overflow
  → 對策：定義最大封包大小、MPU 保護 Stack
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上加入以下分析維度）

除了介面分析，我還會按照攻擊者能力分層：

1. 純網路攻擊者（Remote）：
   - 主要攻擊面常見於 BMC → MCTP → ERoT 路徑（仍需評估供應鏈與實體側通道）。
   - 最大威脅：SPDM/PLDM 解析器的 Buffer Overflow
   - 防禦重點：Input Validation、Fuzzing 測試

2. 有物理接觸的攻擊者（Local Physical）：
   - 可以探測 I3C/SPI Bus、使用邏輯分析儀
   - 最大威脅：Timing/Power Side-channel → 推導金鑰
   - 防禦重點：Constant-time 演算法、Hardware Crypto

3. 高級持續性威脅（APT / Nation-state）：
   - 有能力做 Decapping、FIB (Focused Ion Beam)
   - 最大威脅：直接讀取 OTP / eFuse 中的 Key
   - 防禦重點：Active Shield、Tamper Detection（超出軟體範圍）

4. 供應鏈攻擊者：
   - 在製造或運輸過程中植入後門
   - 最大威脅：被替換為含有後門的 ERoT
   - 防禦重點：DICE Attestation、Golden Measurement

工程權衡：
- 防禦 Level 1-2 是 ERoT 韌體工程師通常要負責的
- Level 3 主要由 IC 設計團隊負責
- Level 4 需要整個供應鏈的安全管理

每個威脅都需要評估「可能性 × 影響」來決定優先級。
```

**常見陷阱**：
1. 只提軟體漏洞，忽略物理攻擊面 → 對硬體安全產品來說物理攻擊很重要
2. 不會用結構化的方法，只是想到什麼說什麼 → STRIDE 就是為了結構化分析
3. 提的對策太空泛（「做好安全就好」）→ 必須說明具體的技術措施

---

### Q2：什麼是 Constant-time 演算法？為什麼在安全MCU 上很重要？請舉例說明

**面試官的意圖**：考察你對 Side-channel 防護的實務理解，尤其是寫出安全程式碼的能力。

#### 及格回答 (60 分)

```
Constant-time 是指不管輸入是什麼，執行時間都一樣。
這可以防止 Timing Attack。
比較兩個字串時不要提前退出。
```

#### 良好回答 (80 分)

```
Constant-time 表示演算法的執行時間不依賴於秘密資料的值。

為什麼重要：
  在 MCU 上，攻擊者可以精確測量操作的時間（精度到奈秒級）。
  如果 ECDSA 簽章驗證的時間會因為 Private Key 的 bit 值不同而改變，
  攻擊者就能透過統計分析推導出 Key。

三個必須是 Constant-time 的場景：
1. Hash/MAC 比對 → 用 XOR 累加而不是 early-exit
2. 密碼學運算（AES/ECC）→ 使用 Montgomery Ladder 等技術
3. 條件分支避免 → 將 if/else 改為 bitwise 操作

示例：
  // 安全的條件選擇（不使用 if）
  // 如果 condition=1，選 a；否則選 b
  uint32_t secure_select(uint32_t condition, uint32_t a, uint32_t b) {
      uint32_t mask = -(int32_t)condition;  // 全 1 或全 0
      return (a & mask) | (b & ~mask);
  }
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

實務上的困難：
1. 編譯器優化可能破壞 constant-time 保證
   → GCC -O2 可能將你精心設計的 constant-time loop 最佳化為 early-exit
   → 解法：使用 volatile、Memory Barrier、或專門的 CT 函式庫（如 libsodium）

2. CPU 快取也是時序洩漏的來源
   → Table Lookup（查表）操作：不同 index 可能命中不同 cache line
   → AES T-table 實作就有這個問題
   → 解法：使用 AES-NI（x86）或 Hardware AES（MCU）

3. Branch Prediction 也可能洩漏
   → 在 Cortex-M4 上比較不嚴重（pipeline 較短），
      但 Cortex-M7+ 有更進階的預測器

OpenBMC 對照：
  在 Linux User-space 中，這些攻擊比較難利用（因為 OS Noise）。
  在 MCU 裸機/RTOS 上，執行環境更可預測 → Side-channel 反而更容易利用。
  這是從 BMC 軟體轉到 MCU 安全韌體時需要特別注意的思維轉變。
```

**延伸追問**：
- 「`memcmp` 是 constant-time 嗎？」→ C 標準不保證，大部分實作不是。安全場景必須用自己的 constant-time 比對函式
- 「如何測試一段程式碼是否真的是 constant-time？」→ 用 Timing Leakage Detection 工具（如 ctgrind / Dudect），或在靜態分析中標註 `__attribute__((secret))` 

---

> **下一篇**：[QA-notes.md](QA-notes.md) — 綜合面試題庫

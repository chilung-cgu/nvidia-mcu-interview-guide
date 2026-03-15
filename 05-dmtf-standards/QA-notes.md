# Module 05：綜合面試題 — DMTF 協定整合與系統設計

> 以下題目整合 MCTP、PLDM、SPDM 三個協定，
> 模擬面試官在系統層級考察你對協定棧整體運作的理解。
> 這些題目通常需要你畫出封包結構或時序圖。

---


## 零基礎入口

### 先備知識
先讀完 MCTP/PLDM/SPDM 三篇並能講分層。

### 白話版
QA 著重在跨協定整合：同一故障要能判斷是傳輸問題還是語意/安全問題。

### OpenBMC 對照
對照 OpenBMC 實戰：先從 MCTP link 健康，再看 PLDM 命令，再看 SPDM 信任。

### 最小練習
模擬「裝置回應 timeout」題，分三層提出排查順序。

### 常見卡點
只會背標準名詞，缺少分層除錯步驟。

## Q1：請畫出一個完整的「BMC 透過 ERoT 更新 GPU 韌體」的訊息交換流程，包含所有協定層

**面試官的意圖**：考察你能否將 MCTP + SPDM + PLDM 三個協定串聯成一個完整的端到端流程。這是 ERoT 工程師的 Big Picture 問題。

### 及格回答 (60 分)

```
BMC 先用 SPDM 做認證，然後用 PLDM 傳韌體，都走 MCTP 傳輸。
```

### 良好回答 (80 分)

```
完整流程分為四個階段：

階段 1: MCTP Discovery
  BMC → ERoT: Set Endpoint ID (EID=0x10)
  BMC → ERoT: Get Message Type Support
  → 確認 ERoT 支援 SPDM (0x05) 和 PLDM (0x01)

階段 2: SPDM Authentication + Session
  BMC → ERoT: GET_VERSION → VERSION
  BMC → ERoT: GET_CAPABILITIES → CAPABILITIES
  BMC → ERoT: NEGOTIATE_ALGORITHMS → ALGORITHMS
  BMC → ERoT: GET_CERTIFICATE → CERTIFICATE (DICE Certificate Chain)
  BMC → ERoT: CHALLENGE → CHALLENGE_AUTH
  → BMC 確認 ERoT 身分
  BMC → ERoT: KEY_EXCHANGE → KEY_EXCHANGE_RSP
  BMC → ERoT: FINISH → FINISH_RSP
  → Secure Session 建立（AES-GCM-256）

階段 3: PLDM FW Update（在 SPDM Secured Session 中）
  所有 PLDM 訊息都用 SPDM Secured Message 封裝
  BMC → ERoT: RequestUpdate → ACK
  BMC → ERoT: PassComponentTable → ACK
  BMC → ERoT: UpdateComponent → ACK
  ERoT → BMC: RequestFirmwareData (拉取資料) × N 次
  ERoT → BMC: TransferComplete
  ERoT → BMC: VerifyComplete (ECDSA 驗簽通過)
  ERoT → BMC: ApplyComplete (寫入 Active + 重啟 GPU)

階段 4: Attestation 確認
  BMC → ERoT: GET_MEASUREMENTS → MEASUREMENTS
  → BMC 確認新韌體的 Measurement 與 Golden DB 匹配
```

### 優秀回答 (95 分)

```
（在良好回答基礎上補充封包嵌套結構和安全細節）

封包嵌套關係（以階段 3 中的 RequestFirmwareData 為例）：

┌─────────────────────────────────────────────────┐
│ I3C Private Write                                │
│ ┌───────────────────────────────────────────┐   │
│ │ MCTP Header                                │   │
│ │ [Dest=0x08(BMC)] [Src=0x10(ERoT)]         │   │
│ │ [SOM=1, EOM=1, Seq=0]                     │   │
│ │ ┌───────────────────────────────────────┐ │   │
│ │ │ MsgType = 0x05 (SPDM)                │ │   │
│ │ │ ┌─────────────────────────────────┐  │ │   │
│ │ │ │ SPDM Secured Message            │  │ │   │
│ │ │ │ [Session ID]                     │  │ │   │
│ │ │ │ [Seq #]                          │  │ │   │
│ │ │ │ ┌────────────────────────────┐  │  │ │   │
│ │ │ │ │ Encrypted PLDM Payload    │  │  │ │   │
│ │ │ │ │ [Type=5, Cmd=0x14         │  │  │ │   │
│ │ │ │ │  (RequestFirmwareData)]   │  │  │ │   │
│ │ │ │ │ [Offset, Length]          │  │  │ │   │
│ │ │ │ └────────────────────────────┘  │  │ │   │
│ │ │ │ [AES-GCM Tag (16B)]            │  │ │   │
│ │ │ └─────────────────────────────────┘  │ │   │
│ │ └───────────────────────────────────────┘ │   │
│ └───────────────────────────────────────────┘   │
└─────────────────────────────────────────────────┘

安全設計的五個面向：
1. MCTP 層：EID 確保訊息送到正確的 Endpoint
2. SPDM 層：Session ID 確保訊息在正確的加密 Session 中
3. SPDM 層：Sequence Number 防止 Replay Attack
4. SPDM 層：AES-GCM 加密防止 竊聽 + 竄改
5. PLDM 層：FW Image 的 ECDSA Signature 防止惡意韌體

→ 多層防禦（Defense in Depth）：即使一層被突破，其他層仍有保護

OpenBMC 對照：
  在 OpenBMC 上，PLDM FW Update 通常不走 SPDM Secured Session
  （BMC 跟 Host 的通訊走 PCIe 或 Internal Bus，安全性較高）。
  但 BMC ↔ ERoT 走外部 I3C Bus → 容易被物理探測 → 必須加密。
  這是「相同的 PLDM 邏輯，不同的安全包裝」。
```

**常見陷阱**：
1. 忘記 PLDM FW Update 在 SPDM Session 中 → 不加密就做 FW Update 是安全隱患
2. 不知道 RequestFirmwareData 是 FD→UA（反向的）→ 很多人以為是 UA 推送
3. 忘記最後的 Attestation 確認步驟 → 沒有驗證新韌體 = 只做了一半

---

## Q2：一個 SPDM 封包從 BMC 發出到 ERoT 處理完畢，經歷的每一層是什麼？

**面試官的意圖**：考察你對協定棧的分層理解——不只是知道每個協定，還要知道它們怎麼嵌套。

### 及格回答 (60 分)

```
BMC 組 SPDM 訊息 → 放進 MCTP 封包 → 透過 I3C 傳送 → ERoT 收到後解析。
```

### 良好回答 (80 分)

```
發送端 (BMC)：
  1. SPDM 層：產生 SPDM 訊息（如 CHALLENGE）
  2. MCTP 層：加上 MCTP Header（EID、SOM/EOM）
     如果超過 MTU → 碎片化成多個 Fragment
  3. I3C Binding 層：包裝成 I3C Private Write 封包
  4. I3C 物理層：在 I3C Bus 上傳輸

接收端 (ERoT)：
  5. I3C 物理層：I3C Target 硬體接收資料 → 觸發 IRQ
  6. I3C ISR：讀取 Rx FIFO → 存入 SRAM Buffer → 通知 MCTP Task
  7. MCTP 層：碎片重組 → 組裝完整訊息 → 根據 MsgType 分派
  8. SPDM 層（MsgType=0x05）：解析 SPDM 命令 → 執行對應邏輯
  9. 如果需要 Crypto 運算 → 呼叫 Hardware Crypto Engine
  10. 組裝 SPDM Response → 反向通過每一層送回
```

### 優秀回答 (95 分)

```
（在良好回答基礎上加入 RTOS 上下文和中斷處理細節）

ERoT 端的 RTOS 層級分析：

┌──────────────────────────────────────────────────┐
│ I3C Hardware IRQ Handler (ISR Context)            │
│  → 最小化處理：讀 FIFO → DMA 到 Buffer           │
│  → xSemaphoreGiveFromISR(mctp_rx_sem)            │
│  → 不做任何解析（ISR 原則：快進快出）             │
├──────────────────────────────────────────────────┤
│ MCTP Rx Task (Task Context, Priority=3)           │
│  → xSemaphoreTake(mctp_rx_sem)                   │
│  → 解析 MCTP Header                              │
│  → Fragment Reassembly                            │
│  → 安全檢查：Buffer 邊界、Seq 驗證、Timeout      │
│  → 完整訊息 → xQueueSend(dispatch_queue)         │
├──────────────────────────────────────────────────┤
│ Message Dispatcher (可以是同一個 Task)             │
│  → 根據 Message Type 分派：                       │
│    0x00 → MCTP Control Handler                   │
│    0x01 → PLDM Handler                           │
│    0x05 → SPDM Handler                           │
│    其他 → Drop + Log                             │
├──────────────────────────────────────────────────┤
│ SPDM Handler (Task Context, Priority=2)           │
│  → 解析 SPDM Header (Version, RequestCode)       │
│  → 狀態機驅動：                                   │
│    - 未認證狀態：只接受 Negotiation 命令           │
│    - 認證中：接受 Auth 命令                       │
│    - Session 建立後：接受 Secured Messages        │
│  → Crypto 運算：直接呼叫 mbedTLS API             │
│    或透過 HAL 呼叫 Hardware Crypto                │
│  → 組裝 Response → MCTP 層 → I3C Tx              │
└──────────────────────────────────────────────────┘

關鍵設計決策：
- ISR 與 Task 的分界：ISR 只做資料搬移，所有解析在 Task 中
  → 減少中斷延遲、避免 ISR 中做慢操作
- 為什麼 MCTP 比 SPDM 優先級高？
  → MCTP 負責收資料，如果不及時收 → I3C FIFO 溢出 → 丟資料
  → SPDM 的處理可以稍微延後（有 Queue 緩衝）
```

---

## Q3：如果有人攻擊 ERoT 的 MCTP/SPDM 介面，你會怎麼做 Threat Analysis？

**面試官的意圖**：結合 Module 04（Threat Modeling）和 Module 05（協定知識），考察跨領域分析能力。

### 及格回答 (60 分)

```
用 STRIDE 模型分析每種攻擊，然後做對應的防護。
```

### 良好回答 (80 分)

```
用 STRIDE 分析 ERoT 的 MCTP/SPDM 介面：

S (Spoofing)：
  攻擊方式：偽造 MCTP Source EID，冒充 BMC 發送命令
  對策：SPDM Mutual Authentication → ERoT 驗證 BMC 的 Certificate

T (Tampering)：
  攻擊方式：在 I3C Bus 上用探針修改封包內容
  對策：SPDM Secured Message → AES-GCM 加密 + MAC 驗證

R (Repudiation)：
  攻擊方式：BMC 操作者否認曾發送 FW Update 命令
  對策：Security Event Log 記錄所有安全操作 + HMAC Chain

I (Info Disclosure)：
  攻擊方式 1：竊聽 I3C Bus 取得 Measurement 值
  攻擊方式 2：SPDM Error Response 洩漏內部狀態
  對策：Secured Session 加密、Error Message 最小化

D (DoS)：
  攻擊方式 1：發送大量無效 MCTP Fragment → 耗盡 Reassembly Buffer
  攻擊方式 2：不停發送 GET_VERSION → SPDM Task 無法處理正常請求
  對策：Rate Limiting、Fragment 逾時、Source EID 過濾

E (Elevation of Privilege)：
  攻擊方式：MCTP 碎片重組的 Buffer Overflow → RCE
  對策：嚴格的 Buffer 邊界檢查、MPU 保護、Stack Canary
```

### 優秀回答 (95 分)

```
（在良好回答基礎上加入攻擊者分層和量化風險評估）

按攻擊者能力分層：

Level 1 — 網路攻擊者（透過 BMC 作為跳板）：
  前提：攻擊者已取得 BMC 的 Shell（例如 BMC 的 Web Server 有漏洞）
  可以做：發送任意 MCTP 封包給 ERoT
  最大威脅：SPDM/PLDM Parser 的 Buffer Overflow
  防禦優先級：★★★★★（最高）

Level 2 — 物理攻擊者（有主機板接觸權限）：
  可以做：I3C Bus 上安裝探針、邏輯分析儀
  最大威脅：竊聽未加密通訊、Side-channel 分析
  防禦優先級：★★★★（高）

Level 3 — 供應鏈攻擊者：
  可以做：替換 ERoT 晶片或修改 Flash 內容
  最大威脅：植入後門
  防禦優先級：★★★（中）→ 由 DICE Attestation 偵測

量化風險評估：

| 攻擊向量 | 可能性 | 影響 | CVSS 類比 | 優先修復 |
|---------|-------|------|----------|---------|
| MCTP Reassembly BOF | 中 | Critical | 9.8 | 立即 |
| SPDM State Machine bypass | 低 | Critical | 8.1 | 高 |
| I3C Bus 竊聽 | 低 | High | 6.5 | 中 |
| DoS via Fragment Flood | 中 | Medium | 5.3 | 中 |
| EID Spoofing | 低 | Medium | 4.3 | 低 |

測試策略：
1. Fuzzing：用 AFL/libFuzzer 對 MCTP/SPDM Parser 做模糊測試
2. Protocol Conformance：DMTF SPDM Test Suite
3. Penetration Testing：由安全團隊對 I3C Bus 做實際攻擊測試
4. Static Analysis：MISRA C + Coverity 掃描所有 Parser 程式碼
```

---

## Q4：PLDM FW Update 過程中突然斷電，ERoT 要如何處理？

**面試官的意圖**：考察你對韌體更新可靠性的理解。這是實際產品開發中最常遇到的邊界情況。

### 及格回答 (60 分)

```
用 A/B Image 方案，斷電後就從另一個 Slot 啟動。
```

### 良好回答 (80 分)

```
根據斷電發生在哪個階段，處理策略不同：

1. DOWNLOAD 階段斷電（資料到一半）：
   → Staging Area 中有不完整的資料
   → 重啟後：ERoT Secure Boot 正常啟動（Active Slot 未受影響）
   → FD 回到 IDLE 狀態 → BMC 重新開始 RequestUpdate
   → Staging Area 的不完整資料被新更新覆蓋

2. VERIFY 階段斷電：
   → 同 DOWNLOAD — Active Slot 未受影響
   → 重啟後正常運作，BMC 重新發起更新

3. APPLY 階段斷電（最危險！）：
   → 正在從 Staging 複製到 Active → Active 可能是半寫入狀態
   → 解法：A/B Image Scheme
     a) 不覆寫 Active Slot，而是寫入「另一個 Slot」
     b) 寫入完成後，原子性地更新 Boot Flag 指向新 Slot
     c) 如果在步驟 a) 中斷電 → Boot Flag 仍指向舊 Slot → 安全啟動
     d) 如果在步驟 b) 中斷電 → Boot Flag 可能不一致
        → Bootloader 檢查兩個 Slot：先驗簽 Flag 指向的 Slot，
          失敗就嘗試另一個

4. OTP Counter 更新階段斷電：
   → 最壞情況：OTP 已燒了一半的 bit
   → OTP 的電氣特性決定：已開始燒的 bit 可能處於不確定狀態
   → 對策：設計 OTP Counter 格式為容錯格式
     （例如 Thermometer Coding：每個版本燒 N 個 bit，部分燒毀仍可辨識。或者使用 Multiple Checkpoint 策略（例如寫入兩份相同的欄位加上 Magic Number），提高在硬體掉電瞬間保留至少一份可驗證標記的機率，降低不可逆毀損風險。）
```

### 優秀回答 (95 分)

```
（在良好回答基礎上加入 Flash 操作原子性設計）

5. Flash 寫入的原子性保證：

   NOR Flash 的特性：
   - 擦除是按 Sector（4KB/64KB）
   - 寫入是按 Page（256 bytes）
   - 多數 NOR Flash 擦除後 bit 為 1，寫入通常是 1→0（仍需以器件規格為準）。

> 註：Flash 的 page size、program/erase 粒度與掉電行為都是器件相依；更新設計前務必以目標 Flash datasheet/勘誤為準，並把「最後一步 commit」設計成最小原子寫入單位。

   原子性策略：
   a) Metadata First：
      - 先寫入新 Image 到 Slot B
      - 全部寫完 → 計算 Hash 驗證完整性
      - 最後更新 Boot Metadata（一個 256-byte Page Write）
      - 如果 Metadata 寫入中斷電 → Bootloader 發現 Metadata CRC 錯誤
        → 使用舊的 Metadata → 啟動 Slot A

   b) Commit Marker：
      - 在 Image 最後寫入一個 Magic Number（"DONE"）
      - Bootloader 檢查 Magic → 沒有 Magic = 不完整 → 忽略

6. 與 OpenBMC 的對比：
   OpenBMC 的 BMC Flash 更新也面臨類似問題：
   - phosphor-software-manager 使用 UBI Volume/Static Layout
   - 更新失敗 → 回到 Alternate Image
   - 但 BMC 有更大的 Flash（比如 64MB）和更複雜的 Filesystem
   - ERoT 的 Flash 只有 1-8MB，沒有 Filesystem，直接管理 Sector
   - ERoT 的原子性設計更底層、更手動、更需要細心
```

**常見陷阱**：
1. 只考慮正常流程不考慮斷電 → ERoT 產品的可靠性要求極高
2. 說「APPLY 時直接覆蓋 Active Image」→ 這是最差的設計，任何中斷都可能磚機
3. 不知道 OTP 斷電問題 → OTP 是單次寫入的，斷電可能導致部分燒入

---

## Q5：SPDM 和 PLDM 在 OpenBMC 上的現有實作有哪些？你在從 BMC 端轉到 ERoT 端時，需要做什麼心態調整？

**面試官的意圖**：直接評估你的 OpenBMC 背景和轉型策略。

### 標準答案

```
OpenBMC 上的現有實作：

MCTP：
  - libmctp：MCTP 封包編解碼和傳輸（C 語言，可 port 到 MCU）
  - mctpd：使用者空間的 MCTP Daemon，管理 EID
  - Linux Kernel MCTP Stack（5.15+）：AF_MCTP socket
  - MCTP Binding：mctp-i2c kernel driver、mctp-pcie

PLDM：
  - libpldm：PLDM 訊息編解碼（純 C，理論上可 port）
  - pldmd / phosphor-pldm：PLDM Daemon
    包含 Type 2 (Monitoring)、Type 5 (FW Update) 的完整實作
  - 角色：BMC 作為 PLDM Requester

SPDM：
  - 目前 OpenBMC 社群正在整合 libspdm（DMTF 的參考實作）
  - libspdm 是 C 語言，可以同時 port 到 BMC 和 MCU
  - 角色：BMC 作為 SPDM Requester

心態調整：

1. 從 Requester 到 Responder：
   OpenBMC 上你「發起」請求 → ERoT 上你「等待並回應」
   看起來更被動，但安全邏輯更複雜（你是信任根，有權拒絕）

2. 從 User-space 到 Bare-metal：
   OpenBMC 上你有 library、有 OS、有 Debug 工具
   ERoT 上你直接面對暫存器、中斷、有限的 RAM
   但核心封包格式與狀態機通常相近 → 協定知識多半可遷移。

3. 從「功能先行」到「安全先行」：
   OpenBMC 上 PLDM 的首要目標是「功能正確」
   ERoT 上同樣的 PLDM 實作，首要目標是「安全」
   → Every input is untrusted
   → Every buffer has a bound
   → Every error path is tested

4. 最大的優勢：
   你理解 BMC 端怎麼「使用」這些協定 →
   當你開發 ERoT 端的 Responder 時，
   你能預判 BMC 會發什麼、期望什麼回應、在什麼情況下重試 →
   這是純 MCU 工程師不具備的系統視角。
```

---

## 面試準備 Checklist

- [ ] 能畫出 MCTP Transport Header 的欄位結構（4 bytes）
- [ ] 能解釋 MCTP 碎片重組的機制（SOM/EOM/Seq）以及相關安全風險
- [ ] 能說出 MCTP Message Type 的常見值（0x00 Control、0x01 PLDM、0x05 SPDM）
- [ ] 能描述 PLDM FW Update 的完整狀態機（6 個狀態）
- [ ] 能解釋 Pull Model（FD 用 RequestFirmwareData 拉取）的設計意圖
- [ ] 能區分 PLDM Type 0/2/5 在 ERoT 中的角色
- [ ] 能描述 SPDM 三階段流程（Negotiation → Authentication → Session）
- [ ] 能說出 SPDM 和 TLS 的至少 3 個差異
- [ ] 能解釋為什麼 SPDM 的 Nonce 對防止 Replay Attack 至關重要
- [ ] 能畫出一個完整的「認證 → 加密 → 韌體更新」端到端流程（Q1）
- [ ] 能描述 SPDM Secured Message 的封包格式（Session ID + Seq + Encrypted + Tag）
- [ ] 能用 STRIDE 分析 MCTP/SPDM 介面的攻擊面（Q3）

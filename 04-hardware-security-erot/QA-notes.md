# Module 04：綜合面試題 — ERoT 系統設計與跨主題整合

> 以下題目整合密碼學、Secure Boot、Device Attestation、PFR、Threat Modeling 五大主題，
> 模擬面試官在系統設計層級的提問。每題都需要跨領域知識才能完整回答。

---


## 零基礎入口

### 先備知識
先完成 secure boot/attestation/threat modeling 三篇。

### 白話版
QA 目的是訓練你講出「攻擊路徑→偵測→阻擋→復原」的完整閉環。

### OpenBMC 對照
OpenBMC 安全事件回顧可改寫成 EROT 面試答案的證據。

### 最小練習
選一題「金鑰外洩怎麼辦」，回答必須包含 key rotation 與 revoke 流程。

### 常見卡點
只談 prevention，不談 detection 與 recovery。

## Q1：請設計一個完整的 ERoT Authenticated Firmware Update 流程

**情境**：BMC 收到一個新的 GPU BIOS 韌體版本，需要透過 ERoT 更新 GPU 的 SPI Flash。
請從 BMC 發起更新請求 → ERoT 驗證 → 寫入 Flash → 重新啟動 → Attestation 確認，
描述完整的端到端安全流程。

**面試官的意圖**：考察你能否將 Module 04 的所有知識串聯成一個完整的系統流程。這是 ERoT 韌體工程師的日常工作。

### 及格回答 (60 分)

```
BMC 把新韌體傳給 ERoT，ERoT 驗證簽章後寫入 Flash，然後重啟 GPU。
```

### 良好回答 (80 分)

```
完整流程分為五個階段：

1. 傳輸階段（PLDM FW Update）：
   - BMC 透過 MCTP/I3C 向 ERoT 發送 PLDM FW Update 請求
   - 韌體 Image 分成多個 PLDM 封包傳輸
   - ERoT 將收到的資料暫存到 Staging Area（Flash 的獨立區域）

2. 驗證階段（Crypto）：
   - ERoT 計算 Staging Area 中整個 Image 的 SHA-256 Hash
   - 從 Image Header 取出 Public Key，驗證其 Hash 與 OTP 中的值匹配
   - 用 Public Key 驗證 ECDSA Signature
   - 檢查 Rollback Counter ≥ OTP 中儲存的 Counter

3. 安裝階段（PFR - Protect）：
   - 解除 Active Region 的 Write Protection（ERoT 控制的 SPI Mux）
   - 擦除 Active Slot 並寫入新韌體
   - 重新啟用 Write Protection
   - ⚠️ 此時「不」更新 OTP Rollback Counter

4. 啟動驗證階段（Secure Boot + PFR - Detect）：
   - ERoT 觸發被保護元件重啟
   - 按照 Secure Boot 流程驗證新韌體
   - 新韌體啟動後，Application 回報 confirm_boot()
   - 此時才安全地更新 OTP Rollback Counter（不可逆操作）

5. 認證確認階段（Attestation）：
   - BMC 透過 SPDM GET_MEASUREMENTS 取得新的度量值
   - 與 Golden Measurement Database 中的新版韌體 Hash 比對
   - 確認一致 → 更新完成
```

### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

6. 失敗恢復場景（PFR - Recover）：
   - 如果第 4 步驗證失敗 → A/B Failover 自動切換到 Backup Slot
   - 如果 Backup 也失敗 → 進入 Recovery Mode，等待 BMC 重新推送
   - ERoT 記錄 Security Event Log（包含失敗原因、時間戳、HMAC 保護）

7. 安全考量：
   - 傳輸過程使用 SPDM Secured Messages（AES-GCM 加密）
     → 防止攻擊者在 I3C Bus 上竄改韌體封包（STRIDE-Tampering）
   - BMC 自身也需被 ERoT 認證（Mutual Authentication）
     → 防止攻擊者冒充 BMC 推送惡意韌體（STRIDE-Spoofing）
   - Staging Area 與 Active Area 分離
     → 即使傳輸中斷，也不影響正在運行的韌體（原子性）

8. 完整流程圖：

   BMC                          ERoT                     GPU SPI Flash
    │                            │                            │
    │── SPDM Mutual Auth ──────→│                            │
    │←── Auth OK ───────────────│                            │
    │                            │                            │
    │── PLDM RequestUpdate ────→│                            │
    │←── RequestUpdate ACK ─────│                            │
    │                            │                            │
    │── PLDM PassComponentTable→│                            │
    │←── Component Can Be       │                            │
    │    Updated ───────────────│                            │
    │                            │                            │
    │── PLDM UpdateComponent ──→│                            │
    │    (多個 TransferComplete) │── Write to Staging ──────→│
    │                            │                            │
    │── PLDM VerifyComplete ───→│                            │
    │                            │── Verify Signature        │
    │                            │── Check Anti-Rollback     │
    │←── Verify OK ─────────────│                            │
    │                            │                            │
    │── PLDM ApplyComplete ────→│                            │
    │                            │── Copy Staging→Active ───→│
    │                            │── Reset GPU ──────────────→│
    │                            │── Secure Boot Verify      │
    │                            │── confirm_boot()          │
    │                            │── Update OTP Counter      │
    │←── Apply OK ──────────────│                            │
    │                            │                            │
    │── SPDM GET_MEASUREMENTS ─→│                            │
    │←── New Measurements ──────│                            │
    │                            │                            │
    │   [比對 Golden Measurement]│                            │
    │   更新完成 ✓               │                            │

OpenBMC 對照：
  在 OpenBMC 中，phosphor-software-manager 處理韌體更新，
  使用 D-Bus ActivateImage 觸發安裝。不同之處：
  - OpenBMC 更新的是「自己」的韌體（BMC Flash）
  - ERoT 更新的是「外部元件」的韌體（GPU SPI Flash）
  - OpenBMC 在 Linux User-space 做驗簽（OpenSSL）
  - ERoT 在 RTOS 中做驗簽（mbedTLS 或硬體加速器）
  - ERoT 多了 Anti-Rollback 的 OTP 操作（不可逆）
```

**常見陷阱**：
1. 忘記 Staging Area → 直接覆寫 Active Image → 傳輸中斷會磚機
2. 驗簽後立即更新 OTP Counter → 如果新韌體有 Bug 無法啟動 → 舊版也回不去 → 磚機
3. 不提 Mutual Authentication → BMC 本身也可能被冒充

---

## Q2：比較 ERoT、TPM、HSM 三者的角色與差異

**面試官的意圖**：測試你是否理解 ERoT 在安全生態中的定位，而不只是孤立地學習 ERoT。

### 及格回答 (60 分)

```
TPM 是安全晶片，HSM 是金鑰管理設備，ERoT 是信任根微控制器。
它們都跟安全有關。
```

### 良好回答 (80 分)

```
| 特性 | ERoT | TPM 2.0 | HSM |
|------|------|---------|-----|
| 形態 | MCU（ARM Cortex-M）| 獨立安全晶片 | 獨立硬體設備/PCIe 卡 |
| 主要角色 | 主動驗證+保護外部韌體 | 被動的金鑰儲存+度量報告 | 金鑰管理+高速加密運算 |
| 位置 | 每個被保護元件旁邊 | 一顆在主機板上 | 伺服器機房/雲端 |
| 韌體可更新 | Bootloader 以上可更新 | 韌體可更新 | 可更新 |
| 標準 | OCP / NIST SP 800-193 | TCG TPM 2.0 | FIPS 140-3 |
| 密碼學能力 | SHA/ECC/AES（硬體加速）| SHA/RSA/ECC | 全功能（含 PQC）|
| 成本 | 低（嵌入式 MCU）| 中 | 高 |

核心差異：
- TPM 是「被動的保險箱」→ Host 請求它做簽章/儲存金鑰
- ERoT 是「主動的保鑣」→ 它主動控制啟動順序、驗證韌體、監控完整性
- HSM 是「金庫」→ 大量金鑰管理和高速加密，通常不在設備上
```

### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

ERoT 在 NVIDIA 架構中同時扮演「TPM + PFR Controller」的角色：
- 類 TPM 功能：DICE 身分推導 + SPDM Attestation → 取代 TPM 的 PCR + Quote
- 類 PFR 功能：SPI Flash 保護 + Runtime Monitoring → 類似 Intel PFR (CPLD)
- 但 ERoT 比 CPLD 更強大 → 有完整的 ARM CPU，可以運行 RTOS 和複雜的安全協定

在 DGX 系統中的分佈：
- 1 個 BMC（OpenBMC）→ 整體管理
- 1 個 TPM（可能有，可能被 ERoT 取代）→ Host OS 的安全需求
- 8+ 個 ERoT → 每個 GPU、NIC、NVSwitch 各一個
- HSM 存在於 NVIDIA 的簽章伺服器上 → 用於韌體簽章的 Private Key 管理

為什麼不用 TPM 做 ERoT 的工作？
- TPM 是「一對一」的 →  一顆 TPM 只服務一個 Host
- ERoT 需要「一對一保護」→ 每個 GPU 需要自己的 ERoT
- TPM 不控制啟動順序 → ERoT 控制被保護元件的 Reset line
- TPM 不做 Runtime Flash 掃描 → ERoT 持續監控

OpenBMC 經驗轉移：
如果你在 OpenBMC 上操作過 TPM 2.0（tpm2-tools、D-Bus TPM 服務），
那你對 PCR、Quote、ECDSA 的概念已經有基礎。
ERoT 的 DICE + SPDM 機制本質上是同一套理念的輕量化版本。
```

**延伸追問**：
- 「ERoT 會不會完全取代 TPM？」→ 短期不會，因為 Host OS 的 Measured Boot / BitLocker 等功能依賴 TPM 的 PCR 機制；但在韌體安全層面，ERoT 的功能確實覆蓋了 TPM 的部分角色
- 「如果 ERoT 本身被攻破怎麼辦？」→ ERoT 的 Boot ROM 是最後防線；如果 ROM 被繞過，需要硬體修訂版，這與其他 RoT 的困境相同

---

## Q3：你在 OpenBMC 上的哪些經驗可以直接應用到 ERoT 開發？

**面試官的意圖**：這是行為與技術混合問題。面試官想評估你轉型的可行性和自我認知的準確性。

### 及格回答 (60 分)

```
我在 OpenBMC 上做過 Secure Boot 和 I2C 通訊，這些在 ERoT 上也需要。
```

### 良好回答 (80 分)

```
可以直接遷移的經驗：

1. 安全啟動概念：
   - OpenBMC: U-Boot verified boot → FIT Image 簽章驗證
   - ERoT: ROM → Bootloader → Application 驗簽鏈
   - 概念相同，但 ERoT 在 ROM level 不可更新，OpenBMC 的 U-Boot 可以更新

2. 韌體更新流程：
   - OpenBMC: phosphor-software-manager + D-Bus ActivateImage
   - ERoT: PLDM FW Update + SPDM Secured Channel
   - 都需要驗簽、版本檢查、A/B 切換

3. 通訊協定：
   - OpenBMC: I2C/SMBus Sensor 讀取、MCTP over I2C
   - ERoT: I2C/I3C Sensor 讀取、MCTP over I3C
   - I3C 是 I2C 的超集，概念可直接延伸

4. 密碼學操作：
   - OpenBMC: OpenSSL / certtool 做 Certificate 管理
   - ERoT: mbedTLS 做 ECDSA 驗簽、SPDM Certificate Chain
   - 概念一致，但 OpenSSL 在 Linux User-space，mbedTLS 在 RTOS 中

5. 系統監控：
   - OpenBMC: D-Bus Sensor 服務、IPMI SDR、Redfish Telemetry
   - ERoT: Runtime Integrity Monitoring、SPDM Measurements
   - 都是「持續監控 → 偵測異常 → 告警」的模式
```

### 優秀回答 (95 分)

```
（在良好回答基礎上增加「需要重新學習的差異點」，展示自我認知的深度）

需要重新建立的知識：

1. 從 Linux 思維 → RTOS/Bare-metal 思維：
   - 沒有 malloc/free → 靜態記憶體配置或 FreeRTOS Heap
   - 沒有 File System → 直接操作 Flash Sector
   - 沒有 OS 排程 → 需要自己設計 Task 架構
   - Bug 影響範圍：Linux 上 segfault 只殺一個 process；
     MCU 上同樣的 Bug 可能導致 Hard Fault → 整台設備停止

2. 安全等級的跳躍：
   - OpenBMC 上的安全：主要防「遠端網路攻擊」
   - ERoT 上的安全：還要防「物理攻擊」（Side-channel、Fault Injection）
   - 這意味著連 memcmp 都不能直接用，要改用 constant-time 版本

3. 不可更新的 ROM Code：
   - OpenBMC 的所有軟體都可以 OTA 更新
   - ERoT 的 Boot ROM 出錯 → 無法修補 → 設計必須完美
   - 這影響了整個開發流程（形式驗證、安全審計）

4. 除錯方式的根本改變：
   - OpenBMC: printf / journalctl / coredump / gdb attach
   - ERoT: JTAG/SWD + 示波器 + 邏輯分析儀
   - 量產後 Debug Port 被永久鎖定 → 只靠 Security Log 除錯

我認為我最大的可遷移優勢是：
理解完整的「BMC ↔ 被管理元件」互動模式。
ERoT 取代的其實是「BMC 直接管理元件」的部分角色，
加入了一層硬體安全保障。
我從 BMC 端理解整個管理鏈的角度，
可以幫助我設計 ERoT 時考慮到 BMC 端的需求和限制。
```

**常見陷阱**：
1. 只說「經驗相同」不提差異 → 面試官會覺得你對轉型的困難沒有認知
2. 過度貶低自己的 OpenBMC 經驗 → 應該強調可遷移性
3. 不提具體的專案名稱或技術細節 → 需要用實際經驗佐證

---

## Q4：如果你負責設計 ERoT 的安全日誌系統，需要考慮哪些安全需求？

**面試官的意圖**：看似簡單的「日誌系統」問題，實際上串聯了 PFR（Detect）、密碼學（MAC/Hash）、RTOS（Task 設計）、和 Threat Modeling。

### 及格回答 (60 分)

```
日誌要記錄安全事件，存在 Flash 裡，不能被竄改。
```

### 良好回答 (80 分)

```
安全日誌的核心需求（CIA + Accountability）：

1. Integrity (完整性)：
   - 每筆 Log 用 HMAC-SHA256 保護
   - HMAC 鏈式結構：Log[n].hmac = HMAC(key, Log[n].data || Log[n-1].hmac)
   - 任何一筆被竄改 → 後續所有 HMAC 驗證失敗

2. Availability (可用性)：
   - 使用 Circular Buffer 搭配 Append-only 策略
   - Buffer 滿時：保留最早的 N 筆（起點），覆蓋中間的，保留最新的
   - 確保「第一個異常事件」不會被覆蓋

3. Authenticity (真實性)：
   - 時間戳來自 ERoT 內部 RTC（不信任外部時間源）
   - 序號單調遞增（偵測 Log 被刪除）

4. Non-volatility (持久性)：
   - 存在 Internal Flash 的專用 Region
   - 該 Region 對外部（Host / BMC）唯讀

5. Reportability (可報告性)：
   - 透過 SPDM/PLDM 將 Log 回傳給 BMC
   - BMC 上的 Redfish Event Log 可呈現 ERoT 的安全事件
```

### 優秀回答 (95 分)

```
（在良好回答基礎上加入 RTOS 實作設計和邊界情況）

6. RTOS Task 架構設計：

   ┌────────────────────────────────────────────────┐
   │  Security Logger — RTOS Task Design            │
   │                                                │
   │  ISR / 其他 Task                               │
   │       │                                        │
   │       │ xQueueSend (log_event)                 │
   │       ↓                                        │
   │  ┌──────────┐    Priority: 中（不能太低也不能  │
   │  │ Log Task │    太高——太低會丟 Log，太高會     │
   │  │          │    影響安全關鍵 Task）             │
   │  │  - 從 Queue 取事件                          │
   │  │  - 計算 HMAC                                │
   │  │  - 寫入 Flash                               │
   │  └──────────┘                                  │
   │                                                │
   │  Queue Size：至少 32 筆                         │
   │  → 避免突發大量事件時丟失                       │
   └────────────────────────────────────────────────┘

7. Flash 磨損管理（Wear Leveling）：
   - 安全事件可能高頻發生（例如 DoS 攻擊觸發大量告警）
   - NOR Flash 的擦寫壽命約 100K 次
   - 對策：Rate Limiting（同類型事件的記錄頻率上限）
   - 對策：分散寫入（在多個 Sector 之間輪轉）

8. 攻擊者對日誌系統的攻擊（STRIDE 分析）：
   - Tampering：竄改已寫入的 Log → HMAC Chain 防護
   - Repudiation：否認安全事件發生過 → 單調序號 + 計數器
   - DoS：大量事件填滿日誌空間 → Rate Limiting + 優先級分類
   - Info Disclosure：Log 中洩漏金鑰片段 → Log 內容審查策略

9. 邊界情況：
   - 寫入 Flash 過程中斷電 → 需要 Write Transaction 原子化
   - OTP 中的 HMAC Key 如何輪替 → 通常不輪替，因為 OTP 不可改
   - Log 可信度的哲學問題：如果 ERoT 本身被攻破，
     攻擊者可以偽造 Log → 這是 Log 系統無法自解的問題，
     需要外部審計（BMC 端的獨立時間戳比對）
```

**延伸追問**：
- 「如何在 MCU 的有限 RAM 下做 HMAC Chain？」→ SHA-256 的 Context 約 100 bytes，可以 streaming 處理，不需要一次載入所有 Log
- 「如果 BMC 讀取 Log 的速度跟不上 ERoT 產生 Log 的速度呢？」→ 這是背壓 (Backpressure) 問題，可以用 Flow Control 或降低 Log 詳細度

---

## Q5：一台 DGX 伺服器裝了 8 張 GPU，每張有一個 ERoT。BMC 開機後要如何確認所有 GPU 都是可信的？請描述完整流程

**面試官的意圖**：這是一道系統設計大題，綜合 SPDM、DICE、Certificate Chain、Measurement、I3C 拓樸等所有概念。

### 及格回答 (60 分)

```
BMC 對每個 ERoT 做 Attestation，檢查韌體是不是合法的。
```

### 良好回答 (80 分)

```
BMC 開機後的 Multi-Device Attestation 流程：

1. Discovery：
   - BMC 透過 I3C Bus 發現所有已連接的 ERoT
   - 使用 MCTP Discovery 建立每個 ERoT 的 Endpoint ID (EID)

2. 逐一 Attestation（對每個 ERoT）：
   a. SPDM GET_VERSION → 確認 SPDM 版本相容性
   b. SPDM GET_CAPABILITIES → 交換能力描述
   c. SPDM NEGOTIATE_ALGORITHMS → 協商加密演算法
   d. SPDM GET_DIGESTS → 取得 Certificate Chain 摘要
   e. SPDM GET_CERTIFICATE → 取得完整 Certificate Chain
   f. BMC 驗證 Certificate Chain（追溯到 NVIDIA Root CA）
   g. SPDM CHALLENGE → 發送 Nonce，取得簽章回應
   h. BMC 驗證 Signature（確認 ERoT 確實擁有 Private Key）
   i. SPDM GET_MEASUREMENTS → 取得所有韌體的度量值

3. 比對 Golden Measurements：
   - 每個 ERoT 回報的 Measurement 與 Golden Database 比對
   - Golden Database 由 NVIDIA 隨韌體版本發佈

4. 結果處理：
   - 全部通過 → 系統正常啟動
   - 部分失敗 → 隔離失敗的 GPU，其餘繼續服務
   - 全部失敗 → 系統拒絕啟動，通報安全團隊
```

### 優秀回答 (95 分)

```
（在良好回答基礎上加入效能最佳化和安全細節）

5. 效能最佳化（8 個 ERoT 的規模化考量）：

   - 循序 vs 平行：
     如果 8 個 ERoT 都在同一條 I3C Bus 上 → 只能循序
     如果 BMC 有多條 I3C Bus（如 2 條，每條 4 個）→ 可以平行
     每個 SPDM 完整 Attestation 常見估算約 200-500ms
     → 循序：2-4 秒；平行（2 路）：1-2 秒

> ⚠️ 待查證：上述時間為容量估算，會受憑證長度、Crypto 加速、Bus 拓樸與並行策略影響。
> 待補來源：平台量測報告（含測試條件）

   - Session Reuse：
     首次做完 SPDM Authentication 後，建立 Secured Session
     後續的 GET_MEASUREMENTS 可以直接在 Session 中做
     → 避免重複的 ECDH 金鑰交換

6. Boot Time 的安全 vs 效能權衡：

   | 策略 | Boot Time | 安全性 |
   |------|-----------|--------|
   | BMC 等所有 Attestation 完成再放行 | ~5 秒 | 最高 |
   | BMC 放行啟動，背景做 Attestation | ~0 秒 | 中（有短暫信任空窗）|
   | 分級：先 Attest GPU，Host BIOS 延後 | ~2 秒 | 高 |

> ⚠️ 待查證：表中時間為示意值，需依實際平台啟動流程與並行度重估。
> 待補來源：Boot profiling / SPDM trace

   NVIDIA DGX 可能採用「分級策略」：
   安全關鍵元件（GPU ERoT）先 Attest，
   非安全關鍵元件（如周邊 I/O）可以延後。

7. 失敗場景的細緻處理：

   a. Certificate Chain 驗證失敗：
      → 可能是 ERoT 晶片被替換（UDS 不同 → DICE Key 不同）
      → 供應鏈攻擊警告！→ 最高嚴重性
   
   b. Measurement 不匹配但 Certificate 有效：
      → 韌體被竄改或合法更新但 Golden DB 未同步
      → 需要區分：查詢版本資訊做交叉驗證
   
   c. SPDM 回應逾時：
      → ERoT 可能故障或被 DoS
      → 重試 3 次 → 仍然逾時 → 視為不可信

8. 與 OpenBMC 軟體架構的對應：

   BMC 端可能需要以下元件：
   - mctp-demux / mctpd：MCTP over I3C 的傳輸層
   - spdm-requester：實作 SPDM Requester 邏輯
   - attestation-manager：管理 Golden Measurements
   - Redfish 擴展：暴露 Attestation 狀態給管理介面

   你在 OpenBMC 上開發 D-Bus 服務、處理 MCTP binding 的經驗
   可以直接應用在 BMC 端的 Attestation Manager 開發上。
   而 ERoT 端就是你的新專長領域。
```

**常見陷阱**：
1. 忘記 Nonce 的作用 → 不用 Nonce 的話攻擊者可以重播舊的合法回應
2. 假設所有 ERoT 在同一條 Bus 上 → 實際拓樸可能更複雜
3. 不提失敗時的處理 → 只談 Happy Path 會讓面試官追問
4. 忽略 Boot Time 的效能考量 → DGX 伺服器的啟動時間有商業影響

---

## 面試準備 Checklist

- [ ] 能畫出完整的 Secure Boot 啟動鏈（ROM → Bootloader → App），包含驗簽的每個步驟
- [ ] 能精確區分 Hash / MAC / Digital Signature 三者的安全保證差異
- [ ] 能解釋為什麼 MCU 上優先使用 ECDSA 而非 RSA（數據級差異）
- [ ] 能描述 DICE 架構的金鑰推導流程，以及「韌體改變 → 身分改變」的安全含義
- [ ] 能用 STRIDE 模型對 ERoT 系統做結構化的威脅分析
- [ ] 能解釋 NIST SP 800-193 的 Protect / Detect / Recover 三支柱
- [ ] 能寫出 Constant-time 比對函式，並解釋為什麼 `memcmp` 不安全
- [ ] 能描述 Anti-Rollback 的 OTP Counter 機制，以及更新時機的關鍵考量
- [ ] 能設計完整的 Authenticated Firmware Update 流程（Q1）
- [ ] 能比較 ERoT / TPM / HSM 的差異與定位（Q2）
- [ ] 能描述 Multi-Device Attestation 的完整流程（Q5）
- [ ] 能說出至少 2 個 Fault Injection 的防護技巧（Double-check、Flow Integrity Counter）

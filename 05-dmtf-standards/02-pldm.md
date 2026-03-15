# PLDM — Platform Level Data Model

> PLDM 是 DMTF DSP0240 定義的應用層協定，建構在 MCTP 之上（Message Type = 0x01）。
> 它定義了伺服器管理用的「語言」——韌體更新怎麼做、Sensor 怎麼讀、Log 怎麼收。
> 你在 OpenBMC 上用過 `libpldm`、`pldmd`，所以 PLDM Messaging 的概念很熟悉。
> 面試重點在 FW Update (Type 5) 的狀態機和 Monitoring (Type 2) 的 PDR。

---


## 零基礎入口

### 先備知識
知道 request/response 模型與 command code 概念。

### 白話版
PLDM 定義管理命令語意，例如 inventory、state sensor、firmware update。

### OpenBMC 對照
OpenBMC 的 PLDM daemon 會把裝置資訊轉成可管理資料模型。

### 最小練習
設計一個最小 PLDM inventory 查詢流程（request、response 欄位）。

### 常見卡點
把所有 PLDM type 混在一起，無法說明 type-specific 用途。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. PLDM Type 分類

### 1.1 PLDM 的六大 Type

| Type | 名稱 | DSP 文件 | 在 ERoT 中的角色 |
|------|------|----------|-----------------|
| **Type 0** | PLDM Messaging / Base | DSP0240 | 版本協商、Type 支援查詢（多數 Endpoint 會實作 Base 命令集）|
| **Type 1** | PLDM for SMBIOS | DSP0246 | ERoT 通常不實作 |
| **Type 2** | PLDM for Monitoring & Control | DSP0248 | **Sensor 回報、Event、PDR**（ERoT 實作）|
| **Type 3** | PLDM for BIOS Control | DSP0247 | ERoT 通常不實作 |
| **Type 4** | PLDM for FRU Data | DSP0257 | 可能實作（回報 ERoT 的 FRU 資訊）|
| **Type 5** | PLDM for Firmware Update | DSP0267 | **韌體更新核心邏輯**（ERoT 常見實作，依產品需求而定）|

> **面試要點**：不需要記住每個 Type 的 DSP 編號，
> 但必須知道 Type 2 (Monitoring) 和 Type 5 (FW Update) 是 ERoT 的核心。

### 1.2 請求/回應模型

```
PLDM 是嚴格的 Request-Response 模型：

  Requester (BMC)                 Responder (ERoT)
       │                              │
       │── PLDM Request ────────────→│
       │   (Command Code + Payload)   │
       │                              │── 處理請求
       │                              │
       │←── PLDM Response ───────────│
       │    (Completion Code + Data)  │
       │                              │

  ⚠️ PLDM 也支援 Async Event（ERoT → BMC 主動通知）：
       - ERoT 先用 I3C IBI 通知 BMC「我有事件」
       - BMC 用 PollForPlatformEventMessage 取得事件內容
       - 或 ERoT 用 PLDM Event 直接發送（需要 BMC 預先 Enable）
```

---

## 2. PLDM 訊息結構

### 2.1 PLDM Message Header

```
 Byte 0 (in MCTP Payload, after Message Type=0x01)
┌──────────────────────────────────────────────────┐
│ PLDM Header                                      │
│                                                   │
│  Byte 0:  Instance ID (5b) │ Rsvd(1b) │ D(1b) │ Rq(1b)
│           [7:3]            │ [2]      │ [1]   │ [0]
│                                                   │
│  Byte 1:  PLDM Type (6b)  │ Header Version (2b)  │
│           [5:0]            │ [7:6]=0b00           │
│                                                   │
│  Byte 2:  Command Code (8b)                       │
│                                                   │
│  Byte 3+: Payload (Command-specific)              │
└──────────────────────────────────────────────────┘

欄位說明：
  Instance ID: 識別 Request/Response 對應關係（0-31 循環）
  Rq:          1=Request, 0=Response
  D:           1=Datagram（無需回應）, 0=需要回應
  PLDM Type:   0-5（對應上面的 Type 分類）
  Command Code: 每個 Type 有自己的 Command Code 定義
```

### 2.2 Completion Code（回應碼）

```c
// PLDM Response 的第一個 byte 是 Completion Code
typedef enum {
    PLDM_SUCCESS                = 0x00,
    PLDM_ERROR                  = 0x01,
    PLDM_ERROR_INVALID_DATA     = 0x02,
    PLDM_ERROR_INVALID_LENGTH   = 0x03,
    PLDM_ERROR_NOT_READY        = 0x04,
    PLDM_ERROR_UNSUPPORTED_CMD  = 0x05,
    // 0x80-0xFF: Command-specific error codes
} pldm_completion_code_t;
```

---

## 3. PLDM Type 5: Firmware Update（核心考點）

### 3.1 FW Update 角色

```
PLDM FW Update 定義了兩個角色：

  Update Agent (UA):  負責發起更新的一方 → 通常是 BMC
  Firmware Device (FD): 被更新的一方     → 通常是 ERoT

  在 OpenBMC 中，你可能開發過 UA 端（pldm-fw-update）。
  在 NVIDIA MCU 職位上，你會開發 FD 端（ERoT 的韌體更新處理器）。
```

### 3.2 FW Update 狀態機（DSP0267 §8）

```
┌──────────────────────────────────────────────────────────────┐
│              PLDM FW Update 狀態機（FD 端）                    │
│                                                               │
│  ┌────────┐   RequestUpdate     ┌───────────────┐            │
│  │  IDLE  │──────────────────→│ LEARN          │            │
│  │        │                    │ COMPONENTS     │            │
│  └────────┘                    └───────┬────────┘            │
│       ↑                               │                      │
│       │ CancelUpdate          PassComponentTable              │
│       │                               │                      │
│       │                        ┌──────┴────────┐             │
│       │                        │ READY XFER    │             │
│       │                        │               │             │
│       │                        └───────┬───────┘             │
│       │                               │                      │
│       │                        UpdateComponent                │
│       │                               │                      │
│       │                        ┌──────┴────────┐             │
│       │                        │ DOWNLOAD      │             │
│       │                        │ (接收資料)     │             │
│       │                        └───────┬───────┘             │
│       │                               │                      │
│       │                        TransferComplete               │
│       │                               │                      │
│       │                        ┌──────┴────────┐             │
│       │                        │ VERIFY        │             │
│       │                        │ (驗證簽章)     │             │
│       │                        └───────┬───────┘             │
│       │                               │                      │
│       │                        VerifyComplete                 │
│       │                               │                      │
│       │                        ┌──────┴────────┐             │
│       │                        │ APPLY         │             │
│       │                        │ (寫入+重啟)    │             │
│       │                        └───────┬───────┘             │
│       │                               │                      │
│       │                        ApplyComplete                  │
│       │                               │                      │
│       └───────────────────────────────┘                      │
│                                                               │
└──────────────────────────────────────────────────────────────┘
```

### 3.3 每個狀態的 ERoT 動作

| 狀態 | UA→FD 命令 | FD (ERoT) 的動作 |
|------|-----------|-----------------|
| **IDLE → LEARN** | `RequestUpdate` | ERoT 檢查是否允許更新（如：電池狀態、是否正在做其他更新）|
| **LEARN → READY** | `PassComponentTable` | ERoT 查看要更新哪些元件，回覆每個元件「可/不可更新」|
| **READY → DOWNLOAD** | `UpdateComponent` | ERoT 準備接收資料，清空 Staging Area |
| **DOWNLOAD** | `RequestFirmwareData` (FD→UA) | ERoT 主動向 UA 請求資料區塊，寫入 Staging |
| **DOWNLOAD → VERIFY** | `TransferComplete` | ERoT 收到所有資料，開始驗證：SHA-256 Hash + ECDSA Signature |
| **VERIFY → APPLY** | `VerifyComplete` | 驗證通過 → ERoT 將 Staging 內容寫入 Active Region |
| **APPLY → IDLE** | `ApplyComplete` | 寫入完成 → ERoT 重啟被保護元件 → Attestation 確認 |

> **面試要點**：在 DOWNLOAD 階段，是 **FD 主動向 UA 請求資料**（`RequestFirmwareData`），
> 而不是 UA 主動推送。這個「拉取模型 (Pull Model)」的設計意圖是讓 FD 控制接收速度，
> 避免被 UA 灌爆（Flow Control）。

### 3.4 ERoT 作為 FD 的程式碼概念

```c
// ERoT 端的 PLDM FW Update FD 實作示意

typedef enum {
    FD_STATE_IDLE,
    FD_STATE_LEARN_COMPONENTS,
    FD_STATE_READY_XFER,
    FD_STATE_DOWNLOAD,
    FD_STATE_VERIFY,
    FD_STATE_APPLY,
} fd_state_t;

void pldm_fw_update_handler(pldm_msg_t *msg) {
    switch (fd_state) {
        case FD_STATE_IDLE:
            if (msg->cmd == PLDM_REQUEST_UPDATE) {
                // 檢查 Component Image Count、Package Data Length
                // 驗證是否允許更新
                if (can_accept_update()) {
                    fd_state = FD_STATE_LEARN_COMPONENTS;
                    send_response(PLDM_SUCCESS);
                } else {
                    send_response(PLDM_FWUP_NOT_IN_UPDATE_MODE);
                }
            }
            break;

        case FD_STATE_DOWNLOAD:
            // 主動向 UA 要資料
            pldm_request_firmware_data(current_offset, chunk_size);
            // UA 回傳資料後：
            write_to_staging(data, offset, length);
            current_offset += length;
            if (current_offset >= total_size) {
                fd_state = FD_STATE_VERIFY;
                send_transfer_complete(PLDM_FWUP_TRANSFER_SUCCESS);
            }
            break;

        case FD_STATE_VERIFY:
            // 在 RTOS Task 中非同步驗證（可能需要數百毫秒）
            if (verify_firmware_image(staging_addr)) {
                fd_state = FD_STATE_APPLY;
                send_verify_complete(PLDM_FWUP_VERIFY_SUCCESS);
            } else {
                fd_state = FD_STATE_IDLE;
                send_verify_complete(PLDM_FWUP_VERIFY_FAIL_SIGNATURE);
            }
            break;
        // ... APPLY 等其他狀態
    }
}
```

---

## 4. PLDM Type 2: Monitoring & Control

### 4.1 Platform Descriptor Records (PDR)

```
PDR 是 PLDM Type 2 的核心資料結構：
  = 描述平台上所有可監控/可控制資源的「型錄」

ERoT 回報的 PDR 範例：
  - Numeric Sensor PDR：ERoT 晶片溫度 Sensor
  - State Sensor PDR：被保護元件的韌體狀態（Normal/Corrupted）
  - State Effecter PDR：強制重啟被保護元件
  - FRU Record Set PDR：ERoT 的製造資訊（Part Number、Serial Number）

BMC 透過 GetPDRRepositoryInfo + GetPDR 命令取得完整的 PDR 列表，
然後根據 PDR 資訊決定怎麼監控 ERoT。
```

### 4.2 Sensor 讀取流程

```
BMC (PLDM Requester)                 ERoT (PLDM Responder)
     │                                     │
     │── GetSensorReading ───────────────→│
     │    (sensorID = 0x01, 溫度)         │
     │                                     │── 讀取 ADC
     │←── SensorReading Response ─────────│
     │    {completionCode=0x00,            │
     │     sensorDataSize=SINT16,          │
     │     operationalState=enabled,       │
     │     presentReading=42}  ← 42°C     │
     │                                     │

  ERoT 端需要：
    1. 實作 GetSensorReading 命令處理
    2. 維護 Sensor 列表（每個 Sensor 有 ID、類型、單位）
    3. 從硬體讀取真實值（ADC → 溫度轉換）
```

### 4.3 Event 通知機制

```
ERoT 偵測到安全事件 → 主動通知 BMC：

ERoT (Event Source)                    BMC (Event Receiver)
     │                                      │
     │   （內部偵測到 Flash 被竄改）          │
     │                                      │
     │── I3C IBI（通知 BMC 有 Event）──────→│
     │                                      │
     │←── PollForPlatformEventMessage ──────│
     │                                      │
     │── PlatformEventMessage ─────────────→│
     │    {eventClass=sensorEvent,           │
     │     sensorID=0x05,                    │
     │     eventType=stateChange,            │
     │     presentState=FIRMWARE_CORRUPTED}  │
     │                                      │
     │                                      │── BMC 記錄到 Redfish
     │                                      │   EventLog 並告警
```

---

## 5. 面試題與深度解析

### Q1：請描述 PLDM FW Update 的完整狀態機，ERoT 作為 Firmware Device 在每個階段做什麼？

**面試官的意圖**：這是 ERoT 開發的日常工作，直接考察你是否能勝任 FD 端的實作。

#### 及格回答 (60 分)

```
PLDM FW Update 分為下載、驗證、安裝三個階段。
BMC 發送韌體給 ERoT，ERoT 驗簽後寫入 Flash。
```

#### 良好回答 (80 分)

```
PLDM FW Update 狀態機有 6 個狀態：
IDLE → LEARN COMPONENTS → READY XFER → DOWNLOAD → VERIFY → APPLY → IDLE

1. IDLE → LEARN：UA 發 RequestUpdate，FD 確認可以接受更新
2. LEARN → READY：UA 發 PassComponentTable，FD 確認可更新的元件
3. READY → DOWNLOAD：UA 發 UpdateComponent，FD 開始接收資料
4. DOWNLOAD：FD 主動用 RequestFirmwareData 向 UA 拉取資料（Pull Model）
5. DOWNLOAD → VERIFY：資料接收完成，FD 計算 Hash + 驗證 ECDSA Signature
6. VERIFY → APPLY：驗證通過，FD 從 Staging Area 複製到 Active Region
7. APPLY → IDLE：安裝完成，FD 可能需要重啟被保護元件

Pull Model 的設計意圖：FD 控制接收速度 → Flow Control
→ MCU 的 SRAM 有限，不能讓 UA 無限制地灌資料
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

ERoT 作為 FD 的特殊考量：

1. Component 概念：
   ERoT 可能同時管理多個可更新的元件：
   - Component 0: ERoT 自己的 Application Firmware
   - Component 1: GPU BIOS（ERoT 保護的外部韌體）
   - Component 2: CPLD Firmware
   PassComponentTable 讓 ERoT 告知 UA 哪些可以更新

2. RTOS Task 設計：
   - DOWNLOAD 階段：PLDM Task 接收資料 → Flash Task 非同步寫入
   - VERIFY 階段：需要數百毫秒做 ECDSA 驗證 → 不能 Block 其他 PLDM 命令
   - 解法：Verify 在低優先級 Task 中執行，
     PLDM Task 回覆「VERIFY_IN_PROGRESS」，
     BMC 之後用 GetStatus 命令輪詢結果

3. 與 Secure Boot / Anti-Rollback 的整合：
   - VERIFY 階段除了驗簽，還要檢查 Rollback Counter
   - APPLY 階段完成後，不能立即更新 OTP Counter
     → 要等新韌體 confirm_boot() 後才燒 OTP
   - 這個設計防止「新韌體有 Bug → counter 已遞增 → 磚機」

4. CancelUpdateComponent：
   任何狀態下 UA 都可以取消更新 → FD 必須正確清理：
   - 釋放 Staging Area
   - 恢復正常操作
   - 不影響正在運行的韌體

OpenBMC 對照：
  phosphor-pldm 中的 fw_update.cpp 實作了 UA 端。
  你如果讀過這段程式碼，知道 UA 怎麼驅動狀態機，
  就能準確描述 FD 端應該怎麼回應 — 角色互換但流程在概念上大致對稱（實作細節可不同）。
```

**常見陷阱**：
1. 說「BMC 把資料推送給 ERoT」→ 錯！是 FD 用 RequestFirmwareData 拉取（Pull Model）
2. 忘記 VERIFY 可能很耗時 → ERoT 不能同步處理，需要非同步機制
3. 不知道 CancelUpdate 的存在 → 任何階段都可能被取消

---

### Q2：OpenBMC 中的 libpldm 和 ERoT 中的 PLDM 實作有什麼本質差異？

**面試官的意圖**：直接考察你對兩端實作差異的理解，判斷你轉型的準備程度。

#### 及格回答 (60 分)

```
OpenBMC 是 Requester，ERoT 是 Responder。
OpenBMC 在 Linux 上，ERoT 在 RTOS 上。
```

#### 良好回答 (80 分)

```
| 面向 | OpenBMC (libpldm) | ERoT PLDM |
|------|-------------------|-----------|
| 角色 | Requester (主動發起) | Responder (被動回應) |
| 運行環境 | Linux User-space | FreeRTOS/Zephyr Task |
| 記憶體 | 可用 malloc | 靜態配置或 RTOS Heap（受限）|
| 傳輸 | AF_MCTP socket (kernel) | 直接接 MCTP Library |
| 非同步 | systemd event loop / co_await | xTaskNotify / xQueueSend |
| 編碼風格 | C++ (libpldm++ wrapper) | 純 C (MISRA C 規範) |
| PDR | 從各 Responder 收集 PDR | 自己產生 PDR |
| FW Update | UA 端：驅動狀態機 | FD 端：回應狀態機 |
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

最核心的三個差異：

1. 角色反轉的心態轉變：
   - 在 BMC 上，你是「管理者」→ 你發指令、收回應、做決策
   - 在 ERoT 上，你是「被管理者」→ 你等指令、處理、回報
   - 但 ERoT 在安全上是「信任根」→ 它雖然回應 BMC，
     但有權拒絕不合法的請求（如簽章不對的 FW Update）
   - 這是「技術上被動、安全上主動」的雙重角色

2. 資源限制帶來的設計差異：
   - BMC 上 libpldm 可以一次 decode 整個 PLDM 訊息到 struct
   - ERoT 上可能需要 streaming decode：邊收邊解析，省 RAM
   - BMC 上用 vector<uint8_t> 存 PDR Repository
   - ERoT 上用 const struct __attribute__((section(".rodata")))
     把 PDR 放在 Flash 的 Read-only 區段

3. 安全要求的差異：
   - BMC 上的 PLDM Bug → 影響管理功能
   - ERoT 上的 PLDM Bug → 可能被利用攻破 RoT → 整個平台安全崩塌
   - 因此 ERoT 的 PLDM Parser 必須：
     a) Input Validation 極度嚴格
     b) 按 MISRA C 規範撰寫
     c) 經 Fuzzing 測試
```

**延伸追問**：
- 「你在 OpenBMC 上用過 libpldm 的哪些 API？」→ 描述 `decode_xxx_req`/`encode_xxx_resp` 模式
- 「ERoT 上的 PLDM 是你自己寫還是用現有的 library？」→ 可能是 from scratch（因為 libpldm 依賴 Linux），也可能 port libpldm 的 codec 部分

---

> **下一篇**：[03-spdm.md](03-spdm.md) — SPDM 安全層

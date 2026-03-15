# MCTP — Management Component Transport Protocol

> MCTP 是 DMTF DSP0236 定義的傳輸層協定，專為「管理元件之間的通訊」設計。
> 它不關心上層是 PLDM 還是 SPDM，只負責把訊息「正確送達」。
> 你在 OpenBMC 上用過 `libmctp`、`mctpd`，所以封包結構和 EID 的概念應該不陌生。
> 面試重點在 I3C Binding 的特殊性、碎片重組、以及 ERoT 端的實作考量。

---


## 零基礎入口

### 先備知識
I2C/SMBus 或 PCIe 基本傳輸概念。

### 白話版
MCTP 像管理網路的「郵差」，關注怎麼把訊息可靠送到 endpoint。

### OpenBMC 對照
OpenBMC 裝置管理常用 MCTP over SMBus/PCIe；除錯時要看 route/EID 分配。

### 最小練習
列出你平台上可能的 MCTP binding，並說明各自限制。

### 常見卡點
只記封包格式，不理解 routing 與 discovery。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. MCTP 基本概念

### 1.1 為什麼需要 MCTP

```
問題：在一台伺服器中，BMC 需要跟幾十個元件通訊（CPU、GPU、NIC、ERoT、CPLD…）。
每個元件可能使用不同的物理介面（I2C、I3C、PCIe、USB）。

沒有 MCTP 的情況：
  BMC → I2C → Sensor Board：用 SMBus 協定
  BMC → PCIe → NIC：用 PCIe VDM
  BMC → I3C → ERoT：用自定義 I3C 訊息
  → 每種介面都要寫不同的通訊邏輯 → 維護成本極高

有 MCTP 的情況：
  BMC → MCTP → Sensor Board：統一封包格式
  BMC → MCTP → NIC：統一封包格式
  BMC → MCTP → ERoT：統一封包格式
  → 上層 PLDM/SPDM 不需要知道底層是 I2C 還是 I3C
  → 介面抽象化
```

### 1.2 核心術語

| 術語 | 說明 |
|------|------|
| **Endpoint** | MCTP 通訊的參與者（BMC、ERoT、NIC 等）|
| **EID (Endpoint ID)** | 8-bit 邏輯位址（0x00 = Null, 0x08-0xFE = 有效範圍）|
| **Physical Address** | 底層介面的位址（I3C Dynamic Address、SMBus Address 等）|
| **Bridge** | 跨介面轉發 MCTP 封包的中間節點 |
| **Bus Owner** | 管理 EID 分配的節點（通常是 BMC）|

```
EID vs Physical Address 的關係：

  物理層：I3C Address = 0x30（可能變動、因 DAA 而異）
  MCTP 層：EID = 0x10（邏輯固定、不隨物理地址改變）

  → 上層 PLDM/SPDM 只看 EID，不關心底層用什麼 Bus
  → 這就是 MCTP 的抽象價值
```

---

## 2. MCTP 封包結構

### 2.1 Transport Header（DSP0236 §8.1）

```
 Byte 0        Byte 1        Byte 2        Byte 3
┌─────────┬──────────┬──────────────┬──────────────┐
│ Rsvd(4) │ Hdr Ver  │ Dest EID     │ Source EID   │
│ [7:4]   │ [3:0]=1  │ (8-bit)      │ (8-bit)      │
├─────────┴──────────┼──────┬───┬───┼──────────────┤
│                     │ SOM  │EOM│Seq│ Msg Tag      │
│                     │ [7]  │[6]│[5:4]│ [2:0]      │
│                     │      │   │ (2b)│ (3b)        │
└─────────────────────┴──────┴───┴─────┴─────────────┘

欄位說明：
  Header Version: 固定為 0x01
  Dest EID:       目的地 Endpoint ID
  Source EID:     來源 Endpoint ID
  SOM:            Start of Message（這是第一個 fragment）
  EOM:            End of Message（這是最後一個 fragment）
  Seq:            Fragment 序號（0-3，循環使用）
  Msg Tag:        訊息識別符（同一訊息的所有 fragment 相同）
  TO:             Tag Owner（Bit 3, 1=Requester 產生的 Tag）
```

### 2.2 Message Body

```
  第一個 Fragment (SOM=1) 的 Payload 開頭包含 Message Type：

 Byte 4 (Message Header)
┌────────┬──────────────────┐
│ IC [7] │ Message Type [6:0]│
│ (1-bit)│ (7-bit)           │
└────────┴──────────────────┘

  IC = Integrity Check（1 = 最後有 CRC-32 校驗）

  Message Type 常見值：
    0x00 = MCTP Control Messages（EID 分配、Discovery）
    0x01 = PLDM
    0x05 = SPDM
    0x7E = Vendor Defined (NVIDIA 自訂)
```

### 2.3 完整封包範例

```
一個 SPDM GET_VERSION 請求封包的完整結構：

┌──────────────────────────────────────────────────────┐
│ I3C Binding Header (I3C Private Write)               │
├──────────────────────────────────────────────────────┤
│ MCTP Transport Header                                │
│  [0x01] [Dest=0x10] [Src=0x08] [SOM=1,EOM=1,Seq=0]  │
├──────────────────────────────────────────────────────┤
│ Message Type = 0x05 (SPDM)                           │
├──────────────────────────────────────────────────────┤
│ SPDM Payload                                         │
│  [Version=0x12] [RequestCode=0x84 (GET_VERSION)]     │
│  [Param1=0x00] [Param2=0x00]                         │
├──────────────────────────────────────────────────────┤
│ I3C PEC (Error Check, 如適用)                         │
└──────────────────────────────────────────────────────┘
```

---

## 3. 碎片重組 (Fragmentation & Reassembly)

### 3.1 為什麼需要碎片化

```
MCTP 的最大 Payload 由底層 Binding 決定：

  Binding        備註（重點）
  ─────────────────────────────────────────
  SMBus/I2C       受 SMBus/I2C 傳輸機制與 binding 定義限制，常需要碎片化
  I3C             受 I3C 傳輸能力與 binding 定義限制，仍可能需要碎片化
  PCIe VDM        與 PCIe payload 能力（如 MPS）與 binding 定義相關

> 重點：**MCTP 是否需要碎片化不是拍腦袋的固定值**，而是由「你用哪一種 transport binding」與「你的控制器/韌體實作」共同決定。
> 參考（可公開）：
> - MCTP Base Specification：<https://www.dmtf.org/dsp/DSP0236>
> - MCTP SMBus/I2C Transport Binding：<https://www.dmtf.org/dsp/DSP0237>
> - MCTP I3C Transport Binding：<https://www.dmtf.org/dsp/DSP0233>
> - PMCI WG（列出 MCTP 協定套件與相關文件入口）：<https://www.dmtf.org/standards/pmci>

PLDM FW Update 的韌體 Image 可能有 MB 級 → 必須拆成多個 MCTP Fragment。
```

### 3.2 碎片化範例

```
原始訊息：300 bytes PLDM 封包
MTU = 64 bytes（SMBus Binding）
可用 Payload = 64 - 4 (MCTP Header) - 1 (Message Type) = 59 bytes (第一個)
後續 Fragment Payload = 64 - 4 = 60 bytes

Fragment 1: SOM=1, EOM=0, Seq=0, Payload=59 bytes（含 MsgType）
Fragment 2: SOM=0, EOM=0, Seq=1, Payload=60 bytes
Fragment 3: SOM=0, EOM=0, Seq=2, Payload=60 bytes
Fragment 4: SOM=0, EOM=0, Seq=3, Payload=60 bytes
Fragment 5: SOM=0, EOM=0, Seq=0, Payload=60 bytes  ← Seq 循環回 0
Fragment 6: SOM=0, EOM=1, Seq=1, Payload=1 byte    ← 最後一個
```

### 3.3 ERoT 端的碎片重組實作考量

```c
// ERoT 端的 MCTP Reassembly Buffer

#define MCTP_MAX_MESSAGE_SIZE  4096  // 受 SRAM 限制
#define MCTP_MAX_FRAGMENTS     64

typedef struct {
    uint8_t  buffer[MCTP_MAX_MESSAGE_SIZE];
    uint16_t offset;          // 目前已組裝的 bytes
    uint8_t  expected_seq;    // 期望的下一個 Seq
    uint8_t  tag;             // 訊息的 Msg Tag
    uint8_t  source_eid;      // 來源 EID
    bool     in_progress;     // 是否正在組裝中
    uint32_t timeout_tick;    // 逾時計時
} mctp_reassembly_ctx_t;

mctp_error_t mctp_receive_fragment(mctp_reassembly_ctx_t *ctx,
                                    const mctp_header_t *hdr,
                                    const uint8_t *payload,
                                    size_t payload_len) {
    // 1. SOM=1 → 開始新的訊息組裝
    if (hdr->som) {
        ctx->offset = 0;
        ctx->expected_seq = 0;
        ctx->tag = hdr->msg_tag;
        ctx->source_eid = hdr->source_eid;
        ctx->in_progress = true;
        ctx->timeout_tick = get_tick() + MCTP_REASSEMBLY_TIMEOUT;
    }

    // 2. 驗證 Seq 連續性
    if (hdr->seq != ctx->expected_seq) {
        // Seq 不連續 → 丟棄整個訊息
        ctx->in_progress = false;
        return MCTP_ERR_SEQ_MISMATCH;
    }

    // 3. 防止 Buffer Overflow（安全關鍵！）
    if (ctx->offset + payload_len > MCTP_MAX_MESSAGE_SIZE) {
        ctx->in_progress = false;
        return MCTP_ERR_MESSAGE_TOO_LARGE;
    }

    // 4. 複製 Payload
    memcpy(ctx->buffer + ctx->offset, payload, payload_len);
    ctx->offset += payload_len;
    ctx->expected_seq = (ctx->expected_seq + 1) & 0x03;  // Seq 是 2-bit

    // 5. EOM=1 → 訊息組裝完成
    if (hdr->eom) {
        ctx->in_progress = false;
        return MCTP_MSG_COMPLETE;
    }

    return MCTP_MSG_IN_PROGRESS;
}
```

> **安全考量**：碎片重組是 ERoT 軟體攻擊面之一（Module 04 STRIDE 分析中的 "E"）。
> 攻擊者可以發送惡意的碎片序列（超長訊息、Seq 跳躍、永不結束的碎片流）
> 來觸發 Buffer Overflow 或耗盡 SRAM。上面程式碼中的 `MCTP_MAX_MESSAGE_SIZE` 檢查和逾時機制是關鍵防護。

---

## 4. MCTP Binding: I3C（NVIDIA 主力）

### 4.1 為什麼 NVIDIA 選 I3C

| 特性 | SMBus (I2C) | I3C |
|------|-------------|-----|
| 速度 | 100-400 KHz（常見） | 12.5 MHz (SDR，常見上限) |
| MTU | 32-64 bytes（常見實作） | 依實作而定（常見 256~4096 bytes） |
| 碎片化開銷 | 高（小 MTU → 多 Fragment）| 低（大 MTU → 少 Fragment）|
| In-Band Interrupt | 不支援 | 支援（IBI）|
| Dynamic Addressing | 不支援 | 支援（DAA）|
| MCTP 規範 | DSP0237 | DSP0233 |

> **IBI 的重要性**：ERoT 偵測到安全事件時，不需要等 BMC 來輪詢 —
> 可以主動透過 IBI 通知 BMC「我有緊急訊息要報告」。
> 這在 SMBus Binding 中做不到（需要 Alert# GPIO 或 BMC 持續 Polling）。

### 4.2 MCTP over I3C 的封包封裝

```
I3C Private Write（BMC → ERoT）：

  I3C Start → [ERoT Dynamic Address + W] → 
  [MCTP/I3C Binding Byte] →
  [MCTP Transport Header (4 bytes)] →
  [MCTP Payload] →
  I3C Stop

I3C Private Read（ERoT → BMC，by IBI 觸發）：

  ERoT 發起 IBI → BMC ACK →
  BMC 發送 Private Read →
  ERoT 回傳 MCTP Response 封包

  ⚠️ 在 I3C 中，ERoT（Target）不能主動發送資料。
  它只能透過 IBI 告訴 BMC「我有資料」，
  然後在 BMC 發起的 Private Read 中回傳。
```

### 4.3 EID 分配流程（MCTP Control Messages）

```
BMC 啟動後，透過 MCTP Control Messages 建立拓樸：

BMC (Bus Owner)                    ERoT (Endpoint)
     │                                │
     │── Set Endpoint ID (EID=0x10) ─→│
     │                                │── 記錄自己的 EID
     │←── Set EID Response (OK) ──────│
     │                                │
     │── Get Endpoint ID ────────────→│
     │                                │
     │←── Endpoint ID = 0x10 ─────────│
     │     Endpoint Type = Simple     │
     │     Medium Specific Info       │
     │                                │
     │── Get Message Type Support ───→│
     │                                │
     │←── Supported Types:            │
     │     0x00 (MCTP Control)        │
     │     0x01 (PLDM)               │
     │     0x05 (SPDM)               │

→ BMC 現在知道 EID=0x10 的 ERoT 支援 PLDM 和 SPDM
→ 可以開始 SPDM Authentication 和 PLDM 操作
```

---

## 5. MCTP Routing（多跳路由）

### 5.1 DGX 中的 MCTP 拓樸

```
┌────────────────────────────────────────────────────┐
│                 DGX MCTP Topology                   │
│                                                     │
│              ┌────────────┐                        │
│              │    BMC     │ EID=0x08               │
│              │  (mctpd)  │ Bus Owner               │
│              └─────┬──────┘                        │
│                    │ I3C Bus 0                      │
│        ┌───────────┼───────────┐                   │
│        │           │           │                    │
│   ┌────┴────┐ ┌────┴────┐ ┌───┴─────┐             │
│   │  ERoT   │ │  ERoT   │ │  ERoT   │             │
│   │ GPU 0   │ │ GPU 1   │ │ GPU 2   │ ...         │
│   │ EID=0x10│ │ EID=0x11│ │ EID=0x12│             │
│   └─────────┘ └─────────┘ └─────────┘             │
│                                                     │
│                    │ I3C Bus 1                      │
│        ┌───────────┼───────────┐                   │
│        │           │           │                    │
│   ┌────┴────┐ ┌────┴────┐ ┌───┴─────┐             │
│   │  ERoT   │ │  ERoT   │ │  ERoT   │             │
│   │ GPU 4   │ │ GPU 5   │ │ NIC     │ ...         │
│   │ EID=0x14│ │ EID=0x15│ │ EID=0x20│             │
│   └─────────┘ └─────────┘ └─────────┘             │
└────────────────────────────────────────────────────┘

如果 BMC 有兩條 I3C Bus，BMC 自身就是 Bridge，
需要根據 Dest EID 決定 Forward 到哪條 Bus。
```

---

## 6. 面試題與深度解析

### Q1：請描述 MCTP 封包的結構，為什麼需要碎片化？ERoT 端碎片重組需要注意哪些安全問題？

**面試官的意圖**：考察你對 MCTP 封包格式的記憶精確度，以及從安全角度思考協定實作的能力。

#### 及格回答 (60 分)

```
MCTP 封包有 Header 和 Payload。Header 包含來源和目的地的 EID。
碎片化是因為底層 Bus 的 MTU 限制。
```

#### 良好回答 (80 分)

```
MCTP Transport Header 是 4 bytes：
  - Byte 0: Reserved(4b) + Header Version(4b, 固定 0x1)
  - Byte 1: Destination EID (8b)
  - Byte 2: Source EID (8b)
  - Byte 3: SOM(1b) + EOM(1b) + Seq(2b) + TO(1b) + Msg Tag(3b)

碎片化原因：
  不同的 Physical Binding 有不同的 MTU 限制。
  例如 SMBus 的 MTU 只有 64 bytes，而一個 PLDM FW Update 封包
  可能有數千 bytes → 必須拆成多個 Fragment。
  SOM/EOM 標記第一個和最後一個 Fragment，Seq 確保順序正確。

ERoT 端重組的安全問題：
  - Buffer Overflow：攻擊者發送超長的 Fragment 序列
    → 重組 Buffer 溢出 → 可能執行任意程式碼
    → 對策：嚴格限制 MCTP_MAX_MESSAGE_SIZE

  - Resource Exhaustion：持續發送 SOM=1 但永不發 EOM
    → 重組 Context 被佔用、SRAM 耗盡
    → 對策：每個 Context 有 Timeout，超時強制釋放

  - Seq Mismatch Attack：故意跳過 Seq
    → 可能導致組裝出損壞的訊息
    → 對策：Seq 不連續時丟棄整個訊息
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

碎片重組在 ERoT 上比在 BMC 上更危險：
  - BMC (Linux)：SRAM/DRAM 充裕，且有 ASLR + NX bit 保護
  - ERoT (MCU)：SRAM 可能只有 256KB，沒有 ASLR/NX
  - MCU 上的 Buffer Overflow = 直接控制 PC (程式計數器)

最佳實踐：
  1. 靜態配置 Reassembly Buffer（不用 malloc）
  2. 用 MPU (Memory Protection Unit) 保護 Buffer 邊界
  3. 限制同時進行的 Reassembly Context 數量
  4. 每個 Source EID 只允許一個活躍的 Reassembly

OpenBMC 對照：
  OpenBMC 的 libmctp 在 Linux 中做 reassembly，
  有 kernel 的記憶體保護。
  ERoT 端必須自己實作所有安全檢查 — 沒有 OS 保護網。

另外值得注意的是 Msg Tag + TO 的組合：
  TO=1 (Tag Owner) 表示這是 Requester 產生的 Tag，
  TO=0 表示 Responder 使用 Requester 的原始 Tag 回應。
  這確保 Response 能正確對應到 Request。
  如果實作錯誤（不驗證 Tag 匹配），可能導致 Response Confusion 攻擊。
```

**常見陷阱**：
1. 不知道 Seq 是 2-bit（只有 0-3 循環）→ 很多人以為是 8-bit
2. 混淆 EID 和 Physical Address → EID 是邏輯位址，跨 Binding 有效
3. 不知道 Message Type 在第一個 Fragment 的 Payload 開頭 → 只有 SOM=1 的 Fragment 有

**延伸追問**：
- 「MCTP over I3C 和 over SMBus 在碎片化行為上有什麼差異？」
  → I3C MTU 較大時，SPDM/PLDM 封包通常可減少碎片化；
  SMBus MTU 只有 64 bytes，幾乎每個訊息都要碎片化

---

### Q2：MCTP 的 EID 分配由誰負責？在 NVIDIA DGX 的多 ERoT 環境中，這個流程是怎麼運作的？

**面試官的意圖**：考察你對 MCTP Discovery/Topology 管理的了解。

#### 及格回答 (60 分)

```
EID 由 Bus Owner（通常是 BMC）負責分配。
BMC 用 Set Endpoint ID 命令分配 EID 給各個 Endpoint。
```

#### 良好回答 (80 分)

```
EID 分配流程：

1. BMC 作為 Bus Owner，在啟動時掃描所有 I3C Bus
2. 對每個 I3C Target，BMC 發送 MCTP Control Message：
   - Get Endpoint ID → 檢查是否已有 EID
   - Set Endpoint ID → 分配新的 EID
3. 分配完成後，BMC 建立 EID Routing Table：
   EID=0x10 → I3C Bus 0, Dynamic Address 0x30
   EID=0x11 → I3C Bus 0, Dynamic Address 0x31
   ...
4. 後續的 PLDM/SPDM 通訊都用 EID 定址

在 DGX 多 ERoT 環境中：
   - 8 個 GPU ERoT + NIC ERoT + NVSwitch ERoT...
   - BMC 可能有多條 I3C Bus，各 Bus 上連接不同的 ERoT
   - BMC 的 Routing Table 需要支援跨 Bus 轉發
   - 如果發往 EID=0x15 的訊息需要經過 Bus 1 → BMC 做 Bridge
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

EID 分配的邊界情況：
1. Hot-plug：如果 GPU 被熱插拔，ERoT 上線 → 需要重新分配 EID
   → 在 I3C 上，DAA 會自動偵測新 Target
   → BMC 偵測到新 I3C Target 後，發送 Set Endpoint ID

2. 靜態 vs 動態 EID：
   - 靜態：OEM 為每個元件預先分配固定 EID（寫入 ERoT 的配置）
     → 優點：Boot 快（不需要 Discovery）
     → 缺點：不靈活，更換元件需要更新配置
   - 動態：BMC 每次啟動時分配
     → 優點：彈性好
     → 缺點：需要 Discovery 階段，增加 Boot Time

3. OpenBMC 的 mctpd：
   - Linux kernel 5.15+ 有 MCTP 核心支援
   - mctpd (from openbmc/mctp) 負責 EID 分配和管理
   - 在 OpenBMC 上操作過 mctpd 的經驗可以直接描述
   
4. ERoT 端的職責：
   ERoT 不負責 EID 分配（它不是 Bus Owner），但需要：
   - 正確回應 MCTP Control Messages
   - 記住 BMC 分配給自己的 EID
   - 在 IBI 發出的回應中使用正確的 Source EID
```

---

> **下一篇**：[02-pldm.md](02-pldm.md) — PLDM 資料模型層

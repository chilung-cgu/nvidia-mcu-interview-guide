# Module 05：伺服器底層通訊標準 (DMTF Standards — MCTP / PLDM / SPDM)

> **JD 對應**：*Experience with DMTF PLDM, MCTP, SPDM specifications.*
>
> 這三個協定構成了 NVIDIA 平台中 BMC ↔ ERoT ↔ 被管理元件之間的完整通訊棧。
> MCTP 是傳輸層，PLDM 是資料模型層，SPDM 是安全層。
> 面試官會考察你對封包結構、狀態機、以及三者如何協同運作的理解。
> 你的 OpenBMC 經驗（libmctp、libpldm、pldmd）是極強的加分項。

---


## 零基礎入口

### 先備知識
了解封包、位址、基本協定分層。

### 白話版
DMTF 模組是管理平面語言：MCTP 負責送達，PLDM/SPDM 負責內容。

### OpenBMC 對照
OpenBMC 與 host/device 管理互通常依賴這三者，面試常考分層邏輯。

### 最小練習
畫出一個例子：同一條 MCTP 通道上同時承載 PLDM 與 SPDM。

### 常見卡點
把「傳輸層」和「協定語意層」混在一起講。

### 零基礎閱讀順序
1. [01-mctp.md](01-mctp.md)
2. [02-pldm.md](02-pldm.md)
3. [03-spdm.md](03-spdm.md)
4. [QA-notes.md](QA-notes.md)

### 建議花法
- 先學 MCTP（傳輸載體）再學 PLDM/SPDM（上層語意）
- PLDM command set 很多，第一輪先掌握 inventory/state sensor 類型即可
- SPDM transcript/key schedule 偏進階，先懂握手目的與失敗回復策略


## 查核註記（audit-modules-03-05）

- 已完成：用語去絕對化、核心流程補強、風險數值加註 `⚠️ 待查證`。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
- 仍需補證：效能數據（ms 級延遲）、部分容量與平台參數（MTU/OTP/Flash page）需以目標平台文件或實測覆核。
- 閱讀建議：先依零基礎路徑建立全局，再回到各篇的 `⚠️ 待查證` 條目補齊來源。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。

## 本模組架構

| 檔案 | 主題 | 說明 |
|------|------|------|
| [01-mctp.md](01-mctp.md) | MCTP 傳輸層 | 封包結構、Binding（I3C/SMBus/PCIe）、路由、碎片重組 |
| [02-pldm.md](02-pldm.md) | PLDM 資料模型層 | Type 分類、FW Update (Type 5)、Monitoring (Type 2)、訊息格式 |
| [03-spdm.md](03-spdm.md) | SPDM 安全層 | Authentication 流程、Key Exchange、Secured Messages |
| [QA-notes.md](QA-notes.md) | 綜合面試題庫 | 跨協定整合設計題、封包解析題 |

---

## 核心知識點速覽

### 協定棧全景圖

```
┌─────────────────────────────────────────────────────────────┐
│                    DMTF 協定棧                               │
│                                                              │
│  ┌───────────────────────────────────────────────────┐      │
│  │  Application Layer                                 │      │
│  │  ┌─────────────┐  ┌───────────┐  ┌─────────────┐ │      │
│  │  │ PLDM        │  │ SPDM      │  │ MCTP Control│ │      │
│  │  │ (Type 1-6)  │  │ (Auth +   │  │ (Discovery) │ │      │
│  │  │             │  │  Session)  │  │             │ │      │
│  │  └──────┬──────┘  └─────┬─────┘  └──────┬──────┘ │      │
│  │         │               │               │         │      │
│  │         └───────────────┼───────────────┘         │      │
│  │                         │                          │      │
│  │              Message Type 識別                     │      │
│  │              PLDM=0x01, SPDM=0x05, Control=0x00   │      │
│  └─────────────────────────┼─────────────────────────┘      │
│                             │                                │
│  ┌─────────────────────────┼─────────────────────────┐      │
│  │  MCTP Transport Layer   │                          │      │
│  │  - Header (SOM/EOM/Seq) │                          │      │
│  │  - Fragmentation        │                          │      │
│  │  - Endpoint ID (EID)    │                          │      │
│  └─────────────────────────┼─────────────────────────┘      │
│                             │                                │
│  ┌─────────────────────────┼─────────────────────────┐      │
│  │  Physical Binding       │                          │      │
│  │  ┌──────┐  ┌──────┐  ┌──────┐  ┌──────┐          │      │
│  │  │SMBus │  │ I3C  │  │ PCIe │  │ USB  │          │      │
│  │  │      │  │(主要)│  │      │  │      │          │      │
│  │  └──────┘  └──────┘  └──────┘  └──────┘          │      │
│  └───────────────────────────────────────────────────┘      │
└─────────────────────────────────────────────────────────────┘
```

> **白話總結**：MCTP 是「信封」（負責寫地址、拆分大件包裹），
> PLDM 是「信件內容」（定義怎麼寫韌體更新請求、怎麼讀 Sensor），
> SPDM 是「封蠟」（確保信件沒被拆開、寄信人是真的）。

### 面試必考排名

| 排名 | 考點 | 出現率 |
|------|------|--------|
| 1 | MCTP 封包結構與碎片重組機制 | 幾乎必考 |
| 2 | SPDM Authentication 完整流程 | 幾乎必考 |
| 3 | PLDM FW Update 狀態機 | 非常高 |
| 4 | MCTP Endpoint ID (EID) 的作用 | 高 |
| 5 | SPDM vs TLS 的差異 | 高 |
| 6 | PLDM Type 分類（Type 0-6） | 中高 |
| 7 | MCTP over I3C Binding 的特殊性 | 中 |

### OpenBMC 經驗對照

| OpenBMC 元件 | DMTF 標準 | ERoT 端對應 |
|-------------|-----------|-------------|
| `libmctp` / `mctpd` | MCTP Transport | ERoT 端的 MCTP Stack（通常 from scratch 或用 libmctp port） |
| `libpldm` / `pldmd` | PLDM messaging | ERoT 端的 PLDM Responder |
| `pldm-fw-update` (phosphor-pldm) | PLDM Type 5 (FW Update) | ERoT 端的 FW Update Agent |
| `sensorservice` / `pdr-manager` | PLDM Type 2 (Monitoring) | ERoT 端的 Sensor 回報 |
| — (BMC 端可能尚未實作) | SPDM | ERoT 端的 SPDM Responder（**核心新技能**）|
| `mctp-i2c` kernel driver | MCTP over SMBus | ERoT 端 MCTP over I3C（Binding 不同）|

> **關鍵差異**：在 OpenBMC 上你是 **PLDM Requester / SPDM Requester** 端（主動發起），
> 在 ERoT 上你是 **PLDM Responder / SPDM Responder** 端（被動回應）。角色互換！

---

> **下一模組**：[06-dgx-gpu-architecture](../06-dgx-gpu-architecture/README.md) — DGX 與 GPU 系統架構

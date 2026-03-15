# OpenBMC 經驗轉化為 MCU/ERoT 優勢

> 這個轉換不是「從零開始」。你的 OpenBMC 經驗在多個面向是 **直接可遷移的優勢**。
> 關鍵是：你要能在面試中清晰地表達出來。

---


## 零基礎入口

### 先備知識
了解 OpenBMC 基本子系統（sensor、firmware update、dbus）。

### 白話版
你的優勢不是「我會 OpenBMC」，而是「我處理過真實硬體邊界條件」。把這件事翻譯成 MCU 語言即可。

### OpenBMC 對照
例如你在 OpenBMC 做韌體更新 rollback；對照 MCU 可說明 dual-bank/boot fallback 思維。

### 最小練習
列出 2 個 OpenBMC 經驗，分別改寫成「MCU 面試官聽得懂」的 STAR 故事。

### 常見卡點
描述經驗時太偏平台細節（Yocto/DBus 名詞），忽略可遷移的工程能力。

## 1. 可遷移經驗對照表

| OpenBMC 經驗 | 在 MCU/ERoT 世界的對應價值 |
|-------------|--------------------------|
| 理解 BMC 的角色（平台管理、OOB 管理） | MCU 在 DGX 中就是「Board-level 的 BMC」，概念相同 |
| 熟悉 IPMI / Redfish | NVIDIA 用 PLDM/MCTP 替代 IPMI，但「平台管理」的概念相通 |
| 了解 I2C/SPI 在 Linux 層的操作 | 現在要「往下走一層」，直接操作 Register |
| 寫過 phosphor-dbus-interfaces | 理解 Service-oriented Architecture，MCTP Endpoint 概念類似 |
| 處理過 Firmware Update (phosphor-bmc-code-mgmt) | PLDM FW Update 的邏輯幾乎相同，只是協定不同 |
| 接觸過 Secure Boot (U-Boot verified boot) | ERoT Secure Boot 是「同一套思想的極致展現」 |
| 用過 Yocto/BitBake build system | MCU 用 CMake/Kconfig (Zephyr) 或 IDE，更簡單 |

**面試中的正確論述**：

> 「我在 OpenBMC 工作了 N 年，深刻理解平台管理的全貌 — 從 Sensor Monitoring 到 Firmware Update 到 Secure Boot。
> 現在我想往下走一層，從 Linux User Space 深入到 RTOS/Bare-metal，直接與硬體對話。
> 我認為我的系統層級思維是我最大的優勢，因為我不只會寫 MCU 程式碼，
> 我還能站在整個伺服器管理架構的高度，理解每一行 MCU firmware 在整個生態系中的意義。」

---

## 2. NVIDIA MCU Firmware 的技術棧全景圖

```
┌──────────────────────────────────────────────────────────────────┐
│                    NVIDIA DGX Server / GPU Module               │
│                                                                  │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────────────────┐  │
│  │  Host CPU   │  │  BMC        │  │  GPU Module             │  │
│  │  (x86)      │  │  (OpenBMC)  │  │  ┌───────────────────┐  │  │
│  │             │  │             │  │  │  ERoT MCU          │  │  │
│  │             │  │             │  │  │  (Cortex-M)        │  │  │
│  │             │  │             │  │  │                     │  │  │
│  │             │  │  PLDM/MCTP  │◄─┤  │  - Secure Boot     │  │  │
│  │             │  │  over       │  │  │  - FW Attestation   │  │  │
│  │             │  │  I2C/I3C    │  │  │  - Thermal Monitor  │  │  │
│  │             │  │             │  │  │  - SPDM Responder   │  │  │
│  │             │  │             │  │  │  - PLDM T5 (FWU)    │  │  │
│  │             │  │             │  │  │                     │  │  │
│  │  SPDM       │  │             │  │  │  FreeRTOS / Zephyr  │  │  │
│  │  Requester  │──┤             │──┤  │  Bare-metal HAL     │  │  │
│  │             │  │             │  │  │  I2C/I3C/SPI Driver │  │  │
│  └─────────────┘  └─────────────┘  │  └───────────────────┘  │  │
│                                     └─────────────────────────┘  │
└──────────────────────────────────────────────────────────────────┘
```

> **白話總結**：NVIDIA MCU Firmware Engineer 寫的程式碼，跑在 GPU 模組上的小型 Cortex-M 微控制器中。
> 這顆 MCU 負責 GPU 的「安全管家」角色：驗證韌體完整性、對外回應安全認證挑戰 (SPDM)、
> 監控溫度/電壓、處理韌體更新。它透過 I2C/I3C 與主板上的 BMC 溝通，使用 MCTP 封包格式、PLDM 資料模型。

---

## 3. 學習路徑建議

根據你的背景，建議的攻略順序（已融入本指南的模組編號）：

```
Phase 1: 補強硬底子（2-3 週）
├── Module 01: C/C++ 白板題特訓（每天至少 2 題）
├── Module 02: MCU 暫存器操作與中斷處理
└── Module 03: RTOS 核心機制

Phase 2: 攻克差異化核心（2-3 週）
├── Module 04: 硬體資安 & ERoT（這是 NVIDIA 最看重的）
├── Module 05: DMTF 標準 (SPDM/MCTP/PLDM)
└── Module 06: DGX/GPU 系統架構

Phase 3: 補齊規範與工具（1 週）
├── Module 07: 軟體安全規範 (MISRA C, Ada/Spark)
└── Module 08: 除錯工具 (JTAG, 示波器, 邏輯分析儀)

Phase 4: 實戰演練（1-2 週）
├── Module 09: 行為面試準備
└── Module 10: 模擬面試（白板 + 系統設計）
```

---

## 面試題

### Q1：在你的 OpenBMC 經驗中，有沒有哪個問題如果發生在 MCU 上會更難處理？

#### 面試官的意圖

看你能否基於真實經驗做深度對比分析，而不是只背教科書。

#### 答題策略

從你的實際 OpenBMC 經驗中選一個真實案例，然後分析它在 MCU 上的差異。以下是範本：

> 「在 OpenBMC 中，我遇到過一個 Memory Leak 問題：某個 D-Bus handler 在每次收到 PropertiesChanged signal 時
> 都會 new 一個物件但忘記 delete。我們用 Valgrind 掃了一下就找到了，修復後重啟 daemon 即可。
>
> 如果同樣的問題發生在 MCU 上：
>
> 1. **找不到**：沒有 Valgrind 可以用。你只能透過定期列印 Heap 剩餘量（如果你用了 Heap 的話），或者等系統在運行幾天後突然掛掉
> 2. **沒有安全網**：Linux 上 Process 吃光記憶體，OOM Killer 會殺掉它。MCU 上 Heap 耗盡，`malloc` 返回 NULL，如果你沒檢查就直接 dereference = Hard Fault
> 3. **影響範圍**：Linux 上只有那個 daemon 掛。MCU 上整台設備需要 Watchdog Reset
>
> 這就是為什麼 MCU 開發嚴格禁止動態記憶體配置 — 它不是『不好用』，而是『一旦出問題，你找不到也救不回』。」

---

### Q2：如果讓你從零設計一個 MCU-based 的 Sensor Monitoring 系統，你會怎麼規劃軟體架構？

#### 面試官的意圖

系統設計題（System Design），測試你是否能把 MCU 的限制條件融入整體架構思維。

#### 標準答案框架

> 「基於我在 OpenBMC 中開發 Sensor Monitoring 的經驗，但轉換到 MCU/RTOS 環境，我的架構規劃如下：」

```
┌──────────────────────────────────────────────────┐
│                  RTOS Scheduler                   │
│                                                    │
│  ┌──────────────┐  ┌──────────────┐  ┌─────────┐ │
│  │ Sensor Task  │  │ Comm Task    │  │ Monitor │ │
│  │ (Low Prio)   │  │ (Med Prio)   │  │ Task    │ │
│  │              │  │              │  │ (High)  │ │
│  │ - 輪詢 ADC   │  │ - 處理 I2C  │  │ - WDT   │ │
│  │ - 讀 I2C     │  │   Master     │  │ - Stack │ │
│  │   Sensor     │  │   Request    │  │   Check │ │
│  │ - 更新       │  │ - MCTP/PLDM  │  │ - Error │ │
│  │   Sensor DB  │  │   Response   │  │   Log   │ │
│  └──────┬───────┘  └──────┬───────┘  └─────────┘ │
│         │                  │                       │
│    ┌────▼──────────────────▼────┐                  │
│    │     Shared Sensor DB       │                  │
│    │  (靜態配置, Mutex 保護)     │                  │
│    └────────────────────────────┘                  │
│                                                    │
│  ┌──────────────────────────────────────────────┐ │
│  │              HAL Layer                        │ │
│  │  ADC Driver │ I2C Driver │ SPI Driver │ GPIO │ │
│  └──────────────────────────────────────────────┘ │
└──────────────────────────────────────────────────┘
```

**關鍵設計決策**：

| 決策點 | 我的選擇 | 理由 |
|--------|----------|------|
| 記憶體配置 | 全部靜態配置 | 避免 Heap 碎片化 |
| Sensor 數量 | 編譯期 `#define MAX_SENSORS 32` | 避免動態陣列 |
| Sensor 輪詢方式 | Timer-triggered, Round-robin | 確保確定性 |
| Task 間通訊 | Queue + Mutex 保護的共享結構 | 比純 Queue 高效 |
| 異常處理 | Sensor Fail → 記錄 + 通知 BMC + 啟用備援值 | 不能因為一個 Sensor 掛掉而影響整個系統 |
| 與 BMC 通訊 | MCTP over I2C/I3C, PLDM Type 2 (Monitoring) | 符合 NVIDIA 架構 |

**和 OpenBMC Sensor Monitoring 的差異點**：

| 面向 | OpenBMC | MCU |
|------|---------|-----|
| Sensor 資料儲存 | D-Bus Property (in-process memory) | 靜態結構體陣列 (SRAM) |
| Threshold 檢查 | phosphor-watchdog / Redfish EventLog | 直接在 ISR 或 Task 中比較 |
| 告警通知 | D-Bus Signal → Redfish Event | PLDM Alert → BMC |
| 新增 Sensor | 修改 Entity-Manager JSON, 動態探測 | 編譯期靜態定義 |

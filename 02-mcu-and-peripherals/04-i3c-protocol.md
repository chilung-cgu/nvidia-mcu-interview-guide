# I3C 協定 — NVIDIA 重點考題

> **JD 特別強調 I3C**。I3C 是 MIPI Alliance 制定的下一代感測器介面標準，
> 在 NVIDIA DGX/GPU 模組中被大量使用。這是與傳統 BMC 工程師拉開差距的關鍵技術點。

---


## 零基礎入口

### 先備知識
I2C 基礎、push-pull/open-drain 差異。

### 白話版
I3C 是 I2C 的現代化版本：更快、可動態位址、支援 in-band interrupt。

### OpenBMC 對照
在新平台 OpenBMC 中，I3C 常用於高速管理感測器，設計上要兼容舊 I2C 裝置。

### 最小練習
列出 I2C 與 I3C 在 addressing、speed、interrupt 機制的三項差異。

### 常見卡點
把 I3C 當成「只是更快 I2C」，忽略 CCC/IBI 流程。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. I3C vs I2C 核心差異

| 特性 | I2C | I3C |
|------|-----|-----|
| **線路** | SCL + SDA (Open-Drain) | SCL + SDA (Push-Pull + Open-Drain 混合) |
| **速率** | 100K / 400K / 1M Hz | 依 mode（SDR/HDR）與實作而異；一般會比 I2C 更高，但**不建議背固定數字** |
| **定址** | 7-bit 靜態 (硬體設定) | 7-bit **動態分配** (DAA) |
| **中斷通知** | 需要額外的 IRQ pin | **In-Band Interrupt (IBI)** — 不需額外線 |
| **Hot-Join** | 不支援 | 支援（裝置可在執行時加入匯流排） |
| **向後相容** | - | 可與部分 Legacy I2C 裝置共存（有條件） |
| **供電** | 無標準 | 支援 (可選) |
| **資料保護** | SMBus PEC (可選) | 依 mode 與裝置能力而異（規格定義 + 實作落差都要考慮） |
| **廣播** | 無 | Common Command Code (CCC) |

> 參考（可公開）：
> - MIPI Alliance 規格總覽（I3C 規格屬其中一項；詳細條文通常需依 MIPI 發布版本為準）：<https://www.mipi.org/specifications>
> - DMTF：MCTP over I3C Transport Binding（雖為 MCTP binding，但可作為「平台管理領域確實使用 I3C」的公開佐證）：<https://www.dmtf.org/dsp/DSP0233>

---

## 2. I3C 的三大關鍵創新

### 2.1 In-Band Interrupt (IBI)

```
傳統 I2C：Slave 需要中斷 Master 時
┌────────┐  IRQ pin  ┌────────┐
│ Master │◄──────────│ Slave  │   ← 需要額外的硬體線路
│        │  I2C bus  │        │      每個 Slave 一條 IRQ line
└────────┘◄─────────►└────────┘

I3C IBI：Slave 透過 SDA 線發送中斷
┌────────┐           ┌────────┐
│ Master │           │ Slave  │   ← 只需要 SCL + SDA 兩條線
│        │◄─────────►│        │      Slave 在 Bus Idle 時
└────────┘  I3C bus  └────────┘      拉低 SDA 請求中斷
```

**IBI 流程**：
1. Slave 偵測到 Bus Idle（SCL 和 SDA 都是 High）
2. Slave 將 SDA 拉低，發起 Start Condition
3. Slave 發送自己的動態位址 + IBI 數據
4. Master 決定是否 ACK（接受）或 NACK（拒絕）
5. ACK 後 Slave 可以傳送 IBI Payload（長度依裝置能力與協定限制）

> **對 NVIDIA MCU 的意義**：GPU 模組上有大量 Sensor（溫度、電壓、電流）。
> 傳統 I2C 架構需要每個 Sensor 一條 IRQ 線，或者 Master 定期輪詢。
> I3C IBI 讓 Sensor 主動通知 MCU「我有異常數據需要你處理」，
> 大幅減少佈線複雜度和輪詢開銷。

### 2.2 Dynamic Address Assignment (DAA)

```
I2C：每個 Slave 的位址在硬體上固定（焊接或 pin strap）
     如果兩個相同的 Sensor 用同一顆 IC → 位址衝突！

I3C DAA 流程：
1. Master 發送 ENTDAA (Enter DAA) CCC
2. 每個 Slave 回報自己的 48-bit Provisional ID
3. Master 為每個 Slave 分配一個唯一的 7-bit 動態位址
4. Slave 儲存並使用這個動態位址

好處：
- 不需要位址 pin strap
- 可以在同一匯流排上使用多個相同的 IC
- 支援 Hot-Join（新裝置隨時加入）
```

### 2.3 Common Command Code (CCC)

I3C 定義了一組標準化的廣播命令：

| CCC | 說明 | 用途 |
|-----|------|------|
| `ENEC` | Enable Events Command | 啟用 Slave 的 IBI |
| `DISEC` | Disable Events Command | 禁用 Slave 的 IBI |
| `ENTDAA` | Enter DAA | 啟動動態位址分配 |
| `RSTDAA` | Reset DAA | 重置所有動態位址 |
| `SETMWL` | Set Max Write Length | 設定最大寫入長度 |
| `SETMRL` | Set Max Read Length | 設定最大讀取長度 |
| `GETMWL` | Get Max Write Length | 查詢最大寫入長度 |
| `GETPID` | Get Provisional ID | 取得 Slave 的 48-bit ID |
| `GETBCR` | Get Bus Characteristics Register | 查詢匯流排特性 |
| `GETDCR` | Get Device Characteristics Register | 查詢裝置特性 |

---

## 3. I3C 與 I2C 混合匯流排

```
I3C Bus
┌──────────────────────────────────────────┐
│                                          │
│  ┌─────────┐  ┌─────────┐  ┌─────────┐ │
│  │ I3C     │  │ I3C     │  │ Legacy  │ │
│  │ Master  │  │ Slave   │  │ I2C     │ │
│  │ (MCU)   │  │ (新 IC)  │  │ Slave   │ │
│  │         │  │         │  │ (舊 IC)  │ │
│  │ Push-   │  │ DAA     │  │ 靜態    │ │
│  │ Pull    │  │ 動態位址 │  │ 位址     │ │
│  └─────────┘  └─────────┘  └─────────┘ │
│                                          │
│  ⚠️ 混合模式下，SCL 驅動方式會降速       │
│     以適應 I2C Slave 的 Open-Drain 需求   │
└──────────────────────────────────────────┘
```

> **實務考量**：I3C 可與 Legacy I2C 共存，但混合匯流排上的 I2C Slave 不支援 IBI 和 DAA。
> Master 需要維護兩份設備清單：I3C 設備（動態位址）和 Legacy I2C 設備（靜態位址）。

---

## 4. I3C 在 NVIDIA DGX 中的角色

```
DGX GPU Module 中的 I3C 匯流排拓樸（推測）：

ERoT MCU (I3C Master)
    │
    ├── I3C Bus 1: GPU 溫度/電壓 Sensors (IBI 通知異常)
    │   ├── Temp Sensor 1 (DAA: 0x08)
    │   ├── Temp Sensor 2 (DAA: 0x09)
    │   └── Voltage Monitor (DAA: 0x0A)
    │
    ├── I3C Bus 2: NVSwitch 管理介面
    │   └── NVSwitch MCU (DAA: 0x0C)
    │
    └── I2C/I3C Bus 3: 連接到 BMC
        └── BMC (OpenBMC, 作為 I2C/I3C Master 或 Slave)
            透過 MCTP over I3C 通訊
```

---

## 面試題

### Q1：I3C 的 In-Band Interrupt (IBI) 是什麼？與傳統 IRQ pin 比有什麼優勢？

#### 標準答案

> 「IBI 讓 I3C Slave 透過 SDA 線本身來通知 Master 有事件需要處理，不需要額外的硬體中斷線。
>
> 優勢：
> 1. **減少佈線**：在 GPU 模組這種高密度 PCB 上，每少一條線就多一分設計彈性
> 2. **可擴展**：不管有多少 Slave，都使用同一條 SDA 線通知中斷
> 3. **帶 Payload**：IBI 可攜帶事件資料，
>    Master 有機會不必再額外讀取就先做快速判斷（長度上限以規範與裝置實作為準）
> 4. **優先級**：Master 可以根據 Slave 的動態位址決定 IBI 的優先級」

### Q2：I3C 的 DAA (Dynamic Address Assignment) 怎麼運作？解決了 I2C 的什麼問題？

#### 標準答案

> 「I2C 的 7-bit 位址是在硬體上固定的，通常由 IC 的 address pin strap 決定。
> 如果一條匯流排上需要多個相同型號的 Sensor，位址就會衝突。
>
> I3C 的 DAA 流程：
> 1. Master 發送 ENTDAA CCC（廣播）
> 2. 所有尚未分配位址的 Slave 用自己的 48-bit Provisional ID（廠商 ID + 零件 ID）回應
> 3. 透過仲裁機制，一次只有一個 Slave 勝出
> 4. Master 為勝出的 Slave 分配一個 7-bit 動態位址
> 5. 重複步驟 2-4 直到所有 Slave 都被分配位址
>
> 這完全消除了 I2C 的位址衝突問題，而且支援 Hot-Join — 新裝置可以隨時加入匯流排。」

### Q3：如果你的 MCU 是 I3C Master，同一條匯流排上有 I3C 和 Legacy I2C 設備，你需要注意什麼？

#### 標準答案

> 「主要注意四點：
>
> 1. **速率與時序限制**：Legacy I2C 裝置通常只能跑 I2C 模式（例如 100k/400k/1MHz）。
>    混合匯流排時，主控器需確保對 Legacy 裝置的傳輸符合 I2C 電氣/時序要求。
>
> 2. **位址管理**：I3C 設備用 DAA 分配動態位址，I2C 設備用靜態位址。
>    Master 的 Device Table 要維護兩種設備。
>
> 3. **IBI 支援**：I2C Slave 不支援 IBI，如果需要異步通知，仍然需要傳統 IRQ pin。
>
> 4. **CCC 與共存策略**：CCC 是 I3C 裝置語意，Legacy I2C 不解析 CCC。
>    主控器必須依控制器能力選擇正確傳輸型態，避免 legacy 裝置誤判 bus 狀態。」

> 混合匯流排的限制通常取決於兩件事：**(1) 目標 I3C controller 的硬體能力/勘誤**、**(2) MIPI I3C 規範對 Mixed Bus 的要求**。實作前務必對照目標 MCU reference manual（I3C controller 章節）與 MIPI I3C 規範。公開入口可參考：https://www.mipi.org/specifications

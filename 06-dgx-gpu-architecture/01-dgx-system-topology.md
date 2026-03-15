# DGX 系統拓樸 — MCU 在 Server 中的分佈

## 零基礎入口

### 先備知識

- 知道「伺服器」內有 CPU、GPU、網卡等元件即可。
- 理解「拓樸」就是元件怎麼連線，不是只看規格表數字。
- 先有概念：BMC 管理整機，MCU/ERoT 負責板上安全與控制。

### 白話版

把 DGX 想成大型交通樞紐：GPU 是主線列車、NVSwitch 是轉運站、NVLink 是軌道、BMC/MCU 是調度中心。這篇的重點是「誰跟誰相連、誰負責開機順序、哪裡出錯會拖垮整機」。面試時你不需要背每條連線寬度，但要能說清楚拓樸如何影響效能與故障隔離。

### OpenBMC 對照

- 在 OpenBMC 角度，BMC 透過 D-Bus service 管理電源、感測器、事件。
- 與 DGX 拓樸對應時，可把 GPU board controller 視為「被管理節點」，重點是狀態回報與 power sequencing。
- 若你做過 `xyz.openbmc_project.State.*` 或 sensor 服務，可直接類比到本文的開機與健康狀態流。

### 最小練習

1. 用 5 分鐘手畫一張「CPU/GPU/NVSwitch/BMC/ERoT」方塊圖。
2. 在圖上標註兩條路徑：資料路徑（高頻寬）與管理路徑（低頻寬控制）。
3. 練習口述 60 秒：某張 GPU 卡失效時，系統如何進入 degraded mode。

### 常見卡點

- 把「資料平面」和「管理平面」混為一談，導致回答失焦。
- 只背拓樸名詞，不會講拓樸對 latency/throughput 的實際影響。
- 忽略 power sequencing，無法解釋為什麼上電順序錯就會整機不穩。

> ⚠️ 進階補充：下方 NVLink/NVSwitch 與面試深度題段落偏進階，第一次閱讀可先抓拓樸角色與啟動順序，第二輪再看細節。


> 理解 DGX 系統拓樸是面試中展示「系統視角」的關鍵。
> 你不需要記住每個訊號的 Pin 腳，但需要知道 MCU/ERoT 的數量、位置和職責。

---

## 1. DGX 系統概覽

### 1.1 DGX H100 系統架構（概念模型）

> ⚠️ **待查證**：下圖為教學化概念拓樸，不代表所有 DGX SKU/世代的實際配線與元件數量。  
> 待補來源：NVIDIA DGX 系列官方 Architecture/Platform 文件。

```
┌──────────────────────────────────────────────────────────────────┐
│                      DGX H100 Server                              │
│                                                                    │
│  ┌────────────────────────────────────────────────────────┐      │
│  │  Baseboard (主機板)                                     │      │
│  │                                                         │      │
│  │  ┌─────┐  ┌─────┐                                     │      │
│  │  │ CPU │  │ CPU │  x2 (Grace or x86)                   │      │
│  │  │  0  │  │  1  │                                      │      │
│  │  └──┬──┘  └──┬──┘                                     │      │
│  │     │PCIe    │PCIe                                     │      │
│  │  ┌──┴────────┴──┐                                     │      │
│  │  │  PCIe Switch  │                                     │      │
│  │  └──────┬───────┘                                     │      │
│  │         │                                              │      │
│  │  ┌──────┴──────┐     ┌────────────┐                  │      │
│  │  │    BMC      │────→│  Baseboard │                   │      │
│  │  │  (OpenBMC)  │     │  ERoT MCU  │                   │      │
│  │  └──────┬──────┘     └────────────┘                   │      │
│  │         │ I3C / MCTP                                   │      │
│  └─────────┼──────────────────────────────────────────────┘      │
│            │                                                      │
│  ┌─────────┼──────────────────────────────────────────────┐      │
│  │  GPU Module Tray (GPU 模組托盤)                         │      │
│  │         │                                               │      │
│  │  ┌──────┴──────────────────────────────────────┐      │      │
│  │  │  I3C Bus                                     │      │      │
│  │  │                                              │      │      │
│  │  │  ┌─────────┐ ┌─────────┐     ┌─────────┐  │      │      │
│  │  │  │ GPU 0   │ │ GPU 1   │ ... │ GPU 7   │  │      │      │
│  │  │  │┌──────┐ │ │┌──────┐ │     │┌──────┐ │  │      │      │
│  │  │  ││ERoT 0│ │ ││ERoT 1│ │     ││ERoT 7│ │  │      │      │
│  │  │  │└──────┘ │ │└──────┘ │     │└──────┘ │  │      │      │
│  │  │  └────┬────┘ └────┬────┘     └────┬────┘  │      │      │
│  │  │       │NVLink     │NVLink         │NVLink  │      │      │
│  │  │  ┌────┴───────────┴───────────────┴────┐   │      │      │
│  │  │  │         NVSwitch x4                  │   │      │      │
│  │  │  │  ┌────────┐  ┌────────┐              │   │      │      │
│  │  │  │  │NVS ERoT│  │NVS ERoT│  ...        │   │      │      │
│  │  │  │  └────────┘  └────────┘              │   │      │      │
│  │  │  └──────────────────────────────────────┘   │      │      │
│  │  └──────────────────────────────────────────────┘      │      │
│  │                                                         │      │
│  │  ┌──────────┐  ┌──────────┐                            │      │
│  │  │ NIC 0    │  │ NIC 1    │  (ConnectX-7)             │      │
│  │  │┌───────┐ │  │┌───────┐ │                            │      │
│  │  ││NIC    │ │  ││NIC    │ │                            │      │
│  │  ││ERoT   │ │  ││ERoT   │ │                            │      │
│  │  │└───────┘ │  │└───────┘ │                            │      │
│  │  └──────────┘  └──────────┘                            │      │
│  └─────────────────────────────────────────────────────────┘      │
└──────────────────────────────────────────────────────────────────┘
```

### 1.2 MCU/ERoT 計數（概估）

| 元件 | 數量 | ERoT/MCU | 職責 |
|------|------|----------|------|
| GPU (H100) | 8（常見 SXM 配置） | 每個 GPU 1 個 ERoT（常見設計） | GPU 韌體保護、Attestation |
| NVSwitch | 4 | 每個 NVSwitch 1 個 ERoT | NVSwitch FW 保護 |
| NIC (ConnectX-7) | 2 | 每個 NIC 1 個 ERoT | NIC FW 保護 |
| Baseboard | 1 | Baseboard MCU/ERoT | CPU BIOS 保護、Power Sequencing |
| BMC | 1 | N/A（通常具備 Secure Boot）| 整體管理者 |
| **合計** | | **~15 個 ERoT/MCU** | |

> ⚠️ **待查證**：上表數量為面試口語化估算，實際會隨 SKU、板卡版本、是否整合某些安全功能而異。  
> 待補來源：NVIDIA 官方 BOM / Service Manual / Platform Security 文件。
>
> **面試要點**：一台高階 DGX 可能有 **十幾個 ERoT/MCU 級管理節點**，你的工作通常會覆蓋其中一部分韌體與其管理整合。
> BMC 透過 MCTP/SPDM/PLDM 跟每一個溝通 — 這是規模化的設計挑戰。

---

## 2. NVLink 與 NVSwitch

### 2.1 基本概念

```
NVLink：NVIDIA 自家的高速 GPU-to-GPU 互連技術。
  - 相較傳統 PCIe 連線可提供更高 GPU 互連頻寬（實際數值依 GPU 世代而變）
  - 用於 GPU 之間直接通訊（不經過 CPU）
  - AI 訓練中，8 顆 GPU 需要頻繁交換 Gradient 資料

NVSwitch：連接所有 GPU 的高速交換器。
  - 讓每個 GPU 可以直接跟任何其他 GPU 通訊
  - 在常見 DGX H100 8-GPU 拓樸中可見 4 個 NVSwitch

與 ERoT 的關係：
  - NVSwitch 上也有 ERoT → 保護 NVSwitch 韌體
  - ERoT 不處理 NVLink 資料流（太快了，ERoT 只做管理）
  - ERoT 管理的是 NVSwitch 的「管理韌體」，不是「資料平面」
```

### 2.2 ERoT 不需要理解的部分

```
面試中不需要（也不會考）：
  ❌ NVLink 的電氣規格（差分對、均衡器設定）
  ❌ CUDA 核心架構（SM、Warp、Thread）
  ❌ GPU 記憶體架構（HBM、L1/L2 Cache）
  ❌ AI 模型的訓練演算法

面試中需要知道的：
  ✅ NVLink 連接的拓樸（All-to-All via NVSwitch）
  ✅ 每個元件上有 ERoT
  ✅ ERoT 保護的是「管理韌體」不是「計算功能」
  ✅ Power Sequencing：GPU 上電順序由 ERoT/CPLD 控制
```

---

## 3. Power Sequencing（電源時序控制）

### 3.1 為什麼 ERoT 參與 Power Sequencing

```
安全啟動的一般前提：ERoT 通常需要在被保護元件之前完成初始化與最小驗證。

（以下時間軸為示意，非產品規格承諾）：
  t=0ms     電源供應開始
  t=10ms    ERoT MCU 上電 → 開始 Secure Boot
  t=50ms    ERoT 完成自身 Secure Boot
  t=50-200ms ERoT 讀取並驗證受保護韌體
  t=200ms   驗證通過 → ERoT 釋放 Reset line
  t=200ms+  被保護元件開始啟動（使用已驗證韌體）

如果 ERoT 和 GPU 同時上電？
  → GPU 可能在 ERoT 完成驗證前就讀取了 SPI Flash
  → 如果 Flash 已被竄改，GPU 會執行惡意韌體
  → Secure Boot 形同虛設
```

### 3.2 Reset 控制

```c
// ERoT 控制被保護元件的 Reset line

// 上電時：ERoT 將 GPU Reset line 拉低（阻止 GPU 啟動）
void erot_early_init(void) {
    // 阻止被保護元件啟動
    gpio_set(GPU_RESET_N, GPIO_LOW);  // Reset = Active Low
    gpio_set(GPU_SPI_MUX_SEL, EROT_OWNS_FLASH);
}

// Secure Boot 驗證通過後：釋放 Reset
void erot_release_protected_device(void) {
    // 將 SPI Mux 切回 GPU（讓 GPU 可以讀取已驗證的 Flash）
    gpio_set(GPU_SPI_MUX_SEL, GPU_OWNS_FLASH);
    
    // 延遲確保 Mux 切換穩定
    delay_ms(1);
    
    // 釋放 Reset → GPU 開始啟動
    gpio_set(GPU_RESET_N, GPIO_HIGH);
}
```

---

## 4. 面試題與深度解析

### Q1：請描述 NVIDIA DGX 伺服器中的 MCU/ERoT 分佈，以及 BMC 和 ERoT 的職責劃分

**面試官的意圖**：考察你是否理解整個系統的 Big Picture，而不只是孤立地看 ERoT。

#### 及格回答 (60 分)

```
DGX 有多個 GPU，每個 GPU 有一個 ERoT。BMC 管理整台伺服器。
```

#### 良好回答 (80 分)

```
以常見 DGX H100 8-GPU 配置為例，MCU/ERoT 分佈可描述為：
  - 8 個 GPU ERoT → 保護 GPU BIOS
  - 4 個 NVSwitch ERoT → 保護 NVSwitch FW
  - 2 個 NIC ERoT → 保護 NIC FW
  - 1 個 Baseboard MCU → Power Sequencing、BIOS 保護
  - 1 個 BMC → 整體管理

BMC 與 ERoT 的職責劃分：
  BMC：管理者角色
    - 透過 SPDM 驗證所有 ERoT 的身分（Attestation）
    - 透過 PLDM 收集 Sensor 資料和推送韌體更新
    - 對外暴露 Redfish/IPMI 管理介面
    - 運行 Linux (OpenBMC)

  ERoT：保鑣角色
    - 保護特定元件的韌體完整性（Secure Boot + Runtime Monitoring）
    - 回應 BMC 的 SPDM/PLDM 請求
    - 控制被保護元件的 Power Sequencing
    - 運行 RTOS (FreeRTOS/Zephyr)
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上加入管理拓樸和通訊細節）

通訊拓樸：
  BMC ─── I3C Bus 0 ─── GPU ERoT 0-3
      └── I3C Bus 1 ─── GPU ERoT 4-7
      └── I3C Bus 2 ─── NVSwitch ERoT 0-3
      └── I3C Bus 3 ─── NIC ERoT 0-1, Baseboard MCU

  每條 I3C Bus 上的所有 ERoT 共享 Bus →
  BMC 用 MCTP EID 區分不同的 ERoT

Critical Path 分析：
  - 如果 GPU ERoT 的 Secure Boot 失敗 → 那顆 GPU 無法啟動
    → 但其他 7 顆 GPU 不受影響 → 系統可以 Degraded Mode 運行
  - 如果 NVSwitch ERoT 失敗 → NVLink 拓樸退化
    → 影響 GPU-to-GPU 通訊效能 → 嚴重影響 AI 訓練
  - 如果 Baseboard MCU 失敗 → 整台伺服器可能無法上電

你的 OpenBMC 經驗正好是這個拓樸的「管理端」：
  你了解 BMC 怎麼管理多個元件（Multi-host、Fan control、Power）。
  現在你要開發的是被管理的那一端（ERoT）。
  但你已經知道 BMC 會「期望」什麼行為 → 這是巨大的優勢。
```

---

### Q2：ERoT 如何在 GPU 啟動前完成韌體驗證？如果驗證時間太長怎麼辦？

**面試官的意圖**：考察你對 Power Sequencing 和 Boot Time 的理解。

#### 及格回答 (60 分)

```
ERoT 先上電，驗證完才讓 GPU 啟動。如果太慢就用硬體加速。
```

#### 良好回答 (80 分)

```
Pre-boot 驗證的時間分析（示意估算）：
  - ERoT Secure Boot：~50ms
  - 讀取 GPU SPI Flash：取決於 Flash 大小和 SPI 速度
    4MB Flash @ 50MHz SPI = ~80ms（全部讀取）
  - SHA-256 Hash 計算：
    硬體加速：~10ms for 4MB
    純軟體：~100ms for 4MB
  - ECDSA 驗簽：
    硬體加速：~30ms
    純軟體：~200ms
  
  最佳情況：~170ms（全硬體加速）
  最差情況：~430ms（全軟體）

⚠️ 待查證：上述時間估算受 MCU 主頻、Flash 介面、簽章演算法與硬體加速器能力影響，不應當成通用指標。
待補來源：晶片 datasheet、FW boot profiling 報告、平台 bring-up 量測記錄。

如果驗證時間太長的最佳化策略：
  1. 只驗證關鍵區域：不驗整個 Flash，只驗 Boot Code Section
  2. 延遲驗證：先放行 GPU 啟動，同時背景掃描 non-critical Region
  3. 快取 Hash：只在韌體更新後做全量驗證，
     正常啟動時只驗 Metadata Hash（更小的資料量）
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上加入安全與效能的權衡分析）

4. 分段驗證（Staged Verification）：
   a) Stage 1（阻塞式）：驗證 GPU 的 Boot Code（幾十 KB）→ ~30ms
      → 通過後立即放行 GPU 開始啟動 Boot Code
   b) Stage 2（背景式）：GPU 在執行 Boot Code 的同時，
      ERoT 繼續驗證剩餘的 Application Code（幾 MB）
   c) 如果 Stage 2 驗證失敗 → ERoT 送 Reset 給 GPU → GPU 停止

   安全隱患：在 Stage 2 驗證完成前，GPU 已在執行 Boot Code。
   如果 Boot Code 被竄改 → 短暫執行了惡意程式碼。
   → 這是「安全性 vs Boot Time」的典型權衡。
   → 如果 Boot Code 區域有硬體寫保護 → 這個風險可以接受。

5. DGX 的 Boot Time 商業影響：
   - 資料中心的伺服器 reboot 成本很高
     → 8 顆 GPU × 430ms = 3.4 秒（循序）或 430ms（平行）
   - Customer SLA 可能要求 Boot Time < 某個閾值
   - 這就是為什麼 NVIDIA 投資 Hardware Crypto Accelerator
```

---

> **下一篇**：[QA-notes.md](QA-notes.md) — 綜合面試題庫

# Module 06：DGX 與 GPU 系統架構 (DGX & GPU System Architecture)

## 零基礎入口

### 先備知識

- 知道 BMC、MCU、ERoT 各自大致角色。
- 對伺服器內部元件（CPU/GPU/交換晶片）有基本印象即可。

### 白話版

本模組目標是讓你能用「管理平面 + 安全平面 + 效能平面」三個視角解釋 DGX。先建立全景圖，再補協定與策略細節。

### OpenBMC 對照

- 把 DGX 視為 OpenBMC 管理的多裝置平台。
- 可連結你在 D-Bus state、sensor、event log 的經驗來講系統可觀測性。

### 最小練習

- 看完每篇後，用 60 秒回答：「若某 GPU 板驗證失敗，平台會怎麼做？」
- 嘗試把答案分成「偵測、決策、執行、追蹤」四句。

### 常見卡點

- 只背架構圖，不會講決策流程。
- 只講安全，不講服務可用性與維運。

### 零基礎閱讀順序

1. `01-dgx-system-topology.md`（先建立整體圖）
2. `02-bmc-mcu-interaction.md`（再看控制與安全互動）
3. `QA-notes.md`（最後做口說演練）

### 建議花法

- Day 1：讀 `01` 到能手畫拓樸（約 45-60 分鐘）。
- Day 2：讀 `02`，練一題失效處置（約 60 分鐘）。
- Day 3：只做 `QA-notes` 口說演練（30-45 分鐘）。
- 可先跳過第一次讀不懂的協定細節段落，第二輪再補。

> ⚠️ 進階補充：本模組後段深度題偏資深系統設計視角，第一次閱讀先求「講得清楚」，再求「講得完整」。


> **JD 對應**：*Development of Firmware for MCU on NVIDIA computing platform products including DGX and GPU module products.*
>
> 面試官會考察你是否理解「你開發的 ERoT/MCU 韌體在整個系統中的位置」。
> 你不需要懂 GPU 的 CUDA 核心架構，但至少要能描述常見 DGX 配置中有哪些 MCU、
> 它們如何分工、以及 BMC 和各 MCU 之間的管理拓樸。

> ⚠️ **待查證**：不同 DGX 世代（例如 H100、B100/B200）在元件數量、互連拓樸與管理分工上可能不同。  
> 待補來源：NVIDIA 官方平台架構白皮書、產品規格書（System Architecture / Product Brief）。

---

## 本模組架構

| 檔案 | 主題 | 說明 |
|------|------|------|
| [01-dgx-system-topology.md](01-dgx-system-topology.md) | DGX 系統拓樸 | MCU 分佈、NVSwitch、NVLink、Power Sequencing |
| [02-bmc-mcu-interaction.md](02-bmc-mcu-interaction.md) | BMC ↔ MCU 互動 | 管理鏈路、通訊協定選擇、事件上報 |
| [QA-notes.md](QA-notes.md) | 綜合面試題庫 | 系統架構設計題 |

---

## 核心知識點速覽

### 面試必考排名

| 排名 | 考點 | 出現率 |
|------|------|--------|
| 1 | ERoT 在 DGX 系統中的位置和數量 | 高 |
| 2 | BMC 和 ERoT 的職責劃分 | 高 |
| 3 | MCU 管理的元件有哪些 | 中高 |
| 4 | Power Sequencing 的概念 | 中 |
| 5 | NVLink / NVSwitch 基本認知 | 中 |

### OpenBMC 經驗對照

| OpenBMC 概念 | DGX 對應 |
|-------------|----------|
| BMC 管理 Host CPU | BMC 管理 GPU / NIC / NVSwitch 的 ERoT |
| IPMI / Redfish 管理介面 | MCTP / PLDM / SPDM 管理介面 |
| GPIO 控制 Host Power | ERoT GPIO 控制 GPU Reset / Power |
| Sensor 讀取（hwmon / D-Bus） | ERoT 讀取 GPU 板載 Sensor |

---

> **下一模組**：[07-software-safety-and-compliance](../07-software-safety-and-compliance/README.md) — 軟體安全與規範

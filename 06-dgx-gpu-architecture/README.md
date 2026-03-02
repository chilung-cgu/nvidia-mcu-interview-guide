# Module 06：DGX 與 GPU 系統架構 (DGX & GPU System Architecture)

> **JD 對應**：*Development of Firmware for MCU on NVIDIA computing platform products including DGX and GPU module products.*
>
> 面試官會考察你是否理解「你開發的 ERoT/MCU 韌體在整個系統中的位置」。
> 你不需要懂 GPU 的 CUDA 核心架構，但必須知道 DGX 中有哪些 MCU、
> 它們如何分工、以及 BMC 和各 MCU 之間的管理拓樸。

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

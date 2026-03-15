# Module 02：微控制器與底層硬體介面

> **JD 對應**：*HW experience in peripherals like I2C, I3C, SPI, USB.*
> *Deep understanding of computer architecture.*
>
> 這個模組是從 Linux User Space 往下走一層的關鍵。你在 OpenBMC 中透過 `i2c-dev` 和 `spidev`
> 間接操作硬體；現在你需要直接操作暫存器、管理中斷向量、理解匯流排時序。
> NVIDIA 特別強調 **I3C**，這是與傳統 BMC 工程師拉開差距的關鍵技術點。

---


## 零基礎入口

### 先備知識
懂基本數位邏輯、訊號線概念（clock/data）。

### 白話版
這個模組回答「MCU 如何跟世界溝通」。重點是 timing、仲裁、錯誤回復。

### OpenBMC 對照
OpenBMC 常透過 I2C/I3C 管理周邊；理解協定細節可直接強化 BMC 韌體除錯能力。

### 最小練習
拿一個你熟悉的周邊（sensor/eeprom），畫出資料從 bus 到 driver 的最短路徑。

### 常見卡點
只背協定欄位，不會解釋 bus error 時系統如何自救。

### 零基礎閱讀順序
1. [01-arm-cortex-m-architecture.md](01-arm-cortex-m-architecture.md)
2. [02-nvic-and-interrupts.md](02-nvic-and-interrupts.md)
3. [05-spi-uart.md](05-spi-uart.md)
4. [03-i2c-protocol.md](03-i2c-protocol.md)
5. [04-i3c-protocol.md](04-i3c-protocol.md)
6. [QA-notes.md](QA-notes.md)

### 建議花法
- 第一週先打底：Cortex-M + NVIC + SPI/UART
- I2C/I3C 可第二輪讀，先掌握 bus arbitration、timing、error recovery 主線
- 若面試在即：先背每種匯流排的「適用場景 + 失敗模式」

## 本模組架構

| 檔案 | 主題 | 說明 |
|------|------|------|
| [01-arm-cortex-m-architecture.md](01-arm-cortex-m-architecture.md) | ARM Cortex-M 系統架構 | 暫存器組、運行模式、Stack Pointer、Hard Fault |
| [02-nvic-and-interrupts.md](02-nvic-and-interrupts.md) | NVIC 與中斷處理 | 中斷向量表、優先級分組、ISR 設計最佳實踐 |
| [03-i2c-protocol.md](03-i2c-protocol.md) | I2C 協定深度解析 | 時序圖、ACK/NACK、Clock Stretching、SMBus |
| [04-i3c-protocol.md](04-i3c-protocol.md) | I3C 協定 — NVIDIA 重點 | 與 I2C 差異、In-Band Interrupt、Dynamic Address Assignment |
| [05-spi-uart.md](05-spi-uart.md) | SPI 與 UART | SPI 四種模式、UART 框架、常見除錯方式 |
| [QA-notes.md](QA-notes.md) | 綜合面試題庫 | 跨協定比較、匯流排選型、除錯情境題 |

---

## 核心知識點速覽

### 你必須掌握的

- ARM Cortex-M 的 Register Set（R0-R12, SP, LR, PC, xPSR）
- NVIC 中斷優先級機制（Preemption Priority vs Sub-priority）
- ISR 中的禁忌清單以及 Deferred Processing 模式
- I2C 的完整通訊時序（Start → Address → ACK → Data → Stop）
- I3C 與 I2C 的核心差異（IBI、DAA、更高速率）
- SPI 的四種 Clock Polarity/Phase 模式

### OpenBMC 經驗對照

| 你在 OpenBMC 做過的 | 在 MCU 上的差異 |
|---------------------|----------------|
| `i2cget -y 1 0x48 0x00` | 直接操作 I2C Controller 暫存器，管理 SCL/SDA 時序 |
| `spidev` 讀寫 SPI Flash | 直接設定 SPI CR (Control Register)，管理 CS pin |
| Kernel Driver 處理中斷 | 你就是寫 ISR 的人，管理 NVIC 優先級 |
| Device Tree 描述硬體 | 視 framework：bare-metal/部分 SDK 無 devicetree；Zephyr 等常有。共同點是硬體配置更貼近你負責的範圍 |

---

> **下一模組**：[03-rtos-fundamentals](../03-rtos-fundamentals/README.md) — 即時作業系統核心

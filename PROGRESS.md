# NVIDIA MCU Firmware Engineer - 學習與準備進度追蹤 (PROGRESS)

這是一份用來嚴格追蹤面試準備進度的 Check-list。請在完成每個模組的深度學習與模擬面試後，將狀態更新為 `[x]`。

## 進度總覽
- [x] **00-mindset-shift** (思維轉換)
- [x] **01-c-cpp-and-algorithms** (C/C++ 與資料結構核心特訓)
- [x] **02-mcu-and-peripherals** (微控制器與底層硬體介面)
- [x] **03-rtos-fundamentals** (即時作業系統核心)
- [x] **04-hardware-security-erot** (硬體資安與信任根)
- [x] **05-dmtf-standards** (伺服器底層通訊標準)
- [x] **06-dgx-gpu-architecture** (DGX 與 GPU 系統架構)
- [x] **07-software-safety-and-compliance** (軟體安全與規範)
- [x] **08-programming-and-tooling** (開發與除錯工具)
- [x] **09-behavioral-interview** (行為與情境面試)
- [x] **10-mock-interviews** (模擬面試實戰)

---

## 詳細 Check-list

### 01. C/C++ & Algorithms
- [ ] 掌握 Bitwise 巨集操作 (Set/Clear/Toggle/Check)
- [ ] 熟練 Double Pointers 與 Function Pointers 的應用
- [ ] 了解 `volatile`, `const`, `static`, `inline` 於底層硬體的應用
- [ ] 掌握 Memory Layout 與 Stack Overflow 防禦機制
- [ ] 基礎演算法白板題演練 (Linked List, 記憶體拷貝實作)

### 02. MCU & Peripherals
- [ ] ARM Cortex-M 暫存器與 NVIC 中斷控制器基礎
- [ ] Interrupt Service Routine (ISR) 的限制與設計模式
- [ ] I2C vs I3C 架構與時序差異
- [ ] SPI / UART 觀念與常見除錯方式

### 03. RTOS Fundamentals (FreeRTOS / Zephyr)
- [ ] Task 排程機制 (Preemptive vs Cooperative)
- [ ] Context Switch 原理與中斷延遲
- [ ] Mutex vs Semaphore vs Spinlock
- [ ] Priority Inversion (優先權反轉) 成因與解法
- [ ] Deadlock (死結) 的預防與分析

### 04. Hardware Security & ERoT (關鍵核心)
- [ ] 密碼學基礎 (Symmetric/Asymmetric Crypto, Hash, MAC, 數位簽章)
- [ ] Secure Boot (安全啟動) 流程與 Chain of Trust 建立
- [ ] Device Attestation (裝置認證) 機制
- [ ] PFR (Platform Firmware Resilience) 概念
- [ ] Threat Modeling (威脅建模) 與防禦手段

### 05. DMTF Standards
- [ ] MCTP 封包結構與傳輸機制
- [ ] PLDM 核心概念與 Type 分類 (Update, Monitor)
- [ ] **SPDM (Security Protocol and Data Model)** 金鑰交換與驗證流程

### 06~08. 系統、規範與工具
- [ ] 了解 NVIDIA DGX / GPU Baseboard 的 MCU 管理拓樸
- [ ] 研讀 MISRA C 規範核心精神
- [ ] 了解為什麼高可靠度系統需要 Ada/Spark 語言的特性
- [ ] 熟悉邏輯分析儀/示波器/JTAG 在除錯上的邏輯

### 09~10. 面試實戰
- [ ] 準備 3~5 個過去解決過最困難的技術問題 (STAR 原則)
- [ ] 完成至少 3 場涵蓋 C 語言白板題的模擬面試
- [ ] 完成至少 2 場系統設計 (Secure Boot 架構設計) 的模擬面試

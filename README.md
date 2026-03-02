# NVIDIA MCU Firmware Engineer 面試準備指南

這是一份專為從 **OpenBMC (Linux Application/System 整合)** 轉型至 **NVIDIA MCU / ERoT (Hardcore RTOS/Bare-metal/Security)** 的韌體工程師所設計的深度面試準備專案。

## 🎯 職務核心與目標 (JD Analysis)

根據 NVIDIA MCU Firmware Engineer (JR2013365) 的職缺描述，本職位隸屬於 ERoT/MCU firmware 團隊，主要負責開發下一代 GPU 模組與 DGX 伺服器的底層微控制器與安全韌體。這是一個極度強調 **系統底層 (System Architecture)**、**硬體安全 (Hardware Security)** 與 **高可靠度軟體工程 (High-Reliability Software)** 的純研發 (RD) 職位。

### 關鍵技能要求萃取：
1. **底層架構與即時系統**：Deep understanding of computer architecture, RTOS (FreeRTOS/Zephyr), Linux environment.
2. **硬體通訊介面**：Peripherals like I2C, I3C (NVIDIA 強調), SPI, USB.
3. **程式語言實力**：Strong programming skills in C/C++, algorithms, data structures. **Ada/Spark** (代表極嚴謹的安全關鍵系統語言要求).
4. **硬體資安與信任根 (ERoT)**：Security threat modelling, building MCU security solutions satisfying DGX/GPU server security guidelines.
5. **伺服器底層標準**：DMTF PLDM, MCTP, **SPDM** (Security Protocol and Data Model).

---

## 📂 專案目錄架構與學習地圖 (Syllabus)

本專案共分為 11 個核心模組，請依照順序或自身弱項進行突破：

* **`00-mindset-shift/` (思維轉換)**
  * 從 OpenBMC (Linux/User-space) 到 MCU (RTOS/Bare-metal) 的典範轉移。
  * 資源受限環境 (Memory Constraints) 下的開發哲學。

* **`01-c-cpp-and-algorithms/` (C/C++ 與資料結構核心特訓)**
  * **面試必考**：Bitwise 操作 (巨集與實戰應用)、指標 (Pointer to Pointer, Function Pointer)。
  * `volatile`, `const`, `static` 在硬體暫存器操作的絕對意義。
  * 記憶體佈局 (Memory Layout)、Alignment 與 Padding。

* **`02-mcu-and-peripherals/` (微控制器與底層硬體介面)**
  * ARM Cortex-M 系統架構、NVIC (Nested Vectored Interrupt Controller)。
  * 中斷服務常式 (ISR) 的最佳實踐與禁忌 (如 ISR 內不可 blocking)。
  * I2C vs I3C (時序、In-Band Interrupt), SPI, UART 深度解析。

* **`03-rtos-fundamentals/` (即時作業系統核心)**
  * FreeRTOS / Zephyr 核心機制解析。
  * Task Scheduling, Context Switch 原理。
  * 同步機制 (Mutex, Semaphore) 與危險情境 (Priority Inversion, Deadlock)。

* **`04-hardware-security-erot/` (硬體資安與信任根)**
  * 密碼學基礎 (Symmetric/Asymmetric Crypto, Hash, MAC)。
  * Secure Boot (安全啟動)、Chain of Trust (信任鏈)。
  * Device Attestation (裝置認證) 與 Threat Modeling (威脅建模) 方法論。

* **`05-dmtf-standards/` (伺服器底層通訊標準)**
  * MCTP (Management Component Transport Protocol) 封包傳輸層。
  * PLDM (Platform Level Data Model) 用於 Firmware Update 與監控。
  * **SPDM (Security Protocol and Data Model)** 認證與金鑰交換機制。

* **`06-dgx-gpu-architecture/` (DGX 與 GPU 系統架構)**
  * NVIDIA DGX 伺服器中的 MCU 拓樸 (Baseboard, GPU Module, NVSwitch)。
  * MCU 與 主機 BMC 之間的互動架構。

* **`07-software-safety-and-compliance/` (軟體安全與規範)**
  * 為什麼 JD 提到 Ada/Spark？探討高可靠度系統的要求。
  * MISRA C 規範核心精神與 Memory Safety。

* **`08-programming-and-tooling/` (開發與除錯工具)**
  * 邏輯分析儀、示波器在通訊協定除錯的應用。
  * JTAG, GDB 在 Bare-metal/RTOS 下的 Hard Fault 除錯技巧。

* **`09-behavioral-interview/` (行為與情境面試)**
  * 針對 "autonomous", "strong teammate", "self-motivated" 特質的情境題準備。

* **`10-mock-interviews/` (模擬面試實戰)**
  * 涵蓋白板題 (Whiteboard coding)、系統設計 (System Design) 與架構規劃。

---

## 🚀 學習與演練策略建議

1. **嚴謹對待 C 語言**：在 MCU 領域，C 語言的指標、記憶體操作與位元運算是基本功，面試中極可能要求「現場白板撰寫沒有漏洞的程式碼」。
2. **規格書驅動學習 (Spec-driven)**：DMTF 標準 (SPDM/MCTP) 極度複雜，請務必掌握核心觀念與封包交換流程，不需要死背每一個 bit，但要懂 State Machine。
3. **善用 AI 進行深度模擬**：建議在進入 `01`, `03`, `04` 這些需要極度嚴謹邏輯推演的單元時，運用高階推理 AI 進行「刁鑽面試官角色扮演」，挑戰你的臨界知識點。

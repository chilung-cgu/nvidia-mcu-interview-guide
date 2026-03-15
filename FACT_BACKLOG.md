# FACT_BACKLOG（待補來源清單）

本檔案由工具自動生成：掃描全 repo `⚠️ 待查證`，彙整成可追蹤清單。

## 統計

- 總項目數：53
- P0（高風險/高誤導成本）：17
- P1（重要但可延後）：36
- P2（可讀性/補強）：0

### 依模組分布（粗略）

- (root): 18
- 04-hardware-security-erot: 10
- 02-mcu-and-peripherals: 8
- 05-dmtf-standards: 5
- 03-rtos-fundamentals: 3
- 10-mock-interviews: 3
- 01-c-cpp-and-algorithms: 2
- 09-behavioral-interview: 2
- 06-dgx-gpu-architecture: 1
- 07-software-safety-and-compliance: 1

---

## 清單（由 P0 → P1 → P2 排序）

### 1. [P0] GLOSSARY.md:22
- 模組：(root)
- 章節：MCU/ERoT 面試術語表（Glossary）
- 原句/片段：
```
| I3C | I3C | 由 MIPI 定義、相容 I2C 生態的進階匯流排。 | ⚠️ 待查證：若提及特定模式實際速率/時序限制需附來源。待補來源：MIPI I3C 規範章節、平台 datasheet。 | [02](02-mcu-and-peripherals/) |
```
- 建議補來源方向：
  - NXP I2C-bus specification（UM10204）+ 目標平台 controller datasheet
  - MIPI I3C 規範 + 目標平台 I3C controller datasheet

### 2. [P0] GLOSSARY.md:42
- 模組：(root)
- 章節：MCU/ERoT 面試術語表（Glossary）
- 原句/片段：
```
| 安全協定與資料模型 | SPDM | 裝置間做身份驗證、量測交換與安全會話建立的標準。 | ⚠️ 待查證：若提及特定版本欄位差異需附章節。待補來源：DMTF DSP0274 對應版本章節。 | [05](05-dmtf-standards/) |
```
- 建議補來源方向：
  - DMTF SPDM 規範（對應版本）

### 3. [P0] GLOSSARY.md:44
- 模組：(root)
- 章節：MCU/ERoT 面試術語表（Glossary）
- 原句/片段：
```
| 真亂數產生器 | TRNG | 依賴物理噪聲產生隨機數的硬體機制。 | ⚠️ 待查證：特定 SoC 的 TRNG 品質/吞吐需有 datasheet 或測試證據。待補來源：SoC TRM / NIST 測試報告。 | [05](05-dmtf-standards/) |
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 4. [P0] GLOSSARY.md:45
- 模組：(root)
- 章節：MCU/ERoT 面試術語表（Glossary）
- 原句/片段：
```
| DGX 管理拓樸 | DGX Management Topology | 描述 DGX 平台中 BMC/MCU/GPU 的管理連結。 | ⚠️ 待查證：若提及特定世代拓樸與責任切分需附官方架構圖。待補來源：NVIDIA 官方文件。 | [06](06-dgx-gpu-architecture/) |
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 5. [P0] fact_check_walkthrough.md:28
- 模組：(root)
- 章節：套用範例
- 原句/片段：
```
⚠️ 待查證：此段提及「某平台 I3C SDR 可穩定達 12.5MHz」，目前尚未附 datasheet 或實測記錄。
```
- 建議補來源方向：
  - MIPI I3C 規範 + 目標平台 I3C controller datasheet

### 6. [P0] fact_check_walkthrough.md:78
- 模組：(root)
- 章節：Phase 4: 架構、暫存器與合規標準查核
- 原句/片段：
```
- ⚠️ 待查證：目前未附特定平台依據與錯誤案例對照。
- 待補來源：MISRA 規範版本資訊、ARM 例外模型文件、平台 TRM/errata。
```
- 建議補來源方向：
  - MISRA C 官方文件 + 專案 coding standard / deviation 記錄

### 7. [P0] fact_check_walkthrough.md:97
- 模組：(root)
- 章節：查核執行準則（摘要）
- 原句/片段：
```
1. 每個高風險陳述旁都要有來源或 `⚠️ 待查證`。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 8. [P0] 02-mcu-and-peripherals/03-i2c-protocol.md:136
- 模組：02-mcu-and-peripherals
- 章節：5. SMBus — I2C 的嚴格子集
- 原句/片段：
```
> ⚠️ 待查證：35ms、10kHz 等 SMBus 數值請以實際版本規範和平台設計文件為準。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 9. [P0] 02-mcu-and-peripherals/04-i3c-protocol.md:43
- 模組：02-mcu-and-peripherals
- 章節：1. I3C vs I2C 核心差異
- 原句/片段：
```
> ⚠️ 待查證：I3C 各模式最高速率與資料保護細節需以 MIPI I3C Basic / I3C 規範版本為準。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - MIPI I3C 規範 + 目標平台 I3C controller datasheet

### 10. [P0] 02-mcu-and-peripherals/05-spi-uart.md:156
- 模組：02-mcu-and-peripherals
- 章節：波特率誤差
- 原句/片段：
```
> ⚠️ 待查證：可容忍誤差（例如 ±2% / ±3%）與 oversampling 設定、資料位數、
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 11. [P0] 02-mcu-and-peripherals/QA-notes.md:78
- 模組：02-mcu-and-peripherals
- 章節：標準答案
- 原句/片段：
```
> ⚠️ 待查證：上拉阻值與 sink current 上限需以目標匯流排電壓、裝置 datasheet 與 I2C 規範
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - NXP I2C-bus specification（UM10204）+ 目標平台 controller datasheet

### 12. [P0] 04-hardware-security-erot/01-cryptography-fundamentals.md:315
- 模組：04-hardware-security-erot
- 章節：良好回答 (80 分)
- 原句/片段：
```
> ⚠️ 待查證：`>1000ms` 與 `<10ms` 屬示意級數值，不可直接當成規格承諾。
> 待補來源：目標平台啟動量測記錄（含金鑰長度、影像大小、是否使用 DMA/crypto engine）
```
- 建議補來源方向：
  - 威脅模型文件 + 目標平台安全啟動/金鑰存放設計文件 + 規範/白皮書

### 13. [P0] 04-hardware-security-erot/03-device-attestation.md:130
- 模組：04-hardware-security-erot
- 章節：3.3 DICE 分層架構
- 原句/片段：
```
> ⚠️ 待查證：UDS lock-down 行為取決於 SoC 安全控制器與 fuse/寄存器設計。
> 待補來源：目標晶片 Security Reference Manual
```
- 建議補來源方向：
  - 威脅模型文件 + 目標平台安全啟動/金鑰存放設計文件 + 規範/白皮書

### 14. [P0] 04-hardware-security-erot/QA-notes.md:437
- 模組：04-hardware-security-erot
- 章節：優秀回答 (95 分)
- 原句/片段：
```
> ⚠️ 待查證：上述時間為容量估算，會受憑證長度、Crypto 加速、Bus 拓樸與並行策略影響。
> 待補來源：平台量測報告（含測試條件）
```
- 建議補來源方向：
  - 威脅模型文件 + 目標平台安全啟動/金鑰存放設計文件 + 規範/白皮書

### 15. [P0] 04-hardware-security-erot/QA-notes.md:453
- 模組：04-hardware-security-erot
- 章節：優秀回答 (95 分)
- 原句/片段：
```
> ⚠️ 待查證：表中時間為示意值，需依實際平台啟動流程與並行度重估。
> 待補來源：Boot profiling / SPDM trace
```
- 建議補來源方向：
  - DMTF SPDM 規範（對應版本）

### 16. [P0] 05-dmtf-standards/01-mctp.md:156
- 模組：05-dmtf-standards
- 章節：3.1 為什麼需要碎片化
- 原句/片段：
```
> ⚠️ 待查證：各 binding 的實際 MTU 受控制器/驅動/韌體實作限制，非單一固定值。
> 待補來源：DSP0236、DSP0233 與平台驅動實測
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 17. [P0] 10-mock-interviews/02-system-design.md:162
- 模組：10-mock-interviews
- 章節：參考答案
- 原句/片段：
```
│     ⚠️ 待查證：是否符合 MISRA C 仍需完整規則檢查          │
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - MISRA C 官方文件 + 專案 coding standard / deviation 記錄

### 18. [P1] LEARNING_PATH_ZERO_BASE.md:12
- 模組：(root)
- 章節：進入前檢核（前置條件）
- 原句/片段：
```
- 遇到高風險敘述（版本、速率、欄位、SoC 細節）會主動標 `⚠️ 待查證`。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 19. [P1] LEARNING_PATH_ZERO_BASE.md:123
- 模組：(root)
- 章節：失敗情境與回退
- 原句/片段：
```
- 若遇到速率/版本爭議，標註 `⚠️ 待查證` 並補 [fact_check_walkthrough.md](fact_check_walkthrough.md) 要求的來源。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 20. [P1] LEARNING_PATH_ZERO_BASE.md:149
- 模組：(root)
- 章節：失敗情境與回退
- 原句/片段：
```
⚠️ 待查證：目前缺少可追溯證據。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 21. [P1] README.md:75
- 模組：(root)
- 章節：🧾 待補來源清單（FACT_BACKLOG）
- 原句/片段：
```
當文件內出現 `⚠️ 待查證`，代表這段內容需要你後續用「官方規範 / datasheet / 原始碼 / 實測」落版。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 22. [P1] README.md:122
- 模組：(root)
- 章節：情境 D：規格看了很多，怕自己記錯
- 原句/片段：
```
- 對版本、速率、欄位定義、硬體細節一律先標 `⚠️ 待查證`，再補官方來源。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 23. [P1] TROUBLESHOOTING_LEARNING.md:39
- 模組：(root)
- 章節：症狀排除表
- 原句/片段：
```
| 害怕被追問版本/數字 | 缺乏可驗證來源 | 對高風險陳述加 `⚠️ 待查證` 並補來源 | [fact_check_walkthrough.md](fact_check_walkthrough.md) |
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 24. [P1] fact_check_walkthrough.md:10
- 模組：(root)
- 章節：高風險聲明範本（必用）
- 原句/片段：
```
當內容涉及以下高風險資訊，若沒有附上可追溯證據，必須標記為 `⚠️ 待查證`：
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 25. [P1] fact_check_walkthrough.md:21
- 模組：(root)
- 章節：建議標記格式
- 原句/片段：
```
⚠️ 待查證：此段提及 [版本/規格/速率/硬體細節]，目前尚未附官方文件或原始碼證據。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 26. [P1] fact_check_walkthrough.md:57
- 模組：(root)
- 章節：Phase 1: C/C++ 程式碼與記憶體安全審查
- 原句/片段：
```
- ⚠️ 待查證：目前未附「已檢查」證據清單。
- 待補來源：對應檔案路徑、commit hash、測試案例/反例紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 27. [P1] fact_check_walkthrough.md:64
- 模組：(root)
- 章節：Phase 2: ARM 架構與 RTOS 排程查核
- 原句/片段：
```
- ⚠️ 待查證：目前未附修改前後差異與對應來源引用。
- 待補來源：相關檔案 commit diff、ARM 文件章節、實測或模擬結果。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 28. [P1] fact_check_walkthrough.md:71
- 模組：(root)
- 章節：Phase 3: DMTF 協定（MCTP/PLDM/SPDM）規範查核
- 原句/片段：
```
- ⚠️ 待查證：目前未附各段對應 DSP 文件章節與版本。
- 待補來源：DMTF 文件編號 + 章節 + 版本、對應內容位置。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 29. [P1] 01-c-cpp-and-algorithms/04-memory-layout-and-alignment.md:120
- 模組：01-c-cpp-and-algorithms
- 章節：4. 對齊規則
- 原句/片段：
```
> ⚠️ 待查證：不同廠商 MCU 對未對齊存取的實際行為可能受 AHB/APB bridge、匯流排寬度與 `CCR.UNALIGN_TRP` 設定影響。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 30. [P1] 01-c-cpp-and-algorithms/07-undefined-behavior.md:59
- 模組：01-c-cpp-and-algorithms
- 章節：2. Strict Aliasing 與 `memcpy` 的正確用法
- 原句/片段：
```
// ⚠️ 待查證：union type punning 在 C 的不同標準與編譯器文件中有實作定義差異，
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 31. [P1] 02-mcu-and-peripherals/01-arm-cortex-m-architecture.md:43
- 模組：02-mcu-and-peripherals
- 章節：1. Cortex-M 系列比較
- 原句/片段：
```
> ⚠️ 待查證：若要引用特定核心型號、FPU 規格、pipeline 細節，請查
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 32. [P1] 02-mcu-and-peripherals/02-nvic-and-interrupts.md:197
- 模組：02-mcu-and-peripherals
- 章節：5. 中斷延遲 (Interrupt Latency)
- 原句/片段：
```
> ⚠️ 待查證：實際 interrupt latency 受 Flash wait states、匯流排仲裁、FPU lazy stacking、
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 33. [P1] 02-mcu-and-peripherals/03-i2c-protocol.md:115
- 模組：02-mcu-and-peripherals
- 章節：4. Clock Stretching
- 原句/片段：
```
> ⚠️ 待查證：SMBus timeout 的精確數值/定義（clock low timeout、bus timeout）請以
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 34. [P1] 02-mcu-and-peripherals/04-i3c-protocol.md:211
- 模組：02-mcu-and-peripherals
- 章節：標準答案
- 原句/片段：
```
> ⚠️ 待查證：混合匯流排在特定控制器上的限制（例如是否支援 clock stretching、HDR 模式可否與 Legacy 裝置並存）
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 35. [P1] 03-rtos-fundamentals/02-context-switch.md:150
- 模組：03-rtos-fundamentals
- 章節：4. Context Switch 時間開銷
- 原句/片段：
```
> ⚠️ 待查證：上表 cycle/ns 與 Linux 對比屬估算值，會因 CPU、編譯器、是否開啟 FPU lazy stacking 而大幅變動。
> 待補來源：實機 benchmark（同一平台、同一編譯選項）
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 36. [P1] 03-rtos-fundamentals/README.md:46
- 模組：03-rtos-fundamentals
- 章節：查核註記（audit-modules-03-05）
- 原句/片段：
```
- 已完成：用語去絕對化、核心流程補強、風險數值加註 `⚠️ 待查證`。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 37. [P1] 03-rtos-fundamentals/README.md:49
- 模組：03-rtos-fundamentals
- 章節：查核註記（audit-modules-03-05）
- 原句/片段：
```
- 閱讀建議：先依零基礎路徑建立全局，再回到各篇的 `⚠️ 待查證` 條目補齊來源。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 38. [P1] 04-hardware-security-erot/01-cryptography-fundamentals.md:86
- 模組：04-hardware-security-erot
- 章節：1.2 非對稱加密 (Asymmetric Encryption)
- 原句/片段：
```
> ⚠️ 待查證：上述 RSA/ECDSA 延遲數字為經驗值，受硬體加速器、曲線實作、編譯優化影響很大。
> 待補來源：目標 SoC benchmark 報告（mbedTLS/PSA 或廠商 SDK 測試數據）
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 39. [P1] 04-hardware-security-erot/02-secure-boot.md:199
- 模組：04-hardware-security-erot
- 章節：3. Firmware Image 結構
- 原句/片段：
```
> ⚠️ 待查證：實際 header 欄位大小與格式依產品 manifest 定義。
> 待補來源：專案 image format 規格
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 40. [P1] 04-hardware-security-erot/02-secure-boot.md:403
- 模組：04-hardware-security-erot
- 章節：良好回答 (80 分)
- 原句/片段：
```
> ⚠️ 待查證：OTP 容量為平台相關數值。
> 待補來源：目標 SoC datasheet / security TRM
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 41. [P1] 04-hardware-security-erot/04-platform-firmware-resilience.md:172
- 模組：04-hardware-security-erot
- 章節：3.1 Runtime Integrity Monitoring（運行時完整性監控）
- 原句/片段：
```
> ⚠️ 待查證：掃描週期與啟動時間均為情境示意。
> 待補來源：平台安全策略文件與量測紀錄
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 42. [P1] 04-hardware-security-erot/README.md:46
- 模組：04-hardware-security-erot
- 章節：查核註記（audit-modules-03-05）
- 原句/片段：
```
- 已完成：用語去絕對化、核心流程補強、風險數值加註 `⚠️ 待查證`。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 43. [P1] 04-hardware-security-erot/README.md:49
- 模組：04-hardware-security-erot
- 章節：查核註記（audit-modules-03-05）
- 原句/片段：
```
- 閱讀建議：先依零基礎路徑建立全局，再回到各篇的 `⚠️ 待查證` 條目補齊來源。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 44. [P1] 05-dmtf-standards/03-spdm.md:374
- 模組：05-dmtf-standards
- 章節：4.3 效能考量
- 原句/片段：
```
> ⚠️ 待查證：以下時間受憑證長度、I/O MTU、硬體加速與 RTOS 負載影響，僅供容量規劃參考。
> 待補來源：目標平台實測報告（含測試條件）
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 45. [P1] 05-dmtf-standards/QA-notes.md:342
- 模組：05-dmtf-standards
- 章節：優秀回答 (95 分)
- 原句/片段：
```
> ⚠️ 待查證：Flash 寫入原子性與 page 大小為器件相依。
> 待補來源：目標 Flash datasheet
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 46. [P1] 05-dmtf-standards/README.md:44
- 模組：05-dmtf-standards
- 章節：查核註記（audit-modules-03-05）
- 原句/片段：
```
- 已完成：用語去絕對化、核心流程補強、風險數值加註 `⚠️ 待查證`。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 47. [P1] 05-dmtf-standards/README.md:47
- 模組：05-dmtf-standards
- 章節：查核註記（audit-modules-03-05）
- 原句/片段：
```
- 閱讀建議：先依零基礎路徑建立全局，再回到各篇的 `⚠️ 待查證` 條目補齊來源。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 48. [P1] 06-dgx-gpu-architecture/01-dgx-system-topology.md:300
- 模組：06-dgx-gpu-architecture
- 章節：良好回答 (80 分)
- 原句/片段：
```
⚠️ 待查證：上述時間估算受 MCU 主頻、Flash 介面、簽章演算法與硬體加速器能力影響，不應當成通用指標。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 49. [P1] 07-software-safety-and-compliance/QA-notes.md:147
- 模組：07-software-safety-and-compliance
- 章節：良好回答 (80 分)
- 原句/片段：
```
⚠️ 待查證：Boot ROM 代碼量與是否可更新屬平台細節，需以實際 SoC 設計資料為準。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 50. [P1] 09-behavioral-interview/01-star-method.md:155
- 模組：09-behavioral-interview
- 章節：Q1：Why NVIDIA? Why this role?
- 原句/片段：
```
⚠️ 待查證：實際平台上的 ERoT 數量、部署規模與團隊責任範圍
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 51. [P1] 09-behavioral-interview/01-star-method.md:164
- 模組：09-behavioral-interview
- 章節：Q1：Why NVIDIA? Why this role?
- 原句/片段：
```
⚠️ 待查證：是否「Requester 變 Responder」要依實際職務內容與系統分工確認。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 52. [P1] 10-mock-interviews/02-system-design.md:98
- 模組：10-mock-interviews
- 章節：答題策略（時間分配）
- 原句/片段：
```
⚠️ 待查證：是否有形式驗證需依公司流程與安全要求決定
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）

### 53. [P1] 10-mock-interviews/02-system-design.md:153
- 模組：10-mock-interviews
- 章節：參考答案
- 原句/片段：
```
│             ⚠️ 待查證：是否可行取決於實際 MCU/RTOS 配置   │
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
```
- 建議補來源方向：
  - 官方規範 / datasheet / 對應原始碼 / 實測輸出（擇一或多個）


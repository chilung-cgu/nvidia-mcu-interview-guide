# MCU/ERoT 面試術語表（Glossary）

> 格式：**術語（英文）**｜一句白話定義｜常見誤解/邊界｜章節連結

| 術語（中） | 英文 | 一句白話定義 | 常見誤解 / 邊界條件 | 章節連結 |
|---|---|---|---|---|
| 位元運算 | Bitwise Operation | 用位元層級做設定、清除、檢查，常用於暫存器控制。 | 容易漏掉遮罩範圍與符號位，需明確型別與位寬。 | [01](01-c-cpp-and-algorithms/) |
| 指標 | Pointer | 儲存記憶體位址的變數。 | 指標有效不代表目標物件生命週期仍有效。 | [01](01-c-cpp-and-algorithms/) |
| 雙重指標 | Double Pointer | 指向另一個指標的指標。 | 常見於 API 需要改變呼叫端指標（如配置/釋放）。 | [01](01-c-cpp-and-algorithms/) |
| 函式指標 | Function Pointer | 把函式當參數傳遞，常用於 callback 與驅動抽象。 | 呼叫約定與簽名不一致會造成未定義行為。 | [01](01-c-cpp-and-algorithms/) |
| 揮發性 | volatile | 告訴編譯器該存取不可被省略或隨意重排（常見於 MMIO/ISR 共享變數）。 | **不是** atomic、**不是** lock、**不是** 記憶體屏障。 | [01](01-c-cpp-and-algorithms/) |
| 常數限定 | const | 宣告不可經由該名稱修改資料，可提升介面安全。 | `const` 不代表資料在所有路徑都不可改；需看別名與轉型。 | [01](01-c-cpp-and-algorithms/) |
| 靜態儲存期 | static | 用來控制生命週期或可見範圍。 | `static` 在函式內與檔案層級意義不同。 | [01](01-c-cpp-and-algorithms/) |
| 未定義行為 | Undefined Behavior | 語言標準未定義結果的行為，編譯器可自由處理。 | 在某平台「看起來可用」不代表可移植。 | [01](01-c-cpp-and-algorithms/) |
| 記憶體對齊 | Alignment | 物件位址符合對齊需求可避免效能下降或例外。 | 部分架構對未對齊存取會 fault。 | [01](01-c-cpp-and-algorithms/) |
| 嚴格別名規則 | Strict Aliasing | 編譯器通常假設不同型別指標不會別名同一物件。 | 違反規則可能在優化後產生隱性錯誤。 | [01](01-c-cpp-and-algorithms/) |
| 中斷服務常式 | ISR (Interrupt Service Routine) | 硬體事件觸發時執行的短小處理函式。 | ISR 內應避免 blocking、動態配置與長時間迴圈。 | [02](02-mcu-and-peripherals/) |
| 巢狀向量中斷控制器 | NVIC | Cortex-M 用來管理中斷優先權與分派的單元。 | 優先權數值意義依實作與位元寬度而異。 | [02](02-mcu-and-peripherals/) |
| 搶佔 | Preemption | 高優先工作打斷低優先工作的執行。 | Task preemption 與 interrupt preemption 不完全等價。 | [02](02-mcu-and-peripherals/) |
| 尾端鏈結 | Tail-chaining | Cortex-M 連續中斷時減少例外進出開銷的機制。 | 僅在特定例外序列與條件下觸發。 | [02](02-mcu-and-peripherals/) |
| I2C | I2C | 兩線式序列匯流排，常用於感測器與管理元件。 | 速率與穩定性受佈線、上拉與負載影響。 | [02](02-mcu-and-peripherals/) |
| I3C | I3C | 由 MIPI Alliance 定義、相容 I2C 生態的進階匯流排。 | 規格與上限（速率/時序/模式）請以 **MIPI I3C 規範版本** 與 **目標平台 I3C controller datasheet** 對照；面試回答避免背固定數字。參考：<https://www.mipi.org/specifications> | [02](02-mcu-and-peripherals/) |
| SPI | SPI | 高吞吐同步序列介面。 | 沒有統一高層協定，需明確 mode/clock/polarity。 | [02](02-mcu-and-peripherals/) |
| UART | UART | 非同步序列通訊，常用於 debug console。 | 容易受 baud rate 誤差與雜訊影響。 | [02](02-mcu-and-peripherals/) |
| 即時作業系統 | RTOS | 以可預測時限（deadline/latency）為核心的作業系統。 | 即時不等於一定高效能。 | [03](03-rtos-fundamentals/) |
| 任務 | Task | RTOS 中可被排程的執行單位。 | 不同 RTOS 對 stack/priority/狀態定義不同。 | [03](03-rtos-fundamentals/) |
| 行程切換 | Context Switch | CPU 在任務間切換時儲存並還原執行上下文。 | FPU、特權層與中斷巢狀會改變成本。 | [03](03-rtos-fundamentals/) |
| 互斥鎖 | Mutex | 用於保護共享資源的一種所有權鎖。 | 通常具所有權概念，不應在 ISR 任意釋放。 | [03](03-rtos-fundamentals/) |
| 訊號量 | Semaphore | 用於計數資源或任務通知的同步原語。 | 二元 semaphore 不是 mutex 的完整替代。 | [03](03-rtos-fundamentals/) |
| 優先權反轉 | Priority Inversion | 高優先任務被較低優先路徑間接阻塞。 | 需說明是否有 priority inheritance/ceiling。 | [03](03-rtos-fundamentals/) |
| 死結 | Deadlock | 多個工作互相等待且無法前進。 | 需檢查資源取得順序與超時策略。 | [03](03-rtos-fundamentals/) |
| 安全啟動 | Secure Boot | 開機鏈路中逐層驗證映像的完整性與來源。 | 主要保護開機可信，不等同執行期全域防護。 | [04](04-hardware-security-erot/) |
| 信任鏈 | Chain of Trust | 從信任根延伸到後續元件的驗證關係。 | 任一節點驗證失效都會破壞整體可信性。 | [04](04-hardware-security-erot/) |
| 裝置認證 | Device Attestation | 裝置向驗證方證明自身狀態與身份。 | 證明內容取決於量測範圍與證書鏈設計。 | [04](04-hardware-security-erot/) |
| 對稱式加密 | Symmetric Crypto | 加解密使用同一把密鑰，通常效率較高。 | 金鑰配送與輪替是主要風險。 | [04](04-hardware-security-erot/) |
| 非對稱式加密 | Asymmetric Crypto | 公私鑰分離，常用於簽章與金鑰交換。 | 計算成本通常高於對稱式加密。 | [04](04-hardware-security-erot/) |
| 雜湊 | Hash | 將資料映射成固定長度摘要。 | 只能保完整性指紋，不能單獨提供身分驗證。 | [04](04-hardware-security-erot/) |
| 訊息驗證碼 | MAC | 使用共享密鑰保護訊息完整性與資料來源驗證。 | 驗證雙方都需持有同一密鑰。 | [04](04-hardware-security-erot/) |
| 威脅建模 | Threat Modeling | 系統化辨識攻擊面、威脅與緩解策略的方法。 | 需持續迭代，不是一次性文件。 | [04](04-hardware-security-erot/) |
| 管理元件傳輸協定 | MCTP | 管理平面元件間交換封包的傳輸基礎。 | 需區分傳輸層行為與上層協定語意。 | [05](05-dmtf-standards/) |
| 平台層資料模型 | PLDM | 用於平台管理資料模型與控制命令的一組標準。 | 各 Type/Command 支援度依裝置實作而異。 | [05](05-dmtf-standards/) |
| 安全協定與資料模型 | SPDM | 裝置間做身份驗證、量測交換與安全會話建立的標準。 | 版本/欄位差異以 DMTF **DSP0274** 對應版本為準（回答時說明你引用的版本）。參考：<https://www.dmtf.org/dsp/DSP0274> | [05](05-dmtf-standards/) |
| 隨機數 | Nonce | 一次性值，用於防止重播攻擊。 | 不可重用；品質不足會削弱安全性。 | [05](05-dmtf-standards/) |
| 真亂數產生器 | TRNG | 依賴物理噪聲產生隨機數的硬體機制。 | TRNG「品質/吞吐」屬 SoC 實作與驗證結果；面試回答應區分「熵源設計要求」與「特定 SoC 實測」。參考：NIST SP 800-90B（entropy source 指南）<https://csrc.nist.gov/pubs/sp/800/90/b/final> | [05](05-dmtf-standards/) |
| DGX 管理拓樸 | DGX Management Topology | 描述 DGX 平台中 BMC/MCU/GPU 的管理連結。 | DGX 管理拓樸依機型/世代而異；面試回答避免背固定拓樸，改描述角色（BMC/ERoT/Host）與資料面/控制面。參考：NVIDIA DGX Docs hub <https://docs.nvidia.com/dgx/> | [06](06-dgx-gpu-architecture/) |
| 根信任元件 | ERoT (Embedded Root of Trust) | 平台可信啟動與身分基礎的信任錨點。 | 需區分硬體信任根與韌體信任鏈責任。 | [06](06-dgx-gpu-architecture/) |
| MISRA C | MISRA C | 安全關鍵 C/C++ 開發常用的規範集合。 | 遵循規範不等同自動無 bug。 | [07](07-software-safety-and-compliance/) |
| 偏差申請 | Deviation | 對規範例外給出風險評估與可追溯理由。 | 沒有審核與證據的 deviation 等同規範破口。 | [07](07-software-safety-and-compliance/) |
| 記憶體保護單元 | MPU | 透過區段權限限制存取，降低越界破壞風險。 | 區段切分錯誤會造成誤報或保護缺口。 | [08](08-programming-and-tooling/) |
| 硬體故障例外 | Hard Fault | MCU 發生重大錯誤時觸發的例外機制。 | 原因需結合 CFSR/HFSR/堆疊現場交叉判讀。 | [08](08-programming-and-tooling/) |
| 可設定故障狀態暫存器 | CFSR | 用於判斷 fault 類型與原因的關鍵狀態暫存器。 | 需拆分 MMFSR/BFSR/UFSR 子欄位解讀。 | [08](08-programming-and-tooling/) |
| 聯合測試行動小組 | JTAG | 常用於晶片除錯、燒錄與低層觀察的硬體介面。 | 鎖定策略不當可能成為實體攻擊入口。 | [08](08-programming-and-tooling/) |
| GNU 除錯器 | GDB | 常見的軟體除錯工具，可搭配 JTAG 調試韌體。 | 無法單靠 GDB 解決時序競態，需配合硬體觀測。 | [08](08-programming-and-tooling/) |
| 情境任務行動結果 | STAR | 行為面試回答框架：Situation/Task/Action/Result。 | 重點是可驗證細節，不是背模板。 | [09](09-behavioral-interview/) |
| 模擬面試 | Mock Interview | 以正式面試方式演練並取得回饋。 | 若缺追問環節，評估結果會偏樂觀。 | [10](10-mock-interviews/) |

# Module 00：綜合面試題 — MCU 基礎觀念

> 以下題目涵蓋跨主題的 MCU 基礎觀念，不歸屬於單一認知轉換面向，
> 但在面試中經常出現於 warm-up 或 system design 環節。

---


## 零基礎入口

### 先備知識
至少讀過本模組 01~03，能口頭說出轉換重點。

### 白話版
這份 QA 是模擬追問，不是標準答案。目的是訓練你在壓力下仍維持結構化回答。

### OpenBMC 對照
對照 OpenBMC incident review：先講現象、再講 root cause、最後講預防，面試回答同理。

### 最小練習
錄音回答 3 題，每題 90 秒；回放檢查是否有「情境→決策→結果→反思」。

### 常見卡點
回答只講做了什麼，沒講為什麼這樣取捨。

## Q1：解釋 MCU 的啟動流程（Boot Sequence），以及它和 Linux 啟動有何不同？

### 面試官的意圖

確認你理解 Bare-metal 程式碼「從 Reset 到 main()」之間發生了什麼。這是 MCU 工程師的基本功。

### 標準答案

**MCU 啟動流程（以 ARM Cortex-M 為例）**：

```
Power-On / Reset
    │
    ▼
1. CPU 從 0x00000000 讀取 Initial SP (Stack Pointer) 值
    │
    ▼
2. CPU 從 0x00000004 讀取 Reset Vector (Reset_Handler 位址)
    │
    ▼
3. 跳轉到 Reset_Handler 執行 startup code：
    │
    ├── a. 初始化 .data 段：從 Flash 複製已初始化全域變數到 SRAM
    ├── b. 清零 .bss 段：將未初始化全域變數所在的 SRAM 清為 0
    ├── c. 初始化 C Runtime (如 FPU 啟用、clock 設定)
    │
    ▼
4. 呼叫 main()
    │
    ▼
5. main() 中初始化周邊 (GPIO, UART, I2C, SPI, Timer...)
    │
    ▼
6. 啟動 RTOS Scheduler (如果使用 RTOS)
    │  或進入 Super Loop (while(1) { ... })
    ▼
   [系統正式運行]
```

**與 Linux 啟動的對比**：

| 階段 | Linux | MCU |
|------|-------|-----|
| 硬體初始化 | BIOS/UEFI → U-Boot | Startup Code (幾十行組合語言) |
| OS 載入 | Bootloader 載入 Kernel Image 到 RAM | 沒有 OS 載入步驟，Code 直接從 Flash 執行 (XIP) |
| 根檔案系統 | Mount rootfs (ext4/squashfs) | 沒有檔案系統 |
| 服務啟動 | systemd 依序啟動 daemon | main() 中依序初始化 |
| 到可用狀態耗時 | 數十秒 | 數十毫秒 |

### 延伸追問：Secure Boot 如何改變這個流程？

> 「加入 Secure Boot 後，在 Step 2 和 Step 4 之間會插入 **驗證步驟**：
>
> 1. Boot ROM（不可修改的硬體 ROM）先驗證 First Stage Bootloader 的數位簽章
> 2. First Stage Bootloader 再驗證 Application Firmware 的簽章
> 3. 形成 **Chain of Trust**：ROM → Bootloader → Application
>
> 這就是 ERoT (External Root of Trust) 的核心職責之一：確保每一層都被上一層驗證過，沒有被竄改。
> 詳細機制會在 [Module 04](../04-hardware-security-erot/README.md) 深入探討。」

---

## Q2：什麼是 Watchdog Timer？為什麼 MCU 系統幾乎都需要它？

### 面試官的意圖

簡單但重要的基礎題。測試你是否理解 MCU 系統的可靠性設計哲學。

### 標準答案

> 「Watchdog Timer (WDT) 是一個獨立的硬體計時器。軟體必須在規定時間內定期『餵狗』（重置計時器），
> 否則 WDT 會認為系統已經掛死，觸發硬體 Reset 強制重啟系統。」

**為什麼 MCU 需要 WDT？**

> 「在 Linux 系統中，如果一個 Process 掛了，systemd 會幫你重啟它。但在 MCU 的 Bare-metal 或 RTOS 環境中：
>
> - 沒有 supervisor process 在監控你
> - 一個無窮迴圈就能讓整台 MCU 永遠卡死
> - Hard Fault 如果沒有正確處理，系統就停在 Fault Handler 裡
>
> WDT 通常是最後一道「自動復原」防線之一：即使軟體出了未預期的 bug 或卡死，仍可在超時後把系統拉回到已知狀態。
> 但它不是萬靈丹——若系統陷入 reset loop、或持久狀態已損壞，仍需要額外的診斷與保護設計。」

**進階觀念 — Window Watchdog**：

> 「進階的 Window Watchdog 不只檢查『太久沒餵』，還檢查『太早餵』。餵狗必須在特定的時間窗口內，
> 這可以偵測到更多類型的軟體異常（例如：某個迴圈跑太快可能代表邏輯錯誤）。」

### 常見陷阱

- **不要只回答「防止系統掛死」**：太淺，補上 Window WDT 和 Independent WDT 的概念
- **不要忘記提到 WDT 在 Secure Boot 中的角色**：如果 Secure Boot 驗證失敗卡住，WDT 確保系統不會永遠磚化

---

## 面試準備建議

1. **準備 2-3 個你自己的 OpenBMC 真實案例**，並事先演練「如果這件事發生在 MCU 上會怎樣」的分析
2. **不要害怕說『我不確定』**：但要接著說「我會怎麼查證」，展現你的學習能力
3. **展現全局觀**：面試 NVIDIA MCU 最強的表現，是讓面試官覺得「這個人不只會寫 MCU code，他理解整個 Server 管理生態系」

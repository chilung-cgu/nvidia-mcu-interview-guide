# SPI 與 UART 深度解析

> SPI 和 UART 是 MCU 上除了 I2C 之外最常用的通訊介面。
> SPI 用於高速通訊（Flash、ADC），UART 用於除錯和低速通訊。

---


## 零基礎入口

### 先備知識
同步/非同步傳輸概念，知道 full-duplex。

### 白話版
SPI 適合高速短距離、UART 適合簡單序列通訊；選型重點在 pin 成本與容錯。

### OpenBMC 對照
OpenBMC debug console 常是 UART；某些外設 flash/sensor 透過 SPI。

### 最小練習
各寫一張表：SPI 與 UART 的優點、缺點、典型故障模式。

### 常見卡點
只比較速度，不比較 framing、clock dependency、線材噪聲容忍度。

## 1. SPI (Serial Peripheral Interface)

### 連接架構

```
        ┌─────────┐                  ┌─────────┐
        │  Master  │     SCLK ──────►│  Slave  │
        │  (MCU)   │     MOSI ──────►│ (Flash) │
        │          │◄────── MISO     │         │
        │          │     CS#  ──────►│         │
        └─────────┘                  └─────────┘

4 線制：
- SCLK: Clock（Master 驅動）
- MOSI: Master Out, Slave In（主→從的資料）
- MISO: Master In, Slave Out（從→主的資料）
- CS#:  Chip Select（低有效，選擇目標 Slave）

特性：
- 全雙工（同時收發）
- 沒有定址機制（靠 CS# pin 選擇 Slave）
- 沒有 ACK 機制（Master 不知道 Slave 是否正確接收）
- 速率遠高於 I2C（可達數十 MHz）
```

### SPI 四種模式 (CPOL / CPHA)

```
Mode 0 (CPOL=0, CPHA=0)：最常見
SCLK: ___┌──┐__┌──┐__┌──┐__
         │  │  │  │  │  │
Data:  XX╱D7 ╲╱D6 ╲╱D5 ╲╱  
       ↑ 在上升沿取樣

Mode 1 (CPOL=0, CPHA=1)：
SCLK: ___┌──┐__┌──┐__┌──┐__
Data:  ___╱D7 ╲╱D6 ╲╱D5 ╲
       在下降沿取樣

Mode 2 (CPOL=1, CPHA=0)：
SCLK: ───┘  └──┘  └──┘  └──
Data:  XX╱D7 ╲╱D6 ╲╱D5 ╲╱
       在下降沿取樣

Mode 3 (CPOL=1, CPHA=1)：
SCLK: ───┘  └──┘  └──┘  └──
Data:  ───╱D7 ╲╱D6 ╲╱D5 ╲
       在上升沿取樣
```

| 參數 | 0 | 1 |
|------|---|---|
| **CPOL** (Clock Polarity) | Idle 時 SCLK = Low | Idle 時 SCLK = High |
| **CPHA** (Clock Phase) | 在第一個邊沿取樣 | 在第二個邊沿取樣 |

> **面試關鍵**：你必須能說出「Mode 0 是 CPOL=0, CPHA=0，在 SCLK 上升沿取樣」。
> 不同的 SPI Slave 裝置要求不同的 Mode，設錯會讀到全是 0xFF 或亂碼。

> ⚠️ **進階補充**：SPI 是 full-duplex。即使你只想「讀」，Master 仍需送出 dummy byte 產生時鐘；
> 即使你只想「寫」，也可能同時收到無效回傳資料，driver 必須明確丟棄或檢查。

### SPI vs I2C 比較

| 特性 | SPI | I2C |
|------|-----|-----|
| 線路數量 | 4 (+ 每個 Slave 一條 CS#) | 2 (SCL + SDA) |
| 速率 | 可達 50+ MHz | 最高 3.4 MHz (HS-mode) |
| 全雙工 | 是 | 否（半雙工） |
| 多 Slave | 每個 Slave 需要獨立 CS# | 用位址區分 |
| ACK 機制 | 無 | 有 |
| 適用場景 | SPI Flash、ADC、顯示器 | Sensor、EEPROM、系統管理 |

---

## 2. UART (Universal Asynchronous Receiver/Transmitter)

### 訊框格式

```
Idle ──┐   ┌───┬───┬───┬───┬───┬───┬───┬───┬───┬───┐   ┌── Idle
       │   │ D0│ D1│ D2│ D3│ D4│ D5│ D6│ D7│ P │ S │   │
       └───┘   │   │   │   │   │   │   │   │   │   └───┘
       Start   └───────── 8 Data Bits ─────────┘ Parity Stop
       Bit                                        (可選)  Bit

常見配置：8N1 = 8 data bits, No parity, 1 stop bit
波特率：9600, 115200, 1000000 (1M) 等
```

### UART 在 MCU 除錯中的角色

```c
// 在 MCU 上，UART 通常用於：
// 1. Debug Console（替代 printf 的輸出管道）
// 2. 與外部設備的低速通訊
// 3. Boot Mode 下的 Firmware 載入

// 重新導向 printf 到 UART（Retarget）
int _write(int fd, const char *buf, int len) {
    for (int i = 0; i < len; i++) {
        while (!(USART1->SR & USART_SR_TXE));  // 等待 TX 就緒
        USART1->DR = buf[i];                     // 寫入一個 byte
    }
    return len;
}

// ⚠️ 注意：在 production firmware 中通常會禁用 UART printf
// 因為：
// 1. 每次 printf 都在 busy-wait，浪費 CPU cycles
// 2. printf 的 Stack 使用量很大（1KB+）
// 3. UART 輸出可能洩漏敏感資訊（安全考量）
//
// 替代方案：SWO/ITM Trace（低侵入性的 debug output）
```

### 波特率誤差

```
UART 沒有共用 Clock（不像 SPI 有 SCLK），
所以 Master 和 Slave 必須事先約定相同的波特率。

波特率由 MCU 的時鐘源除頻產生：
  BaudRate = f_PCLK / (16 × USARTDIV)

如果時鐘源不精確（例如使用內部 RC 振盪器而非外部晶振），
實際波特率會偏離目標值。

常見工程經驗：總誤差（TX+RX）若超過幾個百分點，通訊錯誤率會明顯升高。
這就是為什麼高速 UART 通訊通常需要外部晶振或更精準時鐘源。

> 這段沒有通用的「±X%」標準答案：可容忍誤差是**兩端 UART 實作 + oversampling + frame 格式（資料位/stop/parity）+ 時鐘源誤差**共同決定。
> 面試時建議把重點放在「如何評估與驗證」：查目標 MCU UART 章節（`baud rate tolerance`, `oversampling`, `receiver sampling`）、對端裝置 datasheet，並用 logic analyzer/示波器量測位元時間與錯誤率。
```

---

## 3. SPI Flash 操作範例

```c
// SPI Flash 常用命令
#define SPI_FLASH_READ_ID       0x9F
#define SPI_FLASH_READ_DATA     0x03
#define SPI_FLASH_WRITE_ENABLE  0x06
#define SPI_FLASH_PAGE_PROGRAM  0x02
#define SPI_FLASH_SECTOR_ERASE  0x20
#define SPI_FLASH_READ_STATUS   0x05

// 讀取 SPI Flash JEDEC ID
uint32_t spi_flash_read_id(void) {
    uint8_t tx[4] = { SPI_FLASH_READ_ID, 0, 0, 0 };
    uint8_t rx[4] = { 0 };

    CS_LOW();                           // 拉低 CS# 選擇 Flash
    spi_transfer(tx, rx, 4);            // 發送命令同時接收回應
    CS_HIGH();                          // 拉高 CS# 結束

    // rx[1] = Manufacturer ID
    // rx[2] = Memory Type
    // rx[3] = Capacity
    return (rx[1] << 16) | (rx[2] << 8) | rx[3];
}

// ⚠️ SPI Flash 寫入注意事項：
// 1. 寫入前必須先 Write Enable (WREN)
// 2. 寫入前必須先擦除（Erase），Flash 只能從 1→0，不能從 0→1
// 3. 擦除的最小單位是 Sector (通常 4KB)
// 4. 寫入的最大單位是 Page (通常 256 bytes)
// 5. 擦除/寫入需要時間（ms 級），要用 Read Status 等待完成
```

> **在 NVIDIA MCU 情境中的 SPI Flash 應用**：
> ERoT MCU 的 Firmware 通常存在 SPI Flash 中。Secure Boot 流程會從 SPI Flash 讀取
> Firmware Image，驗證數位簽章後才跳轉執行。PLDM Firmware Update 也是透過
> 先將新 Image 寫入 SPI Flash 的備用 Bank，驗證後切換 Boot Bank。

---

## 面試題

### Q1：SPI 的四種模式 (Mode 0~3) 是什麼？你怎麼確定要用哪種？

#### 標準答案

> 「SPI 的四種模式由 CPOL（Clock Polarity）和 CPHA（Clock Phase）決定：
> - Mode 0 (CPOL=0, CPHA=0)：Idle Low，第一邊沿（上升沿）取樣 — 最常見
> - Mode 1 (CPOL=0, CPHA=1)：Idle Low，第二邊沿（下降沿）取樣
> - Mode 2 (CPOL=1, CPHA=0)：Idle High，第一邊沿（下降沿）取樣
> - Mode 3 (CPOL=1, CPHA=1)：Idle High，第二邊沿（上升沿）取樣
>
> 確定方式：**查閱 Slave 裝置的 Datasheet**。Datasheet 會明確說明支援哪種 mode。
> 設錯 mode 不會產生硬體損壞，但讀出來的資料會全是 0xFF 或亂碼。」

### Q2：SPI 和 I2C 各適合什麼場景？

#### 標準答案

> 「SPI 適合 **高速、大量資料傳輸** 的場景：SPI Flash (Firmware 儲存)、
> 高速 ADC、TFT 顯示器。缺點是每個 Slave 需要一條 CS# 線，佈線多。
>
> I2C 適合 **低速、多設備** 的場景：溫度 Sensor、電壓監控、EEPROM。
> 只需要 2 條線就能連接數十個設備，節省 GPIO。
>
> 在 NVIDIA DGX 中：
> - SPI：MCU 與 SPI Flash（韌體儲存）之間
> - I2C/I3C：MCU 與各種 Sensor、BMC 之間（MCTP over I2C/I3C）」

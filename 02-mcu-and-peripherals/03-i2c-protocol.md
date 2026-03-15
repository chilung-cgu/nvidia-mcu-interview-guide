# I2C 協定深度解析

> 你在 OpenBMC 中用 `i2cget` / `i2cset` 或 `i2c-dev` 操作 I2C，
> 現在你需要理解 I2C 的 **每一個時序細節**，因為你要直接操作 I2C Controller 暫存器。

---


## 零基礎入口

### 先備知識
open-drain、pull-up、start/stop 基礎。

### 白話版
I2C 是共享兩條線的慢速多裝置匯流排，可靠性取決於時序與錯誤處理。

### OpenBMC 對照
OpenBMC sensor/hwmon 常走 I2C；理解 clock stretching 與 NACK 對除錯很關鍵。

### 最小練習
用邏輯分析儀記錄一次讀取 transaction，標出 START、address、ACK、STOP。

### 常見卡點
忽略 bus stuck recovery（SCL/SDA 被拉低）。

## 1. I2C 基礎架構

```
        VDD
         │
        ┌┤├─────────────────────────────────── SCL (Clock)
        │                   │           │
        ┌┤├─────────────────────────────────── SDA (Data)
        │                   │           │
   ┌─────────┐        ┌─────────┐  ┌─────────┐
   │  Master  │        │ Slave A │  │ Slave B │
   │ (MCU)    │        │ (0x48)  │  │ (0x50)  │
   └─────────┘        └─────────┘  └─────────┘

特性：
- 兩線制：SCL (Clock) + SDA (Data)
- Open-Drain：需要外部上拉電阻
- 多 Master / 多 Slave 架構
- 7-bit 或 10-bit 定址
```

---

## 2. I2C 通訊時序

### 標準寫入流程

```
Master:  [S][Addr+W][   ][Reg ][   ][Data][   ][P]
               │     ACK   │    ACK   │    ACK
Slave:         │      │    │     │    │     │
               ▼      ▼    ▼     ▼    ▼     ▼
          Start  地址+寫  暫存器  資料   Stop
                 (7bit)   位址   寫入
```

### 標準讀取流程（Combined Format）

```
Master:  [S][Addr+W][   ][Reg ][   ][Sr][Addr+R][   ][    ][NACK][P]
               │     ACK   │    ACK       │      ACK  Data
Slave:         │      │    │     │        │       │    │
               ▼      ▼    ▼     ▼        ▼       ▼    ▼
          Start  地址+寫  暫存器  Repeated  地址+讀  Slave   Stop
                          位址    Start            回傳資料
```

> **為什麼讀取需要 Repeated Start？**
> 因為你需要先「告訴 Slave 你要讀哪個暫存器」（寫操作），
> 然後才能「從那個暫存器讀取資料」（讀操作）。
> Repeated Start 讓你不用釋放匯流排就能從寫切換到讀。

---

## 3. I2C 速率等級

| 模式 | 速率 | 典型應用 |
|------|------|----------|
| Standard Mode | 100 kHz | 一般 Sensor |
| Fast Mode | 400 kHz | 溫度/電壓 Sensor |
| Fast Mode Plus | 1 MHz | 較高速的 Sensor/EEPROM |
| High-speed Mode | 3.4 MHz | 較少見 |

---

## 4. Clock Stretching

```
正常情況：
SCL:  ┌──┐  ┌──┐  ┌──┐
      │  │  │  │  │  │
   ───┘  └──┘  └──┘  └──

Clock Stretching（Slave 拉住 SCL）：
SCL:  ┌──┐  ┌──────────────┐  ┌──┐
      │  │  │  Slave 處理中  │  │  │
   ───┘  └──┘              └──┘  └──
               ↑
          Slave 將 SCL 拉低
          Master 等待 SCL 被釋放
```

> **Clock Stretching 是 MCU 作為 I2C Slave 時的重要機制**：
> 當 Master 發送資料的速度超過 Slave 的處理能力時，
> Slave 可以將 SCL 拉低，暫停通訊，直到準備好再釋放。
>
> **SMBus 規範對 clock low timeout 有明確上限**（常見引用為 25ms 等級）。超過後，
> 主機通常會判定裝置異常並執行 recovery。
>
> ⚠️ 待查證：SMBus timeout 的精確數值/定義（clock low timeout、bus timeout）請以
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
> 最新 SMBus Specification 為準，關鍵字：`Clock Low Timeout`, `Bus Timeout`, `tTIMEOUT`。

---

## 5. SMBus — I2C 的嚴格子集

| 特性 | I2C | SMBus |
|------|-----|-------|
| Clock Stretching | 無限制 | 最長 25ms |
| 最低頻率 | 無要求 | 10 kHz（避免太慢卡住匯流排） |
| 邏輯電壓 | VIL < 0.3Vdd, VIH > 0.7Vdd | 固定閾值 (0.8V / 2.1V) |
| CRC 校驗 | 無（可選） | PEC (Packet Error Checking, CRC-8) |
| Alert 機制 | 無標準 | SMBALERT# pin |
| 超時 | 無 | 35ms 超時 |

> **為什麼 NVIDIA 使用 SMBus 而不是純 I2C？**
> 伺服器環境需要更嚴格的通訊可靠性。SMBus 的超時機制和 CRC 校驗
> 防止匯流排被一個故障設備永久佔用。

> ⚠️ 待查證：35ms、10kHz 等 SMBus 數值請以實際版本規範和平台設計文件為準。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。

---

## 6. MCU 端 I2C 暫存器操作範例

```c
// 以簡化的 I2C Controller 為例
typedef struct {
    volatile uint32_t CR1;      // Control Register 1
    volatile uint32_t CR2;      // Control Register 2
    volatile uint32_t OAR1;     // Own Address Register (Slave mode)
    volatile uint32_t DR;       // Data Register
    volatile uint32_t SR1;      // Status Register 1
    volatile uint32_t SR2;      // Status Register 2
    volatile uint32_t CCR;      // Clock Control Register
} I2C_TypeDef;

// 發送一個 byte 到指定 Slave
int i2c_write_byte(I2C_TypeDef *i2c, uint8_t slave_addr,
                    uint8_t reg, uint8_t data) {
    // 1. 產生 Start Condition
    i2c->CR1 |= I2C_CR1_START;
    while (!(i2c->SR1 & I2C_SR1_SB));     // 等待 Start 完成

    // 2. 發送 Slave Address + Write bit
    i2c->DR = (slave_addr << 1) | 0;       // bit 0 = 0 表示寫
    while (!(i2c->SR1 & I2C_SR1_ADDR));    // 等待 ACK
    (void)i2c->SR2;                         // 清除 ADDR flag（讀 SR2）

    // 3. 發送 Register Address
    i2c->DR = reg;
    while (!(i2c->SR1 & I2C_SR1_TXE));    // 等待 TX 完成

    // 4. 發送 Data
    i2c->DR = data;
    while (!(i2c->SR1 & I2C_SR1_TXE));

    // 5. 產生 Stop Condition
    i2c->CR1 |= I2C_CR1_STOP;

    return 0;
}
```

> ⚠️ **簡化說明**：上面是教學用 happy-path，實務上必須補上 timeout 與錯誤旗標處理  
> （如 `NACK/AF`, `BERR`, `ARLO`, `OVR`, bus busy timeout），否則 ISR 或輪詢可能卡死。

> **對比 OpenBMC**：在 Linux 上你只需要 `i2c_smbus_write_byte_data(fd, reg, data)`，
> Kernel Driver 幫你處理所有時序。在 MCU 上你必須自己管理每一個步驟和每一個 flag。

---

## 面試題

### Q1：I2C 讀取一個 Sensor 暫存器需要幾個步驟？請畫出完整時序。

#### 標準答案

> 「讀取需要 Combined Format（寫後讀）：
> 1. Master 發送 Start
> 2. Master 發送 Slave Address + Write bit → Slave ACK
> 3. Master 發送 Register Address → Slave ACK
> 4. Master 發送 Repeated Start（不釋放匯流排）
> 5. Master 發送 Slave Address + Read bit → Slave ACK
> 6. Slave 回傳 Register Data → Master NACK（表示不再讀取）
> 7. Master 發送 Stop」

### Q2：I2C 匯流排上有一個 Slave 掛了（一直拉住 SDA），你怎麼恢復？

#### 標準答案

> 「這是 I2C Bus Stuck 的經典問題。SDA 被拉低通常是因為 Slave 卡在傳輸中間
> （例如 Master 突然重啟，Slave 還在等待 Clock）。恢復步驟：
>
> 1. **Master 手動 Clock 9 個 SCL 脈衝**：Slave 會在 SDA 上移出剩餘的 bit
> 2. 確認 SDA 已經被釋放（回到高電平）
> 3. Master 發送一個 Stop Condition
> 4. 如果仍然卡住，硬體 Reset 該 Slave
>
> 在 MCU 程式中，I2C 初始化時應該先做 Bus Recovery 確保匯流排乾淨。」

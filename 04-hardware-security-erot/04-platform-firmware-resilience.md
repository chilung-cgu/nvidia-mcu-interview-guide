# Platform Firmware Resilience (PFR) — 平台韌體防禦

> PFR 可對照 NIST SP 800-193 的框架；ERoT 常被用作該框架在平台韌體上的主要執行者之一。
> 面試時提到 PFR 的三支柱（Protect / Detect / Recover）能立即展現你的系統安全知識深度。

---


## 零基礎入口

### 先備知識
secure boot、update rollback、故障復原概念。

### 白話版
PFR 是在攻擊或損毀後仍能恢復可信狀態，重點在偵測+復原閉環。

### OpenBMC 對照
OpenBMC 韌體更新機制中的 A/B bank 與 rollback policy 可作為 PFR 的實作對照。

### 最小練習
列出三種韌體損毀情境，分別給偵測點與復原動作。

### 常見卡點
只有備援映像，卻沒有完整的觸發條件與驗證流程。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. NIST SP 800-193 概述

### 1.1 文件全名與目的

```
NIST SP 800-193: Platform Firmware Resiliency Guidelines

目的：定義平台韌體在面對攻擊時的「防護 → 偵測 → 恢復」能力要求。

適用範圍：
  - 伺服器 BIOS/UEFI
  - BMC 韌體
  - NIC 韌體
  - GPU 韌體
  - 所有影響平台安全的非 OS 軟體（包含 ERoT 自身的韌體）
```

### 1.2 三大支柱

```
┌────────────────────────────────────────────────────────────┐
│                 NIST SP 800-193 三大支柱                    │
│                                                            │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐     │
│  │   Protect    │  │   Detect     │  │   Recover    │     │
│  │   (保護)     │  │   (偵測)     │  │   (恢復)     │     │
│  │              │  │              │  │              │     │
│  │ 防止未授權的 │  │ 偵測韌體是否 │  │ 將韌體恢復到 │     │
│  │ 韌體修改     │  │ 已被竄改     │  │ 已知安全狀態 │     │
│  └──────┬───────┘  └──────┬───────┘  └──────┬───────┘     │
│         │                 │                 │              │
│    Secure Boot      Runtime Hash       A/B Recovery       │
│    Write Protect    Comparison         Firmware Update     │
│    Access Control   Attestation        Factory Reset       │
│    Anti-Rollback    Event Logging      Safe Mode           │
└────────────────────────────────────────────────────────────┘
```

---

## 2. Protect（保護）

### 2.1 ERoT 作為 Flash 保護者

```
典型架構：ERoT 控制被保護元件的 SPI Flash 存取

┌─────────────┐      SPI Bus       ┌─────────────┐
│  被保護元件  │←───── (Host IF) ───│  SPI Flash   │
│  (GPU/CPU)   │                    │  (BIOS/FW)   │
└──────────────┘                    └──────┬───────┘
                                          │
                                    SPI Bus (Protected IF)
                                          │
                                   ┌──────┴───────┐
                                   │    ERoT      │
                                   │   (MCU)      │
                                   └──────────────┘

ERoT 作為 SPI Flash 的「守門人」：
  - 正常運行時：ERoT 透過 SPI Mux 控制被保護元件對 Flash 的存取
  - 防寫保護：ERoT 鎖定 Flash 的寫入通道，被保護元件只能讀取
  - 韌體更新時：ERoT 先驗證新 Image 的簽章 → 通過後才允許寫入
```

### 2.2 Access Control Policy（存取控制策略）

```c
// ERoT Flash 存取控制的概念實作

typedef enum {
    FLASH_REGION_BOOTLOADER,   // 量產常設為長期寫保護（依策略可調）
    FLASH_REGION_APP_PRIMARY,  // 只有 Authenticated Update 可寫
    FLASH_REGION_APP_BACKUP,   // 只有 Authenticated Update 可寫
    FLASH_REGION_CONFIG,       // ERoT 可寫（配置資料）
    FLASH_REGION_LOG,          // ERoT 可寫（安全日誌，Append-only）
} flash_region_t;

typedef enum {
    ACCESS_NONE     = 0x00,
    ACCESS_READ     = 0x01,
    ACCESS_WRITE    = 0x02,
    ACCESS_EXECUTE  = 0x04,
} access_perm_t;

// 存取控制矩陣
//                     ERoT      Host (GPU/CPU)   BMC (透過 MCTP)
// BOOTLOADER:        R -- X       R -- --         R -- --
// APP_PRIMARY:       R W  X       R -- --         R -- --
// APP_BACKUP:        R W  --      R -- --         R -- --
// CONFIG:            R W  --      R -- --         R -- --
// LOG:               R W  --      R -- --         R -- --     (Append-only)

bool check_access(flash_region_t region,
                  requester_t requester,
                  access_perm_t requested) {
    access_perm_t allowed = policy_table[region][requester];
    return (requested & allowed) == requested;
}
```

### 2.3 Write Protection 機制

| 保護層級 | 機制 | 效果 |
|---------|------|------|
| 硬體寫保護 | Flash WP# pin 由 ERoT GPIO 控制 | 即使韌體有漏洞也無法寫入 |
| 軟體寫保護 | Flash Status Register 的 Block Protect bits | 可彈性設定保護區域 |
| ERoT Mux 控制 | SPI Mux 由 ERoT 切換 | 被保護元件無法直接存取 Flash |

---

## 3. Detect（偵測）

### 3.1 Runtime Integrity Monitoring（運行時完整性監控）

```c
// ERoT 定期掃描被保護的 Flash 內容

void runtime_integrity_check_task(void *param) {
    while (1) {
        for (int i = 0; i < NUM_PROTECTED_REGIONS; i++) {
            // 1. 讀取 Flash 區域內容
            uint8_t hash[32];
            sha256_flash_region(regions[i].start,
                              regions[i].size,
                              hash);

            // 2. 與啟動時記錄的 Golden Hash 比對
            if (memcmp(hash, regions[i].golden_hash, 32) != 0) {
                // 偵測到竄改！
                security_event_t event = {
                    .type = SEC_EVENT_INTEGRITY_VIOLATION,
                    .region = i,
                    .timestamp = get_rtc_time(),
                };
                log_security_event(&event);
                trigger_recovery(i);
            }
        }

        // 掃描間隔：需要在「偵測速度」和「CPU 使用率」之間權衡
        // 常見設定：每 30 秒到 5 分鐘掃描一次（依風險與功耗策略調整）。

> ⚠️ 待查證：掃描週期與啟動時間均為情境示意。
> 待補來源：平台安全策略文件與量測紀錄
        vTaskDelay(pdMS_TO_TICKS(SCAN_INTERVAL_MS));
    }
}
```

> **設計考量**：
> - 掃描太頻繁 → 佔用 SPI Bus 頻寬，影響正常運作
> - 掃描太慢 → 攻擊者有時間竄改後恢復，逃過偵測 (TOCTOU)
> - 最佳實踐：隨機化掃描間隔，讓攻擊者無法預測掃描時機

### 3.2 Pre-Boot Detection（啟動前偵測）

```
每次系統開機前，ERoT 完整驗證被保護元件的韌體：

1. ERoT 先於被保護元件上電
   （Power Sequencing 確保 ERoT 掌控啟動順序）

2. ERoT 讀取被保護元件的 SPI Flash → 計算 Hash → 驗簽

3. 驗證通過 → ERoT 釋放 Reset line → 被保護元件開始啟動
   驗證失敗 → ERoT 保持 Reset 拉低 → 被保護元件無法啟動

Power Sequencing 時序：
  t=0ms    ERoT 上電
  t=50ms   ERoT 完成自身 Secure Boot（示意）
  t=100ms  ERoT 讀取並驗證 GPU SPI Flash（示意）
  t=300ms  驗證通過 → 釋放 GPU Reset（示意）
  t=300ms  GPU 開始啟動（示意）
```

### 3.3 Security Event Logging（安全事件日誌）

```c
// 安全日誌必須滿足以下要求：
// 1. Append-only：設計上只允許追加，不允許原地修改
// 2. Authenticated：每筆記錄都有 HMAC 保護
// 3. Persistent：儲存在非揮發性記憶體中
// 4. Reportable：可透過 SPDM/PLDM 回報給 BMC

typedef struct {
    uint32_t sequence;     // 單調遞增序號
    uint32_t timestamp;    // RTC 時間戳
    uint8_t  event_type;   // 事件類型
    uint8_t  severity;     // 嚴重程度
    uint8_t  data[16];     // 事件詳情（如：哪個 region 被竄改）
    uint8_t  hmac[32];     // HMAC-SHA256(上述所有欄位 + 前一筆的 HMAC)
} security_log_entry_t;

// HMAC 鏈式結構：
//   Entry[n].hmac = HMAC(key, Entry[n].data || Entry[n-1].hmac)
//   → 任何一筆被竄改 → 後續所有 HMAC 都會驗證失敗
//   → 類似簡化版的 Blockchain
```

---

## 4. Recover（恢復）

### 4.1 恢復策略

```
┌───────────────────────────────────────────────────┐
│             Recovery 策略選擇                      │
│                                                   │
│  ┌─────────────┐  最快    風險：備份也可能是舊版本 │
│  │ A/B Failover│  ←──── 自動切換到備份 Image      │
│  └──────┬──────┘                                  │
│         │ 失敗                                    │
│  ┌──────┴──────┐  中等    需要外部介入             │
│  │ Recovery FW │  ←──── 啟動最小恢復韌體          │
│  │ Update      │         接收 BMC 推送的新 Image  │
│  └──────┬──────┘                                  │
│         │ 失敗                                    │
│  ┌──────┴──────┐  最慢    需要實體接觸             │
│  │ Factory     │  ←──── 使用 JTAG/SWD 重新燒錄   │
│  │ Reset       │         回到出廠狀態             │
│  └─────────────┘                                  │
└───────────────────────────────────────────────────┘
```

### 4.2 A/B Image Scheme 詳解

```c
// A/B Image 管理

typedef struct {
    uint8_t active_slot;     // 目前使用的 Slot (A=0, B=1)
    uint8_t boot_attempts;   // 啟動嘗試次數
    uint8_t max_attempts;    // 最大嘗試次數（典型值 = 3）
    uint8_t update_pending;  // 是否有等待安裝的更新
} boot_state_t;

void boot_manager(void) {
    boot_state_t state;
    read_boot_state(&state);

    // 1. 增加啟動計數
    state.boot_attempts++;
    save_boot_state(&state);

    // 2. 驗證當前 Slot 的 Image
    if (!verify_image(state.active_slot)) {
        // 驗證失敗 → 切換到另一個 Slot
        state.active_slot ^= 1;  // A↔B 切換
        state.boot_attempts = 0;

        if (!verify_image(state.active_slot)) {
            // 兩個 Slot 都失敗 → Recovery Mode
            enter_recovery_mode();
            return;
        }
    }

    // 3. 超過最大啟動次數（可能 Application 啟動後 crash）
    if (state.boot_attempts > state.max_attempts) {
        // 自動切換到另一個 Slot
        state.active_slot ^= 1;
        state.boot_attempts = 0;
        save_boot_state(&state);
    }

    // 4. 啟動成功後，Application 呼叫 confirm_boot()
    //    → 將 boot_attempts 歸零
    //    → 此 Slot 被確認為「已知正常」

    boot_from_slot(state.active_slot);
}

// Application 啟動成功後呼叫
void confirm_boot(void) {
    boot_state_t state;
    read_boot_state(&state);
    state.boot_attempts = 0;
    save_boot_state(&state);
    // 此時才能安全地更新 Anti-Rollback Counter（如果需要）
}
```

### 4.3 Authenticated Recovery

```
關鍵安全要求：Recovery Image 本身也必須被驗證！

如果 Recovery Image 不需要驗證 → 攻擊者可以：
  1. 竄改主要韌體 → 觸發 Recovery
  2. 替換 Recovery Image 為惡意程式碼
  3. 設備「恢復」後執行的是攻擊者的程式碼

正確做法：
  - Recovery Image 用同一個（或獨立的）Root Key 簽章
  - Recovery Image 存在受保護的 Flash 區域（例如 Write-Protected）
  - Recovery 模式只接受透過安全通道（SPDM Secured Message）傳送的韌體
```

---

## 5. ERoT 作為 PFR Controller 的完整角色

```
┌──────────────────────────────────────────────────────────────┐
│             ERoT 的 PFR 完整職責                              │
│                                                              │
│  ┌──────────┐                                               │
│  │ Protect  │ → Secure Boot (驗證自身韌體)                   │
│  │          │ → Flash Write Protection (控制被保護元件的Flash)│
│  │          │ → Access Control (SPI Mux 管理)                │
│  │          │ → Anti-Rollback (OTP Counter)                  │
│  └──────────┘                                               │
│                                                              │
│  ┌──────────┐                                               │
│  │ Detect   │ → Pre-Boot Verification (開機前驗證)           │
│  │          │ → Runtime Integrity Monitoring (定期掃描)      │
│  │          │ → SPDM Attestation (回報給 BMC)                │
│  │          │ → Security Event Logging (稽核日誌)            │
│  └──────────┘                                               │
│                                                              │
│  ┌──────────┐                                               │
│  │ Recover  │ → A/B Image Failover (自動切換備份)            │
│  │          │ → Recovery Mode (接收 BMC 推送的新韌體)         │
│  │          │ → PLDM FW Update (標準化更新協定)              │
│  └──────────┘                                               │
└──────────────────────────────────────────────────────────────┘
```

---

## 6. 面試題與深度解析

### Q1：請解釋 NIST SP 800-193 的三大支柱，以及 ERoT 如何實現每個支柱

**面試官的意圖**：考察你是否能將抽象的安全框架對應到具體的 ERoT 功能實作。

#### 及格回答 (60 分)

```
三大支柱是 Protect、Detect、Recover。
Protect 是防止修改，Detect 是偵測竄改，Recover 是恢復到安全狀態。
```

#### 良好回答 (80 分)

```
NIST SP 800-193 定義了 PFR 的三大支柱：

1. Protect：
   - Secure Boot 確保只有簽章通過的韌體能執行
   - Flash Write Protection 由 ERoT 透過 SPI Mux 控制
   - Anti-Rollback 防止降級到有漏洞的版本

2. Detect：
   - 啟動前：ERoT 完整驗證被保護元件的 Flash 內容
   - 運行時：定期掃描 Flash 並比對 Hash
   - 回報：透過 SPDM Attestation 將狀態回報 BMC

3. Recover：
   - A/B Image Scheme 實現自動 Failover
   - Recovery Mode 接受經驗證的韌體推送
   - 整個恢復過程也必須是認證過的（Authenticated Recovery）
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

ERoT 實現 PFR 的獨特之處，與傳統 BMC PFR 的差異：

傳統 BMC PFR（如 Intel PFR with CPLD）：
  - CPLD 監控 BMC 和 BIOS 的 SPI Flash
  - 邏輯較簡單，通常只做啟動前驗證
  - 不支援 SPDM Attestation

NVIDIA ERoT PFR：
  - 基於 ARM Cortex-M MCU → 可以運行更複雜的安全邏輯
  - 支援 SPDM 1.2+ → 可以做 Runtime Attestation
  - 保護多種元件（GPU BIOS、NIC FW、CPLD FW）
  - 與 BMC 透過 MCTP/I3C 整合 → 標準化管理

OpenBMC 經驗轉移：
  在 OpenBMC 中，韌體更新（phosphor-software-manager）也遵循類似模式：
  - Protect: 簽章驗證 + 只有 root 能寫入 /run/initramfs
  - Detect: phosphor-image-signing 驗證 MANIFEST + publickey
  - Recover: 保留 functional image + 支援 factory reset

  但 ERoT 的保護粒度更細（到 Flash Region level），
  且「保護對象」是外部元件而非自身——這是本質差異。
```

**常見陷阱**：
1. 只提 Secure Boot 就以為涵蓋了 Protect → Protect 還包含 Write Protection 和 Access Control
2. 忽略 Recover 也需要認證 → Recovery Image 本身也要驗簽
3. 不知道 NIST SP 800-193 的文件編號 → 至少記住「NIST PFR Guidelines」

---

### Q2：ERoT 如何在不影響系統效能的情況下做 Runtime Integrity Monitoring？

**面試官的意圖**：考察你在「安全性 vs 效能」之間的工程權衡能力。

#### 及格回答 (60 分)

```
定期讀取 Flash 計算 Hash 並比對。掃描間隔需要合理設定，避免影響效能。
```

#### 良好回答 (80 分)

```
Runtime Integrity Monitoring 的效能最佳化策略：

1. 分段掃描：不一次掃完整個 Flash，分成小區塊逐步掃描
   - 每次只讀 4KB-16KB → 分散 SPI Bus 佔用
   - 使用增量 Hash（streaming SHA-256）

2. 優先級排程：掃描任務設為低優先級
   - 當 ERoT 有更重要的任務（如處理 SPDM 請求）時自動讓出 CPU

3. 隨機化掃描順序：
   - 不固定掃描順序 → 攻擊者無法預測哪個區域會先被檢查
   - 防止「掃到 A 區域時竄改 B 區域」的攻擊

4. Bus 仲裁：
   - 如果 SPI Bus 是共享的，掃描必須避開被保護元件的高頻存取時段
   - 使用 I3C IBI 通知機制協調 Bus 使用
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

5. DMA 加速 + Hardware SHA：
   - 使用 DMA 從 Flash 搬資料到 SRAM → CPU 不參與資料搬移
   - 使用 Hardware SHA 引擎計算 Hash → CPU 只需設定 DMA 描述子和檢查結果
   - 結果：CPU 利用率從 ~30% 降到 ~3%

6. 事件觸發掃描（補充定期掃描）：
   - 正常情況下：每 60 秒掃描一次（低頻）
   - 偵測到異常時（如被保護元件異常重啟）：立即觸發全掃描
   - GPIO 中斷偵測到 Flash WP# pin 狀態改變：立即觸發掃描

7. 與 SPDM Attestation 整合：
   - BMC 做 SPDM GET_MEASUREMENTS 時，ERoT 可以回報
     最近一次 Runtime Scan 的結果，而不是重新掃描
   - 這樣 Attestation 回應時間不會因為掃描而增加
```

**延伸追問**：
- 「如果攻擊者在 ERoT 掃描的間隔中竄改 Flash 又恢復原狀（TOCTOU 攻擊），怎麼防？」
  → 硬體層面：使用 Flash access monitor（計數器）；軟體層面：隨機化 + 持續監控 SPI Bus 活動

---

> **下一篇**：[05-threat-modeling.md](05-threat-modeling.md) — 威脅建模與攻擊面分析

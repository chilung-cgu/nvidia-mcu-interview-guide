# Secure Boot 與 Chain of Trust — 安全啟動與信任鏈

> Secure Boot 是 ERoT 最核心的功能。面試官會要求你**畫出完整的啟動流程**，
> 解釋「信任」是如何從硬體（OTP）一路傳遞到應用程式韌體的。
> 你的 OpenBMC U-Boot Verified Boot 經驗可以直接轉換為答案中的對比論述。

---


## 零基礎入口

### 先備知識
boot 流程、金鑰/憑證基礎、不可變儲存概念。

### 白話版
Secure Boot 是每一步都驗前一步是否可信，像接力賽交棒前先驗證身分。

### OpenBMC 對照
OpenBMC dual-image + signature 驗證可對照 secure boot failover 設計。

### 最小練習
畫出 boot chain，標記每個階段的驗證材料與失敗處置。

### 常見卡點
只講驗證成功路徑，沒定義驗證失敗後的安全狀態。


> ⚠️ 進階補充：以下段落保留原本的進階細節，第一輪可先讀完「零基礎入口」，第二輪再深讀。

## 1. Root of Trust (RoT) — 信任的起點

### 1.1 什麼是 Root of Trust

```
Root of Trust = 系統中「無條件被信任」的起點。

問題：如果每個元件的信任都來自「被另一個元件驗證」，那誰來驗證第一個？
答案：硬體本身。ROM code + OTP 中的 Public Key Hash = Root of Trust。

                 無條件信任
                     │
     ┌───────────────┼──────────────────┐
     │               │                  │
  ROM Code    OTP/eFuse Key Hash    Hardware Logic
  (不可改)      (一次性寫入)        (Tamper Detection)
```

### 1.2 Root of Trust 的三種角色

| 角色 | 全名 | 功能 | ERoT 中的實現 |
|------|------|------|-------------|
| **RoT for Measurement** | 度量信任根 | 計算韌體 Hash → 產生度量報告 | Boot 過程中記錄每階段的 Hash |
| **RoT for Storage** | 儲存信任根 | 安全儲存金鑰和度量值 | OTP + Secure Key Store |
| **RoT for Reporting** | 報告信任根 | 向外部報告平台狀態 | Device Attestation (SPDM) |

> **與 TPM 的對比**：TPM 主要是 RoT for Storage + Reporting（被動角色）。
> ERoT 同時也是 **RoT for Verification**（主動角色）——它不只記錄，還主動阻止未授權韌體執行。

---

## 2. Secure Boot 完整流程

### 2.1 MCU 啟動鏈（四階段模型）

```
┌─────────────────────────────────────────────────────────────┐
│                    MCU Secure Boot Flow                      │
│                                                              │
│  Stage 0         Stage 1          Stage 2          Stage 3   │
│  ┌─────────┐    ┌─────────────┐  ┌──────────────┐ ┌───────┐│
│  │ Boot ROM │───→│ Bootloader  │─→│ RTOS + App   │→│ Run   ││
│  │ (Mask ROM)│   │ (1st Image) │  │ (2nd Image)  │ │ Time  ││
│  └─────────┘    └─────────────┘  └──────────────┘ └───────┘│
│       │               │                │                     │
│   信任來源:         驗證者:           驗證者:                │
│   OTP Key Hash    ROM 驗證了它      Bootloader 驗證了它      │
│   (不可竄改)                                                 │
│                                                              │
│  ◄── 信任鏈方向：每一階段驗證下一階段 ──►                   │
└─────────────────────────────────────────────────────────────┘
```

### 2.2 每個階段的詳細動作

#### Stage 0：Boot ROM（硬體信任根）

```c
// Boot ROM 是 Mask ROM — 製造時就燒入，無法修改
// 這是整個信任鏈唯一「不需要被驗證」的元件

void boot_rom_entry(void) {
    // 1. 初始化最基本的硬體
    //    - Clock (使用內部 RC oscillator)
    //    - 必要的 GPIO (Secure Boot 模式偵測 pin)
    //    - Internal SRAM

    // 2. 讀取 Boot Mode（生產 vs 開發模式）
    uint32_t boot_mode = read_otp_boot_mode();
    if (boot_mode == SECURE_BOOT_DISABLED) {
        // 開發模式：跳過驗證，直接跳到 Bootloader
        // ⚠️ 量產時必須永久關閉此選項（Fuse lock）
        jump_to_bootloader();
        return;
    }

    // 3. 從 OTP 讀取 Root Public Key Hash
    uint8_t otp_key_hash[32];
    read_otp(OTP_ROOT_KEY_HASH_OFFSET, otp_key_hash, 32);

    // 4. 從 Flash 讀取 Bootloader Image Header
    fw_header_t *header = (fw_header_t *)BOOTLOADER_FLASH_ADDR;

    // 5. 驗證 Public Key
    uint8_t computed_hash[32];
    sha256(header->public_key, header->key_len, computed_hash);
    if (memcmp(computed_hash, otp_key_hash, 32) != 0) {
        // Public Key 被替換 → 進入安全故障模式
        secure_boot_failure(ERR_KEY_MISMATCH);
        // 不返回！MCU 停止或重設
    }

    // 6. 驗證 Firmware Signature
    if (!ecdsa_verify(header->public_key,
                      header->fw_digest,
                      header->signature)) {
        secure_boot_failure(ERR_SIGNATURE_INVALID);
    }

    // 7. 驗證 Firmware Image Hash
    uint8_t fw_hash[32];
    sha256((uint8_t *)BOOTLOADER_CODE_ADDR, header->fw_size, fw_hash);
    if (memcmp(fw_hash, header->fw_digest, 32) != 0) {
        secure_boot_failure(ERR_HASH_MISMATCH);
    }

    // 8. 所有驗證通過 → 跳轉到 Bootloader
    jump_to_bootloader();
}
```

> **關鍵認知**：Boot ROM 程式碼在多數晶片上屬於出廠後不可更新（是否支援 patch 取決於 SoC 設計）。
> 如果 ROM code 有 Bug，若無 ROM patch 或外部緩解機制，這類 Bug 可能影響已出貨晶片。
> → 這就是為什麼 Boot ROM 必須盡可能簡單、經過嚴格形式驗證。

#### Stage 1：Bootloader 驗證 Application

```c
// Bootloader 使用與 ROM 相同的機制驗證 Application Image
// 但 Bootloader 可以更新（因為它本身已被 ROM 驗證）

void bootloader_main(void) {
    // 1. 初始化更多硬體（Flash 控制器、Watchdog）
    hw_init_extended();

    // 2. 檢查是否需要 Firmware Update
    if (check_update_pending()) {
        // 在安裝新版本前，先驗證新 Image 的簽章
        if (verify_update_image()) {
            install_update();  // 寫入 Flash
            clear_update_flag();
        } else {
            // 簽章驗證失敗 → 拒絕安裝，保留舊版本
            log_update_failure();
        }
    }

    // 3. 驗證 Application Image（與 ROM 驗 Bootloader 的流程相同）
    if (!verify_firmware_image(APP_IMAGE_ADDR)) {
        // Application 驗證失敗 → 嘗試啟動備份 Image
        if (!verify_firmware_image(APP_BACKUP_ADDR)) {
            // 備份也失敗 → 進入 Recovery Mode
            enter_recovery_mode();
        }
        boot_from_backup();
    }

    // 4. 跳轉到 Application
    jump_to_application();
}
```

---

## 3. Firmware Image 結構

```
┌────────────────────────────────────────────┐
│            Firmware Image Layout            │
│                                            │
│  Offset 0x0000 ┌────────────────────────┐  │
│                │     Image Header       │  │
│                │  ┌──────────────────┐  │  │
│                │  │ Magic Number     │  │  │  ← 識別是否為有效 Image
│                │  │ Version          │  │  │  ← Anti-rollback 檢查
│                │  │ Image Size       │  │  │
│                │  │ Entry Point      │  │  │  ← 跳轉地址
│                │  │ Public Key       │  │  │  ← 常見為 256 bytes（依憑證/格式而異）

> ⚠️ 待查證：實際 header 欄位大小與格式依產品 manifest 定義。
> 待補來源：專案 image format 規格
│                │  │ Firmware Digest  │  │  │  ← SHA-256 of code+data
│                │  │ Signature        │  │  │  ← ECDSA Signature
│                │  │ Rollback Counter │  │  │  ← Anti-rollback version
│                │  └──────────────────┘  │  │
│                └────────────────────────┘  │
│                                            │
│  Offset 0x0200 ┌────────────────────────┐  │
│                │    Code + Read-only    │  │
│                │    Data Section        │  │  ← 被 Signature 保護的區域
│                │                        │  │
│                └────────────────────────┘  │
│                                            │
│  Offset 0xXXXX ┌────────────────────────┐  │
│                │    Manifest /          │  │
│                │    Component List      │  │  ← PLDM FW Update 用
│                └────────────────────────┘  │
└────────────────────────────────────────────┘
```

---

## 4. Anti-Rollback Protection（降版防護）

### 為什麼需要 Anti-Rollback

```
漏洞場景：
  舉例：v1.0 韌體有已知安全漏洞（如 Buffer Overflow 可提權）
  v1.1 修補了此漏洞
  攻擊者如果能「降級」到 v1.0 → 漏洞重新出現 → 攻破 ERoT

Anti-Rollback 的目的：即使攻擊者拿到舊版韌體的合法簽章 Image，也無法安裝。
```

### 實作機制

```c
// Anti-Rollback 使用 OTP 中的 Monotonic Counter

// OTP 中有一組 counter bits（例如 64 bits）
// 每次韌體更新，燒掉一個 bit → counter 單調遞增
// 已燒掉的 bit 無法恢復 → 不可逆

// 驗證流程（在 Boot ROM 或 Bootloader 中）：
uint32_t otp_counter = read_otp_rollback_counter();
uint32_t fw_counter  = header->rollback_counter;

if (fw_counter < otp_counter) {
    // 韌體版本比 OTP 記錄的舊 → 拒絕啟動！
    secure_boot_failure(ERR_ROLLBACK_DETECTED);
}

// 更新成功後，燒入新的 counter 值
if (fw_counter > otp_counter) {
    write_otp_rollback_counter(fw_counter);
    // ⚠️ 這個操作不可逆！必須確保新韌體已驗證且能正常運行後才燒入
}
```

> **常見陷阱**：不能在驗證簽章通過後就立即燒入新 counter。
> 必須等韌體**實際成功運行**（通過 Self-Test）後才更新 counter。
> 否則如果新韌體有 Bug 導致無法啟動 → counter 已遞增 → 舊版也無法啟動 → 磚機 (Brick)！

---

## 5. Secure Boot 失敗處理

```
驗證失敗時的處理策略（面試常問）：

┌─────────────────────────┐
│  Secure Boot 失敗       │
└──────────┬──────────────┘
           │
     ┌─────┴─────┐
     │ 有備份     │
     │ Image？    │
     └─────┬─────┘
       是  │  否
     ┌─────┴─────┬──────────────┐
     │           │              │
  嘗試備份   Recovery Mode   完全停止
  Image      (等待外部        (最嚴格)
  (A/B       重新燒錄)
  Scheme)

A/B Scheme：
  Slot A：目前版本    Slot B：備份版本
  如果 A 驗證失敗 → 自動切換到 B
  如果 B 也失敗 → 進入 Recovery Mode

Recovery Mode：
  - 僅啟動最小的通訊功能（如 I2C/SPI Slave）
  - 等待 BMC 或外部工具重新燒錄韌體
  - 這個 Recovery ROM 也必須被驗證！
```

---

## 6. 面試題與深度解析

### Q1：請畫出 ERoT 的 Secure Boot 流程，並解釋 Chain of Trust 是如何建立的

**面試官的意圖**：這是 ERoT 面試的**招牌題**。考察你是否理解「信任」的本質不是軟體邏輯，而是硬體不可竄改性。

#### 及格回答 (60 分)

```
Secure Boot 就是開機時驗證韌體簽章。
Boot ROM 驗 Bootloader，Bootloader 驗 Application。
信任從 ROM 開始，因為 ROM 不能被修改。
```

#### 良好回答 (80 分)

```
Chain of Trust 的建立有四個關鍵步驟：

1. 硬體基礎：OTP 中燒入 Root Public Key 的 SHA-256 Hash
   - OTP 寫入後不可修改 → 攻擊者無法替換信任根
   
2. Boot ROM 驗證 Bootloader：
   - ROM 從 Flash 讀取 Bootloader 的 Header（含 Public Key + Signature）
   - 先計算 Public Key 的 Hash，與 OTP 中的比對 → 確認 Key 沒被替換
   - 再用 Public Key 驗證 Bootloader 的 ECDSA Signature → 確認程式碼未被竄改
   
3. Bootloader 驗證 Application：
   - 使用相同或衍生的 Key 驗證 Application Image
   
4. Application 執行：
   - 此時整條信任鏈完整：
     OTP (不可改) → ROM (不可改) → Bootloader (已驗證) → App (已驗證)

信任鏈的核心原則：每一層只有在被上一層驗證後才被信任。
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上加入以下深度分析）

在 NVIDIA ERoT 的情境中，這條信任鏈還有更多考量：

1. Multi-Key 架構：
   - 不同階段可能使用不同的簽章金鑰
   - 例如：NVIDIA ROM Key 驗 Bootloader，OEM Key 驗 Application
   - 這允許 OEM 客製化 Application 而不需要 NVIDIA 重簽

2. Runtime 信任延伸：
   - Secure Boot 只保證「啟動時」韌體是合法的
   - ERoT 還需要做「運行時」監控：
     定期重新計算被保護元件（如 GPU BIOS）的 Hash
     與預期值比對 → 偵測運行時竄改

3. 與 OpenBMC 的對比：
   - OpenBMC 的 Secure Boot：U-Boot SPL → U-Boot → Linux Kernel → rootfs
   - ERoT 的不同之處：
     a) 沒有 Linux，所有驗證邏輯在 ROM 和 RTOS 中
     b) ROM 程式碼一旦有 Bug 無法 OTA 修補（OpenBMC 的 U-Boot 至少可以更新）
     c) ERoT 不只驗證自己的韌體，還要驗證「外部元件」的韌體（如 GPU BIOS）
        → 這是 ERoT 「External Root of Trust」的核心意義

4. 安全失敗模式：
   - 必須遵循 Fail-Secure 原則：驗證失敗 → 拒絕啟動
   - 但也不能讓設備變磚 → 需要 A/B Image + Recovery Mode
   - Anti-Rollback 的 OTP counter 更新時機是關鍵設計決策
```

**常見陷阱**：
1. 混淆 Secure Boot 和 Measured Boot → Secure Boot **拒絕**未授權韌體；Measured Boot **記錄**韌體狀態但不阻止
2. 忽略 Boot ROM 不可更新的事實 → 這是硬體安全與軟體安全的根本差異
3. 只講「驗證簽章」而不提「如何確保 Public Key 本身可信」→ Pub Key Hash in OTP 是關鍵

---

### Q2：如果 Secure Boot 的 ROM Code 有 Bug，怎麼辦？

**面試官的意圖**：考察你對硬體安全設計的成熟度。這個問題沒有「完美答案」，面試官想看你的工程權衡思維。

#### 及格回答 (60 分)

```
ROM Code 無法修改，所以出貨前要做充分測試。
```

#### 良好回答 (80 分)

```
ROM Code 確實無法修改，這是硬體安全的根本限制。
對策包含兩個層面：

1. 預防：
   - ROM Code 保持極簡（通常只有幾 KB），減少攻擊面
   - 形式驗證 (Formal Verification) 確保正確性
   - 大量安全審計和 Penetration Testing

2. 減災（Mitigation through ROM Patch）：
   - 部分 MCU 支援 ROM Patch 機制：
     ROM 本身有 Hook 點，可以從 OTP 讀取 Patch 指令
     「跳過 ROM 中的第 N 條指令，改執行 OTP 中的替代指令」
   - 但 OTP 空間通常很有限（常見只有數百 bytes 等級），因此可修補範圍往往受限。

> ⚠️ 待查證：OTP 容量為平台相關數值。
> 待補來源：目標 SoC datasheet / security TRM
```

#### 優秀回答 (95 分)

```
（在良好回答基礎上補充）

3. 設計哲學上的根本對策：
   - ROM Code 應該只做「最低限度的驗證」然後跳到可更新的 Bootloader
   - 複雜的安全邏輯放在 Bootloader（可更新）而不是 ROM（不可更新）
   - 例如：ROM 只驗 Bootloader 的簽章（~500 行 C 程式碼），
          所有 anti-rollback、recovery、通訊等邏輯都在 Bootloader

4. MCU 世代演進：
   - 如果是嚴重的安全漏洞（如簽章驗證繞過），
     在最嚴重情境下，可能需要新的矽晶片修訂版 (Silicon Revision)；實務上也會先評估 ROM patch、Bootloader 緩解與營運層補償措施。
   - 這是成本極高的決策，但在安全產品中確實發生過
   - 例如：某些 ARM TrustZone 實作的 BootROM 漏洞，
     最終透過新的晶片修訂版解決

5. OpenBMC 對照：
   OpenBMC 的 U-Boot SPL 雖然是第一階段 Bootloader，但它存在 Flash 中可以更新。
   ERoT 的 Boot ROM 是 Mask ROM（光罩寫死），這個差異是本質性的。
   這也是為什麼 ERoT ROM Code 的開發流程比一般韌體嚴格得多。
```

**延伸追問**：
- 「你知道哪些真實世界的 BootROM 漏洞案例？」→ Apple checkm8 (A5-A11)、Qualcomm EDL mode vulnerabilities
- 「ROM Patch 機制本身會不會成為攻擊面？」→ 是的，如果 Patch 驗證邏輯有問題，反而給了攻擊者第二個注入點

---

> **下一篇**：[03-device-attestation.md](03-device-attestation.md) — 裝置認證機制

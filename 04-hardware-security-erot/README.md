# Module 04：硬體資安與信任根 (Hardware Security & ERoT)

> **JD 對應**：*Development of Firmware for External Root of Trust (ERoT) on NVIDIA computing platform products.*
>
> 這是整份 JD 的**核心職責**。ERoT 是 NVIDIA 平台安全架構的基石，
> 面試官會從密碼學基礎、Secure Boot 流程、裝置認證、PFR 韌體防護到威脅建模，
> 全面考察你是否有能力開發「信任的起點」。
> 你的 OpenBMC Secure Boot 經驗是極強的加分項，但必須展示對 MCU-level 信任鏈的理解。

---

## 本模組架構

| 檔案 | 主題 | 說明 |
|------|------|------|
| [01-cryptography-fundamentals.md](01-cryptography-fundamentals.md) | 密碼學基礎 | 對稱/非對稱加密、Hash、MAC、數位簽章 |
| [02-secure-boot.md](02-secure-boot.md) | Secure Boot 與 Chain of Trust | 啟動鏈驗簽流程、Root of Trust、Rollback Protection |
| [03-device-attestation.md](03-device-attestation.md) | Device Attestation | 裝置身分驗證、DICE/TCG 架構、Certificate 管理 |
| [04-platform-firmware-resilience.md](04-platform-firmware-resilience.md) | Platform Firmware Resilience | NIST SP 800-193、Protect/Detect/Recover 三支柱 |
| [05-threat-modeling.md](05-threat-modeling.md) | 威脅建模 | STRIDE 模型、Attack Surface 分析、Side-channel 防護 |
| [QA-notes.md](QA-notes.md) | 綜合面試題庫 | ERoT 系統設計題、跨主題整合問答 |

---

## 核心知識點速覽

### 面試必考排名

| 排名 | 考點 | 出現率 |
|------|------|--------|
| 1 | Secure Boot 的完整流程 | 幾乎必考 |
| 2 | 對稱加密 vs 非對稱加密的差異與用途 | 幾乎必考 |
| 3 | Chain of Trust 是如何建立的 | 非常高 |
| 4 | ERoT 在系統中扮演的角色 | 非常高 |
| 5 | Hash vs MAC vs Digital Signature 的差異 | 高 |
| 6 | Rollback Protection 的做法 | 高 |
| 7 | PFR 的 Protect/Detect/Recover 架構 | 中高 |
| 8 | STRIDE 威脅建模 | 中 |

### OpenBMC 經驗對照

| OpenBMC 經驗 | ERoT 對應概念 |
|-------------|--------------|
| `phosphor-image-signing` (簽章驗證) | Secure Boot verification logic |
| U-Boot verified boot (`FIT Image`) | MCU ROM → Bootloader → App 驗簽鏈 |
| `obmc-flash-bmc` (韌體更新) | Authenticated Firmware Update + Anti-rollback |
| TPM 2.0 interaction (若有) | ERoT 本身就是 RoT，比 TPM 更底層 |
| D-Bus `Software.Version` | Firmware manifest / version management |
| OpenSSL / mbedTLS 在 BMC 上的使用 | MCU 上的 Hardware Crypto Engine 或 mbedTLS port |

### 關鍵概念圖：ERoT 在系統中的位置

```
┌─────────────────────────────────────────────────────┐
│                    Server Platform                   │
│                                                      │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐           │
│  │   CPU    │  │   GPU    │  │  NIC     │           │
│  │ (Host)   │  │ (A100/   │  │ (CX-7)  │           │
│  │          │  │  H100)   │  │          │           │
│  └────┬─────┘  └────┬─────┘  └────┬─────┘           │
│       │              │              │                 │
│     SPI/I3C        SPI/I3C       SPI/I3C             │
│       │              │              │                 │
│  ┌────┴─────┐  ┌────┴─────┐  ┌────┴─────┐           │
│  │  ERoT    │  │  ERoT    │  │  ERoT    │           │
│  │ (MCU)    │  │ (MCU)    │  │ (MCU)    │ ← 你開發的│
│  │ ARM-CM   │  │ ARM-CM   │  │ ARM-CM   │    韌體   │
│  └────┬─────┘  └────┬─────┘  └────┬─────┘           │
│       │              │              │                 │
│       └──────── I3C/MCTP ───────────┘                │
│                      │                                │
│               ┌──────┴──────┐                        │
│               │     BMC     │                        │
│               │  (OpenBMC)  │ ← 你的原有專長         │
│               └─────────────┘                        │
└─────────────────────────────────────────────────────┘
```

> **白話總結**：ERoT 就像每個晶片的「保鑣」，在晶片開機前先檢查韌體是否合法，
> 開機後持續監控韌體完整性。BMC 是「管理中心」，透過 MCTP/SPDM 與各 ERoT 溝通，
> 驗證整個平台的健康狀態。

---

> **下一模組**：[05-dmtf-standards](../05-dmtf-standards/README.md) — 伺服器底層通訊標準 (MCTP/PLDM/SPDM)

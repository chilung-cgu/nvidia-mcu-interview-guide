# 極限事實查核追蹤報告 (Extreme Fact-Check Walkthrough)

這份文件記錄針對 `nvidia-mcu-interview-guide` 專案所進行的嚴格審查軌跡。
目的在於降低 AI 幻覺與錯誤引用風險，提升內容可驗證性。

---

## 高風險聲明範本（必用）

當內容涉及以下高風險資訊，若沒有附上可追溯證據，必須加上「待查證標記」，並在同段落附上你預計補的證據方向。

> 待補來源方向：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。

- 版本號（例如：SPDM 版本差異、規範 revision）
- 規格欄位/bit 定義
- 速率/效能數據（例如：介面速率、加解密耗時）
- 硬體細節（例如：特定 SoC、TRNG、加速器行為）

待查證標記（固定字串）：

```text
⚠️ 待查證
```

### 建議標記格式

```markdown
⚠️ 待查證：此段提及 [版本/規格/速率/硬體細節]，目前尚未附官方文件或原始碼證據。
待補來源：<規範章節、原始碼路徑、實測報告連結>
```

### 套用範例

```markdown
⚠️ 待查證：此段提及「某平台 I3C SDR 速率」，目前尚未附 datasheet 或實測記錄。
待補來源：Vendor datasheet Rev.X、logic analyzer capture #YYYY-MM-DD。
```

---

## 引用來源優先序

在整理知識或回答面試問題時，請依下列優先序採信：

1. **官方規範**（優先）
   - 例如：DMTF DSP 系列、ARM Architecture Reference Manual、供應商 datasheet。
2. **原始碼**（次優先）
   - 專案實作、驅動程式、SDK 範例（需標明 commit/版本）。
3. **次級資料**（最後參考）
   - 部落格、簡報、論壇、二手教學文章。

> 原則：**次級資料只能輔助理解，不能單獨當最終事實依據。**

---

## 查核狀態（需可追溯）

> 這裡的重點不是「宣稱已查核」，而是讓你每次補資料都能留下可追溯證據（章節/檔案/commit/量測條件）。

### Phase 1: C/C++ 程式碼與記憶體安全審查

- 目標：`01-c-cpp-and-algorithms`
- 重點：位元操作正確性、`volatile` 語意、UB 風險、alignment/aliasing 邊界條件。
- 驗收輸出（你要留下的證據）：
  - 檔案清單 + 版本/commit（你查的是哪一版）
  - 反例/測試案例（最小可重現）
  - 結論：Confirmed / Contradicted / Partial（含邊界條件）

### Phase 2: ARM 架構與 RTOS 排程查核

- 目標：`02-mcu-and-peripherals` 與 `03-rtos-fundamentals`
- 既有觀察：`02-nvic-and-interrupts.md` 已補入中斷生命週期（Inactive → Pending → Active → Active and Pending）說明。
- 驗收輸出（你要留下的證據）：
  - 你引用的 ARM 文件章節（含版本/文件編號）
  - 修改前後 diff（若有改稿）
  - 模擬/實測結果（若你有做）與重現條件

### Phase 3: DMTF 協定（MCTP/PLDM/SPDM）規範查核

- 目標：`05-dmtf-standards`
- 既有觀察：MCTP 封包分段（SOM/EOM）與序號、PLDM Type 5、SPDM challenge/nonce 概念已覆蓋。
- 驗收輸出（你要留下的證據）：
  - DMTF 文件編號（DSPxxxx）+ 版本 + 章節定位
  - 若同一概念跨版本有差異：明確寫出「你採用哪一版」

### Phase 4: 架構、暫存器與合規標準查核

- 目標：`06-dgx-gpu-architecture`, `07-software-safety-and-compliance`, `08-programming-and-tooling`
- 既有觀察：MISRA C 與 Deviation、Hard Fault 分析路徑（PC/LR/CFSR/MMFAR）有覆蓋。
- 驗收輸出（你要留下的證據）：
  - 合規：MISRA 規範版本 + 使用的工具/規則集 + deviation 紀錄樣式
  - 平台：TRM/errata/平台設計文件（到章節層級）
  - 失敗案例：你用什麼 log/trace 把問題定位到哪一類 fault/哪一個模組

---

## 最小證據格式（建議）

每次補證據，至少包含：

- Claim：要驗證的句子
- Source Type：Spec / Source Code / Measurement
- Source Locator：章節、檔案路徑、commit、量測檔名
- Result：Confirmed / Contradicted / Partial
- Note：邊界條件與尚未覆蓋範圍

---

## 查核執行準則（摘要）

1. 每個高風險陳述旁都要有來源；若暫時無法提供來源，使用「待查證標記」（見上方範本）並寫出你要補的證據種類。
2. 先查官方文件，再看原始碼，最後才參考次級資料。
3. 若來源互相衝突，以官方規範版本與目標平台實測為準。
4. 面試用說法優先「可驗證、可追溯、可重現」。

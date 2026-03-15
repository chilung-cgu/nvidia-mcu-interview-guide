# Module 07：綜合面試題 — 軟體品質與安全規範

## 零基礎入口

### 先備知識

- 先看過 MISRA 與 Ada/SPARK 兩篇主文。
- 會把答案拆成：問題辨識 → 風險等級 → 改善方案。
- 了解 safety/security/compliance 三者有重疊但不相同。

### 白話版

這份 QA 在訓練你「像 reviewer 一樣思考」。面試官要看的是：你能不能迅速指出高風險點，並提出可執行、可驗證的修正計畫。

### OpenBMC 對照

- 可結合你在 OpenBMC CI、code review、測試覆蓋率治理上的經驗。
- 回答時可提「規則落地」：lint gate、review checklist、failure escalation。

### 最小練習

1. 對 Q1 寫一個三欄表：違規點 / 風險 / 修正策略。
2. 對 Q2 練習 90 秒回答，至少包含一個可形式化驗證的 ERoT 子系統。
3. 每題最後補一句「如何在團隊流程中避免再犯」。

### 常見卡點

- 只講理論，不提工程流程與交付節奏。
- 風險描述過於籠統（例如只說「不安全」）。
- 缺少驗證閉環：修正後如何證明有效。

> ⚠️ 進階補充：下方完整題解偏向資深審查視角，初學先建立風險分類框架再展開。


> 以下題目整合 MISRA C、Ada/Spark 背後的哲學、以及安全關鍵軟體的開發實務。

---

## Q1：請給我一段有問題的 C 程式碼，指出其中違反 MISRA C 的地方，並說明風險

**面試官的意圖**：考察你能否在 Code Review 中發現安全問題。

### 題目程式碼

```c
void process_mctp_packet(char *buf, int len) {
    char temp[64];
    memcpy(temp, buf, len);
    int msg_type = temp[4];
    if (msg_type == 1)
        handle_pldm(temp + 5, len - 5);
    if (msg_type == 5)
        handle_spdm(temp + 5, len - 5);
}
```

### 標準答案

```
問題列表：

1. Buffer Overflow（對應 MISRA 的邊界安全規則，嚴重！）：
   len 沒有檢查 → 如果 len > 64 → 堆疊溢位
   修正：if (len <= 0 || len > sizeof(temp)) return;

2. Signed/Unsigned 混用 (MISRA Rule 10.4)：
   len 是 int（有號），但 memcpy 期望 size_t（無號）
   如果 len < 0 → 被解釋為極大的正數 → 更嚴重的溢位
   修正：改為 size_t len 或在入口檢查 len >= 0

3. 缺少 NULL 指標檢查（對應 MISRA 防禦式設計精神）：
   buf 可能為 NULL
   修正：if (buf == NULL) return;

4. Magic Number（對應 MISRA 可讀性/可維護性精神）：
   4, 5, 1, 5 都是 magic number
   修正：使用 #define MCTP_MSG_TYPE_OFFSET 4 等常數

5. 缺少 default 行為：
   如果 msg_type 不是 1 也不是 5 → 靜默忽略
   修正：else { log_unknown_type(msg_type); }

6. 使用 char 而不是 uint8_t（對應 MISRA 型別一致性精神）：
   char 的有號/無號在不同平台上不同
   修正：使用 uint8_t

修正後：

void process_mctp_packet(const uint8_t *buf, size_t len) {
    if (buf == NULL || len < MCTP_HEADER_SIZE || len > MCTP_MAX_SIZE) {
        return;
    }

    uint8_t temp[MCTP_MAX_SIZE];
    (void)memcpy(temp, buf, len);

    uint8_t msg_type = temp[MCTP_MSG_TYPE_OFFSET];
    size_t payload_len = len - MCTP_HEADER_SIZE;
    const uint8_t *payload = &temp[MCTP_HEADER_SIZE];

    switch (msg_type) {
        case MCTP_MSG_TYPE_PLDM:
            handle_pldm(payload, payload_len);
            break;
        case MCTP_MSG_TYPE_SPDM:
            handle_spdm(payload, payload_len);
            break;
        default:
            log_unknown_msg_type(msg_type);
            break;
    }
}
```

---

## Q2：什麼是形式驗證 (Formal Verification)？在 ERoT 的哪些部分值得投入形式驗證？

**面試官的意圖**：考察你對高品質軟體工程方法的認知深度。

### 及格回答 (60 分)

```
形式驗證是用數學證明程式碼正確。可以用在 Secure Boot 的驗證邏輯上。
```

### 良好回答 (80 分)

```
形式驗證 vs 傳統測試：
  - 測試：證明「在這幾個輸入下程式行為正確」→ 有限覆蓋
  - 形式驗證：在明確模型與前提下，證明某些性質對所有狀態成立

在 ERoT 中值得形式驗證的部分：

1. Boot ROM 的簽章驗證邏輯（約數百行 C，視平台而定）
   → 不可更新或更新成本極高 + 安全核心 → 優先追求高保證

2. MCTP 碎片重組的邊界檢查
   → 直接面對外部輸入 → Buffer Overflow 是首要威脅

3. SPI Flash 存取控制邏輯
   → 錯誤的權限設定 = 被保護韌體可被竄改

工具：CBMC (C Bounded Model Checker)、Frama-C、KLEE

Boot ROM 的代碼量與是否可更新屬平台細節；面試回答建議把 ROM 當成「極難更新、應維持極簡」的信任起點，並強調你會以目標 SoC 的安全架構文件/勘誤確認更新策略與限制。
```

### 優秀回答 (95 分)

```
（在良好回答基礎上加入成本分析和實務經驗）

形式驗證的實務考量：

代價：形式驗證一段 500 行的程式碼，可能需要寫 500+ 行的 annotation。
  → 3-5x 的開發時間 → 只用在最核心的安全邏輯上

ROI 最高的場景（按投資報酬排序）：
1. Boot ROM 簽章驗證 → 不可更新，Bug 成本最高 → ★★★★★
2. MCTP/SPDM Parser 的 Buffer 檢查 → 攻擊面最大 → ★★★★
3. OTP 操作邏輯 → 不可逆操作 → ★★★★
4. AES-GCM 的 IV/Counter 管理 → 重複 IV = 安全崩塌 → ★★★
5. 整個 Application 韌體 → 可更新，ROI 較低 → ★★

OpenBMC 經驗：
  OpenBMC 開發很少用形式驗證（因為軟體可 OTA 更新）。
  但 ERoT 的 Boot ROM 不可更新 → 形式驗證的投資是值得的。
  這是從 OpenBMC 轉到 ERoT 後，品質標準的根本提升。
```

---

## 面試準備 Checklist

- [ ] 能解釋 MISRA C 的核心精神（限制 C 語言的危險用法）
- [ ] 至少能列出 3 條 MISRA C 規則並說明在 ERoT 中的影響
- [ ] 能解釋為什麼 JD 提到 Ada/Spark（品質標準而非語言要求）
- [ ] 知道 Spark 的 GNATprove 是什麼（編譯時數學證明正確性）
- [ ] 能說出在 C 語言中追求 Ada/Spark 等級品質的具體做法
- [ ] 能在 Code Review 中識別至少 5 個 MISRA C 違規（Q1）
- [ ] 知道 CBMC / Frama-C 等形式驗證工具的名字和用途

# STAR 原則與故事庫

## 零基礎入口

### 先備知識

- 知道面試不是只看技術正確，也看溝通與決策。
- 準備 2-3 個你真實做過的專案事件。
- 了解 STAR 四段：Situation/Task/Action/Result。

### 白話版

STAR 是把「零散經驗」變成「可評分故事」的格式。重點不在背模板，而是讓面試官聽到你的判斷、取捨、影響力。沒有結構的故事通常聽起來像流水帳。

### OpenBMC 對照

- 可用你在 OpenBMC 的真實例子：debug 某 sensor issue、修 CI breakage、推動 code review 流程改善。
- 請務必講可量化結果（例如故障率下降、回歸時間縮短）。

### 最小練習

1. 寫一個 8 句 STAR 故事（每段 2 句以內）。
2. 把 Action 拆成 3 個具體動作，避免只說「我努力排查」。
3. 練習 90 秒版本與 45 秒版本各一次。

### 常見卡點

- Situation 太長，真正做了什麼反而講不清楚。
- Result 沒有數字或可驗證成果。
- 只講個人成就，沒提跨團隊合作與影響。

> ⚠️ 進階補充：下方題解會要求更細的敘事策略，初學先把 STAR 四段講完整再進階優化。


> STAR = Situation, Task, Action, Result。
> 這是行為面試的「萬用結構」。注意：面試官最看重的是 Action 和 Result，
> Situation 和 Task 要精簡帶過。

---

## 1. STAR 結構詳解

```
S — Situation（情境）：用 1-2 句話描述背景
    「在我的上一份工作中，我負責 OpenBMC 專案的...」
    → 不要花太長時間設定背景

T — Task（任務）：你具體被要求做什麼
    「我需要在兩週內完成 I2C Sensor 驅動的重構...」
    → 明確、具體、有時間限制

A — Action（行動）：你具體做了什麼（最重要的部分）
    「我先分析了現有程式碼的瓶頸...然後我設計了...」
    → 用「我」不是「我們」（展示個人貢獻）
    → 說明你的思考過程和決策理由

R — Result（結果）：量化的成果
    「最終效能提升了 40%，且通過所有回歸測試」
    → 盡可能量化（百分比、時間、數量）
    → 也可以提「學到了什麼」
```

---

## 2. 故事庫模板（準備 5 個故事覆蓋所有題型）

### 故事 1：解決最困難的技術問題

```
適用題目：
  「Tell me about the most difficult bug you've debugged.」
  「Describe a time when you had to solve a complex technical problem.」

STAR 框架：
  S: 在 OpenBMC 專案中，某個平台的 BMC 偶爾在開機後 5-10 分鐘出現 D-Bus timeout...
  T: 我需要找到根本原因並修復，但問題難以重現...
  A: [根據你的實際經歷填寫]
     - 我先用 systemd-analyze 分析開機時間...
     - 接著啟用 D-Bus monitor 持續收集 trace...
     - 發現是 Entity Manager 在某種 JSON 配置組合下陷入迴圈...
     - 我設計了一個最小重現環境...
  R: 修復後問題消失，並且貢獻了單元測試防止回歸...
```

### 故事 2：跨團隊合作

```
適用題目：
  「Tell me about a time you worked with a difficult teammate.」
  「Describe how you handled conflicting opinions in a team.」

STAR 框架：
  S: 專案需要跟硬體團隊合作定義 I2C Sensor 的存取方式...
  T: 硬體團隊偏好 polling，我認為 interrupt-driven 更好...
  A: 我準備了數據對比（CPU 佔用率、回應延遲）...
     主動安排會議展示 PoC...
     最終達成妥協方案...
  R: 採用的方案兼顧雙方需求...
```

### 故事 3：主動學習 / Self-motivated

```
適用題目：
  「Why are you transitioning from OpenBMC to MCU/ERoT?」
  「Tell me about a time you learned something completely new.」

STAR 框架：
  S: 我注意到伺服器安全架構正在從「BMC-centric」轉向「ERoT-distributed」...
  T: 我決定主動學習 MCU 韌體開發和硬體安全，為職涯轉型做準備...
  A: 我建立了一個系統性的學習計畫（就是這份面試準備指南）...
     購買了 STM32 開發板實作 FreeRTOS 專案...
     深入研讀 SPDM/PLDM 規範...
     用 AI 輔助做模擬面試...
  R: 在 N 週內建立了完整的 MCU + 安全知識體系...
     能夠用 RTOS 觀點思考問題...
```

### 故事 4：時間壓力下的決策

```
適用題目：
  「Tell me about a time you had to make a quick decision.」
  「Describe a time when you had to prioritize under pressure.」
```

### 故事 5：失敗經驗

```
適用題目：
  「Tell me about a time you failed.」
  「What's the biggest mistake you've made in your career?」

⚠️ 關鍵：選擇「有學習價值的失敗」，而不是災難性的失敗。
  結尾一定要說「我從中學到了...」
```

---

## 3. 面試題與深度解析

### Q1：Why NVIDIA? Why this role?

**標準答案框架**

```
「我選擇這個職位有三個理由（以下內容需依 JD 調整）：

1. 技術下沉（From Application to Foundation）：
   在 OpenBMC 中，我是安全功能的"使用者"——我呼叫 OpenSSL 做驗簽。
   在 ERoT 中，我會成為安全功能的"實作者"——我寫 Boot ROM 的驗簽邏輯。
   這種從上層到底層的技術深度提升是我職涯的目標。

2. 影響力放大：
   ⚠️ 待查證：實際平台上的 ERoT 數量、部署規模與團隊責任範圍
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
   會隨產品線而異，面試中建議改成「我希望參與平台級安全能力」，
   並補上你可貢獻的具體能力（協定、安全啟動、除錯）。

3. 經驗可遷移性：
   我在 OpenBMC 上累積的 MCTP/PLDM 協定知識、
   I2C/SPI 驅動經驗、以及對伺服器 BMC 管理架構的理解，
   可以部分應用在 ERoT 的開發中（例如協定流程理解與測試思維）。
   ⚠️ 待查證：是否「Requester 變 Responder」要依實際職務內容與系統分工確認。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
   我不是從零開始，我是帶著 BMC 端的完整系統視角加入。」
```

---

## 可執行練習與評估標準

### 練習：同一故事輸出三個版本

1. 45 秒版：只講 S/T 與最關鍵 A/R。
2. 90 秒版：完整 STAR，含至少 1 個量化結果。
3. 追問版：面試官追問「為何不是別的方案？」時，補上權衡依據。

### 評估標準（每項 0-2 分，滿分 8）

| 項目 | 判準 |
|------|------|
| Action 可操作性 | 是否明確說出步驟、工具、決策依據 |
| Result 可驗證性 | 是否有量化指標或可交叉驗證證據 |
| 權衡思維 | 是否說出替代方案與選擇理由 |
| 技術銜接 | 是否能自然接到技術追問（測試、風險、限制） |

**建議門檻**：至少 6/8，且連續兩次練習不低於 6 分。

> 依職缺調整：若面試偏管理或跨部門協作，請提高「權衡思維」比重；若偏 IC 技術職，請提高「技術銜接」比重。

> **下一篇**：[02-nvidia-culture.md](02-nvidia-culture.md) — NVIDIA 文化特質

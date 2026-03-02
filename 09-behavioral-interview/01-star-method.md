# STAR 原則與故事庫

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
「我選擇這個職位有三個理由：

1. 技術下沉（From Application to Foundation）：
   在 OpenBMC 中，我是安全功能的"使用者"——我呼叫 OpenSSL 做驗簽。
   在 ERoT 中，我會成為安全功能的"實作者"——我寫 Boot ROM 的驗簽邏輯。
   這種從上層到底層的技術深度提升是我職涯的目標。

2. 影響力放大：
   一台 DGX 有十幾個 ERoT，每個資料中心有成百上千台 DGX。
   我寫的韌體會保護數十萬台設備的安全。
   相比之下，OpenBMC 影響的是「每台伺服器的管理功能」，
   ERoT 影響的是「每台伺服器的安全基礎」。

3. 經驗可遷移性：
   我在 OpenBMC 上累積的 MCTP/PLDM 協定知識、
   I2C/SPI 驅動經驗、以及對伺服器 BMC 管理架構的理解，
   可以直接應用在 ERoT 的開發中（只是角色從 Requester 變成 Responder）。
   我不是從零開始，我是帶著 BMC 端的完整系統視角加入。」
```

---

> **下一篇**：[02-nvidia-culture.md](02-nvidia-culture.md) — NVIDIA 文化特質

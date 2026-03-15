# Module 06：綜合面試題 — DGX 系統架構與 MCU 角色

## 零基礎入口

### 先備知識

- 先讀完本模組兩篇主文，至少能說出 DGX 拓樸與 BMC/ERoT 分工。
- 會用 STAR 或「情境→判斷→決策→結果」來回答情境題。
- 了解 degraded mode 與 fail-safe 的差異。

### 白話版

這份 QA 不是背答案，而是練你在壓力下「結構化講清楚」。每題都在測三件事：你是否懂系統、是否會權衡風險、是否能讓非該領域面試官聽懂。

### OpenBMC 對照

- 可用 OpenBMC 的 state manager、event log、health policy 當你的落地例子。
- 回答時可補一句：策略會透過 BMC policy 配置，並在 log 中保留可追溯證據。

### 最小練習

1. 挑 Q1 與 Q2 各做一次 90 秒口答。
2. 錄音回放，檢查有沒有清楚說出「決策依據」。
3. 把每題答案壓縮成 3 句版本，訓練時間不足時的精簡表達。

### 常見卡點

- 一開始就鑽協定細節，忽略題目其實在考決策邏輯。
- 沒有 trade-off（安全、可用性、維運成本）就直接下結論。
- 舉例太抽象，沒提到可操作的監控/告警/回復機制。

> ⚠️ 進階補充：下方題解包含高密度策略權衡，建議先練短答版再進入完整版。


> 以下題目考察你對 DGX 平台中 MCU/ERoT 角色的系統性理解。

---

## Q1：如果一台 DGX 伺服器中有一個 GPU 的 ERoT Attestation 失敗，系統應該怎麼處理？

**面試官的意圖**：考察你對 Degraded Mode 和安全 vs 可用性權衡的理解。

### 及格回答 (60 分)

```
隔離那顆 GPU，其他 GPU 繼續工作。
```

### 良好回答 (80 分)

```
分級處理策略：

1. 確認失敗原因：
   a) Certificate 驗證失敗 → 可能是供應鏈攻擊（晶片被替換）→ 最嚴重
   b) Measurement 不匹配 → 可能是韌體被竄改或合法更新未同步 → 需要區分
   c) SPDM 逾時 → ERoT 可能故障或 I3C Bus 問題 → 需要重試

2. 處置措施：
   - 記錄 Security Event 到 BMC EventLog + Redfish
   - 將失敗的 GPU 從 GPU Pool 中移除（不分配給 Job Scheduler）
   - 通知 Fleet Manager / 管理員
   - 嘗試自動修復：PLDM FW Update → 重新 Attestation

3. 其他 7 顆 GPU 不受影響，繼續服務
   - DGX 可以 Degraded Mode 運行（少一顆 GPU）
   - 但 NVLink 拓樸可能需要重新配置
```

### 優秀回答 (95 分)

```
（在良好回答基礎上加入企業環境考量）

4. 企業環境的考量：
   - Kubernetes / SLURM 等 Job Scheduler 需要知道 GPU 數量變化
   - BMC 透過 Redfish 更新 GPU 狀態 → Orchestrator 自動調整
   - 某些 AI 訓練任務可能需要完整 8-GPU 拓樸 → 該 Node 可能暫時移出調度

5. 安全與合規：
   - 在某些合規環境（金融/政府），Attestation 失敗的 Node
     不只是移出調度，還需要實體隔離和安全審計
   - Attestation 記錄通常需要依組織政策保留供稽核

6. OpenBMC 端的實作：
   - BMC 的 attestation-manager 服務管理所有 ERoT 的狀態
   - 透過 D-Bus Property 暴露每個 ERoT 的 Attestation 結果
   - Redfish 的完整性狀態（可能透過標準或 OEM 擴展）呈現給上層
```

---

## Q2：你會如何向非技術的面試官解釋「ERoT 在 DGX 系統中的角色」？

**面試官的意圖**：測試你的溝通能力和對職位的理解深度。

### 標準答案

```
「想像一台 DGX 伺服器是一座大樓。

  大樓裡有很多房間（GPU、NIC、NVSwitch），
  每個房間有自己的門禁卡系統。

  ERoT 就是每個房間的門禁卡讀卡機：
  - 開門前（Secure Boot）：刷卡驗證 → 確認有權進入
  - 進門後（Runtime Monitoring）：監視器持續監控
  - 發現異常（PFR Detect）：警報 + 鎖門
  - 出問題（PFR Recover）：重設門禁 → 恢復正常

  BMC 是大樓管理中心：
  - 遠端監控所有房間的門禁（SPDM Attestation）
  - 更新門禁規則（PLDM FW Update）
  - 接收警報（PLDM Event）

  我之前做的工作是開發『管理中心的軟體』（OpenBMC）。
  現在我要做的是開發『每個房間的門禁系統的韌體』（ERoT）。
  因為我已經懂管理中心怎麼運作，
  所以我知道門禁系統應該怎麼配合管理中心。」
```

---

## 面試準備 Checklist

- [ ] 能畫出 DGX 系統中 MCU/ERoT 的分佈圖（GPU、NVSwitch、NIC、Baseboard）
- [ ] 能說出一台高階 DGX 可能有十幾個 ERoT（常見口語估算 ~15，依 SKU 變動）
- [ ] 能解釋 BMC 和 ERoT 的職責劃分（管理者 vs 保鑣）
- [ ] 能描述 Power Sequencing 中 ERoT 的角色（先啟動 → 驗證 → 釋放 Reset）
- [ ] 能解釋 ERoT 和 BMC 開機時間不同步帶來的安全考量
- [ ] 能用非技術語言解釋 ERoT 的角色（門禁系統的類比）

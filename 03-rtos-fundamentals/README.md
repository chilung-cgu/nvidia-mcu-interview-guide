# Module 03：即時作業系統核心 (RTOS Fundamentals)

> **JD 對應**：*Background with FreeRTOS/Zephyr.*
>
> RTOS 是 NVIDIA MCU Firmware 的執行環境。面試官會從排程機制、同步原語、
> 到經典的 Priority Inversion 和 Deadlock 問題，系統性地考察你對 RTOS 的理解。
> 如果你在 OpenBMC 上用過 multi-thread programming，很多概念可以遷移，
> 但 RTOS 的 **確定性 (Determinism)** 要求遠比 Linux pthread 嚴格。

---


## 零基礎入口

### 先備知識
C 語言、基本中斷概念、while loop 狀態機。

### 白話版
RTOS 模組在訓練你把「程式能跑」升級成「系統可預測且可證明」。

### OpenBMC 對照
OpenBMC 多數服務由 Linux 排程；MCU 常要自己定義任務優先權與同步策略。

### 最小練習
用一頁圖畫出你的系統任務、優先權、共享資源。

### 常見卡點
不知道系統哪裡可能 block，導致卡死難以重現。

### 零基礎閱讀順序
1. [01-task-scheduling.md](01-task-scheduling.md)
2. [02-context-switch.md](02-context-switch.md)
3. [03-synchronization-primitives.md](03-synchronization-primitives.md)
4. [04-priority-inversion.md](04-priority-inversion.md)
5. [05-deadlock-prevention.md](05-deadlock-prevention.md)
6. [QA-notes.md](QA-notes.md)

### 建議花法
- 先完整讀 01~03（約 2 小時）建立 RTOS 執行模型
- 04/05 偏設計與除錯，建議搭配你熟悉的 FreeRTOS 範例一起看
- 面試前 1 天：只看每篇「白話版 + 常見卡點」做快速回顧


## 查核註記（audit-modules-03-05）

- 已完成：用語去絕對化、核心流程補強、風險數值加註 `⚠️ 待查證`。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。
- 仍需補證：效能數據（ms 級延遲）、部分容量與平台參數（MTU/OTP/Flash page）需以目標平台文件或實測覆核。
- 閱讀建議：先依零基礎路徑建立全局，再回到各篇的 `⚠️ 待查證` 條目補齊來源。
> 待補來源：官方規範章節、目標平台資料手冊（datasheet/reference manual）、對應原始碼或實測紀錄。

## 本模組架構

| 檔案 | 主題 | 說明 |
|------|------|------|
| [01-task-scheduling.md](01-task-scheduling.md) | Task 排程機制 | Preemptive vs Cooperative、Task 狀態機、Idle Task |
| [02-context-switch.md](02-context-switch.md) | Context Switch 原理 | PendSV 實作、暫存器保存/恢復、時間開銷分析 |
| [03-synchronization-primitives.md](03-synchronization-primitives.md) | 同步原語 | Mutex vs Semaphore vs Spinlock vs Queue |
| [04-priority-inversion.md](04-priority-inversion.md) | Priority Inversion | 成因、Mars Pathfinder 案例、Priority Inheritance |
| [05-deadlock-prevention.md](05-deadlock-prevention.md) | Deadlock 預防 | 四大必要條件、預防策略、RTOS 實務 |
| [QA-notes.md](QA-notes.md) | 綜合面試題庫 | FreeRTOS API 實戰題、系統設計題 |

---

## 核心知識點速覽

### 面試必考排名

| 排名 | 考點 | 出現率 |
|------|------|--------|
| 1 | Mutex vs Semaphore 差異 | 幾乎必考 |
| 2 | Priority Inversion 成因與解法 | 幾乎必考 |
| 3 | Preemptive vs Cooperative Scheduling | 非常高 |
| 4 | Deadlock 四大必要條件 | 高 |
| 5 | Context Switch 的具體步驟 | 高 |
| 6 | FreeRTOS Task 狀態機 | 中高 |
| 7 | Binary Semaphore vs Counting Semaphore | 中 |

### OpenBMC 經驗對照

| Linux 概念 | RTOS 對應 |
|-----------|-----------|
| `pthread_create` | `xTaskCreate()` |
| `pthread_mutex_t` | `xSemaphoreCreateMutex()` |
| `sem_t` (POSIX) | `xSemaphoreCreateBinary()` / `xSemaphoreCreateCounting()` |
| `pthread_cond_t` | `xTaskNotify()` / `xQueueReceive()` |
| CFS (Completely Fair Scheduler) | Priority-based Preemptive Scheduler |
| `nice` / `sched_setscheduler` | `vTaskPrioritySet()` |

---

> **下一模組**：[04-hardware-security-erot](../04-hardware-security-erot/README.md) — 硬體資安與信任根

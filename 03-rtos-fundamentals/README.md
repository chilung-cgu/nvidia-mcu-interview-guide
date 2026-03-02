# Module 03：即時作業系統核心 (RTOS Fundamentals)

> **JD 對應**：*Background with FreeRTOS/Zephyr.*
>
> RTOS 是 NVIDIA MCU Firmware 的執行環境。面試官會從排程機制、同步原語、
> 到經典的 Priority Inversion 和 Deadlock 問題，系統性地考察你對 RTOS 的理解。
> 如果你在 OpenBMC 上用過 multi-thread programming，很多概念可以遷移，
> 但 RTOS 的 **確定性 (Determinism)** 要求遠比 Linux pthread 嚴格。

---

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

# 為什麼需要思維轉換

> 面試官不會直接考你「思維轉換」，但你的每一個回答都會暴露你是否真正理解 MCU 開發的本質。

---


## 零基礎入口

### 先備知識
知道 process/thread 差別、懂基本硬體中斷概念。

### 白話版
在 Linux 可把問題交給 OS；在 MCU 常常你就是 OS。你要自己決定排程、錯誤復原、資源分配。

### OpenBMC 對照
把 OpenBMC 的 daemon 架構對應成 MCU 的 task + ISR：功能不變，但時間保證方式完全不同。

### 最小練習
挑一個你熟悉的 daemon（如 sensor service），寫出 MCU 版本會拆成哪些 ISR 與 main loop 任務。

### 常見卡點
以為「縮小版 Linux」就能直接套用到 MCU，導致設計過重。

## 1. Linux 世界 vs MCU 世界

你過去在 OpenBMC 的工作本質是 **Linux Application / System Integration**：

- 你的程式碼跑在 Linux Kernel 之上，有完整的 MMU、Virtual Memory、Process Isolation
- 你依賴 systemd 管理 daemon 生命週期，用 D-Bus 做 IPC
- 你有幾百 MB 的 RAM，有 ext4 檔案系統，可以 `printf` debug
- 你的「底層」是 Kernel Driver，但你很少直接碰 Register

NVIDIA MCU Firmware Engineer 的世界完全不同：

- **沒有 OS 或只有 RTOS**：你的程式碼就是整台機器上唯一在跑的東西
- **沒有 MMU**：一個 wild pointer 直接讓整台 MCU 硬當，沒有 Segfault 會救你
- **RAM 以 KB 計算**：典型 Cortex-M4 只有 256KB SRAM，`malloc` 是禁忌
- **沒有 Shell**：除錯只能靠 JTAG/SWD + 示波器/邏輯分析儀
- **時間是硬性約束**：中斷必須在 μs 等級內處理完畢，否則系統故障

---

## 2. 核心典範差異對照表

| 面向 | OpenBMC (Linux) | NVIDIA MCU (RTOS/Bare-metal) |
|------|-----------------|------------------------------|
| **執行環境** | Linux Kernel + User Space | Bare-metal 或 FreeRTOS/Zephyr |
| **記憶體管理** | Virtual Memory, MMU 保護, `malloc`/`free` 隨意用 | 物理記憶體直接存取, 通常禁止動態配置 |
| **記憶體大小** | 512MB ~ 2GB RAM | 64KB ~ 512KB SRAM |
| **儲存空間** | eMMC/SPI NOR (GB 級) + 檔案系統 | 內建 Flash (256KB ~ 2MB), 無檔案系統 |
| **多工機制** | Process + Thread (Kernel 排程) | Task (RTOS 排程) 或 Super Loop + ISR |
| **隔離機制** | 每個 Process 有獨立 Address Space | 所有 Task 共享同一 Address Space |
| **IPC 機制** | D-Bus, Unix Socket, Shared Memory | Queue, Semaphore, Event Flag, 共享全域變數 |
| **錯誤處理** | Segfault → Core Dump → 分析 | Hard Fault → 系統直接停擺 (或 Watchdog Reset) |
| **中斷處理** | Kernel Driver 處理, User Space 幾乎無感 | 你直接寫 ISR, 管理 NVIC 優先級 |
| **除錯工具** | GDB + strace + journalctl + printf | JTAG/SWD + GDB Server + 示波器 + 邏輯分析儀 |
| **通訊介面** | 透過 Kernel Driver 間接操作 (i2c-dev, spidev) | 直接操作 SFR (Special Function Register) |
| **啟動流程** | U-Boot → Kernel → rootfs → systemd → app | Reset Vector → 初始化 .bss/.data → main() |
| **安全模型** | Linux Permission, SELinux, Secure Boot (via U-Boot) | Hardware Root of Trust, Secure Boot Chain, ERoT |
| **更新機制** | BMC Firmware Update (phosphor-bmc-code-mgmt) | PLDM Firmware Update, 雙 Bank 切換 |
| **程式語言** | C++ (phosphor-dbus-interfaces), Python, Shell | C (為主), 部分 C++, Ada/Spark (safety-critical) |
| **編碼規範** | OpenBMC Coding Style | MISRA C, CERT C, 嚴禁未定義行為 |

---

## 面試題

### Q1：請簡單介紹你的背景，以及你為什麼想從 OpenBMC 轉到 MCU Firmware？

#### 面試官的意圖

這不是閒聊。面試官想要判斷：
1. 你是否理解兩個領域的 **本質差異**
2. 你的轉職動機是否 **技術驅動**（而非逃避現職）
3. 你能否清晰表達自己的 **可遷移優勢**

#### 標準答案框架

> 「我在 OpenBMC 領域工作了 N 年，主要負責 [具體工作內容，例如：Sensor Monitoring daemon 開發、Firmware Update 流程整合、D-Bus 介面設計]。
>
> 在這個過程中，我對整個伺服器平台管理架構有了深入理解 — 從 BMC 如何監控硬體、如何與 Host 溝通、到如何做 Secure Boot 和 Firmware Update。
>
> 但我越做越覺得，我想往更底層走。在 OpenBMC 裡，我是透過 Linux Kernel Driver 間接操作硬體；我想直接跟暫存器對話，寫真正的 Bare-metal / RTOS 程式碼。
>
> NVIDIA 的 ERoT MCU 職位特別吸引我，因為它結合了我熟悉的平台管理架構（PLDM/MCTP 我在 OpenBMC 都有接觸）、加上我想深入的硬體資安與 RTOS 開發。我認為我的系統層級思維是從 Linux 帶過來最有價值的資產。」

#### 常見陷阱

- **不要說**「我覺得 OpenBMC 太簡單了」→ 面試官會覺得你傲慢
- **不要說**「我想學新東西」→ 太空泛，沒有技術深度
- **不要迴避差異**：面試官希望聽到你「知道自己不知道什麼」

---

### Q2：在 MCU 開發中，為什麼通常禁止使用 `malloc`？

#### 面試官的意圖

這是最經典的「是否理解 MCU 本質」探測題。答案的深度直接暴露你的層級。

#### 層級一（及格）：記憶體碎片化

> 「MCU 的 RAM 非常有限（通常只有幾十到幾百 KB），反覆 `malloc`/`free` 會造成 Memory Fragmentation。
> 在沒有 MMU 的環境下，即使總剩餘記憶體足夠，也可能因為碎片化而找不到連續的可用區塊，導致配置失敗。」

#### 層級二（良好）：不確定性 (Non-determinism)

> 「除了碎片化之外，更關鍵的原因是 **時間不確定性**。`malloc` 的執行時間取決於當前 Heap 的狀態，
> 在 Real-time 系統中，我們需要每個操作的 WCET (Worst-Case Execution Time) 是可預測的。
> 如果 `malloc` 在某次呼叫中突然花了很久才找到合適的 block，可能導致 ISR 延遲或 Task Deadline Miss。」

#### 層級三（優秀）：可靠性與規範

> 「第三，MISRA C 規範（Rule 21.3）明確禁止使用 `malloc` / `free` / `calloc` / `realloc`。
> 這不只是效能問題，而是 **可靠性** 問題：
>
> - `malloc` 可能返回 `NULL`，你必須處理每一個失敗路徑 — 在資源受限環境中，Out of Memory 時通常沒有合理的 Recovery 策略
> - `free` 後的 dangling pointer 在沒有 MMU 的環境中不會觸發 Segfault，而是 **靜默損毀其他資料**
> - Memory Leak 在長時間運行的 MCU 系統中（uptime 可能是幾年）最終會耗盡所有記憶體
>
> 正確做法是 **所有記憶體在編譯期靜態分配**，或使用固定大小的 Memory Pool（Pool Allocator）。」

#### 延伸追問：那 FreeRTOS 的 `pvPortMalloc` 呢？

> 「FreeRTOS 提供了 5 種 Heap 實作 (`heap_1.c` ~ `heap_5.c`)。
> 其中 `heap_1` 只能配置不能釋放（最安全但彈性最低），`heap_4` 支援合併相鄰 free block。
> 但即使在 FreeRTOS 中，業界最佳實踐仍然是 **只在初始化階段配置**（建立 Task、Queue、Semaphore 時），
> 系統進入正常運行後不再做任何動態配置。」

---

### Q3：Linux 的 Process 和 RTOS 的 Task 有什麼本質區別？

#### 面試官的意圖

確認你理解「沒有 MMU 保護」的深層含義，以及對 RTOS 並行機制的正確認知。

#### 標準答案

| 面向 | Linux Process | RTOS Task |
|------|--------------|-----------| 
| **Address Space** | 獨立（MMU 提供隔離） | 共享（所有 Task 看到同一塊記憶體） |
| **建立成本** | 重（fork/exec, 需要複製 Page Table） | 輕（只需配置 Stack 和 TCB） |
| **Context Switch 成本** | 重（TLB Flush, Cache 可能失效） | 輕（只需保存/恢復 CPU Register） |
| **Crash 影響** | 該 Process 死亡，其他不受影響 | 整個系統可能損毀 |
| **通訊方式** | IPC (Pipe, Socket, Shared Memory, D-Bus) | 直接存取共享變數, Queue, Semaphore |
| **權限模型** | User/Kernel Mode 分離 | 通常都在 Privileged Mode |

#### 延伸追問：那 Linux Thread 和 RTOS Task 呢？

> 「Linux Thread（pthread）比較接近 RTOS Task，因為同一 Process 內的 Thread 也共享 Address Space。
> 但關鍵差異有兩點：
>
> 1. Linux Thread 仍受 Kernel 排程，有 CFS (Completely Fair Scheduler) 的公平性保證。
>    RTOS Task 用的是 **Priority-based Preemptive Scheduling**，高優先級 Task 會無條件搶佔低優先級 Task。
>
> 2. Linux Thread 可以用 `pthread_mutex_t` 搭配 `PTHREAD_PRIO_INHERIT` 解決 Priority Inversion。
>    RTOS 必須用 **Priority Inheritance Protocol** 或 **Priority Ceiling Protocol**，這是面試必考的知識點。」

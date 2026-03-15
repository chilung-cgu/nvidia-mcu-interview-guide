# Runnable Labs（Zephyr / QEMU / native_sim）

這一組 labs 的目的：把「看懂」變成「跑得起來、能觀測、能解釋」。

本 repo 的主體是面試準備筆記；`labs/` 則提供一條**零硬體也能做**的實作路徑（先用模擬/仿真把 RTOS 與常見除錯手法跑過一遍，再視情況搬到實板）。

---

## 你會用到哪些 Zephyr target？（先選路徑）

### A. 最推薦（零硬體、可練周邊概念）：`native_sim`
- `native_sim` 會把 Zephyr 應用編譯成一個**主機端可執行檔** `./build/zephyr/zephyr.exe`，可直接在 macOS/Linux 以一般程式方式執行、用 `Ctrl+C` 結束。
- 依官方文件，`native_sim` 提供多種「可用來開發/測試的周邊」與 emulator（含 I2C emulator controller、SPI emulator controller、USB device controller…等），很適合拿來做「周邊概念 + RTOS 互動」的 runnable lab。
  - 參考：Zephyr `native_sim` board 文件：
    https://docs.zephyrproject.org/latest/boards/native/native_sim/doc/index.html

### B. 想練 Cortex-M 中斷/例外的感覺：`qemu_cortex_m3` / `qemu_cortex_m0`
- 這兩個 board 是 Zephyr 官方提供的 QEMU emulation 目標。
- 最小跑法（依官方 board 文件的範例流程）：

```bash
cd ~/zephyrproject/zephyr
source ../.venv/bin/activate

# 例：跑 Zephyr 內建 sample（先用官方 sample 驗證 runner）
west build -b qemu_cortex_m3 samples/synchronization
west build -t run

# 退出 QEMU：CTRL+A x
```

- 官方文件與範例輸出：
  - `qemu_cortex_m3`：https://docs.zephyrproject.org/latest/boards/qemu/cortex_m3/doc/index.html
  - `qemu_cortex_m0`：https://docs.zephyrproject.org/latest/boards/qemu/cortex_m0/doc/index.html

> 註：如果你是要跑本 repo 的 `labs/apps/lab*`，把 `samples/synchronization` 換成 `../nvidia-mcu-interview-guide/labs/apps/<lab>` 即可；先用官方 sample 跑通可以降低「問題到底在你 app 還是工具鏈」的診斷成本。

### C. 為什麼不以 `qemu_x86` 當主路徑？
官方文件列出 `qemu_x86` 有多項限制，包含 **SPI/GPIO/I2C 不支援**，因此不適合拿來做周邊相關 labs：
- https://docs.zephyrproject.org/latest/boards/qemu/x86/doc/index.html

---

## 建議把本 repo 放在哪？（避免路徑地獄）

建議把本 repo clone 到你的 west workspace 旁邊，例如：

- `~/zephyrproject/.venv`（Zephyr venv）
- `~/zephyrproject/zephyr`（Zephyr repo）
- `~/zephyrproject/nvidia-mcu-interview-guide`（本 repo）

這樣你在 `~/zephyrproject/zephyr` 裡就可以用相對路徑：

```bash
west build -b native_sim ../nvidia-mcu-interview-guide/labs/apps/lab1_hello_logging
```

---

## macOS：最小安裝與驗證路徑（官方 Getting Started + SDK）

以下步驟來自 Zephyr 官方 Getting Started（含 macOS tab）與 Zephyr SDK 官方安裝頁：
- Getting Started（macOS）：https://docs.zephyrproject.org/latest/develop/getting_started/index.html
- Zephyr SDK（macOS）：https://docs.zephyrproject.org/latest/develop/toolchains/zephyr_sdk.html

### 1) 安裝 host 依賴（macOS / Homebrew）

```bash
# 安裝 Homebrew（若你尚未安裝）
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# 安裝依賴（官方清單）
brew install cmake ninja gperf python3 python-tk ccache qemu dtc libmagic wget openocd
```

> 註：官方 Getting Started 也有提供把 Homebrew 的 Python 路徑加入 `~/.zprofile` 的做法；若你環境已能正常 `python3/pip` 就不一定需要再改 PATH。

### 2) 建立 west workspace + venv（建議照官方路徑）

```bash
python3 -m venv ~/zephyrproject/.venv
source ~/zephyrproject/.venv/bin/activate
pip install west

west init ~/zephyrproject
cd ~/zephyrproject
west update
west zephyr-export
west packages pip --install
```

### 3) 安裝 Zephyr SDK（macOS）

```bash
cd ~
# Apple Silicon：把 x86_64 換成 aarch64
curl -L -O https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v0.17.4/zephyr-sdk-0.17.4_macos-x86_64.tar.xz
curl -L https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v0.17.4/sha256.sum | shasum --check --ignore-missing

tar xvf zephyr-sdk-0.17.4_macos-x86_64.tar.xz
cd zephyr-sdk-0.17.4
./setup.sh
```

---

## Labs 索引

1. [Lab 0：環境 sanity check](00-environment-sanity/)
2. [Lab 1：Hello + Logging（printk vs LOG）](01-hello-logging/)
3. [Lab 2：deferred work（把「重活」從 time-critical callback 移出去）](02-interrupt-deferred-work/)
4. [Lab 3：同步原語（msgq/semaphore/mutex 的最小可觀測例）](03-scheduling-sync/)
5. [Lab 4：Fault / assert 可觀測性（讓錯誤變成可定位的輸出）](04-fault-observability/)

---

## 你完成後，面試要能講什麼？（每個 lab 的口述驗收）

每個 lab 都建議你準備 60 秒口述版本：
- 你做了什麼（現象）
- 你怎麼觀測（log/trace/判斷）
- 你怎麼縮小問題（假設與驗證）
- 你會如何搬到真實硬體（風險與差異）

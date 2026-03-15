# Lab 0：環境 sanity check（先把最小路徑跑起來）

目標：你要能在**零硬體**情況下，確定 Zephyr toolchain / west / build / run 全鏈路都通。

> 先讀：[`labs/README.md`](../README.md)

---

## 0) 你目前在哪個目錄？（避免迷路）

以下命令假設你在：
- `~/zephyrproject/.venv`：Python venv
- `~/zephyrproject/zephyr`：Zephyr repo（許多官方 board 文件也用這個當「root of the zephyr repository」）

---

## 1) 啟用 venv + 檢查版本

```bash
cd ~/zephyrproject/zephyr
source ../.venv/bin/activate

west --version
cmake --version
python3 --version
dtc --version
```

---

## 2) Path A：`native_sim` 跑起來（最快）

依官方 `native_sim` 文件：

```bash
cd ~/zephyrproject/zephyr
west build -b native_sim samples/hello_world
./build/zephyr/zephyr.exe
# Ctrl+C 結束
```

參考：
- https://docs.zephyrproject.org/latest/boards/native/native_sim/doc/index.html

---

## 3) Path B：QEMU Cortex-M 跑起來（練「像 MCU」的 console/runner）

依 `qemu_cortex_m3` 文件範例：

```bash
cd ~/zephyrproject/zephyr
west build -b qemu_cortex_m3 samples/synchronization
west build -t run
# 退出 QEMU：CTRL+A x
```

參考：
- https://docs.zephyrproject.org/latest/boards/qemu/cortex_m3/doc/index.html

---

## 4) 你要達到的驗收標準（最小）

- 你能在 10 分鐘內重跑一次 `native_sim` 的 hello_world（不看筆記）
- 你知道 QEMU 如何退出（CTRL+A x）
- 你能說清楚：`native_sim` 跟 QEMU 的差別（「主機可執行檔」vs「仿真板子」）

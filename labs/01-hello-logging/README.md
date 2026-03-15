# Lab 1：Hello + Logging（printk vs LOG）

目標：建立「我能把狀態觀測出來」的基本功。

- `printk()`：直覺、簡單，但格式/時序/效能/ISR 安全性要小心
- `LOG_INF/LOG_ERR`：更像工程化的 log pipeline（可控等級、可延遲輸出…）

本 lab 提供一個最小 Zephyr app：`labs/apps/lab1_hello_logging/`。

---

## 1) Build（native_sim）

```bash
cd ~/zephyrproject/zephyr
source ../.venv/bin/activate

west build -b native_sim ../nvidia-mcu-interview-guide/labs/apps/lab1_hello_logging
./build/zephyr/zephyr.exe
# Ctrl+C 結束
```

你應該會看到 `printk` 與 `LOG_INF` 都有輸出（取決於 log backend 與設定）。

---

## 2) Build（QEMU Cortex-M3）

```bash
cd ~/zephyrproject/zephyr
source ../.venv/bin/activate

west build -b qemu_cortex_m3 ../nvidia-mcu-interview-guide/labs/apps/lab1_hello_logging
west build -t run
# 退出 QEMU：CTRL+A x
```

---

## 3) 面試口述驗收（60 秒）

- `printk` 與 Zephyr logging 的差異是什麼？
- 你會如何決定「哪些訊息要 LOG、哪些要只留給 debug build」？
- 如果 log 變成效能問題，你的第一個處置會是什麼？

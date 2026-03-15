# Lab 2：deferred work（把「重活」從 time-critical callback 移出去）

目標：建立「中斷/時間敏感 callback 只做最小事，把重活丟到 thread/context」的直覺。

本 lab 用 `k_timer` 週期觸發一個 callback，並在 callback 內把工作丟到 `k_work` handler。
- 我們不在 callback 裡做耗時動作
- 透過 `k_is_in_isr()` 的結果（由程式輸出）來觀察該 callback 是否在 ISR context

對應 app：`labs/apps/lab2_deferred_work/`

---

## Build + Run（native_sim）

```bash
cd ~/zephyrproject/zephyr
source ../.venv/bin/activate

west build -b native_sim ../nvidia-mcu-interview-guide/labs/apps/lab2_deferred_work
./build/zephyr/zephyr.exe
# Ctrl+C 結束
```

你應該會看到：timer 觸發計數、work handler 處理計數，並印出「上一次 callback 是否在 ISR」。

---

## Build + Run（QEMU Cortex-M3）

```bash
cd ~/zephyrproject/zephyr
source ../.venv/bin/activate

west build -b qemu_cortex_m3 ../nvidia-mcu-interview-guide/labs/apps/lab2_deferred_work
west build -t run
# 退出 QEMU：CTRL+A x
```

---

## 面試口述驗收（60 秒）

- ISR/時間敏感 callback 為什麼要「少做事」？
- 你會用哪些機制把工作延後？（workqueue / task / bottom half…）
- 你如何驗證自己沒在 ISR 裡做 blocking？

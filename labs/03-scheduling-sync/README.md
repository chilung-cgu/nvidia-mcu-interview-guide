# Lab 3：同步原語（msgq/semaphore/mutex 的最小可觀測例）

目標：把「同步原語」從名詞變成可觀測的程式行為。

對應 app：`labs/apps/lab3_sync_primitives/`

這個 app 會建立：
- producer thread：產生訊息並送進 msgq
- consumer thread：從 msgq 取出並處理
- monitor thread：定期輸出統計（送出/取出/丟棄）

---

## Build + Run（native_sim）

```bash
cd ~/zephyrproject/zephyr
source ../.venv/bin/activate

west build -b native_sim ../nvidia-mcu-interview-guide/labs/apps/lab3_sync_primitives
./build/zephyr/zephyr.exe
# Ctrl+C 結束
```

---

## Build + Run（QEMU Cortex-M3）

```bash
cd ~/zephyrproject/zephyr
source ../.venv/bin/activate

west build -b qemu_cortex_m3 ../nvidia-mcu-interview-guide/labs/apps/lab3_sync_primitives
west build -t run
# 退出 QEMU：CTRL+A x
```

---

## 面試口述驗收（60 秒）

- msgq vs semaphore vs mutex 分別解決什麼問題？
- 如果 consumer 偶爾跑得很慢，你要如何避免 producer 把記憶體打爆？
- 你如何在 log 裡看出「排程/同步」真的照你想像在運作？

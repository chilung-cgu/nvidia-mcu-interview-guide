# Lab 4：Fault / assert 可觀測性（讓錯誤變成可定位的輸出）

目標：練習「故意讓系統壞掉」，並建立可觀測性。

對應 app：`labs/apps/lab4_fault_observability/`

這個 app 會在啟動後延遲一小段時間，然後觸發 `__ASSERT(false, ...)`，讓你觀察：
- 系統會印出哪些資訊
- 你能不能從輸出推回到「哪裡壞了」

---

## Build + Run（native_sim）

```bash
cd ~/zephyrproject/zephyr
source ../.venv/bin/activate

west build -b native_sim ../nvidia-mcu-interview-guide/labs/apps/lab4_fault_observability
./build/zephyr/zephyr.exe
# 觀察 assert/fatal 輸出
```

> `native_sim` 是主機可執行檔，除錯方式可以像一般程式一樣用 gdb 觀察（官方文件也提到可以用 gdb/valgrind）。

---

## Build + Run（QEMU Cortex-M3）

```bash
cd ~/zephyrproject/zephyr
source ../.venv/bin/activate

west build -b qemu_cortex_m3 ../nvidia-mcu-interview-guide/labs/apps/lab4_fault_observability
west build -t run
# 退出 QEMU：CTRL+A x
```

---

## 面試口述驗收（60 秒）

- 你會如何把「HardFault/Assertion」轉成可行的 debug 計畫？
- 你需要哪些觀測資料？（PC/LR、stack、log、最後一次狀態…）
- 如果現場沒有 debugger，你要怎麼做最小化定位？

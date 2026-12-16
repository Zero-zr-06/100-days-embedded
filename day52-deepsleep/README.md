# Day 52：Deep Sleep 定时唤醒，让板子睡过去再自己醒

## 今天解决什么问题

前面 51 天板子一直在**全速跑**——WiFi 开着、每秒采样、主循环空转。插着电没事，但如果用电池供电，几天就没电了。
今天做嵌入式绕不开的一课：**Deep Sleep 深度休眠**——让板子几乎断电"睡过去"，到点自己醒过来继续干活。这是所有电池设备（传感器节点、穿戴、远程监测）的核心技能，面试也常问。

## Deep Sleep 是什么（重要，先理解再填）

- 休眠时 CPU 停、大部分外设断电，**只留 RTC 定时器**在跑，耗电从几十 mA 降到几十 µA（省几百倍）
- 靠 `esp_sleep_enable_timer_wakeup(微秒)` 设一个闹钟，时间到自动醒
- **醒来后程序从 `setup()` 重新开始跑**，像重启一样——所有全局变量恢复到初始值
  - 但 NVS 里存的东西还在（前几天的闹钟、日志、WiFi 配置都不丢）
- 跟 `ESP.restart()`（reboot）的区别：reboot 是重新开始、一直耗电；deep sleep 是几乎断电省电，闹钟到了才醒

## 新函数

```
esp_sleep_enable_timer_wakeup(10 * 1000000ULL);  // 设 10 秒后唤醒（单位是微秒）
esp_deep_sleep_start();                          // 进入休眠，这行之后的代码不再执行
esp_sleep_get_wakeup_cause();                    // 读唤醒原因（醒来后用）
```

## 填空（都在 src/main.cpp，搜 "Day 52" 定位）

**填空 A（4 行）** — `handleCmd()` 里 `sleep ` 分支：
- 取 "sleep " 后面的数字转成 int（`substring(6).toInt()`）
- 打印 `sleeping N s...`（这样你敲完命令能立刻看到回显，不然板子马上睡了没机会打印）
- `esp_sleep_enable_timer_wakeup(sec * 1000000ULL)` 设闹钟
- `esp_deep_sleep_start()` 进入休眠

**填空 B（3 行）** — `setup()` 开头：
- `esp_sleep_get_wakeup_cause()` 读唤醒原因存到 `cause`
- 如果是 `ESP_SLEEP_WAKEUP_TIMER` 打印 `=== WAKE from deep sleep ===`
- 否则打印 `=== cold boot ===`

## 编译 & 烧录

```
platformio run -t upload
```
（先关串口监视器）

## 验收（重点：睡过去 → 自己醒）

1. 烧完开串口按 RST，看到 `=== cold boot ===`（正常开机）
2. 敲 `sleep 10` → 串口回 `sleeping 10 s...`，然后**沉默 10 秒**（板子睡了）
3. 10 秒后串口自动冒出 `=== WAKE from deep sleep ===` + `FW: Day 52 - deep sleep`——**板子自己醒了，程序从头跑**
4. 醒来后 WiFi 会重连、NTP 重新对时，闹钟和日志（存在 NVS 里的）都还在

第 2、3 步是今天的铁证：板子真的睡过去、又真的自己醒过来。
想睡久点就 `sleep 30`，想验证"数据不丢"就先设个闹钟再 sleep，醒来敲 `alarm` 还在。

## 踩坑提醒

- **敲完 sleep 串口没回显**：正常——`esp_deep_sleep_start()` 一执行，串口就断了。所以填空 A 第 2 行的打印要在休眠**之前**做，这是你唯一能看到"命令生效"的机会
- **醒来后串口监视器没输出**：有些 USB 转串口芯片在 deep sleep 后要重新打开监视器。如果没看到唤醒打印，关掉监视器重开，再按 RST 或再 `sleep` 一次
- **休眠时间_units**：`1000000ULL` 是微秒换算，`ULL` 后缀别丢（大整数防溢出）
- **变量全丢**：休眠醒来全局变量归零（不是保留），但 NVS 存的不丢——这是 deep sleep 和"暂停"的本质区别
- **别设太短的睡眠**：`sleep 1` 你可能还没反应过来就醒了，验收用 10 秒最清楚

## 学到什么

学习新函数，esp_deep_sleep_start()，esp_sleep_enable_timer_wakeup(sec * 1000000ULL)，
esp_sleep_get_wakeup_cause()

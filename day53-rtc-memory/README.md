# Day 53：RTC 内存 —— 让板子记住自己睡醒过几次

## 今天解决什么问题

昨天 Day 52 说"Deep Sleep 醒来全局变量全丢"——这话只对了一半。普通 RAM 确实断电清零，但 ESP32 里有一小块 **RTC 内存**，深睡时保持供电，里面的变量**睡醒还在**。

今天要做的事：让板子每睡醒一次，计数 +1，并且分清"睡醒"和"冷启动/硬复位"。

## 三个关键区别（先想清楚再填）

| 存储位置 | 写完变量后… | Deep Sleep 醒来 | 按 RST / 硬复位 |
|---|---|---|---|
| 普通全局变量（RAM） | 在 | 清零 | 清零 |
| `RTC_DATA_ATTR` 变量（RTC 内存） | 在 | **还在** | 清零 |
| NVS / Preferences（Flash） | 在 | 在 | 在 |

- 昨天 NVS 的闹钟、阈值、日志能在睡醒后保留，走的是第三种（Flash）。
- 今天要补的是第二种：**不用写 Flash、速度最快、但只跨睡不跨硬复位**的 RTC 内存。
- 硬复位（RST/EN 键）会把 RTC 内存也清掉——所以按 RST 后 wake count 会回到 0，这个现象正好证明你用的是 RTC 而不是 NVS。

## 新写法

```
RTC_DATA_ATTR int wakeCount = 0;   // 变量放进 RTC 内存：深睡不丢，硬复位丢
```

`RTC_DATA_ATTR` 是 ESP32 专属修饰符，写在类型前面。除了深睡，软件 `ESP.restart()` 也保留它；只有硬件复位/上电才清零。

## 填空（都在 src/main.cpp，搜 "Day 53" 定位）

**填空 A（1 行）** — 全局变量区，FW_TAG 下面：
- 声明 `RTC_DATA_ATTR int wakeCount = 0;`

**填空 B（2 行）** — `setup()` 里，判断唤醒原因那两行下面：
- 如果是 `ESP_SLEEP_WAKEUP_TIMER`，`wakeCount++`
- 用 `Serial.printf("wake count: %d\n", wakeCount);` 打印，这样醒来一眼看到次数

**填空 C（1 行）** — `handleApi()` 里，lastLog 那行下面：
- 加进 JSON：`j += ",\"wake\":" + String(wakeCount);`（数字，不用引号）

**填空 D（1 行）** — `page()` 的 JS `upd()` 里，log 那行下面：
- `document.getElementById('wake').innerHTML='wake: '+j.wake`

串口 `wake` 命令和网页的 wake 显示容器我都写好了，不用填。

## 编译 & 烧录

```
platformio run -t upload
```
（先关串口监视器）

## 验收（重点：睡醒计数涨，硬复位清零）

1. 烧完按 RST，看到 `=== cold boot ===`，敲 `wake` 显示 `wake count: 0 (RTC memory)`
2. 敲 `sleep 10` → 沉默 10 秒 → 自动冒出 `=== WAKE from deep sleep ===` + `wake count: 1`
3. 再 `sleep 10` → 醒来 `wake count: 2`，再睡一次变 3
4. 网页 Live Data 那行 `wake: 3` 跟着跳（每 2 秒自动刷）
5. **关键一步**：按 RST 硬复位 → 开机 `=== cold boot ===` + `wake count: 0` —— 证明 RTC 内存被硬复位清掉
6. 对比一下：RST 后敲 `alarm`、看 `threshold restored`，这些 NVS 里的东西还在

第 2、3 步证明"RTC 跨深睡不丢"，第 5 步证明"RTC 不跨硬复位"——两条合起来才算懂。

## 踩坑提醒

- **醒来没看到 wake count 打印**：串口监视器可能在深睡后断开，关掉重开，再 `sleep` 一次
- **写错位置**：填空 B 必须放在 `setup()` 里判断 `cause` 的那两行**下面**，不能放进 `handleCmd()`（那是串口命令函数，开机根本不执行）
- **`wakeCount++` 写在 else 分支**：那就变成冷启动时加，睡醒不加，现象完全反了
- **按 RST 后计数没清零**：检查你用的是不是真 `RTC_DATA_ATTR`（不是 `static`、不是 NVS）；也可以敲 `ver` 确认烧的是 Day 53 固件

## 学到什么

RTC 内存 = 睡觉时不关电的一小块 RAM

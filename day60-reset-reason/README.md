# Day 60：复位原因排查

## 今天干什么

Day 52 开始你一直在用 `esp_sleep_get_wakeup_cause()` 问「**谁叫醒的**」（定时器 / BOOT 键）。但每次 setup 从头跑，其实还有另一个问题：「**它是怎么重启的**」——按了 RST、软件复位、掉电重插、还是深睡醒来？

今天用新函数 `esp_reset_reason()` 回答第二个问题，把这两个容易混的概念彻底分清。顺带用 Day 59 的 NVS 存一个 `resetCount`，每次启动 +1，统计总共重启过多少次。

## 三处填空（搜 `Day 60` 定位）

- **填空 A**（5~6 行）：`setup()` 开头 `prefs.begin` 之后，读 `esp_reset_reason()` 并用 if / else if 分别给 `bootReason` 赋值：`POWERON` / `EXT(RST)` / `SW` / `DEEPSLEEP`，最后补一个 `else`
- **填空 B**（2 行）：`getInt("resetCount", 0) + 1` 再 `putInt` 存回 NVS
- **填空 C**（1 行）：`restart` 命令里调 `esp_restart();`

`reset` 查询命令、开机打印、`bootReason` / `resetCount` 全局变量都已写好，不用填。

## 验收

1. 烧完按 RST → `=== boot #N, reset reason: EXT(RST) ===`，敲 `reset` 随时查
2. 敲 `restart` → 立刻重启打印 `SW`，`boot #` 加 1
3. 敲 `sleep 5` → 5 秒后醒来打印 `DEEPSLEEP`（同时 `=== WAKE by timer ===`）——**同一次醒来，两个原因同时成立**
4. 拔掉 USB 再插回 → 打印 `POWERON`，`boot #` 接着涨（NVS 存的计数掉电不丢）

## 学到什么

（自己写一句大白话：get_wakeup_cause 和 esp_reset_reason 到底各管啥？为什么深睡醒来两个都会报？）
get_wakeup_cause 管谁叫醒的，esp_reset_reason 管怎么重启的；深睡醒来既是一次唤醒也是一次复位，所以两个都报。
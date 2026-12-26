# Day 62：设备健康面板 —— 串口状态搬到网页一眼看全

## 今天干什么

Day 52~61 这十天，板子学会了定时睡、RTC 计数、按键唤醒、自动循环、批量上报、时间戳、CSV 导出、NVS 持久化、复位原因排查、看门狗自救。但这些「健康状态」只能靠串口敲 `reset` / `wake` / `samples` 一条条查。

今天把它们汇到 `/api` 和网页上，做一行设备健康信息：**开机第几次 | 上次复位原因 | 睡醒几次 | 已攒几个样本**。刷新网页就能看到，不用连串口。这也是真实设备里常见的「健康检查接口」——网页只是它的一个消费者，手机 App、监控脚本都能读同一份 JSON。

## 三处填空（搜 `Day 62` 定位）

- **填空 A**（1 行）：`page()` 里 `wake` 显示框下面，加一个 `<div id='health' ...>` 显示框
- **填空 B**（3 行）：`handleApi()` 里 `wake` 字段后面，加 `boot`（字符串 `bootReason`）、`boots`（数字 `resetCount`）、`sample`（数字 `sampleCount`）
- **填空 C**（1 行）：`upd()` 里 `wake` 那行下面，把 `j.boot / j.boots / j.wake / j.sample` 拼成一行写进 `id='health'`

⚠️ 三个字段的 key 名（boot / boots / sample）要和填空 C 里 `j.xxx` 一一对应，少一个或拼错，网页上就会显示 `undefined`。

## 验收

1. 烧完按 RST → 串口 `boot #N, reset reason: EXT(RST)`
2. 浏览器打开板子 IP → 健康行显示 `boot #N | reset: EXT(RST) | wake: 0 | samples: 0/5`
3. 敲 `auto on` 攒几个样本、再睡醒几次，刷新网页 → wake、samples 跟着涨
4. 敲 `hang` 触发看门狗重启 → 刷新网页 → `boot #` 加 1、`reset: WDT/PANIC`（其他状态跨睡保留）

## 学到什么

（自己写一句大白话：为什么把状态放进 `/api` 后，网页、手机、脚本都能看同一份数据？字符串字段和数字字段在写法上差在哪？） 因为 /api 是板子对外开的唯一一个状态出口，差在值两侧那一对双引号

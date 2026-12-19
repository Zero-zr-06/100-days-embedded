# Day 55：自动休眠循环 —— 让板子自己「醒来干活 → 睡回去」

## 今天解决什么问题

前三天都是**人盯着**才睡:敲 `sleep 10` 定时睡、敲 `keywait` 按键睡。但真实的电池设备没人盯着——它得自己安排节奏:醒来采一次数据、发上报、然后**自己睡回去**,过一阵再醒,循环往复。今天就把前三天的拼图串成这个自动循环。

## 今天把前三天的东西串起来了

- Day 52:`esp_sleep_enable_timer_wakeup()` 定时唤醒 ← 今天用它安排"睡 5 秒后自己醒"
- Day 53:`RTC_DATA_ATTR` 变量跨睡不丢 ← 今天用它存 `autoLoop` 开关,睡醒还在
- Day 54:`get_wakeup_cause()` 分清谁叫醒的 ← 醒来打印的原因还是靠它

不一样的是:**以前唤醒后要你再敲一次命令才睡,现在程序自己在 `loop()` 末尾判断"干够了就睡"**,不用人管。

## 循环逻辑（想清楚再看填空）

```
敲 auto on  → autoLoop=true,开始干活
   ↓ 干满 8 秒(WORK_INTERVAL)
loop 里判断到点 → 设 5 秒闹钟 → deep sleep
   ↓ 5 秒后定时器叫醒,setup() 从头跑
wake count +1,打印 WAKE by timer
   ↓ millis 归零、lastWorkMs 归零
又干满 8 秒 → 再睡……自动转下去
```

关键点:醒来后 `millis()` 和 `lastWorkMs` 都归零,所以"干满 8 秒"是从醒来重新算的——这就是循环能一直转的原因。而 `autoLoop` 存在 RTC 里,睡醒不归零,循环才不会断。

## 填空（都在 src/main.cpp，搜 "Day 55" 定位）

**填空 A（1 行）** — 全局变量区,FW_TAG 下面:
- 声明 `RTC_DATA_ATTR bool autoLoop = false;`
- ⚠️ 别用普通 `bool`,睡醒会归零,循环第一轮就断了

**填空 B（4 行）** — `loop()` 最末尾:
- `if (autoLoop && millis() - lastWorkMs >= WORK_INTERVAL) {`
- 打印 `auto: sleep 5s, see you soon...`
- `esp_sleep_enable_timer_wakeup(SLEEP_SEC * 1000000ULL);`
- `esp_deep_sleep_start(); }`

`auto on` / `auto off` 两个串口命令、常量(8000ms / 5s)我都写好了,不用填。

## 编译 & 烧录

```
platformio run -t upload
```
(先关串口监视器)

## 验收（重点：没人敲命令,它自己睡了自己醒）

1. 烧完按 RST → `=== cold boot ===`,敲 `ver` 看到 `Day 55 - auto loop`
2. 敲 `auto on` → 打印 `auto loop ON: work 8s -> sleep 5s -> repeat`
3. **别碰键盘**,盯着串口:干约 8 秒 → 打印 `auto: sleep 5s, see you soon...` → 沉默 5 秒(睡了)
4. 5 秒后自己冒出 `=== WAKE by timer ===` + `wake count: 1` + `FW: Day 55 - auto loop`——**没人叫它,自己醒了**
5. 又过 8 秒再睡、再醒,`wake count` 一路涨到 2、3、4……循环转起来了
6. 在它醒着的 8 秒窗口里敲 `auto off` → 打印 `auto loop OFF`,循环停,不再自己睡

第 3、4、5 步连起来就是铁证:板子自己安排睡和醒,不用人敲命令。

## 踩坑提醒

- **敲 auto on 后一直不睡**:检查填空 B 的 `if` 条件——两个条件要同时满足(autoLoop 为真、时间到)。少写 `autoLoop` 就一直睡,少写时间判断就没完没了
- **`autoLoop` 睡醒变回 false**:说明填空 A 用了普通 `bool` 没加 `RTC_DATA_ATTR`,或者压根没填。敲 `wake` 看计数能涨、但循环只转一轮就停,基本就是这个毛病
- **醒来后立刻又睡,没干满 8 秒**:检查 `lastWorkMs` 是不是在 `auto on` 和填空 B 里都参与了计算;`millis() - lastWorkMs` 这个减法别写成加法
- **想停下来**:醒着的 8 秒窗口里敲 `auto off`。因为开关在 RTC 里,直接按 RST 硬复位也会把它清零(复习 Day53)
- **串口没输出**:深睡后 USB 转串口可能断,关掉监视器重开
- **验完发现 wake count 不对**:那是 RTC 计数(Day53),跟 autoLoop 是两码事,别混

## 学到什么

（自己写一句大白话:自动循环跟手动敲 sleep 到底差在哪?为什么开关要放 RTC 内存?）
 手动 sleep 是"人当闹钟",自动循环是"程序当闹钟"​。deep sleep 醒来相当于重启,普通变量全部归零


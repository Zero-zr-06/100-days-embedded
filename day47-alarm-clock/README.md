# Day 47：闹钟 —— 让板子按时开灯

## 今天解决什么问题

昨天板子学会了"知道现在是几点"。今天让它**用这个时间做事**：设一个闹钟，到点自动开灯。这是从"显示时间"到"时间触发动作"的关键一步，也是物联网定时任务（自动浇花、定时开关、闹钟提醒）的通用套路。

用法：串口敲 `alarm 7 30`，早上 7:30 灯自动亮。网页也能看到闹钟设没设。

## 原理（30 秒版）

1. **闹钟存在变量里**：`alarmH`/`alarmM` 存时和分，`-1` 表示没设。
2. **每秒查一次**：`refreshClock()` 每 1 秒从 NTP 拿到最新时间，顺手调 `checkAlarm(ti)`。
3. **到点判断**：`ti.tm_hour == alarmH && ti.tm_min == alarmM` —— 当前时分跟闹钟一样，就开灯。
4. **防重复**：一分钟有 60 秒，`checkAlarm` 会被调 60 次。用 `alarmFired` 标记"这分钟响过了"，响一次就不重复。分钟数一变（`alarmLastMin` 记录），标记清零，为下次准备。

`struct tm ti` 是 C 标准库的时间结构，`ti.tm_hour`（时 0-23）、`ti.tm_min`（分 0-59）今天直接用。

## 四处填空（共 10 行）

都在 `src/main.cpp`，搜 `Day 47` 定位。

**A（5 行）** — `checkAlarm()` 里。到点且没响过 → 置标记、开灯、打印。
- `if (ti.tm_hour == alarmH && ti.tm_min == alarmM && !alarmFired) {`
- 里面 3 行：`alarmFired = true;` / `setLedOn(true);` / `Serial.println("ALARM! light ON");`
- 第 5 行 `}` 收尾。防重复重置那行我写好了在下面，不用填。

**B（4 行）** — `handleCmd()` 的 `alarm HH MM` 分支。从字符串里切出时和分。
- `indexOf(' ')` / `lastIndexOf(' ')` 找两个空格，`substring(起点, 终点).toInt()` 转数字。
- 照 Day 的 `wifi` 命令那段抄，同一个套路。

**C（4 行）** — `handleApi()` 里 `clock` 下面。把闹钟加进 JSON。
- 先拼字符串 `a`：设了就是 `"07:30"`，没设就是 `"off"`。
- 再 `j += ",\"alarm\":\"" + a + "\"";`（字符串要带引号）。

**D（1 行）** — `page()` 的 `upd()` 里。把闹钟显示到网页 `alarm` 那个 div。
- 照上面 `clock` 那行写。

串口 `alarm` / `alarm off` / `alarm HH MM` 三个命令框架我写好了，你只填解析那 4 行。

## 复现命令

```powershell
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
```

关掉串口监视器再烧。只有一个环境，不用带 `-e`。

## 验收步骤

1. 烧完开串口按 RST，等 WiFi 连上、NTP 对上时（敲 `time` 回真实时间）。
2. 敲 `alarm` → 回 `alarm: off`（默认没设）。
3. **设一个 1~2 分钟后的闹钟**（看 `time` 当前是几点几分，往后推 1~2 分钟）。比如现在 `22:30:10`，就敲 `alarm 22 32`。
4. 敲 `alarm` 确认回 `alarm: 22:32`，网页也显示 `alarm: 22:32`。
5. 等到那个时间点，串口打印 `ALARM! light ON`，**灯自动亮了**。
6. 过了那一分钟后，串口再敲 `alarm` 还是 `22:32`（闹钟没清），但灯不会反复开关——防重复生效。

**关键现象**：你没碰任何按键、没敲任何命令，灯自己在设定时间亮了。这是"时间触发动作"的铁证。

## 踩坑提醒

- **灯没在预期时间亮**：① NTP 对上了吗？先敲 `time` 看是不是真实时间，syncing 状态下不触发；② 闹钟用 24 小时制，晚上 7:30 要敲 `alarm 19 30`，敲 `alarm 7 30` 是早上 7:30；③ 整点分钟别写错，`alarm 22 5` 是 22:05 不是 22:50。
- **一分钟亮好几次**：说明 `alarmFired` 标记没生效，检查填空 A 的条件里 `!alarmFired` 有没有写、第 2 行置标记有没有写。
- **闹钟每天都会响**：触发后 `alarmH`/`alarmM` 没清零（一直保留），`alarmFired` 只在**当前这一分钟**防重复，分钟一变就重置。所以第二天到同一个时分，又会响一次——这其实是个**每天重复的闹钟**。想让它只响一次，在填空 A 的 if 里加一行 `alarmH = -1;`（触发后清掉），这是今天的思考题。
- **闹钟掉电丢失**：今天闹钟只存在内存变量里，重启就没了。想掉电不丢得存 NVS（Day30 学过 `prefs.putInt`）——明天可以加。
- **贴错位置**（老毛病）：`checkAlarm()` 是判断闹钟的函数，串口解析在 `handleCmd()`，API 在 `handleApi()`，网页在 `page()`。四处别混，贴前先看你人在哪个函数里。

## 学到什么

学习定闹钟

# Day 48：闹钟升级 —— 一次性 / 每天重复 + 掉电不丢

## 今天解决什么问题

昨天闹钟能用，但留了两个尾巴：
1. 闹钟**每天都会响**（README 里我写错过，代码其实没法只响一次）
2. 闹钟**重启就没了**（只存在内存变量里）

今天两个都解决：
- 加**两种模式**：`alarm 7 30` = 每天 7:30 响；`alarm once 7 30` = 只响一次，响完自动清掉
- 闹钟存进 **NVS**，掉电重启还在

昨天的思考题答案就在填空 A——一次性闹钟响过后把 `alarmH` 清成 `-1`。

## 今天的套路：统一入口 saveAlarm()

你已经用过 `setLedOn()` / `setDemo()` / `setThreshold()` 三个统一入口。今天第四个：

- **所有改闹钟的地方**（串口设 / 串口关 / 一次性响过清除）都只调 `saveAlarm()` 这一个函数
- 存盘逻辑（`prefs.putInt` / `putBool`）只写在 `saveAlarm()` 里一份

好处：以后改存储方式只改一处，不用到处找。填空 B 写好 `saveAlarm()`，A 和 C 里调它的代码就自动生效。

## 五处填空（共 15 行）

都在 `src/main.cpp`，搜 `Day 48` 定位。

**A（4 行）** — `checkAlarm()` 里，开灯打印之后。一次性闹钟响过就清掉：
- `if (alarmOnce) { alarmH = -1; alarmM = -1; saveAlarm(); Serial.println(...); }`

**B（3 行）** — `saveAlarm()` 函数体。把三个闹钟变量存进 NVS：
- `prefs.putInt("alarmH", alarmH);` / `putInt("alarmM", ...)` / `putBool("alarmOnce", ...)`
- key 名要跟填空 D 读回的对应

**C（6 行）** — `handleCmd()` 的 `alarm HH MM` 分支。解析时分 + 模式 + 存盘：
- `alarmOnce = line.startsWith("alarm once");`
- 两个 `lastIndexOf(' ')` 找空格（注意 once 版第一个空格后是 "once 7"，要找倒数第二个空格）
- 切出时和分，最后 `saveAlarm();`

**D（3 行）** — `setup()` 里 `led switch` 打印之后。开机读回闹钟：
- `prefs.getInt("alarmH", -1)` / `getInt("alarmM", -1)` / `getBool("alarmOnce", false)`

**E（1 行）** — `handleApi()` 里闹钟字符串拼接。设了闹钟时加模式后缀：
- `a += alarmOnce ? " (once)" : " (daily)";`

## 复现命令

```powershell
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
```

关串口监视器再烧。只有一个环境，不用带 `-e`。

## 验收步骤

1. 烧完开串口按 RST，等 NTP 对上（敲 `time` 回真实时间）。
2. **测每天模式**：设一个 1~2 分钟后的闹钟 `alarm HH MM`，敲 `alarm` 回 `HH:MM (daily)`。到点灯亮。
3. **测掉电不丢**：设好闹钟后按 RST 重启，等 NVS 读回（开机打印 `alarm restored: set`），敲 `alarm` —— 闹钟还在！
4. **测一次性模式**（核心）：先 `alarm off`，再设一个 1~2 分钟后的一次性闹钟 `alarm once HH MM`，敲 `alarm` 回 `HH:MM (once)`。到点灯亮，串口打印 `ALARM! light ON` 紧接着 `alarm cleared (once)`。再敲 `alarm` → **回 `off`**！
5. 网页顶部 `alarm:` 那行也跟着变（含模式后缀）。

**关键现象**：一次性闹钟响完自己消失了，重启也还在（直到响过清掉）。

## 踩坑提醒

- **重启后闹钟没了**：填空 D 没读回，或填空 B 存的 key 跟读的 key 对不上（`"alarmH"` 两边要一模一样）。
- **一次性响完没清掉**：填空 A 的 `if (alarmOnce)` 没写对，或 `saveAlarm()`（填空 B）是空的——清了内存但没存盘，重启又回来了。
- **`alarm once 7 30` 解析错**：第一个空格后面是 "once 7" 不是 "7"，要用 `lastIndexOf(' ', s2-1)` 找倒数第二个空格。填空 C 提示里有。
- **掉电不丢的前提**：NVS 写有次数限制（约 10 万次），但闹钟一天改几次完全没事，别在 loop 里每秒写就行——今天只在"设/关/响过"三个时刻写，没问题。
- **贴错位置**：存盘在 `saveAlarm()`，查找在 `handleCmd()`，开机读在 `setup()`，判断响在 `checkAlarm()`，网页在 `handleApi()`。五处别混，贴前先看你在哪个函数里。

## 学到什么

加桌面检测器

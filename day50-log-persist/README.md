# Day 50：告警日志持久化，掉电重启还在

## 今天解决什么问题

Day 49 的告警日志（温度 + NTP 时间戳）只存在内存数组里，**一断电/重启就没了**。
今天把整个日志数组存进 NVS（板子的 Flash），重启后自动读回——这样"哪天几点温度超标过"才是真的留痕。

这是"统一入口"套路的**第 5 次**：`setLedOn()` / `setThreshold()` / `setDemo()` / `saveAlarm()` / 今天的 `saveLogs()`。
记住这个模式：所有改动状态的地方，都只调一个函数，存盘逻辑只写一份。

## 新东西：putBytes / getBytes

之前存的是单个值（int / float / bool），用 `putInt` / `putFloat` / `putBool`。
今天要存一**整个数组**（8 条 Event 结构体），一条条存太麻烦——`putBytes` 把整块内存原样写进 Flash，一行搞定：

```
prefs.putBytes("logs", logs, sizeof(logs));   // 存：key / 数组首地址 / 字节数
prefs.getBytes("logs", logs, sizeof(logs));   // 读：三个参数一模一样，put 换成 get
```

`sizeof(logs)` 是整个数组占的字节数，不用自己算。

## 填空（都在 src/main.cpp，搜 "Day 50" 定位）

**填空 A（3 行）** — `saveLogs()` 函数体，在 `logEvent()` 上面：
- `putBytes("logs", logs, sizeof(logs))` 存整个数组
- `putInt("logCount", logCount)` 存条数
- `putInt("logPos", logPos)` 存游标（下一条写哪儿）

**填空 B（1 行）** — `logEvent()` 末尾，`if (logCount < LOG_N) {...}` 之后：
- 调 `saveLogs();`，这样每次记一条立刻存盘
- 照 `handleCmd()` 里设闹钟后那句 `saveAlarm();` 写

**填空 C（3 行）** — `setup()` 里闹钟读回那段下面：
- `getBytes("logs", logs, sizeof(logs))` 先把数组读回来
- `logCount = getInt("logCount", 0)`、`logPos = getInt("logPos", 0)` 读两个游标
- key 名必须和填空 A 存的**完全一致**，默认值给 0

串口 `log` 命令、网页 `last alert:` 都是现成的，不用改。

## 编译 & 烧录

```
platformio run -t upload
```
（今天只有一个有线环境，不用带 `-e`，记得先关串口监视器）

## 验收（重点：重启后日志还在）

1. 烧完开串口按 RST，开机打印 `logs restored: 0`（第一次没存过，默认 0）
2. 造一次告警：`show` 看当前温度 → `th 28`（设得比当前温度低）→ 等 2 秒 → `ALERT ON`
3. 敲 `log` → 看到一条带时间戳的 `1. 2026-12-14 xx:xx:xx 28.xC ON`
4. **按 RST 重启** → 开机打印 `logs restored: 1`
5. 再敲 `log` → **那条告警记录还在**

第 4、5 步是今天的铁证：日志跨重启存活 = NVS 持久化生效。
想让温度恢复正常再记一条：`th 50` → `ALERT OFF` → `log` 变成两条 ON/OFF。

## 踩坑提醒

- **key 名要对齐**：存的 key 和读的 key 差一个字母，就读不到（默认 0）
- **空数组别慌**：第一次 `logs restored: 0` 是正常的，NVS 里还没存过日志
- **putBytes 是整块写**：跟结构体里字段顺序有关，同一份代码读写没问题；以后改了 `struct Event` 结构，旧数据读回来会是乱码（今天不涉及）
- 之前 Day49 存的 `ledOn`/`alarmH`/`threshold` 等 key 不受影响，各存各的

## 学到什么

学习数组

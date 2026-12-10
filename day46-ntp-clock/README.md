# Day 46：NTP 网络对时 —— 让板子知道现在是几点

## 今天解决什么问题

之前的板子只知道"开机多久了"（uptime），不知道**现在的真实日期时间**。今天让它连上 WiFi 后，向互联网的时间服务器 `pool.ntp.org` 要时间，然后：

- 串口敲 `time` → 打印当前时间
- 网页 Live Data → 顶部多一行 `clock: 2026-12-10 20:30:15`

这是"桌面环境检测仪"最后缺的时钟模块，也是嵌入式联网的经典一课。

## 原理（30 秒版）

1. **NTP**（Network Time Protocol）：互联网上专门对时的协议。板子问一句，服务器回一个精确时间戳。
2. `configTime(8*3600, 0, "pool.ntp.org")`：告诉 ESP32 用哪个服务器、时区偏移多少。`8*3600` 是东八区（中国）比 UTC 快 8 小时，单位是秒。
3. `getLocalTime(&ti)`：把同步好的时间取出来，放进 `struct tm ti`。**同步没完成时返回 false**——这是关键，开机头几秒还没对上，得等。
4. `strftime(buf, size, "%Y-%m-%d %H:%M:%S", &ti)`：把 `struct tm` 格式化成字符串，跟 printf 类似。`%Y`年 `%m`月 `%d`日 `%H`时 `%M`分 `%S`秒。

## 四空填空（共 6 行）

都在 `src/main.cpp`，搜 `Day 46` 定位。

**A（2 行）** — `refreshClock()` 函数里。对上时间就格式化进 `clockBuf`。
- 第 1 行：`if (getLocalTime(&ti)) {`
- 第 2 行：`strftime(clockBuf, sizeof(clockBuf), "%Y-%m-%d %H:%M:%S", &ti); }`
- 花括号别漏，格式串照抄。

**B（1 行）** — `handleApi()` 里，`demo` 字段下面。把 `clockBuf` 加进 JSON。
- 字符串值要带引号，照上面 `color` 那行写。

**C（1 行）** — `page()` 的 `upd()` 里。把时钟显示到网页 `clock` 那个 div。
- 照 `lightStatus` 那行写：`getElementById('clock').innerHTML = ...`

**D（2 行）** — `loop()` 里 WiFi 已连接块内。只启动一次 NTP。
- 跟 `otaStarted` 一个套路：`if (!ntpStarted) { configTime(...); ntpStarted = true; }`
- `8*3600` 是东八区秒偏移，服务器用双引号包。

串口 `time` 命令我已经写好了，不用填，专门给你验收用。

## 复现命令

```powershell
# 编译 + 烧录（关掉串口监视器再烧）
trun -t upload
```

今天只有一个环境，**不用带 `-e`**。

## 验收步骤

1. 烧完开串口，按 RST。开机打印 `FW: Day 46 - NTP clock`。
2. 等 WiFi 连上（看到 `>>> open: http://...`），再等 3~5 秒让 NTP 同步。
3. 串口敲 `time` 回车：
   - 刚开机可能回 `time: syncing...` —— 正常，NTP 还没对上
   - 几秒后再敲，应该回 `time: 2026-12-10 20:30:15` 这样的真实时间
4. 打开网页，顶部 `clock:` 那行也要显示同样的时间，每 2 秒自动刷新。

**关键现象**：`syncing...` → 真实时间，这个变化证明板子真的去互联网对时了，不是瞎编的。

## 踩坑提醒

- **一直 syncing 不变**：① 板子和手机热点得能上网（NTP 要访问互联网，热点开了但没流量不行）；② 有些公司/校园 WiFi 挡了 UDP 123 端口（NTP 用的），换手机热点试；③ 确认填空 D 的 `configTime` 真的执行了（连上网才会执行）。
- **时间差 8 小时**：时区偏移写错了。`8*3600` 才对，写 0 就是 UTC。
- **贴错位置**（老毛病）：`refreshClock()` 是取时间的函数，NTP 启动在 `loop()` 的 WiFi 块里，网页显示在 `page()` 里。三处别混。贴之前先看自己在哪个函数里。
- **花括号 / 双引号**：填空 A 的 `if` 花括号、格式串的双引号，漏一个就编译报错 `expected` 或 `missing terminating " character`。

## 学到什么
学会在网页显示时间

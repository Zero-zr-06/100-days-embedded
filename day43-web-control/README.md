# Day 43 — 网页反向控制 demo：把开关收成统一入口

## 目标

到昨天为止，网页只能**看**灯状态（`light / led / demo` 三行自动刷新），要**改**还是得敲串口或按 BOOT。今天反过来：网页加两个按钮直接控 demo 开关。

更重要的不是两个按钮，是**改法**：demo 现在只有串口一条路，直接改 `demoMode`。今天造一个统一入口 `setDemo()`，串口和网页两条路都调它——跟 Day 30 的 `applyRgbMode()`、Day 33 的 `setLedOn()`、Day 36 的 `setThreshold()` 是同一个套路，这是第 4 次了。

> 一处状态，两条路改；两条路，一个入口。

## 今天写 6 行填空

### 填空 A（2 行）— `setDemo()` 函数体

文件靠上，`setLedOn()` 下面新加的函数。照 Day 34 填空 A 的写法：
1. `demoMode = on;`（形参直接赋给全局变量）
2. `lastDemoMs = millis();`（重置计时基准，开演示后等满一个周期才切第一次）

### 填空 B（1 行）— 串口改走统一入口

`handleCmd()` 里 `demo on|off` 那个分支。把原来直接改 `demoMode` / `lastDemoMs` 的部分删掉，换成一行 `setDemo(...)`，形参就是 `line == "demo on"`（比较本身是 bool）。照 Day 33 串口 `led on|off` 调 `setLedOn()` 那行抄。

### 填空 C（2 行）— 网页加两个按钮

`page()` 里 `Live Data` 那行上面。照 `Breath ON / Breath OFF` 那两行抄，链接改成 `/demo?on=1` 和 `/demo?on=0`，按钮文字 `DEMO ON` / `DEMO OFF`。

### 填空 D（1 行）— 网页路由

`server.on("/demo", ...)` 里，`sendHome()` 上面。照 `/breath` 路由的形状：
```cpp
if (server.hasArg("on")) {
  setDemo(server.arg("on").toInt() == 1);
}
```
`server.hasArg` 那行和 `sendHome()` 我已经写好了，你填中间那行调用。

## 我替你搭好的前提（别改）

- 版本标记 `Day 43: web controls demo, one setDemo() entry`
- `setDemo()` 函数壳、网页按钮的填空位置、`/demo` 路由壳
- Day 42 的全部成果（API 的 `mode`/`led`/`demo`、网页 `lightStatus` 行）原样保留
- 自动演示的执行逻辑（loop 里每 `DEMO_MS` 切模式）没动——今天只改"开关怎么被拨动"

## 编译

在 `D:\100-days-embedded\day43-web-control` 目录下：

```
$env:PLATFORMIO_SETTING_CHECK_PLATFORMIO_INTERVAL="999999"
$env:PLATFORMIO_SETTING_ENABLE_TELEMETRY="No"
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
```

## 烧录 + 验收

先 `Ctrl+C` 退出串口监视器，再：

```
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
```

等 `Hash of data verified` + `[SUCCESS]`，开监视器、按 RST，看到 `>>> open: http://192.168.x.x`，复制进浏览器：

1. 网页多了 **DEMO ON / DEMO OFF** 两个按钮（在 Breath 那排下面）
2. 点 **DEMO ON** → 网页 `demo: ON`，串口每 3 秒自动打印 `light mode: N (...)`
3. 串口敲 `demo off` → 最多 2 秒，网页那行变 `demo: OFF`，自动切模式停
4. 再点 **DEMO OFF** → 串口敲 `demo` 查询也回 `OFF`（网页改的，串口看见）
5. 按 RST 重启 → demo 不自动开（今天没存 NVS，符合预期）

第 3、4 步是核心：**串口和网页拨同一个开关，两边立刻同步**——因为都走 `setDemo()`。

## 踩坑预告

- `setDemo()` 里漏了 `lastDemoMs = millis()` → 开演示瞬间就切一次模式，像是"刚开就跳"
- 串口分支忘了删旧的两行 → 旧代码直接改 `demoMode`，绕开入口，网页能改但串口不生效（或反过来）
- 网页按钮的 `on=1` / `on=0` 和路由 `toInt() == 1` 必须对上，写反了按钮作用相反
- 网页点了没反应 → 浏览器 F12 看 Network 里 `/demo?on=1` 是不是 303 跳转，或者直接敲 `http://192.168.x.x/demo?on=1`

## 学到什么

学习setLedOn() / setThreshold()，造入口setDemo()

## 复现命令

```
cd D:\100-days-embedded\day43-web-control
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令：`demo on|off` / `demo` 查询 / `led on|off` / `rgb on|off|grad` / `rgb` / `irq`。

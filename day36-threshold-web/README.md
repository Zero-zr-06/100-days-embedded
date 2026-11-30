# Day 36 — 阈值统一入口 + 网页 ±1 按钮

## 目标

温度阈值 `threshold` 现在有两条修改路：串口 `th 40`、网页表单填数字。
两条路各自写了一遍「范围判断 + 改变量 + 存 NVS」——重复代码，改一处忘另一处就出错。

今天做两件事：

1. 把这套逻辑收成**一个函数** `setThreshold(v)`，串口和网页都调它（跟 Day 30 `applyRgbMode()`、Day 33 `setLedOn()` 一个套路）
2. 网页表单旁边加 `-1` / `+1` 两个按钮，点一下阈值变 1 度，不用手输数字

## 今天只写 3 行填空

### 填空 A（2 行）— 统一入口函数里

在 `setThreshold(float v)` 函数里找 `// Day 36 填空 A`：

1. 把形参 `v` 赋给全局变量 `threshold`
2. 存进 NVS：照 `setLedOn()` 里 `prefs.putBool("ledOn", on);` 的写法，
   动作 `put` + 类型 `Float`，key 用 `"th"`，存的值是 `threshold`

范围判断（20~80）和确认打印我都写好了，**你只填中间这两行**。

### 填空 B（1 行）— 网页路由调入口

在 `server.on("/set", ...)` 里找 `// Day 36 填空 B`：

调 `setThreshold()`，参数是 `server.arg("th").toFloat()`（网页表单和 ±1 按钮都走这里）。

## 我替你搭好的前提（别改）

- 版本标记 `Day 36: threshold one entry, web +/- buttons`
- `setThreshold(float v)` 函数外壳（范围判断 + 打印），填空 A 在里面
- 串口 `th` 命令已改成直接调 `setThreshold(v)`，删掉原来的重复逻辑
- 网页 `-1` / `+1` 两个按钮，请求 `/set?th=当前值±1`
- 开机读阈值、告警判断、OLED 显示都读同一个 `threshold`，不用动
- Day 29–35 全部功能保留（三路切模式、NVS、ledOn、演示、状态上屏）

## 编译

在 `D:\100-days-embedded\day36-threshold-web` 目录下：

```
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
```

卡超过两分钟先设环境变量：

```powershell
$env:PLATFORMIO_SETTING_CHECK_PLATFORMIO_INTERVAL="999999"
$env:PLATFORMIO_SETTING_ENABLE_TELEMETRY="No"
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
```

## 烧录 + 验收

先 `Ctrl+C` 退出串口监视器，再：

```
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
```

等 `Hash of data verified` + `[SUCCESS]`，**先开监视器、按 RST**，然后：

1. 版本标记 `Day 36: threshold one entry, web +/- buttons`
2. 串口敲 `show` → 记下当前阈值（比如 `th 38.0`）
3. 串口敲 `th 40` → `threshold -> 40.0 C (saved)` ← 串口那条路走入口
4. 浏览器打开开机打印的 `http://192.168.x.x`，看 Threshold 输入框变成 `40.0`
5. 点网页 **+1** → 串口 `threshold -> 41.0 C (saved)`，输入框变 `41.0` ← 网页那条路也走入口
6. 点 **-1** → 回到 `40.0`
7. `reboot` → 开机 `threshold restored: 40.0 C`，网页还是 40.0 ← 存盘生效，两条路都存住了

第 3、5、7 步是核心：串口和网页改的是同一个数，都存在 Flash 里。

## 踩坑预告

- `putFloat` 别写成 `putInt` 或 `putBool`——阈值是 `float`（带小数），类型写错编译过但读出来是乱数
- 填空 B 的参数是 `server.arg("th").toFloat()`，**别忘 `.toFloat()`**，网页传过来的是字符串
- 范围判断在入口函数里，所以串口 `th 90` 和网页 `+1` 到 80 以外，都会被挡掉并打印 `th out of range`——这是对的，防止阈值设成离谱的值
- ±1 按钮拼 URL 用的是 `String(threshold - 1, 1)`，第二个参数 `1` 表示保留 1 位小数；删了会变成 `40.00000` 一长串

## 学到什么

学习形参赋值，调用setThreshold(server.arg("th").toFloat());

## 复现命令

```
cd D:\100-days-embedded\day36-threshold-web
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令：`th 40` 改阈值 / `show` 看当前值 / `rgb` 查模式 / `led on/off` 控亮灭 / `demo on/off` 自动演示。

# Day 35 — 状态上屏（一张模式表，三处共用）

## 目标

前几天灯的模式、总开关、演示状态只能在串口看到，展台上放着得开电脑才查得到。
今天把这三样**搬到 OLED 系统页**，不看串口也能一眼看清当前状态。

顺便收拾一个老问题：模式名（BREATH/STATUS/GRAD）以前在网页、串口、开机打印里
各写了一遍三元判断。今天把它收成**一张全局表** `MODE_NAMES[3]`，
网页按钮、OLED、串口查询全读它——以后加第四种模式只改一个地方。

## 今天只写 3 行填空

### 填空 A（2 行）— OLED 系统页显示灯状态

在 `refreshOled()` 的 `else`（页 3/3 系统信息）里找 `// Day 35 填空 A`：

1. 模式名从全局表取：`MODE_NAMES[rgbMode]`，用 `oled.printf("light %s\n", ...)` 打出来
2. `ledOn` 和 `demoMode` 都是 bool，照上面 `idle %s` 那行的写法
   （`idleEnabled ? "ON" : "OFF"`）变成 ON/OFF 字符串，一行打两个

标签自己定，比如 `light %s\n` 和 `led %s demo %s\n`。
屏幕只有 8 行，我已经删掉了 RSSI/heap 两行腾位置（串口仍能查）。

### 填空 B（1 行）— 串口查询也读同一张表

在 `handleCmd()` 的 `line == "rgb"` 分支找 `// Day 35 填空 B`：
把下面那行三元判断

```cpp
rgbMode == 2 ? "GRAD" : (rgbMode == 1 ? "STATUS" : "BREATH"),
```

**整个替换**成 `MODE_NAMES[rgbMode],`（注意末尾逗号别丢）。

`applyRgbMode()` 里那处我已经替你换成读表了，你可以对比着看。

## 我替你搭好的前提（别改）

- 版本标记 `Day 35: status on OLED, one name table`
- 全局 `const char* MODE_NAMES[3] = {"BREATH", "STATUS", "GRAD"};`（从 `page()` 里挪出来）
- 网页 Day31 的按钮循环继续用这张表，功能不变
- `applyRgbMode()` 的开机打印改用 `MODE_NAMES[rgbMode]`
- OLED 系统页删掉 RSSI/heap 两行，腾出的位置和注释
- Day 29–34 全部功能保留（三路切模式、NVS、ledOn、自动演示）

## 编译

在 `D:\100-days-embedded\day35-status-screen` 目录下：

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

1. 版本标记 `Day 35: status on OLED, one name table`
2. **短按 BOOT 两下**翻到第 3 页 `== SYSTEM ==`（短按同时会切灯模式，这是 Day 29 的设计，正常）
   ——注意：**长按是回首页**，别长按
3. 屏幕上应出现两行灯状态，比如 `light STATUS` 和 `led ON demo OFF` ← 填空 A 的成果
4. 敲 `rgb grad` → 屏幕立刻变 `light GRAD`
5. 敲 `led off` → 屏幕变 `led OFF`，灯灭
6. 敲 `demo on` → 屏幕变 `demo ON`，灯每 3 秒自动轮模式，屏幕跟着变 ← 核心
7. 敲 `rgb` → 串口 `rgb mode: 2 (GRAD)` 跟屏幕一致 ← 填空 B 的成果（读同一张表）

第 3、7 步是核心：屏幕上看得见，且屏幕和串口说的是同一个名字。

## 踩坑预告

- 全局 `MODE_NAMES` 已经定义了，**别再写一遍** `const char* MODE_NAMES[3] = ...`
  ——同名局部变量会把全局的盖住，改一处忘了另一处，正是今天要修的毛病
- `MODE_NAMES[rgbMode]` 里的 `rgbMode` 必须是 0/1/2，不能是 3——取模循环保证了这点
- 串口那行替换完**末尾逗号要留**，这是 `printf` 的参数分隔符，删了编译不过
- `oled.printf` 的 `%s` 接字符串，`%d` 接整数，别用错（C 不会帮你检查，跑出来是乱码）
- 屏幕 8 行放不下更多内容，别再加行；想少显示就把不用的行删掉

## 学到什么

条件 ? 条件为真时拿出的值 : 条件为假时拿出的值，idleEnabled ? "ON" : "OFF" 就等于"如果 idleEnabled 为真取 ON，否则取 OFF"，一行写完

## 复现命令

```
cd D:\100-days-embedded\day35-status-screen
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令：`rgb on/grad/status` 切模式 / `rgb` 查询 / `led on/off` 控亮灭 / `demo on/off` 自动演示。

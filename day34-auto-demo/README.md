# Day 34 — 自动演示模式（非阻塞定时 + 取模 + 统一入口）

## 目标

前几天切灯模式都得手动：串口敲命令、按 BOOT、点网页。今天做一个**自动演示**：
敲 `demo on`，灯每 3 秒自己换一种模式（呼吸 → 状态灯 → 渐变 → 呼吸 ……），展台上放着就能看。

这是对三个老招的综合复习：

- **Day 20/21 的 `millis()` 非阻塞定时** —— 不用 `delay`，主循环不卡
- **Day 29 的取模循环** —— `(rgbMode + 1) % 3`
- **Day 30/33 的统一入口** —— 只改 `rgbMode`，调 `applyRgbMode()` 翻译成开关 + 存盘

## 今天只写 4 行填空

### 填空 A（2 行）— 串口开关演示

在 `handleCmd()` 里 `line == "demo on" || line == "demo off"` 分支的 `// Day 34 填空 A` 处：

1. `demoMode = line == "demo on";`（比较本身就是 bool，跟 Day 33 的 `setLedOn` 那个套路一样）
2. `lastDemoMs = millis();` —— 把计时基准归零，这样敲完 `demo on` **立刻**切第一次，
   不用等满 3 秒（这个「归零」的细节是今天的隐藏考点）

确认打印我写好了。另外 `demo`（不带参数）查询命令我也加好了。

### 填空 B（3~4 行）— 定时切换

在 `loop()` 里 `// Day 34 填空 B` 处，照 Day 21「空闲回首页」那个 `millis()` 写法：

```cpp
if (demoMode && millis() - lastDemoMs >= DEMO_MS) {
  // 更新计时基准
  // 切模式：取模循环 + 调统一入口
}
```

- 条件：`demoMode` 开着 **且** 距上次切换过了 `DEMO_MS`（3000ms）
- 里面：先 `lastDemoMs = millis();`，再 `rgbMode = (rgbMode + 1) % 3;` 和 `applyRgbMode();`

**关键**：这里跟 BOOT 短按切模式是**同一套**——只改 `rgbMode` 一个变量，
调 `applyRgbMode()` 翻译成三个开关。别自己去改 `breathing`/`rgbGradMode` 那些 bool。

## 我替你搭好的前提（别改）

- 版本标记 `Day 34: auto demo cycles light modes`
- 全局 `bool demoMode = false;`、`unsigned long lastDemoMs = 0;`、`const unsigned long DEMO_MS = 3000;`
- 串口 `demo`（查询）和 `demo on/off`（带填空 A 外壳 + 确认打印）
- `loop()` 里填空 B 的位置和注释
- Day 29–33 全部功能保留（BOOT/网页/串口切模式、ledOn 总开关、NVS 存模式与开关）

## 编译

在 `D:\100-days-embedded\day34-auto-demo` 目录下：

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

1. 版本标记 `Day 34: auto demo cycles light modes`
2. 敲 `demo` → `demo now: OFF (every 3000 ms)`
3. 敲 `demo on` → `demo -> ON`，**立刻**打印一次 `light mode: 1 (STATUS)`（填空 A 归零的功劳）
4. 什么都不做，等 3 秒 → 自动打印 `light mode: 2 (GRAD)`，再等 3 秒 → `light mode: 0 (BREATH)` ← 核心：不用按键，灯自己轮
5. 敲 `demo` 查询 → `demo now: ON`
6. 敲 `demo off` → `demo -> OFF`，灯停在当时的模式不再自动切
7. 灭灯状态下（先 `led off`）再 `demo on` → 串口照样打印模式，但灯不亮（Day 32 的 ledOn 没被破坏）

第 3、4 步是核心：开演示立刻切一次，之后每 3 秒自己轮。

## 踩坑预告

- **别用 `delay(3000)`** —— 那会让主循环卡死 3 秒，按键和串口命令全没反应（Day 20 的老坑）。
  用 `millis()` 差值判断，主循环照常飞转。
- 填空 B 里 `lastDemoMs = millis();` **不能漏** —— 漏了的话每轮循环条件都成立，灯会疯狂闪
- 填空 A 第 2 行归零不能漏 —— 漏了要等满 3 秒才开始第一次切换（功能也有，但体验差，验收第 3 步对不上）
- `DEMO_MS` 是 `const unsigned long`，别想去改它；想改演示速度改这个常量就行（比如 1000 就是 1 秒）
- 演示和 BOOT 手动切模式会「抢」——开着 demo 时你按 BOOT 也会切一下，这是正常的，两个入口都改同一个 `rgbMode`

## 学到什么

用 millis() 计时不用 delay，主循环不会卡住；开演示时把 lastDemoMs 归零才能立刻切第一次。

## 复现命令

```
cd D:\100-days-embedded\day34-auto-demo
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令：`demo on/off` 开关自动演示 / `demo` 查询 / `led on/off` 控亮灭 / `rgb` 查模式。

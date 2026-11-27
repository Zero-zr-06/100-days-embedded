# Day 33 — 灯总开关也掉电不丢（NVS 存 bool + 串口命令）

## 目标

昨天（Day 32）引入了 `ledOn` 总开关，把亮灭和模式拆开了。但它**没存 NVS**——
点网页 OFF 灭灯后一重启，灯又亮了。

今天把 `ledOn` 也存进 Flash，重启后保持上次状态。顺带加串口命令 `led on` / `led off`，
不用网页也能控灯。这是对 Day 24（存 bool）+ Day 30（统一入口存盘）+ Day 32（总开关）的小综合。

## 今天只写 3 行填空

### 填空 A（1 行）— 统一入口里存盘

在 `setLedOn()` 函数里 `// Day 33 填空 A` 处：

- 照 Day 24 的 `prefs.putBool("idleOn", idleEnabled);` 写
- 动作 `put` + 类型 `Bool`，key 用 `"ledOn"`，存的值就是**形参 `on`**

为什么放这里：我把网页 `/breath`、`/off` 和你今天要写的串口 `led` 命令**全部改成走 `setLedOn()`**，
在这一个函数里存一次，三条路全覆盖（跟 Day 30 的 `applyRgbMode()` 一个思路）。

### 填空 B（1 行）— 串口命令

在 `handleCmd()` 里 `line == "led on" || line == "led off"` 分支的 `// Day 33 填空 B` 处：

- 调 `setLedOn()`，参数是 `line == "led on"`（这个比较本身就是 true/false，直接传）
- `Serial.printf("led -> %s\n", ...)` 我写好了，你只填那 1 行

### 填空 C（1 行）— 开机读回

在 `setup()` 里 `// Day 33 填空 C` 处（在 Day 30 那段 `applyRgbMode()` 之后）：

- 照 `idleEnabled = prefs.getBool("idleOn", true);` 写
- 动作 `get` + 类型 `Bool`，key 用 `"ledOn"`，默认值 `true`（首次开机灯是亮的）
- 这里**直接给 `ledOn` 赋值**，别调 `setLedOn()`——开机没必要再写一遍 Flash

## 我替你搭好的前提（别改）

- 版本标记 `Day 33: led switch survives reboot`
- 新函数 `setLedOn(bool on)` 的外壳（里面留填空 A）
- 网页 `/breath`、`/off` 两处改成调用 `setLedOn()`（昨天你填的两行被我替换了，功能一样，多了存盘）
- 串口 `led` 命令的 `if` 分支和确认打印
- `setup()` 里填空 C 之后的 `Serial.printf("led switch: ...")`
- Day 29/30/31/32 全部功能保留

## 编译

在 `D:\100-days-embedded\day33-led-nvs` 目录下：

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

1. 版本标记 `Day 33: led switch survives reboot`，开机串口 `led switch: ON`，灯亮
2. 敲 `led off` → 串口 `led -> OFF`，灯灭
3. 敲 `reboot` → 开机串口 **`led switch: OFF`**，灯**还是灭的** ← 今天核心
4. 敲 `led on` → `led -> ON`，灯按当前模式亮
5. 网页点 OFF → 灯灭；`reboot` → 开机还是灭（网页那条路也存了）
6. 按 BOOT 短按 → 串口打印模式，但灭灯状态下灯不亮（Day 32 的成果没坏）

第 3 步是核心：灯总开关重启后保持。

## 踩坑预告

- 填空 A 存的是**形参 `on`**，不是全局 `ledOn`——两个值这时候一样，但写 `on` 更直接
- 填空 C 别调 `setLedOn()`：那会在开机时又写一遍 NVS，虽然不出错但没必要（我注释里标了）
- `putBool` / `getBool` 要配对，key 字符串 `"ledOn"` 三处一致（存、读、网页入口）
- `led on/off` 命令里别写成 `line == "led on" ? true : false`——多此一举，`line == "led on"` 本身就是 bool

## 学到什么

学会调用setLedOn() 函数

## 复现命令

```
cd D:\100-days-embedded\day33-led-nvs
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令：`led on/off` 控灯开关（存 NVS）/ `rgb on/grad/off` 切模式 / `rgb` 查询 / `reboot` 验证保持。

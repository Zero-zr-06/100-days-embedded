# Day 32 — 亮灭归亮灭，模式归模式（补掉昨天的坑）

## 目标

昨天（Day 31）留下一个坑：网页上的老按钮 `Breath OFF` / `OFF` 还是 Day 4–7 的老代码，
**直接写 `breathing = false`**，绕开了 `rgbMode`。后果：

1. 点网页 `OFF` → 灯灭
2. 按一下 BOOT → `applyRgbMode()` 把 `breathing` 设回 `true` → **灯又亮了**
3. 网页说关、按键说开，状态错乱

根因：**「亮不亮」和「什么模式」被挤在同一个变量 `breathing` 里**。今天把它们拆开：

- `ledOn`（bool）= 总开关，只管亮不亮
- `rgbMode`（0/1/2）= 模式编号，只管按什么花样亮

两个变量各管一件事，谁也不覆盖谁 —— 这就是「关注点分离」。

## 今天只写 3 行填空

### 填空 A（1 行）— 老按钮 Breath ON/OFF 改成只动总开关

在 `setup()` 里 `server.on("/breath", ...)` 中 `// Day 32 填空 A` 处：

- 照 Day 24 那个填空题的套路：把参数 `on` 转成 `int`，判断是不是 1，结果**直接赋给 `ledOn`**
- 一行搞定：`ledOn = <判断表达式>;`

### 填空 B（1 行）— OFF 按钮 = 关总开关

在 `server.on("/off", ...)` 里 `// Day 32 填空 B` 处：

- 一行：`ledOn = false;` —— 别再碰 `breathing`

### 填空 C（1 行）— 总开关把关：关了就灭灯

在 `loop()` 结尾 `if (ledOn) { ...模式链... } else { ... }` 的 `// Day 32 填空 C` 处：

- 一行：`neopixelWrite(RGB_PIN, 0, 0, 0);` —— 三个通道全 0 就是灭

整个模式链我已经包进 `if (ledOn)` 里了：开关一关，渐变/状态灯/告警/呼吸**一个分支都不跑**，
直接走 else 灭灯。所以 BOOT 再怎么切模式，灯也不会自己亮回来。

## 我替你搭好的前提（别改）

- 版本标记 `Day 32: ledOn switch separates on/off from mode`
- 全局 `bool ledOn = true;`（开机默认亮）
- `/breath` 和 `/off` 路由的外壳（`hasArg` 判断 + `sendHome()`）
- `loop()` 里把整条模式链包进 `if (ledOn) { ... } else { ... }` 的结构
- Day 29/30/31 全部功能保留（BOOT 切换、NVS 存模式、网页三按钮）

## 编译

在 `D:\100-days-embedded\day32-led-switch` 目录下：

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

等 `Hash of data verified` + `[SUCCESS]`，**先开监视器、按 RST**，然后按这个顺序验：

1. 版本标记 `Day 32: ledOn switch separates on/off from mode`，开机灯在呼吸
2. **点网页 `OFF` 按钮** → 灯灭
3. **按一下 BOOT 短按** → 串口照常打印 `light mode: 1 (STATUS)`，但**灯还是灭的** ← 今天核心！昨天这会重新亮
4. 点网页 `Breath ON` → 灯**按当前模式**亮（现在是 STATUS 就绿灯常亮，不是呼吸灯）
5. 点网页 `STATUS` / `GRAD` 按钮 → 灯按模式变
6. 串口 `rgb` 查询 → 模式编号跟网页一致（Day 31 的成果没坏）
7. `reboot` → 开机模式保持（Day 30 的 NVS 没坏）

**第 2、3 步是今天的验收核心**：关灯后切模式，灯**不**自己亮回来。

## 踩坑预告

- 填空 A 别写成 `ledOn = server.arg("on");` —— 那是 String，得 `.toInt()` 变数字再比
- 填空 A 也别再写 `breathing = ...` —— 那就没拆开，bug 还在
- 填空 C 的 `neopixelWrite` 第一参数必须是 `RGB_PIN`（GPIO48），别写成 0
- `ledOn` 今天**没有**存 NVS —— 重启后灯默认是亮的（合理：开机总开关默认开）。想存是明天的扩展，今天不做
- 告警快闪也在 `if (ledOn)` 里 —— 所以 OFF 状态下就算温度超阈值，灯也不会闪，这是刻意的（总开关最大）

## 学到什么

亮灭和模式要拆成两个变量：ledOn 只管亮不亮，rgbMode 只管什么花样。
以前挤在 breathing 一个变量里，关灯后按 BOOT 又把它设回 true，灯就自己亮回来了。

## 复现命令

```
cd D:\100-days-embedded\day32-led-switch
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令：`rgb` 查询 / `rgb on/grad/off` 切模式；网页 OFF / Breath ON 控亮灭；BOOT 短按切模式。

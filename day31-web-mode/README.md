# Day 31 — 网页也能切灯模式（三条路归一）

## 目标

到现在切灯模式有两条路：串口 `rgb on/grad/off`、BOOT 短按。昨天（Day 30）让两条路都走
`rgbMode` 这一个变量 + `applyRgbMode()` 这一个函数，还存进了 NVS。

今天加**第三条路**：网页上做三个按钮（BREATH / STATUS / GRAD），点一下就切模式。
关键是这三条路**都只改 `rgbMode`**，谁也不另起炉灶 —— 这就是「单一数据源」的完整闭环。

## 今天只写 4 行填空

### 填空 A（2 行）— 网页画按钮

在 `page()` 里 `// Day 31 填空 A` 处。我已经放好了：

```cpp
const char* MODE_NAMES[3] = {"BREATH", "STATUS", "GRAD"};
s += "<h3>Light Mode</h3>";
```

你照上面颜色按钮那行的写法补 2 行：

1. `for` 循环，变量 `i` 从 0 到 2
2. `s += "<a href='/mode?m=" + String(i) + "'>... 按钮 ...</a>";`
   按钮文字用 `MODE_NAMES[i]`，样式照抄颜色按钮那行（`font-size:18px;padding:12px 20px;margin:5px`）

点按钮 = 浏览器请求 `/mode?m=0`（或 1、2）。

### 填空 B（2 行）— 处理网页请求

在 `setup()` 里 `// Day 31 填空 B` 处，`server.on("/mode", ...)` 的 `if (server.hasArg("m"))` 里：

1. 读参数 `m` 转成 `int`，`% 3` 防越界，赋给 `rgbMode`
2. 调 `applyRgbMode()` —— 翻译成三个开关，而且**顺带把模式存进 NVS**（Day 30 的成果自动复用，今天不用再写存盘那行）

`if` 判断和 `sendHome()` 我都写好了，你只填中间 2 行。

**关键**：这里只改 `rgbMode` 一个变量，**不要**碰 `breathing` / `rgbGradMode` 那些 bool ——
一旦绕开 `applyRgbMode()`，网页说状态灯、串口以为在呼吸，就乱了。

## 我替你搭好的前提（别改）

- 版本标记 `Day 31: web buttons switch light mode`
- `page()` 里的 `MODE_NAMES[3]` 数组和 `<h3>Light Mode</h3>` 标题
- `server.on("/mode", ...)` 路由的外壳（`if hasArg` + `sendHome()`）
- Day 29 / Day 30 的全部功能原样保留

> 老按钮 `Breath ON/OFF`、`OFF`、`颜色` 是 Day 4–7 的遗留，仍然直接改 `breathing/colorIdx`，
> 不走 `rgbMode`。今天先不动它们（那是明天的活），**用新的模式按钮验收**。

## 编译

在 `D:\100-days-embedded\day31-web-mode` 目录下：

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

1. 版本标记 `Day 31: web buttons switch light mode`
2. 看开机串口打印的 `>>> open: http://192.168.x.x`，浏览器打开那个地址（WiFi 连着才有）
3. 网页出现 **Light Mode** 一组三个按钮：BREATH / STATUS / GRAD
4. 点 **STATUS** → 串口打印 `light mode: 1 (STATUS)`，灯变绿/黄 ← 网页这条路通了
5. 串口敲 `rgb` 查询 → 显示 `rgb mode: 1 (STATUS)` ← **和网页一致（单一数据源生效）**
6. 按一下 BOOT 短按 → `light mode: 2 (GRAD)`，串口 `rgb` 也是 2 ← 按键那条路没坏
7. 敲 `reboot` → 开机还是 `light mode: 2 (GRAD)` ← 昨天 NVS 的成果没被破坏

第 4/5/6 步三路一致，就是今天的验收核心。

## 踩坑预告

- `server.arg("m")` 拿到的是 **String**，要 `.toInt()` 变数字；忘了转就是拿字符串跟 int 比
- `% 3` 别漏：手滑点出 `m=9` 也不该让数组越界（跟 Day 29 BOOT 那个 `% 3` 一个道理）
- 填空 A 里 `s +=` 那行别忘了分号；HTML 里单引号包属性、外面用双引号包 C 字符串
- 编译报 `MODE_NAMES was not declared`：说明填空 A 写在了数组定义之前，往下挪

## 学到什么

学会参数类型转换，复习for循环

## 复现命令

```
cd D:\100-days-embedded\day31-web-mode
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令：`rgb` 查询 / `rgb on/grad/off` 切模式；或网页按钮、BOOT 短按；`reboot` 验证 NVS 保持。

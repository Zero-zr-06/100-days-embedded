# Day 41 — 彩虹模式 + 消灭魔法数字（一处定义，处处复用）

## 目标

连着四天啃中断，今天换个轻松的：**加第 4 种灯模式「彩虹」**，6 色常亮、每 1.5 秒换一色，展台上很好看。

顺手收一个老毛病：模式数量 `3` 在代码里写死了 **4 处**（网页按钮、网页参数、BOOT 切模式、演示切换）。今天把它收成 `MODE_COUNT` 一个常量——以后加第 5 种模式，只改 `MODE_NAMES` 那一行，这 4 处自动跟着变。

## 今天写 3 组填空（共 7 处小改）

### 填空 A（1 行）— 置彩虹开关

在 `applyRgbMode()` 里找 `// Day 41 填空 A`：

照上面 `rgbGradMode = (rgbMode == 2);` 的样子写，把模式 3 翻译成 `rainbowMode`。

### 填空 B（4 处小改）— 把写死的 3 换成 MODE_COUNT

找带 `Day 41 填空 B①~④` 标记的行，把那个 `3` 改成 `MODE_COUNT`：

| 标记 | 位置 | 原代码 |
|---|---|---|
| ① | `page()` 网页按钮 | `for(int i=0;i<3;i++)` |
| ② | `/mode` 路由 | `...toInt() % 3` |
| ③ | BOOT 短按切模式 | `(rgbMode + 1) % 3` |
| ④ | 演示自动切 | `(rgbMode + 1) % 3` |

⚠️ **别改 `oledPage = (oledPage + 1) % 3;`**——那个是 OLED 翻页用的，只有 3 页，跟灯模式无关。

改完这 4 处，BOOT 短按就能循环到模式 3（RAINBOW），网页也会自动冒出第 4 个按钮。**一处不改，彩虹就到不了**——这是今天的现象检验点。

### 填空 C（2 行）— 模式链加彩虹分支

在 `loop()` 灯输出那段找 `// Day 41 填空 C`，在状态灯和告警之间插入：

```cpp
} else if (rainbowMode) {
  showRainbow();
```

放在告警前面，这样彩虹模式时告警快闪不会打断它（想改优先级你说了算）。

## 我替你搭好的前提（别改）

- `MODE_NAMES[4]` 加了第 4 项 `"RAINBOW"`，`MODE_COUNT` 用 `sizeof` 自动算出来
- `showRainbow()` 函数：复用 `COLORS[6][3]` 表，每 1.5 秒换一色，常亮不呼吸
- 全局 `bool rainbowMode`
- 版本标记 `Day 41: rainbow mode + one MODE_COUNT for all loops`
- Day 29–40 全部功能不动（双击切灯、NVS、阈值都在）

## 编译

在 `D:\100-days-embedded\day41-rainbow-mode` 目录下：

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

1. 版本标记 `Day 41: rainbow mode + one MODE_COUNT for all loops`
2. 先看开机 `led switch:` 那行——如果是 **OFF**，先敲 `led on` 把灯打开（昨天双击可能把灯关了，NVS 记住了）
3. **连按 BOOT 三下**（模式 0→1→2→3）→ 第三下串口 `light mode: 3 (RAINBOW)`，灯**常亮每 1.5 秒换一个颜色**（红→绿→蓝→黄→青→紫循环）← 核心
4. OLED 系统页（短按两下翻过去）显示 `light RAINBOW`
5. 网页打开，Light Mode 区域出现 **4 个按钮**，点 RAINBOW 一样变色（证明①改了）

第 3、5 步是核心：**一种模式，按键和网页两条路都能到**。

> 注意：串口**没有** `rgb 3` / `rgb 0~3` 这种数字命令，只有 `rgb`（查询）、`rgb on`（状态灯）、`rgb off`（呼吸）、`rgb grad`（渐变）。彩虹只能用 BOOT 或网页进。

## 踩坑预告

- `sizeof(数组)/sizeof(元素)` 是 C 里算数组长度的固定套路——数组一旦传给函数就退化成指针、算不出来，但这里是全局数组，能用
- 填空 B 那 4 处**一处都不能漏**：漏了网页按钮那处，网页就只有 3 个按钮；漏了 BOOT 那处，按键永远到不了彩虹
- 填空 B② 那个 `% MODE_COUNT` 是防越界的：网页传 `m=4` 会被取模回 0，不会让 `MODE_NAMES[4]` 越界读内存
- `showRainbow()` 里 `colorIdx` 是共用的，切回呼吸灯时颜色接着上次走，不会突兀跳回红色

## 学到什么

学会改模式

## 复现命令

```
cd D:\100-days-embedded\day41-rainbow-mode
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令：`rgb` 查模式 / `rgb on|off|grad` 设模式 / `led on|off` 设灯开关 / `reboot` 重启。
（查灯开关当前状态看开机 `led switch:` 那行，或 OLED 系统页的 `led ON/OFF`。）

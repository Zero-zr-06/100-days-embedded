# Day 42 — 灯状态上网页：串口 / OLED / 网页三处统一

## 目标

这几天加了灯模式、总开关、演示开关，但它们只在**串口**和 **OLED** 能看到。网页 `/api` 里一个都没有——你双击把灯关了，网页完全不知道。

今天把这三个状态加进 API，网页每 2 秒自动刷新时显示出来。**一处状态，三处可见**。

网页其实早就会自动刷新了（Day 6/7 做的 `setInterval(upd,2000)`），今天只是往里加字段。

## 今天写 4 行填空

### 填空 A（3 行）— API 加三个字段

在 `handleApi()` 里找 `// Day 42 填空 A`，在 `breathing` 那行后面、`hist` 那行前面，照着加三行：

| 字段 | 类型 | 值 |
|---|---|---|
| `mode` | 字符串 | `MODE_NAMES[rgbMode]`（灯模式名，如 "RAINBOW"） |
| `led` | 数字 | `ledOn ? 1 : 0` |
| `demo` | 数字 | `demoMode ? 1 : 0` |

**关键区别**（照着现有两行看）：
- `color` 那行是字符串 → `"\"color\":\"" + String(...) + "\""` —— **值两侧要带引号**
- `breathing` 那行是数字 → `",\"breathing\":" + String(...)` —— **不带引号**

`mode` 是字符串（模式名），照 `color` 写；`led` / `demo` 是数字，照 `breathing` 写。

### 填空 B（1 行）— 网页显示这三个字段

在 `upd()` 函数里找 `// Day 42 填空 B`，在 `draw(j.hist);` 上面加一行 JS：

先取元素再写内容，照 `warn` 那行的写法：
```javascript
document.getElementById('lightStatus').innerHTML = 'light: ' + j.mode + ' | led: ' + (j.led ? 'ON' : 'OFF') + ' | demo: ' + (j.demo ? 'ON' : 'OFF');
```

**注意这是拼在 C++ 字符串里的 JS**——你写的这一行要用双引号包起来，跟上下两行的 `"draw(...)"` 一个格式：
```cpp
"document.getElementById('lightStatus').innerHTML='light: '+j.mode+' | led: '+(j.led?'ON':'OFF')+' | demo: '+(j.demo?'ON':'OFF');"
```
单引号是 JS 用的，最外层双引号是 C++ 字符串用的，别混。

## 我替你搭好的前提（别改）

- 版本标记 `Day 42: light status on web, three places in sync`
- 网页加了 `<div id='lightStatus'>` 那一行（灰色底、大字）
- `/api` 接口、自动刷新、温度曲线全是 Day 6/7 就有的，没动
- Day 29–41 全部功能不动

## 编译

在 `D:\100-days-embedded\day42-web-status` 目录下：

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

等 `Hash of data verified` + `[SUCCESS]`，**先开监视器、按 RST**，看到开机打印 `>>> open: http://192.168.x.x`，复制到浏览器打开：

1. 网页出现灰色底的 `light: ... | led: ... | demo: ...` 那一行 ← 填空 A/B 的成果
2. 串口敲 `led off` → 最多等 2 秒，网页那行变成 `led: OFF` ← 核心：串口改的，网页看见了
3. 点网页 **RAINBOW** 按钮 → 串口 `light mode: 3 (RAINBOW)`，网页那行变 `light: RAINBOW` ← 网页改的，串口看见
4. 敲 `demo on` → 网页 `demo: ON`
5. 按 BOOT 切模式 / 双击切灯 → 网页 2 秒内跟着变

**前提：WiFi 得连上**（有 `>>> open:` 那行）。连不上就没网页，先解决 WiFi（2.4GHz 频段）。

第 2、3 步是核心：**串口和网页改同一个状态，两边都看得见**。

## 踩坑预告

- JSON 里字符串要带引号、数字不带——写反了网页 `r.json()` 会解析失败，`catch(e){}` 把错吞了，那行就一直 `loading...`
- 填空 B 最外层是 C++ 双引号，里面是 JS 单引号。写成双引号套双引号会把 C++ 字符串截断、编译报错
- 故障排查：网页那行一直 `loading...` → 按 F12 看 Console，或浏览器直接打开 `http://192.168.x.x/api` 看返回的 JSON 对不对
- 2 秒刷新是 `setInterval(upd,2000)` 控制的，改数字能调刷新快慢

## 学到什么

<!-- 这里自己写一句：今天真正弄明白的那件事，用大白话 -->

## 复现命令

```
cd D:\100-days-embedded\day42-web-status
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令：`led on|off` / `rgb on|off|grad` / `demo on|off` / `rgb` 查模式 / `irq` 查按键计数。

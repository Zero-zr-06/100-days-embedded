# Day 44 — 点按钮不跳页：fetch 无刷新控制

## 目标

Day43 网页能控 demo 了，但有个体验问题：点按钮走的是 `<a href='/demo?on=1'>`，服务端 `sendHome()` 回一个 303 跳转，**整页重新加载**——网页闪一下、滚动位置归零、状态等最多 2 秒才刷新。

今天把按钮改成 **fetch 无刷新**：点按钮只发一个 HTTP 请求，页面纹丝不动，请求回来立刻调 `upd()` 刷新状态行。这就是前端常说的 AJAX，核心就一个 `fetch()`。

> 服务端路由一个字不用改——`/demo`、`/mode` 照旧返回 303，fetch 会自己处理跳转响应，我们只关心"请求发出去了"。

## 今天写 5 行填空

### 填空 A（1 行）— JS 函数 `ctl()`

`page()` 里的 `<script>` 拼接处，`async function upd()` 上面。写一行 JS 函数：

```javascript
async function ctl(u){await fetch(u);upd();}
```

意思是：参数 `u` 是要请求的 URL，先 `await fetch(u)` 发请求等它回来，再 `upd()` 立刻更新页面。因为是拼在 C++ 字符串里的，照上下文每行都带双引号包起来。

### 填空 B（2 行）— DEMO 按钮改成 onclick

原来两行 `<a href='/demo?on=1'><button>...</button></a>` 换成两行 `<button onclick="ctl('/demo?on=1')">DEMO ON</button>` 这种形状。`on=0` 那个是 DEMO OFF。

### 填空 C（2 行）— 模式按钮也改

`Light Mode` 那个 `for` 循环里，原来两行（`<a href>` 开 + `<button>` 关）换成一行带 `onclick="ctl('/mode?m=...')"` 的按钮。URL 里的编号用 `String(i)` 拼进去，别写死。按钮文字还是 `MODE_NAMES[i]`。

## 我替你搭好的前提（别改）

- 版本标记 `Day 44: fetch control, no page reload`
- `sendHome()` / 所有服务端路由（`/demo`、`/mode`、`/breath`、`/off`、`/set`、`/color`）一个字没动
- `upd()` 函数、状态显示、API 字段全是 Day42/43 的成果，原样保留
- 空着填空也能编译——只是按钮没了，页面也没新函数

## 编译

在 `D:\100-days-embedded\day44-fetch-control` 目录下：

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

等 `Hash of data verified` + `[SUCCESS]`，开监视器、按 RST，打开 `>>> open:` 后面的 IP：

1. 页面有 **DEMO ON/OFF** 和四个模式按钮（BREATH / STATUS / GRAD / RAINBOW）
2. 点 **DEMO ON** → **页面不跳、不闪**（关键！地址栏不变、没有白屏重载），`demo: ON` 那行立刻变（不用等 2 秒）
3. 点 **RAINBOW** → 页面同样不跳，`light: RAINBOW` 立刻变，串口打印 `light mode: 3 (RAINBOW)`
4. F12 打开开发者工具 → Network 面板，点按钮能看到一条 `/demo?on=1` 或 `/mode?m=3` 的请求，状态码 303，但页面没导航

第 2、4 步是核心：**按钮只发请求，页面不重载**。

## 踩坑预告

- 按钮写成 `<a href>` 还留着 → 点了必跳页，白改
- `ctl()` 里忘了 `upd()` → 请求发出去了、状态没变，要等 2 秒自动刷新才看见
- JS 函数拼在 C++ 字符串里，每行都要用双引号包；`onclick="ctl('/demo?on=1')"` 外面是 C++ 双引号，里面是 JS 单引号，别混
- 模式按钮 `String(i)` 漏了 → 四个按钮全请求同一个模式
- 点了没反应 → F12 Console 看有没有 `ctl is not defined`（填空 A 没写或写错位置）

## 学到什么

学习JS 函数 ctl(u)

## 复现命令

```
cd D:\100-days-embedded\day44-fetch-control
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令（验证服务端照旧工作）：`demo on|off` / `rgb` / `led on|off` / `irq`。

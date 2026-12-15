# Day 51：日志导出 CSV，把数据下载到电脑

## 今天解决什么问题

日志现在能记、能存、能重启还在，但**数据困在板子里**——只能在串口敲 `log` 或网页看最近一条。
今天加一个下载按钮，点一下把 8 条告警日志导成 CSV 文件，浏览器存到电脑，Excel 直接打开分析。

这是"数据真正可用"的一步：嵌入式设备采的数据，得能拿出来才算数。

## 新东西：HTTP 下载响应头

网页默认是在浏览器里**显示**内容。要让它**下载成文件**，得给响应加一个头：

```
server.sendHeader("Content-Disposition", "attachment; filename=alog.csv");
```

`attachment` 告诉浏览器"这是附件，存成文件"，`filename=alog.csv` 是默认文件名。
然后照常 `server.send(200, "text/csv", csv)`，`text/csv` 是 CSV 文件的类型。

## CSV 是什么

逗号分隔值，纯文本，每行一条记录：

```
time,temp,state
2026-12-15 21:30:05,28.4,ON
2026-12-15 21:31:07,28.3,OFF
```

第一行是表头，后面每行三个字段用逗号隔开。Excel、WPS、记事本都能开。

## 填空（都在 src/main.cpp，搜 "Day 51" 定位）

**填空 A（1 行）** — `page()` 里 log 显示行下面：
- 加一个 `<a href='/log.csv'><button>...</button></a>`，照 Threshold 表单那种标签写法
- 按钮文字随便，比如"下载日志 CSV"

**填空 B（核心，5 行）** — `handleLogCsv()` 里：
- 环形遍历日志（跟串口 `log` 命令一模一样：`start` / `for` / `k`）
- 每条拼成 `时间,温度,状态\n` 加到 `csv` 字符串
- 表头 `csv = "time,temp,state\n";` 我写好了

**填空 C（1 行）** — `handleLogCsv()` 开头：
- `sendHeader("Content-Disposition", "attachment; filename=alog.csv")`
- 提示里有完整写法，照抄

**填空 D（1 行）** — `setup()` 的路由区，`/api` 那行下面：
- `server.on("/log.csv", handleLogCsv);` 照 `/api` 那行写

`server.send(200, "text/csv", csv);` 我写好了，不用填。

## 编译 & 烧录

```
platformio run -t upload
```
（先关串口监视器）

## 验收

1. 先造至少一条告警：`show` → `th 28`（设比当前温度低）→ 等 2 秒 `ALERT ON`
2. 浏览器打开板子 IP，点 **下载日志 CSV** 按钮
3. 浏览器下载一个 `alog.csv` 文件（有的浏览器问"是否下载"，选是）
4. 用记事本或 Excel 打开，看到表头 + 那条告警记录：

```
time,temp,state
2026-12-15 21:30:05,28.4,ON
```

**能下载到电脑、Excel 能打开、内容对得上——今天就成了。**

## 踩坑提醒

- **下载没反应**：先确认已经按 RST 重启过、板子 IP 没变；点按钮后看浏览器有没有下载提示
- **下载下来是网页不是 CSV**：填空 C 的 `sendHeader` 没写对，浏览器会当网页显示，检查 `Content-Disposition` 拼对没
- **CSV 乱码**：`text/csv` 没带 charset，中文时间不会乱（时间都是数字），但如果以后加中文列要注意编码
- **空日志**：一条告警都没造过，`alog.csv` 只有表头一行——正常，先去造一条告警
- key、环形遍历那些跟 Day49/50 一样，不用重新记

## 学到什么

把数据输出变成文件

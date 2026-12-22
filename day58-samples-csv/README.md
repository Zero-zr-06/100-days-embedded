# Day 58 —— 采样数据导出 CSV

## 今天做什么

前六天把数据攒起来了（Day56 采样、Day57 时间戳），但只能在串口看。今天给数据一个真正的出口：**网页上点一个按钮，把攒的样本下载成 CSV 文件**，Excel 直接能开。

这是"采集 → 存储 → 导出"整条链的最后一块。Day51 做过告警日志的 CSV 下载，今天把同样的机制接到采样数据上。

## 今天学的三个东西

1. **CSV 就是逗号分隔的纯文本**，每行一条记录。`time,temp\n` 是表头，后面每行 `2026-12-21 20:06:58,28.3`。
2. **下载靠 HTTP 头**：`Content-Disposition: attachment; filename=...` 告诉浏览器"这是要存成文件，不是显示在页面上"。
3. **采样数组比日志简单**：日志是环形缓冲（要算起点），采样是从 `samples[0]` 到 `samples[sampleCount-1]` 顺序存，直接 for 到 sampleCount 就行。

## 填空（3 处，搜 `Day 58` 定位）

- **填空 A**（1 行）：注册 `/samples.csv` 路由，指向 `handleSamplesCsv`。
- **填空 B**（3 行）：for 循环把 `sampleTimes[i]` + `samples[i]` 拼成 CSV 行。
- **填空 C**（1 行）：`server.sendHeader(...)` 设下载文件名 samples.csv。

网页下载按钮、CSV 表头、`server.send` 都写好了，不用你填。

## 怎么验收

1. 烧完按 RST → 敲 `ver` 看到 `Day 58 - samples csv`。
2. 敲 `auto on` 攒几个样本（或敲 `samples` 确认有数据）。
3. 浏览器打开板子 IP → 点「下载采样 CSV」按钮 → 浏览器下载 `samples.csv`。
4. 用记事本/Excel 打开 → 第一行 `time,temp`，后面每行是「时间,温度」，跟串口 samples 看到的一一对应。

## 学到什么

（自己写一句大白话：CSV 下载跟网页显示数据有啥不一样？为什么采样 CSV 比日志 CSV 简单？）
csv下载比网页更清楚的看数据，日志的更冗余
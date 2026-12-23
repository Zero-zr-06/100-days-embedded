# Day 59：NVS 持久化采样数据

## 今天干什么

Day 58 的样本攒在 RTC 内存里，深睡不丢，但**按一下 RST 硬复位就全清零**。真实设备不可能永远不重启——固件升级、电池耗尽、人为按复位，数据都得留着。

今天把 Day 50 学过的 `putBytes` / `getBytes` 接到采样数组上，存进 NVS（Flash）：

- `setup()` 开头先 `prefs.begin("cfg", false)`，确保读回和保存时 NVS 已打开
- 唤醒原因判断之后、采样之前，先从 NVS 读回上次的样本（填空 B）
- 采样、可能触发 BATCH UPLOAD 清零之后，统一调一次 `saveSamples()` 落盘（填空 C）
- `saveSamples()` 里用 `putBytes` 把温度数组、时间数组整块写进 Flash，再用 `putInt` 存计数（填空 A）

## 三处填空（搜 `Day 59` 定位）

- **填空 A**（3 行）：`saveSamples()` 函数体，三个 `put`，key 分别是 `"samples"`、`"sampleTimes"`、`"sampleCount"`
- **填空 B**（3 行）：`setup()` 里采样之前，对应的两个 `getBytes` + 一个 `getInt`
- **填空 C**（1 行）：上报段之后调用 `saveSamples();`

`samples` 查询（提示改成 RTC+NVS）、`clear` 清空命令、`prefs.begin` 提前都已写好，不用填。

## 验收

1. 烧完按 RST → 敲 `ver` 看到 `Day 59 - nvs samples`，`samples` 显示 `0/5`
2. 敲 `auto on`，攒 2~3 条后敲 `auto off`（或醒着时直接按 RST）
3. **按 RST** → 开机打印 `samples restored from NVS: 2` 或 `3` → 敲 `samples`，之前的时间+温度一条不少（对比 Day 58 回 0/5）
4. 继续攒到 5 条 → `BATCH UPLOAD` → 清零 → 再按 RST → 仍是 `0/5`（清零也落盘了）
5. 想手动清空随时敲 `clear`

## 学到什么

（自己写一句大白话：RTC 内存和 NVS 到底该用哪个？为什么 `saveSamples()` 只要放在一处调用就够？）
RTC，saveSamples() 封装了全部存盘动作
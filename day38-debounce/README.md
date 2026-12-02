# Day 38 — 按键消抖（debounce）

## 目标

昨天 Day 37 用中断数 BOOT 按键，你大概率看到过：**按一下，`irq` 却加了 2~3 次**。
这不是 bug，是机械按键的物理特性——按下那一瞬间金属弹片会**抖动**，电平快速
跳变好几下，每跳一下都触发一次中断。

今天做**消抖**：两次中断间隔小于 50ms 的，认定是同一次按键的抖动，忽略掉。
串口 `irq` 同时显示两个计数，对比看抖动被滤掉：

- `raw` = 原始中断次数（抖动全算进去，昨天的 irqCount）
- `debounced` = 消抖后的真实按键次数（今天的 debouncedCount）

## 今天只写 4 行填空

### 填空 A（3 行）— ISR 里的消抖判断

在 `onBootPress()` 中断服务函数里找 `// Day 38 填空 A`：

照 Day 34 自动演示那个 `millis()` 写法：

```cpp
if (now - lastIrqMs >= DEBOUNCE_MS) {
  debouncedCount++;
  lastIrqMs = now;
}
```

- `now - lastIrqMs >= 50ms` → 距上次有效按键够久了，这次是真按键
- `debouncedCount++` → 真实次数 +1
- `lastIrqMs = now` → **更新基准，不能漏**（漏了就永远只认第一次）

### 填空 B（1 行）— 串口同时打印两个计数

在 `handleCmd()` 的 `line == "irq"` 分支找 `// Day 38 填空 B`：

用 `Serial.printf` 一行打两个 `%d`，按顺序传 `irqCount`（raw）和
`debouncedCount`（消抖后）。标签自己定，比如：

```cpp
Serial.printf("irq raw: %d | debounced: %d\n", irqCount, debouncedCount);
```

## 我替你搭好的前提（别改）

- 版本标记 `Day 38: debounce filters BOOT jitter`
- 全局 `debouncedCount` / `lastIrqMs` / `DEBOUNCE_MS = 50`，`irqCount` 保留为 raw
- ISR 里 `irqCount++` 和 `now = millis();` 已经有了，填空 A 接在后面
- 串口 `irqclr` 已改成三个变量都清零
- Day 37 的中断挂接、Day 29–36 全部功能不动

## 编译

在 `D:\100-days-embedded\day38-debounce` 目录下：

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

1. 版本标记 `Day 38: debounce filters BOOT jitter`
2. 敲 `irqclr` 清零，再 `irq` → 两个都是 0
3. **按一下 BOOT**，敲 `irq` → 看两个数：
   - raw 可能是 2~3（抖动被记下来了）
   - debounced 应该是 **1**（抖动被滤掉）← 今天核心
4. 再按两下 → `irq` → debounced 加 2，raw 加得更多
5. 快速连按 vs 慢速按：慢按（每次间隔 > 50ms）时 raw 和 debounced 接近；
   快速抖动时两者差距大——这就是消抖在起作用

第 3 步是核心：**debounced 严格按你按的次数涨，raw 虚高**。

## 踩坑预告

- `lastIrqMs = now;` **不能漏**——漏了 debouncedCount 永远只加 1 次
  （基准不更新，后面所有触发都被当成"间隔太短"）
- 判断用 `>=`（大于等于），别写成 `=`（那是赋值）
- 这是**软件消抖**，另一种做法是硬件消抖（并个小电容），成本高一毛钱但不用写代码
- 50ms 是经验值，太小滤不干净、太大漏掉快速连按；想调改 `DEBOUNCE_MS` 常量
- 中断里 `millis()` 在这里够用，但严格说法是 ISR 里该用 `xTaskGetTickCountFromISR()`
  ——今天先不展开，记住"中断里越短越好"这个原则就行

## 学到什么

按键抖动就是按一下电平跳好几下，用「距上次有效按键超过 50ms 才算数」就能滤掉；这个 if (now - last >= 间隔) 跟 Day21 空闲回首页、Day34 自动演示是同一个套路。

## 复现命令

```
cd D:\100-days-embedded\day38-debounce
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令：`irq` 查两个计数 / `irqclr` 清零 / `show` 看状态。

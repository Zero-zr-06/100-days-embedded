# Day 37 — 硬件中断（BOOT 按键计数）

## 目标

前面所有按键都是**轮询**：主循环一遍遍 `digitalRead(0)` 问"按了没"。
今天换成**中断**：给 BOOT 键（GPIO0）挂一个中断服务函数，按下的那一瞬间硬件
**主动喊你**，不用主循环傻等。串口敲 `irq` 就能看到按了几次。

这是嵌入式最核心的概念之一，以后学 RTOS、外部传感器触发都靠它。

## 今天只写 2 行填空

### 填空 A（1 行）— 挂中断

在 `setup()` 里 `pinMode(0, INPUT_PULLUP);` 后面找 `// Day 37 填空 A`：

```cpp
attachInterrupt(digitalPinToInterrupt(0), 中断函数名, FALLING);
```

- 第一个参数：GPIO0 转成中断号（`digitalPinToInterrupt(0)`）
- 第二个参数：中断服务函数名 `onBootPress`（不带括号、不带参数）
- 第三个参数：`FALLING`（下降沿 = 电平从高变低 = 按键按下的瞬间）

### 填空 B（1 行）— 串口查询打印计数

在 `handleCmd()` 里 `line == "irq"` 分支找 `// Day 37 填空 B`：

用 `Serial.printf` 加 `%d` 打印 `irqCount`（volatile int 用 %d 就行）。
标签自己定，比如 `irq count: %d\n`。

## 我替你搭好的前提（别改）

- 版本标记 `Day 37: BOOT press counted by interrupt`
- 全局 `volatile int irqCount = 0;` 和中断服务函数 `onBootPress()`（里面 `irqCount++`）
- 串口 `irq` 查询的外壳 + `irqclr` 清零命令
- 原来的轮询按键逻辑（翻页 + 切模式）**保留不动**——今天中断和轮询并存，
  按一次 BOOT 会同时被中断计数和轮询处理，这是正常的

## 编译

在 `D:\100-days-embedded\day37-interrupt` 目录下：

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

1. 版本标记 `Day 37: BOOT press counted by interrupt`
2. 敲 `irq` → `irq count: 0`（还没按过）
3. **按一下 BOOT**（短按就行）→ 再敲 `irq` → 计数加了
4. 再按两下 → `irq` → 计数又加 2 ← 核心：中断在数
5. 敲 `irqclr` → `irq counter cleared`，再 `irq` → 回到 0
6. 顺带看：按 BOOT 时 OLED 照样翻页、灯模式照样切（Day 29 的轮询逻辑没被破坏）

第 3、4 步是核心：不用主循环问，硬件自己记下了你按了几次。

## 踩坑预告

- **按键抖动**：机械按键按下那一瞬间电平会抖几下，中断可能一次按下数出 2~3 次。
  你如果看到"按一下加了 2"，不是 bug，是抖动——这是中断的经典问题，
  明天我们专门做消抖。**今天先观察，接受它**。
- `attachInterrupt` 第二个参数写 `onBootPress`（函数名），**不要写 `onBootPress()`**（带括号就变成调用了）
- `volatile` 不能省：中断里改的变量不加它，主循环可能永远读到旧值
- 中断函数里**只加 1**，别在里面 `Serial.printf` 或 `delay`——中断要越快越好，
  打印会卡死主循环（这是中断第二大坑）
- 中断和轮询并存是今天的特殊安排：BOOT 一次按下会既被中断计数、又被轮询翻页。
  明天学消抖时再决定要不要让它们分工

## 学到什么

学习GPIO0 转中断号 / 中断函数名（不带括号）/ 下降沿

## 复现命令

```
cd D:\100-days-embedded\day37-interrupt
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令：`irq` 查中断次数 / `irqclr` 清零 / `show` 看状态 / `th 40` 改阈值。

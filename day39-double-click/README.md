# Day 39 — 双击检测（同一个时间骨架，换个阈值）

## 目标

昨天做了消抖：50ms 内的多次中断算一次按键。
今天在它基础上再进一步——**双击检测**：两次有效按键间隔小于 300ms，就算一次双击。

关键点：这跟昨天用的是**同一套 `now - last` 骨架**，只是：

| 天数 | 阈值 | 含义 |
|---|---|---|
| Day 38 消抖 | 50ms | 太近 → 同一次按键的抖动，忽略 |
| Day 39 双击 | 300ms | 太近 → 两次按键算一次双击 |
| Day 34 演示 | 3000ms | 到了 → 自动切一次模式 |
| Day 21 空闲 | 5000ms | 到了 → 回首页 |

**同一个骨架，阈值不同、含义完全不同**——认出这个模式比记住代码重要。

## 今天只写 4 行填空

### 填空 A（3 行）— ISR 里加双击判断

在 `onBootPress()` 里找 `// Day 39 填空 A`，位置在 Day 38 消抖那个 `if` 内部
（`debouncedCount++;` 后面）。

照这个骨架写：

```cpp
if (now - lastPressMs < DOUBLE_MS) {
  doubleCount++;
}
lastPressMs = now;
```

- 只有**通过 50ms 消抖的真按键**才会走到这里（抖动的那些被挡在外面了）
- `lastPressMs` 每次真按键都更新；第二次按得太快（< 300ms）就算双击
- 首次按键时 `lastPressMs` 是 0，`now` 是开机后的毫秒数，差值远大于 300，不会误判

### 填空 B（1 行）— 串口打印三个计数

在 `handleCmd()` 的 `line == "irq"` 分支找 `// Day 39 填空 B`：

用 `Serial.printf` 一行打三个 `%d`，按顺序传 `irqCount` / `debouncedCount` / `doubleCount`。

## 我替你搭好的前提（别改）

- 版本标记 `Day 39: double-click detection`
- 全局 `doubleCount` / `lastPressMs` / `DOUBLE_MS = 300`
- Day 38 的 50ms 消抖逻辑原样保留（填空 A 加在它里面）
- 串口 `irqclr` 已改成五个变量都清零
- Day 29–38 全部功能不动

## 编译

在 `D:\100-days-embedded\day39-double-click` 目录下：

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

1. 版本标记 `Day 39: double-click detection`
2. 敲 `irqclr` 清零，再 `irq` → 三个都是 0
3. **慢按两下**（每下间隔 1 秒以上）→ `irq` → debounced 是 2，**dbl 是 0**
4. `irqclr` 清零 → **快速按两下**（半秒内连按）→ `irq` → **dbl 是 1** ← 今天核心
5. 再快速连按两下 → dbl 变 2
6. 慢按一下（> 300ms 后再按）→ dbl 不增加

第 3、4 步对比是核心：**慢按不算双击，快按才算**。

## 踩坑预告

- 填空 A 必须放在**消抖的 if 内部**——放外面的话抖动也会被算成双击，昨天白做了
- `lastPressMs = now;` **不能漏**（老规矩，基准不更新就永远只认第一次）
- 300ms 是经验值：太短手速跟不上，太长会把慢按也当双击。想调改 `DOUBLE_MS`
- 今天是"检测到了双击 + 计数"，**还没绑定任何动作**（比如双击回首页）。
  这是故意的——先把检测做对，明天再把双击接到某个功能上
- 中断里仍然只做加减和赋值，没有 `Serial.printf`——打印留给串口命令查询

## 学到什么

学会输出三个计数

## 复现命令

```
cd D:\100-days-embedded\day39-double-click
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令：`irq` 查三个计数 / `irqclr` 清零 / `show` 看状态。

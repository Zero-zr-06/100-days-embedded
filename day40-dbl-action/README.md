# Day 40 — 双击绑定动作：中断只置标志，慢活交回主循环

## 目标

昨天双击只做了"检测 + 计数"，串口 `irq` 能看到 dbl 涨，但双击本身啥也不干。
今天把它**绑到实际功能**：**双击 BOOT → 切换灯总开关**（亮 → 灭，灭 → 亮）。

真正的新知识点不是"切灯"，而是**中断和主循环怎么分工**：

- `setLedOn()` 里有 `prefs.putBool()` 写 Flash，还有一堆状态切换——这是**慢操作**
- 中断服务函数（ISR）必须**极快**，里面绝不能写 Flash、不能 `Serial.printf`、不能 `delay`
- 正确做法：**ISR 里只置一个 `bool` 标志位**，主循环 `loop()` 发现标志后再去干慢活

这是嵌入式的通用套路：中断负责"记下有事发生"，主循环负责"处理这件事"。

## 今天的 4 行填空

### 填空 A（1 行）— ISR 里置标志

在 `onBootPress()` 里找 `// Day 40 填空 A`，位置在双击判断那个 `if` 内部
（`doubleCount++;` 后面）。

就一行：把 `doublePending` 这个标志置成 `true`。

```cpp
if (now - lastPressMs < DOUBLE_MS) {
  doubleCount++;
  ______;   // ← 填空 A：置标志
}
```

⚠️ 这里**绝对不能**调 `setLedOn()`——它里面有写 Flash。中断里只能做最快的赋值。

### 填空 B（3 行）— 主循环处理标志

在 `loop()` 里找 `// Day 40 填空 B`（在 `lastBtn = btn;` 上方）：

照注释里的三步写：

```cpp
if (doublePending) {
  doublePending = false;   // 先清标志，否则每一轮都会切一次
  setLedOn(!ledOn);        // 取反：亮→灭，灭→亮
}
```

- `doublePending = false;` **必须最先做**——不清的话标志一直是 true，灯会疯狂闪
- `!ledOn` 是取反：当前亮就变灭，当前灭就变亮
- 走 `setLedOn()` 统一入口（Day 33 的成果），切灯的同时**自动存 NVS**，重启也保持

## 我替你搭好的前提（别改）

- 版本标记 `Day 40: double-click toggles LED (flag from ISR)`
- 全局 `volatile bool doublePending = false;`
- Day 39 双击检测原样保留（填空 A 加在双击 if 里面）
- `setLedOn()` 是 Day 33 的统一入口，里面已经存了 NVS
- Day 29–39 全部功能不动

## 编译

在 `D:\100-days-embedded\day40-dbl-action` 目录下：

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

1. 版本标记 `Day 40: double-click toggles LED (flag from ISR)`
2. 开机灯是亮的（或上次存的状态），敲 `led` 看当前 `led switch: ON/OFF`
3. **快速按两下** BOOT（半秒内）→ 灯**亮变灭**（或灭变亮）← 今天核心
4. 敲 `irq` → `dbl` 涨了，说明双击被检测到
5. 再快速按两下 → 灯又切回原来的亮灭状态
6. 敲 `reboot` → 开机灯保持刚才双击后的状态 ← Day 33 的 NVS 存盘生效

**一个要说清的现象**：双击 = 两次短按，每次短按都会翻页 + 切灯模式（Day 29 的设定）。
所以双击切灯开关的同时，OLED 会翻两页、灯模式也会切两次。这是正常的，不是 bug。

## 踩坑预告

- 填空 A 别手滑调 `setLedOn()`——中断里写 Flash 会死机，这是今天最核心的规矩
- 填空 B 里 `doublePending = false;` 不能漏、不能放最后——不清标志灯会疯狂闪
- `volatile bool` 别写成普通 `bool`——中断里改的标志，主循环读，必须加 `volatile` 防编译器优化
- 双击阈值还是 300ms：手速跟不上就按快一点，或改 `DOUBLE_MS`

## 学到什么

中断里只能干最快的活（置个标志），写 Flash 这种慢操作得交回主循环做，不然会卡死。

## 复现命令

```
cd D:\100-days-embedded\day40-dbl-action
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" device monitor --echo
```

串口命令：`irq` 查三个计数 / `irqclr` 清零 / `led` 查灯开关 / `reboot` 重启。

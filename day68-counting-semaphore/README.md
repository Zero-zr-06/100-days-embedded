# Day 68：FreeRTOS 计数信号量 —— 快速连按也不丢

## 今天干什么

Day 66 的二值信号量只有 0 / 1 两种状态，相当于**门铃**：连按两次而任务还没来得及处理，两次会被合并成一次，只响一下。

今天换成**计数信号量（Counting Semaphore）**，相当于**带次数的取号机**：中断每按一次就 `Give` 一次、计数 +1；任务每 `Take` 一次、计数 -1。挂了 5 次号，任务就会慢慢取 5 次，一次都不丢。

```
BOOT 连按 5 次 → onBtn() 中断 GiveFromISR ×5 → 计数=5 → keyTask 逐个 Take ×5（每 400ms 消费一次）
```

任务被故意加上 400ms 延时，让「中断跑得快、任务消费得慢」的差距拉大，这样计数信号量的攒数效果一眼就能看见。

## 三处填空（搜 `Day 68` 定位）

- **填空 A**（1 行）：`setup()` 里 `keySem = xSemaphoreCreateCounting(8, 0);` —— 最多攒 8 次，初始 0，**必须在 `attachInterrupt` 之前**
- **填空 B**（1 行）：`onBtn()` 里 `xSemaphoreGiveFromISR(keySem, NULL);` —— 中断里给计数 +1，必须用 `FromISR` 结尾的版本
- **填空 C**（1 行）：`keyTask()` 里 `xSemaphoreTake(keySem, portMAX_DELAY);` —— 取走一个计数，没攒到就阻塞睡着等

⚠️ 三个关键点：
1. 计数信号量是「有上限的计数器」：满 8 次之后再 `Give` 不会增加（上限由第 1 个参数决定），所以别把上限设太小
2. 中断里 50ms 消抖只滤机械抖动，不会把正常连按合并掉；真干活（打印、点灯）仍然交给任务
3. `xSemaphoreCreateCounting` 和 `xSemaphoreCreateBinary` 的区别只在**能不能累计多次事件**：只关心「来没来」用二值，关心「来了几次、一次不能丢」用计数；任务栈照旧 4096，避免浮点 `printf` 踩穿栈底

## 验收

1. 烧完按 RST → 串口打印 `=== Day 68 - counting semaphore ===` 和 `press BOOT 5 times quickly`
2. 快速连按 BOOT 5 次（每次间隔半秒左右）→ 串口出现 5 行 `taken #1` ～ `taken #5`，**一行不少**；因为任务每 400ms 才处理一次，会看到 `isr=5` 领先、任务逐个追上
3. 消费到第 5 次时板载彩灯变蓝；再按一次变灭，第 10 次再变蓝

**对照实验**：把填空 A 改成 `xSemaphoreCreateBinary()`，同样快速连按 5 次，只会打印 1～2 行 `taken`，亲眼看二值信号量怎么把连按合并掉；改回计数版恢复 5 行。

## 复现命令

```bash
cd day68-counting-semaphore
platformio run -t upload
```

## 学到什么

（自己写一句大白话：二值信号量和计数信号量各适合什么场景？为什么中断里仍然要用 `GiveFromISR`？）：二值信号量的 Give 是「置 1」，计数信号量的 Give 是「加 1」凡是在 ISR 里调 FreeRTOS API，一律找 FromISR 结尾的版本

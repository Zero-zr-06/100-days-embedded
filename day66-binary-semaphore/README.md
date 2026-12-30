# Day 66：FreeRTOS 二值信号量 —— 中断只发信号，任务来干活

## 今天干什么

Day 63~65 都是任务之间传数据。今天换一个更常见的场景：**硬件中断通知任务**。

按键按下时中断会立刻触发，但中断服务函数（ISR）里不能打印串口、不能点灯、不能做耗时操作——否则会卡住整个系统。正确做法是 **ISR 只发一个信号就退出，真正干活的任务平时阻塞睡着，收到信号才醒**。

这个「信号」就是**二值信号量（Binary Semaphore）**：只有 0 / 1 两种状态，专门用来传「事情发生了」这一个消息，不带数据。

```
BOOT 按键按下 → onBtn() 中断 → xSemaphoreGiveFromISR → btnTask 醒来 → 翻转彩灯 + 串口打印
```

## 三处填空（搜 `Day 66` 定位）

- **填空 A**（1 行）：`setup()` 里 `btnSem = xSemaphoreCreateBinary();` —— 建二值信号量，**必须在 `attachInterrupt` 之前**
- **填空 B**（1 行）：`onBtn()` 里 `xSemaphoreGiveFromISR(btnSem, NULL);` —— 中断里发信号，必须用 `FromISR` 版本
- **填空 C**（1 行）：`btnTask()` 里 `xSemaphoreTake(btnSem, portMAX_DELAY);` —— 阻塞等信号，没按下就睡着不占 CPU

⚠️ 三个关键点：
1. 中断里**只能**调带 `FromISR` 结尾的 FreeRTOS API，普通 `xSemaphoreGive` 不能在 ISR 里用
2. `btnTask` 优先级给到 2（比 `loopTask` 的 1 高），一有信号就能尽快被调度
3. 中断函数加了 `IRAM_ATTR` 放 IRAM，避免 flash cache 未命中时中断变慢；`isrCount` 加 `volatile` 防止编译器优化掉读取

## 验收

1. 烧完按 RST → 串口打印 `=== Day 66 - binary semaphore ===` 和 `press BOOT to toggle LED`
2. 没按键时串口安静，彩灯不闪（任务在阻塞等信号，不空转）
3. 每按一次 BOOT → 串口冒出一行 `btn handled #N (isr=N), LED RED/OFF`，彩灯红/灭翻转一次；200ms 消抖保证按一次只翻转一次

## 复现命令

```bash
cd day66-binary-semaphore
platformio run -t upload
```

## 学到什么

（自己写一句大白话：为什么不直接在中断里点灯和打印串口？二值信号量和队列各适合传什么？）
中断只记数 + 发信号，几微秒走人；耗时、能阻塞的活交给任务。只需要「叫醒对方」→ 信号量；需要「把数据交过去」→ 队列
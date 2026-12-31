# Day 67：FreeRTOS 互斥锁 —— 两个任务抢同一个计数器

## 今天干什么

Day 66 用二值信号量解决「中断通知任务」。今天解决另一类问题：**两个任务同时改同一份数据**。

`sharedCount = sharedCount + 1` 看着是一行，实际分三步：读旧值 → 加一 → 写回去。两个任务如果正好在「读」和「写」之间被切换，就会读到同一个旧值、都写回 `v+1`，本来加两次只加了一次——这叫**竞态（race condition）**，丢掉的数很难复现也很难查。

互斥锁（Mutex）就是给这段代码上一把锁：谁先拿到锁谁进临界区，另一个任务在门口阻塞等，出来再轮到它。加锁后 400 次加法一次不丢。

## 三处填空（搜 `Day 67` 定位）

- **填空 A**（1 行）：`setup()` 里 `mux = xSemaphoreCreateMutex();` —— 建互斥锁，**必须在创建任务之前**
- **填空 B**（1 行）：`counterTask()` 的 for 循环里 `xSemaphoreTake(mux, portMAX_DELAY);` —— 进入临界区拿锁
- **填空 C**（1 行）：紧接在写回之后 `xSemaphoreGive(mux);` —— 离开临界区还锁

⚠️ 四个关键点：
1. **Take / Give 必须成对**：少了 `Give`，另一个任务会永远阻塞在 `Take` 上
2. **临界区尽量短**：只包住「读 → 改 → 写」那几行，别把整个函数锁起来，否则多任务就没意义了
3. 互斥锁和 Day66 的二值信号量用的都是 `xSemaphoreTake/Give`，但互斥锁带**优先级继承**（防优先级反转），专门用来「保护资源」，不是用来「通知事件」
4. **FreeRTOS 任务函数不能 return**：这个任务跑完 200 次就结束了，末尾必须 `vTaskDelete(NULL);` 自己删掉自己，否则触发 `FreeRTOS Task "B" should not return, Aborting now!` 反复重启。Day63~66 都是 `for(;;)` 死循环所以没碰到

## 验收

1. 烧完按 RST → 串口打印 `=== Day 67 - mutex ===` 和 `two tasks x 200 increments, expect 400`
2. 两行 `taskA done` / `taskB done` 之后出现 `FINAL sharedCount=400 (expect 400, lost=0)`
3. 板载彩灯变绿（绿灯 = 一次没丢）

**亲手看一眼竞态（推荐做）**：把填空 B、C 两行临时注释掉再烧一次，`FINAL` 会明显小于 400（`lost > 0`）；放开注释就恢复 400。代码里 `taskYIELD()` 就是专门用来把竞态放大的。

## 复现命令

```bash
cd day67-mutex
platformio run -t upload
```

## 学到什么

（自己写一句大白话：为什么 `sharedCount++` 这种「一行代码」也会被两个任务改乱？互斥锁跟 Day66 的二值信号量用途差在哪？）因为两个任务抢一个，容易出现错误，要叫醒对方 → 信号量；要守住数据 → 互斥锁

# Day 65：FreeRTOS 队列传结构体 —— 一次打包多个字段

## 今天干什么

Day 64 队列里传的是单个 `float`，只能带一个温度。真实设备里一条消息往往有好几个字段：序号、温度、湿度、告警标志……总不能为每项数据各建一条队列。

今天的做法是把这些字段打包成一个 `struct Sample`，**整条结构体**塞进队列、整条取出来。队列不在乎你传的是 float 还是结构体，它只认「每条占多少字节」，按字节拷贝。同时队列是 FIFO，能保证序号 #1、#2、#3 按顺序到达，不会因为两个任务速度不同错位。

## 三处填空（搜 `Day 65` 定位）

- **填空 A**（1 行）：`setup()` 里 `q = xQueueCreate(4, sizeof(Sample));` —— 建一条能装 4 个 `Sample` 的队列，**必须在创建任务之前**
- **填空 B**（1 行）：`producerTask()` 里 `xQueueSend(q, &s, 0);` —— 把结构体 `s` 整条塞进队列，传首地址 `&s`
- **填空 C**（1 行）：`consumerTask()` 里 `xQueueReceive(q, &s, portMAX_DELAY);` —— 阻塞取一条完整 `Sample` 放进 `s`

⚠️ 两个关键点：
1. `sizeof(Sample)` 是结构体的总字节数（int + float + int + bool，按对齐算），不是 `sizeof(float)`，也不是字段个数
2. 队列只做**值拷贝**：发送后改掉局部变量 `s` 不影响队列里那份数据，所以不必担心局部变量生命周期

⚠️ 实测踩过的坑（任务栈大小）：
任务里 `Serial.printf("%.1f")` 的浮点格式化很吃栈，栈只给 2048 字节时一打印就踩穿栈底，触发 `Stack canary watchpoint triggered` 并反复重启。骨架已把两个 `xTaskCreate` 的栈从 2048 调到 4096 字节；以后任务里要用浮点 `printf`，栈至少给 4096。

## 验收

1. 烧完按 RST → 串口打印 `=== Day 65 - struct queue ===` 和 `producer -> struct queue -> consumer`
2. 每 0.5 秒出现一对：`produced #N: xx.x C, xx%` 紧跟 `-> OK #N: xx.x C, xx%`，**序号一一对应、顺序不乱**
3. 每 5 条里第 4 条温度到 `27.4 C`，打印 `ALERT #N` 且板载彩灯变红，下一条回 `25.0 C` 灯灭

## 复现命令

```bash
cd day65-freertos-struct-queue
platformio run -t upload
```

## 学到什么

（自己写一句大白话：队列传结构体和传单个 float 比省在哪？为什么说拷完 `&s` 之后局部变量被覆盖也不影响队列里的数据？）结构体把「一组相关的数据」变成「一条不可分割的消息」，任务之间只传一条消息，耦合度最低。
因为 xQueueSend 做的是按字节值拷贝（内部就是 memcpy），不是把地址交给队列保存。
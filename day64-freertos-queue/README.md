# Day 64：FreeRTOS 队列 —— 两个任务配合干活

## 今天干什么

Day 63 两个任务各干各的，互不搭理。真实设备里任务往往要**传数据**：采样任务读到温度，得交给告警任务去判断。

今天学 FreeRTOS 最核心的通信机制——**队列（Queue）**。生产者只管往传送带一头放数据，消费者只管从另一头拿，两个任务不用互相认识，速度不一样也能配合。

## 三处填空（搜 `Day 64` 定位）

- **填空 A**（1 行）：`setup()` 里 `q = xQueueCreate(4, sizeof(float));` —— 建一条能装 4 个 float 的队列，**必须在创建任务之前**
- **填空 B**（1 行）：`producerTask()` 里 `xQueueSend(q, &t, 0);` —— 把温度塞进队列，注意传地址 `&t`
- **填空 C**（1 行）：`consumerTask()` 里 `xQueueReceive(q, &t, portMAX_DELAY);` —— 阻塞等数据，拿到放进 t

⚠️ 两个容易踩的坑：
1. `xQueueSend` 传的是 `&t` 不是 `t`，队列是靠地址把那 4 个字节拷进去的
2. `portMAX_DELAY` 是「睡着等」，不是空转死等——不占 CPU，别的任务照常跑

⚠️ 任务栈大小（Day 65 实测踩坑后回补）：
`Serial.printf("%.1f")` 的浮点格式化很吃栈，任务栈给 2048 字节会被踩穿，触发 `Stack canary watchpoint triggered` 反复重启。两个 `xTaskCreate` 的栈已统一调到 4096 字节；以后任务里要用浮点 `printf`，栈至少给 4096。

## 验收

1. 烧完按 RST → 串口打印 `=== Day 64 - freertos queue ===` 和 `producer -> queue -> consumer`
2. 每 0.5 秒出现一对：`produced #N: xx.x C` 紧跟着 `-> consumed xx.x C, OK`
3. 温度升到 27.0 以上时打印 `ALERT!` 且板载彩灯变红，降回 27.0 以下灯灭

## 复现命令

```bash
cd day64-freertos-queue
platformio run -t upload
```

## 学到什么

（自己写一句大白话：队列为什么能让两个任务「不认识对方」也能配合？portMAX_DELAY 等数据时为什么不算浪费 CPU？）队列可以传数据，不用互相认识。因为cpu没被占有

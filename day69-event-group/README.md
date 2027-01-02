# Day 69：FreeRTOS 事件组 —— 两个条件都齐了才干活

## 今天干什么

Day 66 / 68 都是一个信号源通知任务：按键来了就干活。真实设备往往要**等多个条件同时满足**才能动作，比如「WiFi 已连上 **并且** 传感器采样就绪」才上报一次。

事件组（Event Group）就是一组bit，每个 bit 代表一个条件是否达成：

- BOOT 按键中断置 `BIT_KEY`（条件 1）
- 主循环每 3 秒置一次 `BIT_SAMPLE`（条件 2，模拟周期性采样就绪）
- `workTask` 在 `xEventGroupWaitBits` 上阻塞，**两个 bit 都为 1 才醒来干活**，然后自动清位等下一轮

```
BOOT 按下 → 置 BIT_KEY ┐
                       ├─ 两个都齐 → workTask 醒来 → 绿灯 + 打印 ALL READY
每 3 秒  → 置 BIT_SAMPLE┘
```

谁先到都不影响，先按 BOOT 就等 3 秒，先等 3 秒就等按键——条件齐的那一刻才触发。

## 三处填空（搜 `Day 69` 定位）

- **填空 A**（1 行）：`setup()` 里 `eg = xEventGroupCreate();` —— 建事件组，必须在中断和任务之前
- **填空 B**（1 行）：`onBtn()` 里 `xEventGroupSetBitsFromISR(eg, BIT_KEY, NULL);` —— 中断里置位，仍要 `FromISR` 结尾
- **填空 C**（1 行）：`workTask()` 里 `xEventGroupWaitBits(eg, BIT_KEY | BIT_SAMPLE, pdTRUE, pdTRUE, portMAX_DELAY);` —— 第 3 个参数 `pdTRUE` = 等到后自动清位；第 4 个参数 `pdTRUE` = 全部满足（AND）

⚠️ 三个关键点：
1. 第 4 个参数决定 **AND 还是 OR**：`pdTRUE` 是「全部条件都要齐」，`pdFALSE` 是「任意一个条件到了就醒」；今天要的是 AND
2. 第 3 个参数决定**要不要自动清位**：`pdTRUE` 清位后下一轮能重新凑齐两个条件再触发一次；若填 `pdFALSE`，bit 一直留着，以后只要来一个条件就会反复触发
3. 中断里用 `xEventGroupSetBitsFromISR`，任务里用普通 `xEventGroupSetBits`，跟 Day66/68 的 FromISR 规律一致；任务栈照旧 4096

## 验收

1. 烧完按 RST → 串口打印 `=== Day 69 - event group ===` 和 `press BOOT, sample ready after 3s`
2. **只等不按键** → 串口每 3 秒出现 `set BIT_SAMPLE (sample ready)`，但**不会出现 `ALL READY`**，绿灯不亮（证明 AND 生效，一个条件不够）
3. 在某个 3 秒周期内按一次 BOOT → 立刻打印 `ALL READY -> work #1 (isr=1)`，彩灯亮绿 300ms 后灭
4. 再按一次 BOOT → 要等到下一个 `set BIT_SAMPLE` 才触发 `ALL READY -> work #2`（因为上一轮 `pdTRUE` 自动清位，两个条件得重新凑齐）

## 复现命令

```bash
cd day69-event-group
platformio run -t upload
```

## 学到什么

（自己写一句大白话：事件组跟二值/计数信号量最大的区别是什么？`xEventGroupWaitBits` 的第 3、4 个参数各控制什么？）一个来源的通知 / 资源池名额 → 信号量；多个独立前置条件汇合才动作 → 事件组，第 3 个 xClearOnExit（退出时清不清位），第 4 个 xWaitForAllBits（AND 还是 OR）

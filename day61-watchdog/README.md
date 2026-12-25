# Day 61：看门狗 —— 卡死了自己救回来

## 今天干什么

Day 60 里 `esp_reset_reason()` 有个 `WDT` 分支当时归到了 OTHER。今天把它单独认出来，并亲手制造一次看门狗重启。

电池设备安装在远处，没人帮它按 RST。万一程序卡死，得有办法自己救回来——这就是看门狗：**设个倒计时，程序必须定期「喂狗」清零倒计时；一旦卡住没喂，芯片自动重启**。

## 三处填空（搜 `Day 61` 定位）

- **填空 A**（1 行）：`setup()` 开机打印之后 `esp_task_wdt_add(NULL);` —— 把当前 loop 任务纳入监控。板子默认已开 5 秒超时 + 超时重启，不用自己 init
- **填空 B**（1 行）：`loop()` 最开头 `esp_task_wdt_reset();` —— 每轮喂狗
- **填空 C**（1 行）：`hang` 命令里 `while (true) delay(10);` —— 卡在命令处理里不返回，loop 就回不到喂狗那行

`esp_task_wdt.h` 头文件、`WDT/PANIC` 复位原因分支、`hang` 命令框架都已写好，不用填。

## 验收

1. 烧完按 RST → `boot #N, reset reason: EXT(RST)`，正常跑几分钟都不重启（喂狗成功）
2. 敲 `hang` → 打印 `hanging on purpose...` 后沉默约 5 秒
3. 芯片自己重启 → 开机打印 `boot #N+1, reset reason: WDT/PANIC`，敲 `reset` 也能查到

## 学到什么

（自己写一句大白话：看门狗为什么能救卡死的程序？喂狗那行为什么必须放在 loop 里而不是 setup 里？）
卡死的话会自己重启，setup不会一直喂，而loop每轮都喂
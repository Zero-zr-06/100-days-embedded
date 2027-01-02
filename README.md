# 100-days-embedded

二本大三，基础一般，自律偏弱。每天 30 分钟，连续 100 天，把一块 ESP32-S3 玩明白。

规则：每天必须有一条提交。哪怕只改一行字、拍一张照片，也算完成。

## 硬件

- ESP32-S3-N16R8 开发板（16MB Flash + 8MB OPI PSRAM，双 USB-C，带摄像头座）
- 串口：CH343 转接口，COM6，115200
- 按键：左边 RST（复位），右边 BOOT（进下载模式）
- 注意：GPIO48 那颗是 WS2812 彩灯，必须用 `neopixelWrite(48, r, g, b)` 驱动，`digitalWrite` 点不亮它

## 环境

VS Code + PlatformIO（board: `esp32-s3-devkitc-1`，flash 16MB，`memory_type = qio_opi`）

## 进度

| 天数 | 日期 | 今天做了什么 | 现象 |
|---|---|---|---|
| Day 0 | 2026-10-24 | 买板子，建仓库 | — |
| Day 1 | 2026-10-25 | 装好 VS Code + PlatformIO，搭出第一个点灯工程 | 待烧录 |
| Day 2 | 2026-10-27 | 首次烧录成功，串口打印跑通 | `boot:0x8`，烧录成功 + tick 刷屏 |
| Day 3 | 2026-10-28 | WS2812 RGB 呼吸灯点亮（`neopixelWrite` GPIO48） | 彩灯变色呼吸 |
| Day 4 | 2026-10-29 | BOOT 按键控制彩灯：短按换色、长按关灯 | 串口打印 short/long press，颜色跟着变 |
| Day 5 | 2026-10-30 | 呼吸灯 + 按键共存（`millis()` 非阻塞替代 `delay()`） | 呼吸自动换色，短按切色、长按暂停 |
| Day 6 | 2026-10-31 | 连 WiFi + 内建网页服务器，手机/电脑控制彩灯 | 浏览器打开 http://10.2.139.130，点按钮灯立刻变 |
| Day 7 | 2026-11-01 | 网页实时数据面板（/api JSON + 自动刷新 + mDNS） | 手机打开网页，Uptime 每 2 秒自己跳 |
| Day 8 | 2026-11-02 | 网页温度曲线图（环形数组存历史 + Canvas 画图） | 曲线每 2 秒滚一格，手捂芯片曲线上翘 |
| Day 9 | 2026-11-03 | 阈值告警 + 网页可调阈值 + WiFi 掉线自动重连 | 手捂芯片灯红闪、网页 ALERT，松手自动恢复 |
| Day 10 | 2026-11-04 | 阈值掉电保存（NVS/Preferences 库） | 网页设 40，按 RST 重启后仍是 40 |
| Day 11 | 2026-11-05 | 串口命令行（th/show/reboot，非阻塞读串口） | 串口敲 th 36 回车，回显 saved；reboot 后值还在 |
| Day 12 | 2026-11-06 | 串口配网：wifi 命令改 SSID/密码存 NVS | 敲 wifi 热点名 密码 + reboot，连上新热点不用重烧 |
| Day 13 | 2026-11-07 | 接上 0.96" OLED（I2C 扫描 + SSD1306 显示） | 串口打 OLED ready，屏幕显示文字、运行秒数和温度 |
| Day 14 | 2026-11-08 | OLED 与网页合体，一个固件多任务共存 | 屏幕实时显示温度/IP，网页同时可用 |
| Day 15 | 2026-11-09 | OLED 温度曲线（drawLine + 自动缩放） | 屏幕下半折线随捂芯片上爬，网页同步 |
| Day 16 | 2026-11-10 | 接入 ArduinoOTA，修复 OTA 初始化顺序导致的崩溃循环 | 串口不再反复 Backtrace；WiFi 未连上，无线上传待 11-11 补验 |
| Day 17 | 2026-11-11 | BOOT 按键切换 OLED 三页（温度/曲线/系统） | 按一下换一屏，页码跟着变，不依赖 WiFi |
| Day 18 | 2026-11-12 | BOOT 长按回首页（millis 计时，自己写 5 行） | 按住 1 秒屏幕跳回 1/3，串口只打印一次 |
| Day 19 | 2026-11-13 | BOOT 按键计数，跨函数共享全局变量 | 3/3 页显示 press N，长按归零 |
| Day 20 | 2026-11-14 | loop自己写五行|按一下 BOOT → 屏幕马上翻页、串口马上 OLED page -> 2 |
| Day 21 | 2026-11-15 | 空闲 5 秒自动回首页，自己写 millis() 双条件（时间差 + oledPage 挡板） | 串口 Day 21: idle back home；开机 12 秒不刷 idle -> home |
| Day 22 | 2026-11-16 | 串口敲 `idle 1000` 回车 → `idleMs` 变成 `1000`，并打印一句确认| 敲 idle 回车 → idle now: 5000 ms |
| Day 23 | 2026-11-17 | 串口设的值存进 NVS  idle 5000 | 按 RST 重启 → 开机打 idle restored: 1000 ms |
| Day 24 | 2026-11-18 | 设置总开关 | 输入idle off 不会自己回到首页 |
| Day 25 | 2026-11-19 | （把空闲设置显示到屏幕） | （敲 idle 1000 屏幕那行立刻变 1000、idle off 开关变 OFF） |
| Day 26 | 2026-11-20 | （把空闲时间画成进度条） | 按 RST 条从空涨满、idle 1000 后 1 秒涨满 |
| Day 27 | 2026-11-21 | （用 RGB 灯显示系统状态） | （敲 rgb on 后灯长亮绿灯） |
| Day 28 | 2026-11-22 | （灯随温度连续变色） | （捏芯片后灯变红） |
| Day 29 | 2026-11-23 | （ BOOT 短按循环切换三种模式） | （短按一下 BOOT，串口依次打印现象） |
| Day 30 | 2026-11-24 | （ 灯模式掉电不丢（NVS 存 int） ） | （短按 BOOT 两下，灯立刻渐变） |
| Day 31 | 2026-11-25 | （网页按钮 ） | （点 STATUS → 串口 light mode: 1 (STATUS)，灯变色） |
| Day 32 | 2026-11-26 | （亮灭归亮灭，模式归模式，拆成两个变量） | （点 OFF 灭灯后按 BOOT，灯还是灭的） |
| Day 33 | 2026-11-27 | （灯总开关存 NVS + 串口 led 命令） | （led off 后 reboot，开机 led switch: OFF 灯还灭） |
| Day 34 | 2026-11-28 | （自动演示：millis 定时 + 取模循环） | （敲 demo on 后每 3 秒串口自动打印 light mode） |
| Day 35 | 2026-11-29 | （灯状态搬上 OLED + 模式名一张表三处共用） | （短按两下翻到系统页看到 light / led demo，敲 rgb 串口名字一致） |
| Day 36 | 2026-11-30 | （阈值收成 setThreshold 统一入口 + 网页 ±1 按钮） | （串口 th 40 / 网页 +1 都走入口，reboot 后 threshold restored: 40.0） |
| Day 37 | 2026-12-01 | （BOOT 键硬件中断计数，volatile + IRAM_ATTR） | （敲 irq 看次数，按 BOOT 后计数增加，irqclr 清零） |
| Day 38 | 2026-12-02 | （按键消抖：50ms 内多次中断算一次） | （按一下 irq 显示 raw 2~3、debounced 严格加 1） |
| Day 39 | 2026-12-03 | （双击检测：消抖后再判 300ms 内二次按键） | （irqclr 后快按两下，irq 显示 dbl: 1；慢按 dbl 为 0） |
| Day 40 | 2026-12-04 | （双击置标志，主循环切灯：中断不写 Flash） | （快按两下 BOOT 灯亮灭切换，reboot 后保持） |
| Day 41 | 2026-12-05 | （加彩虹模式 + 模式个数收成 MODE_COUNT） | （连按 BOOT 三下到 RAINBOW，灯常亮每 1.5 秒换色） |
| Day 42 | 2026-12-06 | （API 加 mode/led/demo，灯状态串口 OLED 网页三处统一） | （串口 led off，网页 2 秒内变 led OFF；点 RAINBOW 网页串口同步显示） |
| Day 43 | 2026-12-07 | （网页反向控 demo：setDemo 统一入口，串口网页两条路一个出口） | （点 DEMO ON 串口每 3 秒打印模式；串口 demo off 网页 2 秒内变 OFF） |
| Day 44 | 2026-12-08 | （按钮改 fetch 无刷新：ctl() 发请求 + upd() 立即刷新） | （点 DEMO ON / RAINBOW 页面不跳不闪，状态秒变；Network 有请求无导航） |
| Day 45 | 2026-12-09 | （OTA 无线上传补验：FW_TAG 做版本标记，BEFORE→AFTER 靠 ver 命令验证） | （不插数据线 run -e ota -t upload 传 3 分钟 SUCCESS；板子重启后 FW 打印 AFTER，API uptime 归零印证重启） |
| Day 46 | 2026-12-10 | （NTP 网络对时：configTime 启动 + getLocalTime/strftime，串口 time 和网页 clock 双显示） | （开机 time 回 syncing，几秒后变真实时间；网页 clock 同步显示东八区时间） |
| Day 47 | 2026-12-11 | （闹钟：alarm 命令设时分，checkAlarm 每秒比对 NTP 时间，到点 setLedOn(true) 自动开灯） | （设 1~2 分钟后闹钟，到点串口 ALARM! light ON、灯自己亮；一分钟内不重复，网页同步显示 alarm） |
| Day 48 | 2026-12-12 | （闹钟升级：once/daily 两模式 + saveAlarm 统一入口存 NVS，开机读回掉电不丢） | （设闹钟后 RST 重启仍在；一次性闹钟到点亮后 alarm cleared、再查回 off；网页显示模式后缀） |
| Day 49 | 2026-12-13 | （告警事件日志：logEvent 把温度+NTP时间写进环形缓冲，log 命令按序打印，网页 last alert 显示最近一条） | （th 调低造告警，log 输出带时间戳的 ON 记录；th 调高恢复后再记一条 OFF，ON/OFF 成对） |
| Day 50 | 2026-12-14 | （日志持久化：saveLogs 统一入口用 putBytes 把整个日志数组存 NVS，开机 getBytes 读回） | （造告警记一条后按 RST 重启，开机 logs restored: 1，再敲 log 那条带时间戳记录还在） |
| Day 51 | 2026-12-15 | （日志导出 CSV：网页下载按钮 + /log.csv 路由，sendHeader 下载头 + 环形遍历拼 CSV） | （点下载得 alog.csv，Excel 可开，表头+带时间戳的 ON/OFF 记录；实测 HTTP 200 + Content-Disposition attachment） |
| Day 52 | 2026-12-16 | （Deep Sleep 定时唤醒：enable_timer_wakeup 设闹钟 + deep_sleep_start 休眠 + get_wakeup_cause 判断唤醒原因） | （敲 sleep 10 后串口沉默 10 秒，自动打印 WAKE from deep sleep；全局变量归零但 NVS 存的闹钟阈值仍在） |
| Day 53 | 2026-12-17 | （RTC 内存：RTC_DATA_ATTR 计数器跨睡不丢，区分睡醒/冷启动，串口 wake + 网页 wake 显示） | （烧录实测：sleep 10 醒后 wake count 从 0 变 1，再睡变 2；按 RST 硬复位清零回 0，敲 wake 随时可查，网页 wake 行同步显示） |
| Day 54 | 2026-12-18 | （按键唤醒：BOOT 键 GPIO0 做 ext0 低电平唤醒，区分 timer/按键/冷启动三种原因） | （待验收：敲 keywait 睡下，按 BOOT 键立刻醒并打印 WAKE by BOOT key、计数 +1；sleep 5 走定时器唤醒；按 RST 回 cold boot） |
| Day 55 | 2026-12-19 | （自动休眠循环：autoLoop 开关存 RTC，loop 末尾判断干满 8 秒自己睡 5 秒，醒来从头跑再循环，不用人敲命令） | （烧录实测：敲 auto on 后手不碰键盘，干 8 秒→自己睡 5 秒→定时醒来 wake count 一路涨到 2、3……循环自动转；醒着时敲 auto off 停止，按 RST 硬复位清掉 RTC 开关也停） |
| Day 56 | 2026-12-20 | （低功耗采样记录器：每次醒来采一次温度存进 RTC 数组，攒够 5 个批量上报 BATCH UPLOAD 再清零，把睡眠管理和数据存储串成电池节点真实工作方式） | （烧录实测：auto on 后每醒一次 sample x/5 涨 1、敲 samples 可查，攒到 5 打印 BATCH UPLOAD 列出 5 个温度后清零重来；按 RST 硬复位清空回 0/5） |
| Day 57 | 2026-12-21 | （带时间戳的采样记录：给每个样本配 NTP 时间戳存进 RTC 字符串数组，温度和时间一一对应，clockBuf 也放 RTC 让深睡醒来保留对好的时间，上报时「时间+温度」成对打印） | （烧录实测：敲 samples 看到每条带时间如 #1: 2026-12-21 20:06:58 28.3 C，攒到 5 个 BATCH UPLOAD 列出 5 条成对数据；按 RST 清空回 0/5） |
| Day 58 | 2026-12-22 | （采样数据导出 CSV：照 Day51 日志 CSV 机制做 /samples.csv，网页按钮一键下载，采样数组顺序遍历比日志环形简单，采集→存储→导出链路闭合） | （烧录实测：攒几个样本后点网页「下载采样 CSV」按钮，浏览器下载 samples.csv，第一行 time,temp，后面每条「时间,温度」与串口 samples 一一对应） |
| Day 59 | 2026-12-23 | （NVS 持久化采样数据：用 Day50 的 putBytes/getBytes 把样本数组和时间数组存进 Flash，开机先读回、采样/上报后写回，硬复位和掉电都不丢，三层存储 RAM/RTC/NVS 闭环） | （烧录实测：auto on 攒 2~3 个样本后按 RST，开机打印 samples restored from NVS、敲 samples 仍是 2~3/5 且时间温度都在；攒满 5 个 BATCH UPLOAD 清零后按 RST 回 0/5；敲 clear 手动清空） |
| Day 60 | 2026-12-24 | （复位原因排查：esp_reset_reason 区分 POWERON/EXT/SW/DEEPSLEEP，与 get_wakeup_cause 分清「怎么重启」和「谁叫醒」；复位次数存 NVS，串口 reset 查询、restart 软件复位） | （烧录实测：按 RST 打印 EXT(RST)、敲 restart 打印 SW、sleep 5 睡醒同时打印 WAKE by timer 与 DEEPSLEEP、拔插 USB 打印 POWERON；boot #N 一路涨且掉电不丢，敲 reset 随时可查） |
| Day 61 | 2026-12-25 | （任务看门狗：板子默认开 5 秒 TWDT+超时重启，esp_task_wdt_add 登记 loop 任务、loop 开头 esp_task_wdt_reset 喂狗，hang 命令卡死不喂狗触发自动重启，接通 Day60 的 WDT/PANIC 复位原因） | （烧录实测：正常跑不重启；敲 hang 后串口沉默约 5 秒自动重启，开机打印 WDT/PANIC 且 boot # 加 1，敲 reset 随时可查） |
| Day 62 | 2026-12-26 | （设备健康面板：把复位原因、复位次数、睡醒次数、已攒样本数汇进 /api 与网页健康行，串口状态一眼看全，低功耗十天线收口） | （烧录实测：浏览器打开板子 IP 看到 boot #、reset 原因、wake、samples 一行；auto on 攒样本和睡醒后数字跟着涨，hang 重启后 boot # 加 1、reset 变 WDT/PANIC） |
| Day 63 | 2026-12-27 | （FreeRTOS 双任务：新开 RTOS 专题小工程，xTaskCreate 创建 blinkTask 与 tickTask，vTaskDelay + pdMS_TO_TICKS 各自让出 CPU，灯 500ms 闪、串口 1000ms 打印并行跑） | （烧录实测：彩灯每 0.5 秒红/灭闪一次，同时串口每 1 秒打印 tick N，串口每打 1 行灯正好闪 2 次，两边独立运行互不阻塞） |
| Day 64 | 2026-12-28 | （FreeRTOS 队列：xQueueCreate 建 4 个 float 的传送带，producerTask 每 500ms xQueueSend 模拟温度，consumerTask 用 xQueueReceive 阻塞取数、超 27.0 点红灯告警，任务间协作解耦） | （烧录实测：串口每 0.5 秒 produced 与 consumed 成对出现；温度到 27.4 C 时打印 ALERT! 且彩灯变红，降回 25.0 C 灯灭） |
| Day 65 | 2026-12-29 | （FreeRTOS 队列传结构体：把序号/温度/湿度/告警打包成 struct Sample，xQueueCreate 按 sizeof(Sample) 建 4 槽队列，xQueueSend/xQueueReceive 整条拷贝传递，FIFO 保证多字段消息顺序不乱；任务栈 2048 被浮点 printf 踩穿后调到 4096） | （烧录实测：串口每 0.5 秒 produced 与 OK/ALERT 成对出现且序号一一对应；27.4 C 打印 ALERT 且彩灯变红，25.0 C 打印 OK 灯灭） |
| Day 66 | 2026-12-30 | （FreeRTOS 二值信号量：BOOT 按键中断 IRAM_ATTR 里只记数并发 xSemaphoreGiveFromISR，btnTask 用 xSemaphoreTake 阻塞等信号后翻转彩灯并打印，中断与任务解耦） | （烧录实测：静置串口安静、灯不闪；每按一次 BOOT 打印一行 btn handled #N (isr=N) 且彩灯红/灭翻转一次） |
| Day 67 | 2026-12-31 | （FreeRTOS 互斥锁：两个任务各对 sharedCount 加 200 次，xSemaphoreCreateMutex 建锁，Take/Give 包住读改写临界区，taskYIELD 放大竞态，防止丢数；任务末尾补 vTaskDelete(NULL) 避免 return 触发 abort） | （烧录实测：taskA/taskB done 后打印 FINAL sharedCount=400 (expect 400, lost=0)，不再 abort，彩灯变绿） |
| Day 68 | 2027-01-01 | （FreeRTOS 计数信号量：xSemaphoreCreateCounting(8, 0) 建最多攒 8 次的计数器，按键中断 GiveFromISR 每次 +1，keyTask 用 Take 逐个消费，解决二值信号量连按合并丢事件的问题） | （烧录实测：快速连按 5 次 BOOT 打印 taken #1～#5 一行不少，isr 领先任务每 400ms 逐个追上；凑满 5 次彩灯变蓝） |
| Day 69 | 2027-01-02 | （FreeRTOS 事件组：xEventGroupCreate 建双条件标志位，按键中断 SetBitsFromISR 置 BIT_KEY、主循环每 3 秒 SetBits 置 BIT_SAMPLE，workTask 用 WaitBits 的 AND 模式等两条件齐才干活并自动清位） | （烧录实测：只等不按每 3 秒打印 set BIT_SAMPLE 且不触发 ALL READY；按 BOOT 后两条件齐立刻打印 ALL READY 并亮绿灯 300ms，再按需等下一个采样周期） |

> 目录里的 `01-GPIO点灯/` 是 Day 1 最早搭的骨架，代码没改动，留着当备份；真正烧过的版本在 `day01-blink-serial/`。
> 每个 dayXX 目录里都有单独的 README，写当天做了什么、怎么复现。

## 目标清单

- [x] 环境搭好，点亮第一个 LED
- [x] 串口打印
- [x] 按键控制
- [ ] I2C 读温湿度传感器
- [x] OLED 屏显示数据
- [x] WiFi 连上，数据发到手机

## 路线

点灯 → 串口 → I2C → OLED → 期末做出「桌面环境检测仪」→ 暑假 FreeRTOS + 物联网数据采集终端


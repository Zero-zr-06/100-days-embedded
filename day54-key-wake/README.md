# Day 54：按键唤醒 —— 让 BOOT 键把睡死的板子叫醒

## 今天解决什么问题

Day 52 板子会定时睡、定时醒(靠 RTC 定时器)。但真实设备不能只会"到点醒来"——你得能让**外部事件**叫醒它:门磁被打开、按键被按下、传感器报警。

今天用 BOOT 键做这个外部事件:敲 `keywait` 让板子睡过去,**按一下 BOOT 键**它立刻醒。醒来还要能分清"是定时器叫的、还是按键叫的、还是冷启动"。

## 为什么 BOOT 键能做到(关键点)

- BOOT 键接在 **GPIO0**,一端接地、内部上拉 → 平时高电平,**按下变低电平**
- GPIO0 属于 **RTC GPIO**,深睡时 RTC 模块还活着,能盯着它的电平
- 所以可以用 `ext0` 外部唤醒:**指定某个 RTC GPIO 出现某个电平时叫醒芯片**

## 新函数

```
esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0);   // GPIO0 低电平(按下)时唤醒
esp_deep_sleep_start();                        // 进入休眠，等按键叫醒
```

第二个参数是**触发电平**:`0` = 低电平唤醒,`1` = 高电平唤醒。BOOT 键按下是低,所以填 `0`。填反了就永远叫不醒(或者一睡下立刻醒)。

对比昨天:
```
esp_sleep_enable_timer_wakeup(10000000ULL);   // 定时唤醒：10 秒后自己醒
```

两种唤醒源可以**同时开**,谁先到谁叫醒芯片。今天先用按键这一种。

## 填空（都在 src/main.cpp，搜 "Day 54" 定位）

**填空 A（3 行）** — `handleCmd()` 里新增的 `keywait` 分支:
- 先打印 `waiting for BOOT key to wake...`(睡了就没机会打印了)
- `esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0);` 使能按键唤醒
- `esp_deep_sleep_start();` 睡过去

**填空 B（3 行）** — `setup()` 开头,读唤醒原因那段(昨天那段被我留空了):
- TIMER 唤醒 → 打印 `=== WAKE by timer ===`
- EXT0 唤醒 → 打印 `=== WAKE by BOOT key ===`
- 其他 → 打印 `=== cold boot ===`
- 关键:三个分支得用 `if / else if / else`,不能像昨天那样一个 `else` 全兜住

**填空 C（1 行）** — 紧接着的唤醒计数:
- 昨天的条件只数定时器,今天把 EXT0 也用 `||` 连进去,两种唤醒都 +1,冷启动不加

## 编译 & 烧录

```
platformio run -t upload
```
(先关串口监视器)

## 验收（重点：按键能叫醒，且能分清是谁叫的）

1. 烧完按 RST → `=== cold boot ===`,`wake count: 0`,敲 `ver` 看到 `Day 54 - key wake`
2. 敲 `keywait` → 串口回 `waiting for BOOT key to wake...`,然后沉默(板子睡了)
3. **按一下 BOOT 键** → 串口立刻冒出 `=== WAKE by BOOT key ===` + `wake count: 1`,WiFi 重连、程序从头跑
4. 再敲 `keywait`,这次别按键,改用定时:其实今天的 `keywait` 只开了按键源,不会自己醒——所以必须按键
5. 想再验证定时唤醒:敲 `sleep 5` → 5 秒后 `=== WAKE by timer ===`,`wake count` 继续 +1
6. 按 RST → 回到 `cold boot`、`wake count: 0`(RTC 内存被硬复位清掉,昨天学的)

第 2、3 步是今天的铁证:板子在睡,按键把它叫醒了,而且它知道是按键叫的。

## 踩坑提醒

- **敲 keywait 后按键没反应**:
  1. 先敲 `ver` 确认烧的是 Day 54(不是旧固件)
  2. 检查填空 A 第 2 行电平参数是不是 `0`(填 `1` 就永远不醒)
  3. 按键要**按下去**并保持半秒,不是快速点一下就松
- **醒来后串口没输出**:深睡后 USB 转串口可能断开,关掉监视器重开,再试一次
- **按键唤醒后 BOOT 键切页不好使了**:ext0 唤醒后 GPIO0 会短暂进 RTC IO 状态。setup 里已经有 `pinMode(0, INPUT_PULLUP)` 和 `attachInterrupt`,正常会恢复;若异常,按 RST 重置即可
- **唤醒原因判断写反**:填空 B 里 `cold boot` 的 `else` 必须在最后,放中间会把前两个分支都吃掉
- **按键时别一直按着 BOOT 不放**:松开再按,避免反复触发
- **`wake count` 不动**:检查填空 C 的 `||` 两边是不是 `ESP_SLEEP_WAKEUP_TIMER` 和 `ESP_SLEEP_WAKEUP_EXT0`

## 学到什么

（ext0 唤醒和定时唤醒有啥不一样?为什么 BOOT 键能当唤醒源?）
定时唤醒是芯片自己定的闹钟,ext0 是外面有人敲门，BOOT 键按下拉低电平,所以能当唤醒源

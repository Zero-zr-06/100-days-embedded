# Day 45 — OTA 无线上传：拔掉数据线烧程序

## 目标

Day16 就搭好了 OTA 服务端（`startOta()` 一直在跑），但从没真正**无线烧录**过一次——每次都用 USB 线。今天补这个欠账：板子通电连 WiFi，电脑不插线，用 `platformio run -e ota -t upload` 把新程序通过 WiFi 传上去。

怎么证明"新程序真的上去了"而不是幻觉？靠**固件版本标记** `FW_TAG`：先在板子上跑 `BEFORE`，串口敲 `ver` 能查到；改字符串成 `AFTER` 后用 WiFi 传上去，重启再敲 `ver` 变 `AFTER`。两个版本，肉眼可见。

## 今天写 3 处填空

### 填空 B（1 行）— 串口 `ver` 命令

`handleCmd()` 末尾，`unknown cmd` 那个 `else` 上面。加一行打印 `FW_TAG`，照 `setup()` 里 `Serial.printf("\nFW: %s\n", FW_TAG);` 的形状写。不加这个，`ver` 命令走进分支但什么都不打印。

### 填空 C（1 行）— 改版本标记

文件开头 `const char* FW_TAG = "Day 45 - BEFORE OTA";`，把 `BEFORE` 改成 `AFTER`。**这一行是第二阶段的动作**——别一开始就改，先按 BEFORE 烧一次有线版，确认 `ver` 回 BEFORE。

### 填空 A（1 行）— 配 OTA 环境的 IP

`platformio.ini` 最下面 `[env:ota]` 里，`upload_port = 192.168.1.100` 是占位值，改成你板子的真实 IP（串口开机打印的 `>>> open: http://192.168.x.x` 那个）。**也是第二阶段填**——得先有线烧一次才能从串口读到 IP。

## 分两阶段做（顺序不能反）

### 阶段 1：有线烧录 BEFORE 版

1. 填**填空 B**（`ver` 命令），**不要填 C 和 A**
2. 关串口监视器，在 `D:\100-days-embedded\day45-ota-upload` 下：

```
$env:PLATFORMIO_SETTING_CHECK_PLATFORMIO_INTERVAL="999999"
$env:PLATFORMIO_SETTING_ENABLE_TELEMETRY="No"
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload
```

3. 等 `Hash of data verified` + `[SUCCESS]`，开监视器按 RST
4. 看到 `FW: Day 45 - BEFORE OTA` + `>>> open: http://192.168.x.x`
5. 敲 `ver` → 回 `ver: Day 45 - BEFORE OTA` ✓
6. 记下那个 IP，关串口监视器

### 阶段 2：改标记，无线传 AFTER 版

1. 填**填空 C**（FW_TAG 改 AFTER）+ **填空 A**（platformio.ini 的 IP 改成刚才记的）
2. 不用数据线。确认板子还通着电、WiFi 还连着
3. 同一个目录下：

```
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -e ota -t upload
```

4. 等输出出现 `Writing at 0x...` 进度到 100%，最后 `[SUCCESS]`
5. 板子自动重启。开串口监视器，看到：
   - 开机 `FW: Day 45 - AFTER OTA` ✓
   - 敲 `ver` → `ver: Day 45 - AFTER OTA` ✓

**阶段 2 成功 = OTA 真成了**：你没插数据线，新代码自己跑起来了。

## 我替你搭好的前提（别改）

- `startOta()` 函数、loop 里连 WiFi 后只启动一次的 `otaStarted` 逻辑（Day16/20 的老骨架，一直没动）
- `[env:ota]` 环境：跟有线环境唯一的区别是 `upload_protocol = espota` + `upload_port` 从 COM6 换成 IP
- `FW_TAG` 常量、串口 `ver` 分支的壳、开机打印
- Day 31–44 全部功能原样保留

## 踩坑预告

- **OTA 失败 `Connect timeout`** → 十有八九 IP 填错了，或者板子不在同一个 WiFi。重启看 `>>> open:` 确认 IP 没变（DHCP 可能换了 IP）
- **板子和电脑必须同一网段**（连同一个路由器/热点）。电脑连手机热点、板子连家里 WiFi → 找不到
- **ESP32 只支持 2.4GHz**。热点是 5GHz 的话板子连不上，OTA 免谈
- **OTA 传一半断电** → 变砖风险。传的时候别断电，等 `[SUCCESS]`
- **改了 FW_TAG 但 OTA 后还是 BEFORE** → 忘记填 C 就传了，检查字符串再传一次

## 学到什么

学习ver 命令

## 复现命令

```
cd D:\100-days-embedded\day45-ota-upload

# 阶段1：有线烧 BEFORE
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -t upload

# 阶段2：改 FW_TAG + IP 后，无线烧 AFTER（不插数据线）
& "C:\Users\Z1349\.workbuddy\binaries\python\envs\default\Scripts\platformio.exe" run -e ota -t upload
```

串口命令：`ver` / `show` / `rgb` / `led on|off` / `demo on|off` / `wifi` / `reboot`。

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Esp.h>
#include "wifi_secrets.h"
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoOTA.h>
#include <time.h>          // Day 46：NTP 对时要用 struct tm / getLocalTime / strftime
#include <cstring>         // Day 49：strcpy 复制时间字符串
#include <esp_task_wdt.h>  // Day 61：任务看门狗

#define RGB_PIN 48

// 固件标记：开机打印，确认烧的是哪天哪版
const char* FW_TAG = "Day 62 - health panel";

// ==========================================================
// Day 55：自动休眠循环 —— 让板子自己「醒来干活 → 睡回去」
//   前几天都是敲 sleep / keywait 才睡（人盯着）；
//   真实电池设备是：醒来采一次数据 → 睡回去省电 → 到点再醒，没人管。
//   autoLoop 这个开关存在 RTC 内存里：跨睡不丢，按 RST 硬复位才清零。
// ==========================================================
// ---- Day 55 填空 A（1 行）：自动循环开关，睡醒后还在 ----
//   写法：RTC_DATA_ATTR bool autoLoop = false;
//   （用 RTC 不用普通 bool：普通变量睡醒归零，循环就断了）
// ---- 在这里写填空 A ----
RTC_DATA_ATTR bool autoLoop = false;

#define WORK_INTERVAL 8000    // 醒着干活 8 秒（留够时间看现象、敲 auto off）
#define SLEEP_SEC 5           // 每次睡 5 秒
unsigned long lastWorkMs = 0; // 上次开始干活的时间（普通变量，醒来归零正好）

// ==========================================================
// Day 56：低功耗采样记录器
//   昨天的自动循环"干活"是空转。今天派真活：
//   每次醒来采一次温度 → 存进 RTC 内存的数组 → 攒够 5 次
//   → 一口气打印上报（模拟电池节点攒一批数据再发）→ 清零重来
//   数组也要加 RTC_DATA_ATTR 才能跨睡保留，普通数组醒来就空了
// ==========================================================
#define BATCH_N 5                       // 攒够 5 个样本上报一次
// ---- Day 56 填空 A（2 行）：RTC 数组 + 计数 ----
//   第 1 行：RTC_DATA_ATTR float samples[BATCH_N];   ← 装温度的数组，跨睡不丢
//   第 2 行：RTC_DATA_ATTR int   sampleCount = 0;    ← 攒了几个，也跨睡
//   ⚠️ 两个都要加 RTC_DATA_ATTR，少一个循环就断
// ---- 在这里写填空 A ----
RTC_DATA_ATTR float samples[BATCH_N];
RTC_DATA_ATTR int sampleCount = 0;

// ==========================================================
// Day 57：给每个样本配一个时间戳 —— 温度 + 几点采的
//   真实传感器数据必须带时间，否则不知道这条温度是啥时候的。
//   时间存成字符串数组，每个样本一个 char[24]（够放 "2026-12-21 20:06:58"）。
//   ⚠️ 也要加 RTC_DATA_ATTR，跟温度数组一起跨睡保留，否则醒来时间丢了。
// ==========================================================
// ---- Day 57 填空 A（1 行）：RTC 时间字符串数组 ----
//   写法：RTC_DATA_ATTR char sampleTimes[BATCH_N][24];
//   [BATCH_N][24] = 5 行，每行 24 字符，跟 samples[BATCH_N] 一一对应
// ---- 在这里写填空 A ----
RTC_DATA_ATTR char sampleTimes[BATCH_N][24];

// ==========================================================
// Day 53：RTC 内存 —— 深度休眠也不断电的一小块 RAM
//   昨天说"睡醒变量全丢"，其实不全对：ESP32 有一小块 RTC 内存，
//   深睡期间保持供电，里面的变量睡醒还在（普通 RAM 才清零）。
//   但按 RST / EN 硬复位会清零 —— 这正是区分"睡醒"和"重启"的钥匙。
// ==========================================================
// ---- Day 53 填空 A（1 行）：声明一个睡不丢的计数器 wakeCount ----
//   写法：RTC_DATA_ATTR int wakeCount = 0;
//   RTC_DATA_ATTR 是 ESP32 专属修饰符，加在类型前面
// ---- 在这里写填空 A ----
RTC_DATA_ATTR int wakeCount = 0;


// ==========================================================
// Day 46：NTP 网络对时
//   板子连上 WiFi 后，向 pool.ntp.org 要当前的真实日期和时间，
//   存进 clockBuf 这个字符串。串口敲 time、网页 Live Data 都能看。
//   开机还没同步成功时，clockBuf 保持 "syncing..."。
// ==========================================================
// Day 57：clockBuf 也放进 RTC 内存 —— 深睡醒来保留上次对好的时间，
//         否则采样发生在 setup()，那时 NTP 还没重新对上，时间会是 syncing...
RTC_DATA_ATTR char clockBuf[32] = "syncing...";
unsigned long lastClockMs = 0;
void refreshClock();   // 前向声明：函数在下面定义，但前面就要用

// ==========================================================
// 闹钟（Day47 起，Day48 升级）
//   alarmH/alarmM  = 设定的闹钟时/分，-1 表示没设
//   alarmOnce      = true 只响一次 / false 每天重复
//   alarmFired     = 这一分钟有没有响过（防一分钟内重复开灯 60 次）
//   alarmLastMin   = 上次响的分钟，用来重置 alarmFired
//   Day48：这三个设定值存进 NVS，掉电重启还在
// ==========================================================
int alarmH = -1, alarmM = -1;
bool alarmOnce = false;
bool alarmFired = false;
int alarmLastMin = -1;

const char* WIFI_SSID = WIFI_SSID_NAME;
const char* WIFI_PASS = WIFI_PASSWORD;

WebServer server(80);

static const uint8_t MAX_LEVEL = 40;
const uint8_t COLORS[6][3] = {
  {1,0,0},{0,1,0},{0,0,1},{1,1,0},{0,1,1},{1,0,1}
};
const char* NAMES[6] = {"Red","Green","Blue","Yellow","Cyan","Purple"};

int  colorIdx  = 0;
bool breathing = true;
int  level = 0, step = 1;
unsigned long lastBreath = 0;
const int BREATH_INTERVAL = 15;
unsigned long bootMs = 0;
// Day 26：上次按 BOOT 的时刻。原来藏在 loop() 的 static 里，
// 今天 refreshOled() 也要用它算进度条，所以提到全局（跟 bootMs 一样）
unsigned long lastBtnMs = 0;
// Day 27：状态灯模式。false=原来的呼吸灯/告警快闪；true=灯按系统状态变色
bool rgbStatusMode = false;
bool rgbGradMode   = false;   // Day 28：温度渐变模式。true=灯随温度连续变色
bool rainbowMode   = false;   // Day 41：彩虹模式。true=6 色常亮慢换
// Day 29：灯模式编号 0=呼吸 1=状态灯 2=温度渐变。BOOT 短按循环切换
int rgbMode = 0;
// Day 35：模式编号 → 名字，只存这一份。网页按钮、OLED、串口查询都读它
//   （Day 31 时这张表藏在 page() 里面，今天挪到全局，大家共用）
// Day 41：加第 4 种模式 RAINBOW（6 色慢速轮换）
const char* MODE_NAMES[4] = {"BREATH", "STATUS", "GRAD", "RAINBOW"};
// Day 41：模式总数只从表里算一次 —— 加模式只改上面那行，这里自动跟着变
//   sizeof(整个数组) / sizeof(一个元素) = 元素个数
const int MODE_COUNT = sizeof(MODE_NAMES) / sizeof(MODE_NAMES[0]);
// Day 32：灯总开关 —— 「亮不亮」和「什么模式」是两件事！
//   rgbMode 决定按哪种花样亮，ledOn 决定到底亮不亮
//   关灯只动 ledOn，不动 rgbMode；这样 BOOT 切模式不会把灭掉的灯又点亮

bool ledOn = true;
// Day 34：自动演示模式 —— 敲 demo on 后，灯每 3 秒自己换一种模式
bool demoMode = false;
unsigned long lastDemoMs = 0;
const unsigned long DEMO_MS = 3000;
// Day 30：prefs 挪到这里 —— applyRgbMode() 今天要往 NVS 存模式，
//         变量声明必须写在用它的函数前面（原来在下面，所以挪上来）
Preferences prefs;
bool alert = false;         // Day 27：状态灯函数要用，声明挪到 showRgbStatus() 前面

// ==========================================================
// Day 60：复位原因与复位次数
//   bootReason 由 setup() 里的 esp_reset_reason() 填，串口 reset 命令随时查
//   resetCount 存 NVS：每次启动 +1，关电源再上电也还在
// ==========================================================
int resetCount = 0;
const char* bootReason = "unknown";

// ==========================================================
// Day 49：告警事件日志
//   每次温度越过阈值（alert false→true）记一条：当时温度 + NTP 时间
//   LOG_N 条环形缓冲：写满后覆盖最老的，串口敲 log 全部打印
//   Day 50：整个数组用 putBytes 存进 NVS，掉电重启还在
// ==========================================================
#define LOG_N 8
struct Event { float temp; char time[24]; bool alertOn; };
Event logs[LOG_N];
int logCount = 0, logPos = 0;

// Day 36：threshold 挪到这里 —— setThreshold() 要用它，声明必须在函数前面
float threshold = 38.0;

// ==========================================================
// Day 48 统一入口：saveAlarm() —— 把闹钟设定存进 NVS
//   跟 setLedOn() 一个套路：任何改了闹钟的地方都调它，存盘逻辑只有一份
//   prefs 已经 begin 过了（setup 里），这里直接用
// ==========================================================
void saveAlarm() {
  // ---- Day 48 填空 B（3 行）：把三个闹钟变量存进 NVS ----
  //   照 setLedOn() 里的 prefs.putBool("ledOn", on) 写：
  //   prefs.putInt  ("alarmH", alarmH);
  //   prefs.putInt  ("alarmM", alarmM);
  //   prefs.putBool ("alarmOnce", alarmOnce);
  //   key 名记牢，开机读回要用同样的 key
  // ---- 在这里写填空 B ----
  prefs.putInt("alarmH", alarmH);
  prefs.putInt("alarmM", alarmM);
  prefs.putBool("alarmOnce", alarmOnce);
}

// ==========================================================
// Day 50 统一入口：saveLogs() —— 把整个日志数组存进 NVS
//   跟 saveAlarm() 一个套路：任何改了日志的地方都调它，存盘逻辑只有一份
//   日志是数组，没法用 putInt 一条条存——用 putBytes 把整块内存原样写进去
//   prefs 已经 begin 过了（setup 里），这里直接用
// ==========================================================
void saveLogs() {
  // ---- Day 50 填空 A（3 行）：把日志数组和两个游标存进 NVS ----
  //   putBytes 用法：prefs.putBytes(key, 内存地址, 字节数)
  //   第 1 行：prefs.putBytes("logs", logs, sizeof(logs));   ← 整个数组一次性写
  //   第 2 行：prefs.putInt("logCount", logCount);           ← 存了几条
  //   第 3 行：prefs.putInt("logPos", logPos);               ← 下一条写在哪
  // ---- 在这里写填空 A ----
  prefs.putBytes("logs", logs, sizeof(logs));
  prefs.putInt("logCount", logCount);
  prefs.putInt("logPos", logPos);
}

// ==========================================================
// Day 59 统一入口：saveSamples() —— 把采样数组存进 NVS（Flash）
//   RTC 内存跨睡不丢，但按 RST 硬复位就清零；NVS 写进 Flash，
//   硬复位、掉电都还在。任何改了 samples / sampleTimes / sampleCount
//   的地方都调它，存盘逻辑只有一份（跟 saveLogs() 一个套路）。
// ==========================================================
void saveSamples() {
  // ---- Day 59 填空 A（3 行）：照 saveLogs() 写，把两个数组和计数存进 NVS ----
  //   第 1 行：prefs.putBytes("samples", samples, sizeof(samples));
  //   第 2 行：prefs.putBytes("sampleTimes", sampleTimes, sizeof(sampleTimes));
  //   第 3 行：prefs.putInt("sampleCount", sampleCount);
  //   ⚠️ 三个 key 要跟下面读回时的一一对应，别写错字
  // ---- 在这里写填空 A ----
  prefs.putBytes("samples", samples, sizeof(samples));
  prefs.putBytes("sampleTimes", sampleTimes, sizeof(sampleTimes));
  prefs.putInt("sampleCount", sampleCount);
}

// ==========================================================
// Day 49：logEvent(float t, bool on) —— 记一条告警事件
//   写进环形缓冲 logs[LOG_N]，写满覆盖最老的
//   on=true 越阈值 / on=false 退回正常，两个都记（完整时间线）
//   时间取 clockBuf（NTP 对好的），没对上时就记 "syncing..."
// ==========================================================
void logEvent(float t, bool on) {
  // ---- Day 49 填空 A（5 行）：把一条事件写进环形缓冲 ----
  //   第 1 行：logs[logPos].temp = t;                  ← 温度
  //   第 2 行：strcpy(logs[logPos].time, clockBuf);    ← 时间字符串（<cstring> 的 strcpy）
  //   第 3 行：logs[logPos].alertOn = on;              ← 越界还是恢复
  //   第 4 行：logPos = (logPos + 1) % LOG_N;          ← 环形：写满回到 0
  //   第 5 行：if (logCount < LOG_N) logCount++;       ← 条数最多到 LOG_N
  // ---- 在这里写填空 A ----
  logs[logPos].temp = t;
  strcpy(logs[logPos].time, clockBuf);
  logs[logPos].alertOn = on;
  logPos = (logPos + 1) % LOG_N;  
  if (logCount < LOG_N) {
    logCount++;
  }
  // ---- Day 50 填空 B（1 行）：记完就存盘，调统一入口 ----
  //   照串口设闹钟后那句 saveAlarm(); 写
  // ---- 在这里写填空 B ----
  saveLogs();
}

// ==========================================================
// Day 37：中断计数器
//   volatile：这个变量会被「中断服务函数」改，也可能被主循环读。
//             不加 volatile，编译器可能把它缓存到寄存器里，导致主循环
//             永远读到旧值 —— 这是中断最经典的坑。
//   IRAM_ATTR：中断函数必须放在 RAM 里（Flash 可能有缓存未命中，来不及响应）
// ==========================================================
volatile int irqCount = 0;             // 原始中断次数（抖动也算）
volatile int debouncedCount = 0;       // Day 38：消抖后的真实按键次数
volatile unsigned long lastIrqMs = 0;  // 上次被认作有效按键的时刻
const unsigned long DEBOUNCE_MS = 50; // 两次触发间隔小于 50ms = 抖动，忽略
// Day 39：双击检测 —— 同样用时间间隔，但阈值换成 300ms
volatile int doubleCount = 0;          // 双击次数
volatile unsigned long lastPressMs = 0;// 上次「有效按键」的时刻（消抖之后）
const unsigned long DOUBLE_MS = 300;   // 两次有效按键间隔 < 300ms = 双击
// Day 40：双击动作的标志位。中断里只置它，真正切灯留给主循环做
volatile bool doublePending = false;

void IRAM_ATTR onBootPress() {
  irqCount++;                          // 原始次数照旧 +1（抖动全记在这里）
  unsigned long now = millis();
  // ---- Day 38 的成果：50ms 消抖，判断是不是真按键 ----
  if (now - lastIrqMs >= DEBOUNCE_MS) {
    debouncedCount++;
    lastIrqMs = now;
    // ==========================================================
    // Day 39 填空 A（3 行）：在同一个 if 里加双击判断
    //   1. 如果 now - lastPressMs < DOUBLE_MS → doubleCount++
    //   2. 然后 lastPressMs = now（更新基准，不能漏！）
    //   注意：首次按键时 lastPressMs 是 0，now 很大，差值远超 300，不会误判
    // ==========================================================
    // ---- 在这里写填空 A ----
    if (now - lastPressMs < DOUBLE_MS) {
      doubleCount++;
      // ==========================================================
      // Day 40 填空 A（1 行）：双击时置标志位，通知主循环去切灯
      //   ⚠️ 这里绝对不能调 setLedOn()！它里面有 prefs.putBool 写 Flash，
      //      是慢操作，中断里做会卡死系统。中断里只做最快的事：置一个 bool。
      // ==========================================================
      // ---- 在这里写填空 A ----
      doublePending = true;
    }
    lastPressMs = now;
  }
}

// Day 27：把系统状态映射成 RGB 颜色。敲 `rgb on` 后，loop 里会调用它
//   1. WiFi 没连上      → 红 (MAX_LEVEL, 0, 0)
//   2. 温度告警 alert    → 黄 (MAX_LEVEL, MAX_LEVEL, 0)
//   3. 一切正常          → 绿 (0, MAX_LEVEL, 0)
void showRgbStatus() {
  if (WiFi.status() != WL_CONNECTED) {
    neopixelWrite(RGB_PIN, MAX_LEVEL, 0, 0);          // WiFi 断了 → 红
  } else if (alert) {
    neopixelWrite(RGB_PIN, MAX_LEVEL, MAX_LEVEL, 0);  // 温度告警 → 黄
  } else {
    neopixelWrite(RGB_PIN, 0, MAX_LEVEL, 0);          // 正常 → 绿
  }
}

// Day 28：温度渐变灯 —— 把温度这个连续数字变成颜色
//   凉(35°C)→蓝  热(45°C)→红，中间红蓝按比例混合（紫/粉过渡）
void showTempGradient() {
  float t = temperatureRead();
  float ratio = (t - 35.0) / (45.0 - 35.0);   // 35→0, 45→1
  if (ratio < 0) ratio = 0;
  if (ratio > 1) ratio = 1;

  int r = ratio * MAX_LEVEL;
  int g = 0;
  int b = (1 - ratio) * MAX_LEVEL;
  neopixelWrite(RGB_PIN, r, g, b);
}

// Day 33：统一改灯总开关的入口 —— 改变量 + 存 NVS 一次搞定
//   跟 Day 30 的 applyRgbMode() 一个套路：所有改 ledOn 的路都走这个函数，
//   存盘只写一处，串口/网页都不会漏
void setLedOn(bool on) {
  ledOn = on;
  // ==========================================================
  // Day 33 填空 A（1 行）：把新状态存进 NVS
  //   照 Day 24 的 prefs.putBool("idleOn", idleEnabled) 写：
  //   动作 put + 类型 Bool，key 用 "ledOn"，存的值就是形参 on
  // ==========================================================
  // ---- 在这里写填空 A ----
  prefs.putBool("ledOn", on);
}

// ==========================================================
// Day 43：demo 总开关的统一入口 —— 跟 setLedOn() 一个套路
//   现在串口 `demo on/off` 直接改 demoMode，网页还没有开关。
//   今天造一个入口：改变量 + 重置计时基准都在这里，串口和网页都调它。
//   为什么要重置 lastDemoMs：开演示后要等满一个 DEMO_MS 才切第一次，
//   不重置的话可能刚开就立刻切，看着像"刚开就跳了一下"。
// ==========================================================
void setDemo(bool on) {
  // ==========================================================
  // Day 43 填空 A（2 行）：改变量 + 重置计时基准
  //   第 1 行：demoMode = 形参 on
  //   第 2 行：lastDemoMs = millis()（跟 Day 34 填空 A 第 2 行一样）
  // ==========================================================
  // ---- 在这里写填空 A ----
  demoMode = on;
  lastDemoMs = millis();
}

// Day 36：统一改温度阈值的入口 —— 串口 th 和网页 /set 都走这里
//   跟 setLedOn() / applyRgbMode() 一个套路：改变量 + 存 NVS 只写一处
void setThreshold(float v) {
  if (v <= 20.0 || v >= 80.0) {          // 范围保护，两处调用共用
    Serial.println("th out of range (20-80)");
    return;
  }
  // ==========================================================
  // Day 36 填空 A（2 行）：改变量 + 存进 NVS
  //   第 1 行：把形参 v 赋给全局 threshold
  //   第 2 行：照 setLedOn 里 putBool 的写法，动作 put + 类型 Float，
  //           key 用 "th"，存的值就是 threshold
  // ==========================================================
  // ---- 在这里写填空 A ----
  threshold = v;
  prefs.putFloat("th", threshold);
  Serial.printf("threshold -> %.1f C (saved)\n", threshold);
}

// Day 29：把模式编号翻译成三个开关，保证串口/按键两条路一致
//   rgbMode: 0=呼吸 1=状态灯(Day27) 2=温度渐变(Day28)
void applyRgbMode() {
  rgbGradMode   = (rgbMode == 2);
  rgbStatusMode = (rgbMode == 1);
  breathing     = (rgbMode == 0);
  // ==========================================================
  // Day 41 填空 A（1 行）：模式 3 是彩虹，置 rainbowMode 开关
  //   照上面三行的样子写：rainbowMode = (判断条件);
  // ==========================================================
  // ---- 在这里写填空 A ----
  rainbowMode = (rgbMode == 3);
  // Day 35：模式名改从全局表取，不再写三元判断
  Serial.printf("light mode: %d (%s)\n", rgbMode, MODE_NAMES[rgbMode]);

  // ==========================================================
  // Day 30 填空 A（1 行）：把当前模式编号存进 NVS
  //   照 Day 23 的 prefs.putULong("idle", idleMs) 写：
  //   动作 put 换成 putInt，key 用 "rgbMode"，值就是 rgbMode
  //   放在这里的好处：串口 rgb 命令和 BOOT 短按都走这个函数，一处存全盖住
  // ==========================================================
  prefs.putInt("rgbMode", rgbMode);  // ---- 在这里写填空 A ----
}

// ---- 温度历史（Day 8 的环形数组）----
#define HIST_N 60
float hist[HIST_N];
int  histCount = 0, histPos = 0;
unsigned long lastSample = 0;
const unsigned long SAMPLE_MS = 2000;

// ---- Day 9 新增：阈值 + 滞回 + 状态 ----
// Day 36：threshold 已挪到文件前面（setThreshold 要用它），这里不再重复声明
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
const float HYST = 1.0;     // 滞回：低于 阈值-1 才解除，防止临界点反复跳
int oledPage = 0;              // 0=温度 1=曲线 2=系统
int pressCount = 0;            // BOOT 按过几次
// Day 21：多久没按 BOOT 就自动回首页。
// Day 22：从 const 改成「普通变量」—— 这样串口命令才能改它（const 是改不了的）
unsigned long idleMs = 5000;
// Day 24：空闲回首页的总开关。true=开着（跟昨天一样），false=关掉（放着不动也不回）
bool idleEnabled = true;

void applyLevel() {
  if (!breathing) { neopixelWrite(RGB_PIN, 0, 0, 0); return; }
  neopixelWrite(RGB_PIN,
                COLORS[colorIdx][0] * level,
                COLORS[colorIdx][1] * level,
                COLORS[colorIdx][2] * level);
}

// Day 41：彩虹模式 —— 6 色常亮，每 1.5 秒换一色（不呼吸、不渐灭）
//   复用最上面那张 COLORS[6][3] 表，跟呼吸灯同一套颜色，只是 level 拉满
void showRainbow() {
  static unsigned long lastColor = 0;
  if (millis() - lastColor >= 1500) {
    lastColor = millis();
    colorIdx = (colorIdx + 1) % 6;
  }
  neopixelWrite(RGB_PIN,
                COLORS[colorIdx][0] * MAX_LEVEL,
                COLORS[colorIdx][1] * MAX_LEVEL,
                COLORS[colorIdx][2] * MAX_LEVEL);
}

String page() {
  String s = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  s += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
  s += "<title>ESP32-S3 Monitor</title></head><body style='font-family:sans-serif'>";
  s += "<h2>ESP32-S3 Monitor</h2>";

  // 告警横幅
  s += "<div id='warn' style='font-size:22px;font-weight:bold'>checking...</div>";

  // Day 46：网络时钟显示行
  s += "<div id='clock' style='font-size:20px;padding:8px;background:#e8f4ff;margin:8px 0'>clock: syncing...</div>";

  // Day 47：闹钟状态显示行
  s += "<div id='alarm' style='font-size:20px;padding:8px;background:#fff4e0;margin:8px 0'>alarm: loading...</div>";

  // Day 49：最近告警日志显示行
  s += "<div id='log' style='font-size:18px;padding:8px;background:#ffe8e8;margin:8px 0'>last alert: none</div>";

  // Day 53：唤醒次数显示行（我写好容器，填空 D 负责往里填内容）
  s += "<div id='wake' style='font-size:18px;padding:8px;background:#e8ffe8;margin:8px 0'>wake: loading...</div>";

  // ==========================================================
  // Day 62 填空 A（1 行）：网页加一行「设备健康」显示框
  //   照上面 wake 那个 div 写：id 改成 'health'，初始文字随便写个 health: loading...
  //   背景色可以换个颜色（比如 #e8f0ff）区分开
  // ==========================================================
  // ---- 在这里写填空 A ----
  s += "<div id='health' style='font-size:18px;padding:8px;background:#e8f0ff;margin:8px 0'>health: loading...</div>";

  // ==========================================================
  // Day 51 填空 A（1 行）：加一个"下载日志 CSV"按钮，点一下跳到 /log.csv
  //   照上面 Threshold 表单那种标签写法，用一个 <a href='/log.csv'> 包一个 <button>
  //   按钮文字随便写，比如 "下载日志 CSV"，style 照抄别处的 button
  // ==========================================================
  // ---- 在这里写填空 A ----
  s += "<a href='/log.csv'><button style='font-size:18px;padding:12px 20px;margin:5px'>下载日志 CSV</button></a>";
  // Day 58：采样数据下载按钮（我写好，不用填）—— 点一下跳到 /samples.csv
  s += "<a href='/samples.csv'><button style='font-size:18px;padding:12px 20px;margin:5px'>下载采样 CSV</button></a>";

  // 阈值设置表单：填数字点 Set，会请求 /set?th=xx
  s += "<form action='/set'>Threshold: <input name='th' value='";
  s += String(threshold, 1);
  s += "' style='width:70px'> C <button>Set</button></form>";

  // Day 36：±1 按钮，直接请求 /set?th=当前值±1，仍走同一个 setThreshold()
  s += "<a href='/set?th=" + String(threshold - 1, 1) + "'><button style='font-size:20px;padding:8px 18px;margin:5px'>-1</button></a>";
  s += "<a href='/set?th=" + String(threshold + 1, 1) + "'><button style='font-size:20px;padding:8px 18px;margin:5px'>+1</button></a>";
  s += "<br>";

  for (int i = 0; i < 6; i++) {
    s += "<a href='/color?i=" + String(i) + "'>";
    s += "<button style='font-size:18px;padding:12px 20px;margin:5px'>" + String(NAMES[i]) + "</button></a>";
  }
  s += "<br><br><a href='/breath?on=1'><button style='font-size:18px;padding:12px 20px;margin:5px'>Breath ON</button></a>";
  s += "<a href='/breath?on=0'><button style='font-size:18px;padding:12px 20px;margin:5px'>Breath OFF</button></a>";
  s += "<a href='/off'><button style='font-size:18px;padding:12px 20px;margin:5px'>OFF</button></a>";

  // ==========================================================
  // Day 31 填空 A（2 行）：网页加三个「模式按钮」，走 /mode?m=0/1/2
  //   照上面那行颜色按钮的写法，用 MODE_NAMES 当按钮文字：
  //   第 1 行：for 循环变量 i 从 0 到 2（三种模式）
  //   第 2 行：s += "<a href='/mode?m=" + String(i) + "'>... 按钮 ...</a>";
  //            按钮文字用 MODE_NAMES[i]（数组我定义在下面）
  // ==========================================================
  

  // Day 35：MODE_NAMES 已挪到文件开头当全局表，这里直接用
  s += "<h3>Light Mode</h3>";
  // ==========================================================
  // Day 44 填空 C（2 行）：模式按钮也改成 onclick 不跳页
  //   for 循环已经写好了：i 从 0 到 MODE_COUNT-1
  //   里面只放一个 button，onclick="ctl('/mode?m=" + String(i) + "')"
  //   按钮文字还是 MODE_NAMES[i]
  //   提示：URL 里的数字用 String(i) 拼进去，别写死
  // ==========================================================
  for(int i=0;i<MODE_COUNT;i++){
    s += "<button onclick=\"ctl('/mode?m=" + String(i) + "')\" style='font-size:18px;padding:12px 20px;margin:5px'>" + String(MODE_NAMES[i]) + "</button>";
  }
  // ==========================================================
  // Day 44 填空 B（2 行）：DEMO 按钮改成「点了不跳页」
  //   原来：<a href='/demo?on=1'><button>...</button></a>  ← 整页跳
  //   现在：<button onclick="ctl('/demo?on=1')">...</button> ← 只发请求，页面不动
  //   照上面那两行抄，把 <a href> 和 </a> 去掉，button 上加 onclick="ctl('...')"
  //   on=0 是关，两个按钮分别写
  // ==========================================================
  // ---- 在这里写填空 B ----
  s += "<button onclick=\"ctl('/demo?on=1')\" style='font-size:18px;padding:12px 20px;margin:5px'>DEMO ON</button>";
  s += "<button onclick=\"ctl('/demo?on=0')\" style='font-size:18px;padding:12px 20px;margin:5px'>DEMO OFF</button>";
  // ==========================================================
  s += "<h3>Live Data</h3><div id='box'>loading...</div>";
  s += "<div id='lightStatus' style='font-size:18px;padding:8px;background:#eee;margin:8px 0'>light: loading...</div>";
  s += "<h3>Temp (last 2 min)</h3>";
  s += "<canvas id='cv' width='320' height='120' style='border:1px solid #aaa'></canvas>";

  s += "<script>"
       "function draw(a){var c=document.getElementById('cv');if(!c)return;"
       "var g=c.getContext('2d');g.clearRect(0,0,c.width,c.height);"
       "if(!a||a.length<2)return;"
       "var mn=Math.min.apply(null,a),mx=Math.max.apply(null,a);if(mx-mn<1){mx=mn+1;}"
       "g.beginPath();"
       "for(var i=0;i<a.length;i++){"
       "var x=2+i/(a.length-1)*(c.width-4);"
       "var y=c.height-4-(a[i]-mn)/(mx-mn)*(c.height-8);"
       "if(i==0)g.moveTo(x,y);else g.lineTo(x,y);}"
       "g.strokeStyle='#e33';g.lineWidth=2;g.stroke();}"
       // ==========================================================
       // Day 44 填空 A（1 行）：无刷新控制函数 ctl
       //   参数 u 是按钮要请求的 URL（如 /demo?on=1）
       //   两步：先用 fetch 发请求，等它回来再调 upd() 立刻刷新状态
       //   照 upd() 里 fetch('/api') 的写法，写成一行 JS 函数：
       //   "async function ctl(u){await fetch(u);upd();}"
       // ==========================================================
       // ---- 在这里写填空 A ----
       "async function ctl(u){await fetch(u);upd();}"
       "async function upd(){try{var r=await fetch('/api');var j=await r.json();"
       "var w=document.getElementById('warn');"
       "if(j.alert){w.innerHTML='&#9888; ALERT! Temp too high';w.style.color='#d00';}"
       "else{w.innerHTML='OK (temp below '+j.th+' C)';w.style.color='#080';}"
       "document.getElementById('box').innerHTML='Uptime: '+j.uptime+' s<br>Heap: '+j.heap+' B<br>"
       "WiFi RSSI: '+j.rssi+' dBm<br>Temp now: '+j.temp+' C<br>Now: '+j.color"
       "+(j.breathing?' (breathing)':' (solid)');"
       // ==========================================================
       // Day 42 填空 B（1 行）：更新 lightStatus 那行
       //   j.mode 是字符串（模式名），j.led / j.demo 是 0 或 1
       //   照 warn 那行的写法：先 getElementById，再写 innerHTML
       //   1 显示 ON、0 显示 OFF，用 ? : 三元
       // ==========================================================
       // ---- 在这里写填空 B ----
        "document.getElementById('lightStatus').innerHTML='light: '+j.mode+' | led '+(j.led?'ON':'OFF')+' | demo '+(j.demo?'ON':'OFF');"
       // ---- Day 46 填空 C（1 行）：把时钟显示到网页上 ----
       //   照上面 lightStatus 那行写：getElementById('clock').innerHTML = 'clock: '+j.clock
       //   整行用双引号包住，里面的 HTML/JS 用单引号
       // ---- 在这里写填空 C ----
       "document.getElementById('clock').innerHTML='clock: '+j.clock;"
       // ---- Day 47 填空 D（1 行）：把闹钟显示到网页上 ----
       //   照上面 clock 那行写：getElementById('alarm').innerHTML = 'alarm: '+j.alarm
       // ---- 在这里写填空 D ----
        "document.getElementById('alarm').innerHTML='alarm: '+j.alarm;"
       // ---- Day 49 填空 F（1 行）：把最近日志显示到网页上 ----
       //   照 alarm 那行写：getElementById('log').innerHTML = 'last alert: '+j.lastLog
       // ---- 在这里写填空 F ----
       "document.getElementById('log').innerHTML='last alert: '+j.lastLog;"
       // ---- Day 53 填空 D（1 行）：把唤醒次数显示到网页那行 ----
       //   照上面 log 那行写：getElementById('wake').innerHTML='wake: '+j.wake
       // ---- 在这里写填空 D ----
        "document.getElementById('wake').innerHTML='wake: '+j.wake;"
       // ==========================================================
       // Day 62 填空 C（1 行）：upd() 里把健康信息刷到 id='health' 那个框
       //   照上面 wake 那行写：先 getElementById('health').innerHTML=...
       //   把 'boot #'+j.boots、'reset: '+j.boot、'wake: '+j.wake、
       //   'samples: '+j.sample+'/5' 用 ' | ' 拼成一行
       //   ⚠️ 这行是 C++ 字符串，外层双引号、内层单引号，别混
       // ==========================================================
       // ---- 在这里写填空 C ----
        "document.getElementById('health').innerHTML='boot #'+j.boots+' | reset: '+j.boot+' | wake: '+j.wake+' | samples: '+j.sample+'/5';"
       "draw(j.hist);}catch(e){}}"
       "upd();setInterval(upd,2000);</script>";

  s += "</body></html>";
  return s;
}
// ---- Day 11 新增：串口命令处理 ----
String cmdBuf = "";
void handleCmd(String line) {
  line.trim();                          // 去掉末尾回车/空格
  if (line.length() == 0) return;
  if (line.startsWith("th ")) {
    float v = line.substring(3).toFloat();
    setThreshold(v);                    // Day 36：范围判断 + 改变量 + 存盘都在入口里
  } else if (line == "show") {
    Serial.printf("temp %.1f C | th %.1f | %s | heap %u B\n",
                  temperatureRead(), threshold,
                  alert ? "ALERT" : "OK", ESP.getFreeHeap());
  } else if (line == "time") {              // Day 46：查网络对时结果（我写好，当验收工具）
    refreshClock();
    Serial.printf("time: %s\n", clockBuf);
  } else if (line == "log") {               // Day 49：查告警事件日志
    if (logCount == 0) { Serial.println("log: empty (no alert yet)"); }
    else {
      // ---- Day 49 填空 D（5 行）：按时间顺序打印所有日志 ----
      //   环形缓冲最老的一条在下标 (logPos - logCount + LOG_N) % LOG_N
      //   从最老到最新打印 logCount 条，第 i 条下标 = (起点 + i) % LOG_N
      //   格式照这个：Serial.printf("%d. %s  %.1fC  %s\n", i+1, logs[k].time, logs[k].temp, logs[k].alertOn?"ON":"OFF");
      //   第 1 行：int start = (logPos - logCount + LOG_N) % LOG_N;
      //   第 2 行：for (int i = 0; i < logCount; i++) {
      //   第 3 行：  int k = (start + i) % LOG_N;
      //   第 4 行：  Serial.printf("%d. %s %.1fC %s\n", i+1, logs[k].time, logs[k].temp, logs[k].alertOn?"ON":"OFF"); }
      // ---- 在这里写填空 D ----
      int start = (logPos - logCount + LOG_N) % LOG_N;
      for (int i = 0; i < logCount; i++) {
        int k = (start + i) % LOG_N;
        Serial.printf("%d. %s  %.1fC  %s\n", i + 1, logs[k].time, logs[k].temp, logs[k].alertOn ? "ON" : "OFF");
      }
    }
  } else if (line == "alarm") {             // 查当前闹钟（含模式）
    if (alarmH < 0) Serial.println("alarm: off");
    else Serial.printf("alarm: %02d:%02d (%s)\n", alarmH, alarmM,
                       alarmOnce ? "once" : "daily");
  } else if (line == "alarm off") {         // 关闹钟
    alarmH = alarmM = -1;
    saveAlarm();
    Serial.println("alarm: off");
  } else if (line.startsWith("alarm ")) {   // 设闹钟：alarm 7 30 / alarm once 7 30
    // ---- Day 48 填空 C（6 行）：解析闹钟，支持可选的 once ----
    //   line 可能是 "alarm 7 30" 或 "alarm once 7 30"
    //   用 startsWith("alarm once") 判断模式（本身就是 true/false）
    //   解析时分还是老套路：indexOf(' ') 找第一个空格，lastIndexOf(' ') 找最后一个
    //   注意 once 版第一个空格后面是 "once 7"，要再找一次空格才是小时
    //   第 1 行：alarmOnce = line.startsWith("alarm once");
    //   第 2 行：int s2 = line.lastIndexOf(' ');              ← 最后空格（分之前）
    //   第 3 行：int s1 = line.lastIndexOf(' ', s2 - 1);      ← 倒数第二个空格（时之前）
    //   第 4 行：alarmH = line.substring(s1+1, s2).toInt();   ← 时
    //   第 5 行：alarmM = line.substring(s2+1).toInt();       ← 分
    //   第 6 行：saveAlarm();                                  ← 存盘（统一入口）
    //   打印那行我写在下面了
    // ---- 在这里写填空 C ----
    alarmOnce = line.startsWith("alarm once");
    int s2 = line.lastIndexOf(' ');
    int s1 = line.lastIndexOf(' ', s2 - 1);
    alarmH = line.substring(s1 + 1, s2).toInt();
    alarmM = line.substring(s2 + 1).toInt();
    saveAlarm();  
    alarmFired = false;
    alarmLastMin = -1;
    Serial.printf("alarm set: %02d:%02d (%s)\n", alarmH, alarmM,
                  alarmOnce ? "once" : "daily");
  } else if (line == "idle") {              // 不带数字就显示当前值和开关状态
    Serial.printf("idle now: %lu ms | switch %s\n", idleMs, idleEnabled ? "ON" : "OFF");
  } else if (line == "idle off" || line == "idle on") {
    idleEnabled = line == "idle on";  // Day 24 TODO 填空 B（1 行）：改开关变量
    prefs.putBool("idleOn", idleEnabled);  // Day 24 TODO 填空 B（1 行）：存进 NVS
    // ==========================================================
    // Day 24 TODO 填空 B（2 行）：改开关变量 + 存进 NVS
    // ==========================================================
    // 提示 1：`line == "idle on"` 这个比较本身就是 true/false，
    //         直接赋值给 idleEnabled 就行，不用写 if
    // 提示 2：存 NVS 照昨天 putULong 的形状 —— 动作 put + 类型 Bool，
    //         key 用 "idleOn"，存的值就是 idleEnabled
    // ==========================================================
  } else if (line.startsWith("idle ")) {
    unsigned long v = line.substring(5).toInt();// "idle " 是 5 个字符
    if (v > 0) {
      idleMs = v;// 把串口命令里的数字赋给 idleMs
      Serial.printf("idle -> %lu ms\n", idleMs);
      prefs.putULong("idle", idleMs);
    }
  } else if (line == "wifi" || line.startsWith("wifi ")) {   // 精确匹配，别把 wificlr 吞掉
    int s1 = line.indexOf(' ');
    if (s1 < 0) {                     // 不带参数：显示当前
      Serial.printf("wifi now: %s (RSSI %d dBm)\n", WiFi.SSID().c_str(), WiFi.RSSI());
      Serial.println("usage: wifi <ssid> <password>");
    } else {
      int s2 = line.lastIndexOf(' ');   // 用最后一个空格切：SSID 可带空格，密码放最后且不含空格
      if (s2 < 0) { Serial.println("usage: wifi <ssid> <password>"); return; }
      String nssid = line.substring(s1 + 1, s2); nssid.trim();
      String npass = line.substring(s2 + 1);     npass.trim();
      if (nssid.length() == 0 || npass.length() < 8) {
        Serial.println("bad args (password must be >= 8 chars)");
      } else {
        prefs.putString("ssid", nssid);
        prefs.putString("pass", npass);
        Serial.printf("wifi saved: %s, type reboot to apply\n", nssid.c_str());
      }
    }
  } else if (line == "rgb on" || line == "rgb off") {
    rgbMode = line == "rgb on" ? 1 : 0;     // Day 29：统一走模式编号
    applyRgbMode();
  } else if (line == "rgb grad") {
    rgbMode = 2;                            // Day 28：温度渐变模式
    applyRgbMode();
  } else if (line == "rgb") {
    // ==========================================================
    // Day 35 填空 B（1 行）：把下面那行三元判断整个替换成 MODE_NAMES[rgbMode]
    //   这样串口查询和 OLED 读的是同一张表，以后加模式只改一处
    // ==========================================================
    Serial.printf("rgb mode: %d (%s) | temp %.1f C | wifi %s | alert %s\n",
                  rgbMode,
                  MODE_NAMES[rgbMode],
                  temperatureRead(),
                  WiFi.status() == WL_CONNECTED ? "ON" : "OFF",
                  alert ? "YES" : "NO");
  } else if (line == "led on" || line == "led off") {
    // ==========================================================
    // Day 33 填空 B（1 行）：串口控制灯总开关
    //   跟上面 rgb 命令一个套路：调用 setLedOn()，参数是 line == "led on"
    //   （这个比较本身就是 true/false，直接传进去就行）
    // ==========================================================
    // ---- 在这里写填空 B ----
    setLedOn(line == "led on");
    Serial.printf("led -> %s\n", ledOn ? "ON" : "OFF");
  } else if (line == "demo") {
    Serial.printf("demo now: %s (every %lu ms)\n", demoMode ? "ON" : "OFF", DEMO_MS);
  } else if (line == "demo on" || line == "demo off") {
    // ==========================================================
    // Day 43 填空 B（1 行）：串口这条路也改走统一入口
    //   把原来直接改 demoMode / lastDemoMs 的两行删掉，
    //   换成一行 setDemo(...)，形参就是 line == "demo on"
    //   （跟 Day 33 串口 led on|off 调 setLedOn() 一模一样）
    // ==========================================================
    // ---- 在这里写填空 B ----
    setDemo(line == "demo on");
    Serial.printf("demo -> %s\n", demoMode ? "ON" : "OFF");
  } else if (line == "irq") {
    // Day 39 填空 B（1 行）：一行打印三个计数
    //   三个 %d，按顺序传 irqCount / debouncedCount / doubleCount
    //   比如 "irq raw: %d | deb: %d | dbl: %d\n"
    // ---- 在这里写填空 B ----
    Serial.printf("irq raw: %d | deb: %d | dbl: %d\n", irqCount, debouncedCount, doubleCount);
  } else if (line == "irqclr") {
    irqCount = 0;                       // 清零，方便重新数
    debouncedCount = 0;
    doubleCount = 0;                    // Day 39：双击也清
    lastIrqMs = 0;
    lastPressMs = 0;
    Serial.println("irq counters cleared");
  } else if (line == "wificlr") {      // 清掉存的，回到 wifi_secrets.h 那套
    prefs.remove("ssid"); prefs.remove("pass");
    Serial.println("wifi config cleared, reboot to use wifi_secrets.h");
  } else if (line == "reboot") {
    Serial.println("rebooting...");
    delay(300);
    ESP.restart();
  } else if (line.startsWith("sleep ")) {
    // ==========================================================
    // Day 52 填空 A（4 行）：定时休眠 N 秒后自动唤醒
    //   第 1 行：int sec = line.substring(6).toInt();      ← 取 "sleep " 后面的数字
    //   第 2 行：Serial.printf("sleeping %d s...\n", sec); ← 打印，给你看
    //   第 3 行：esp_sleep_enable_timer_wakeup(sec * 1000000ULL);  ← 设唤醒定时器（微秒）
    //   第 4 行：esp_deep_sleep_start();                   ← 进入休眠（这行之后代码不再往下走）
    //   注意：单位为微秒，1 秒 = 1000000 微秒，ULL 是整数后缀别丢
    // ==========================================================
    // ---- 在这里写填空 A ----
    int sec = line.substring(6).toInt();
    Serial.printf("sleeping %d s...\n", sec);
    esp_sleep_enable_timer_wakeup(sec * 1000000ULL);
    esp_deep_sleep_start();
  } else if (line == "keywait") {
    // ==========================================================
    // Day 54 填空 A（3 行）：按 BOOT 键唤醒的休眠
    //   BOOT 键 = GPIO0，平时高电平，按下变低（低电平触发唤醒）
    //   第 1 行：Serial.println("waiting for BOOT key to wake...");  ← 先打印，睡了就没机会了
    //   第 2 行：esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0);  ← 使能 GPIO0 低电平唤醒
    //   第 3 行：esp_deep_sleep_start();                       ← 睡过去，等按键叫醒
    //   注意：ext0 唤醒电平填 0（低），因为按键按下是低电平
    // ==========================================================
    // ---- 在这里写填空 A ----
    Serial.println("waiting for BOOT key to wake...");
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0);
    esp_deep_sleep_start();
  } else if (line == "wake") {              // Day 53：随时查唤醒次数（我写好，当验收工具）
    Serial.printf("wake count: %d (RTC memory)\n", wakeCount);
  } else if (line == "samples") {           // Day 57/59：查已攒的样本（带时间，我写好，当验收工具）
    Serial.printf("samples: %d/%d (RTC+NVS)\n", sampleCount, BATCH_N);
    for (int i = 0; i < sampleCount; i++) Serial.printf("  #%d: %s  %.1f C\n", i+1, sampleTimes[i], samples[i]);
  } else if (line == "clear") {             // Day 59：清空 NVS 里的样本（我写好，当验收工具）
    sampleCount = 0;
    saveSamples();
    Serial.println("samples cleared in NVS");
  } else if (line == "reset") {             // Day 60：随时查本次复位原因和累计次数（我写好）
    Serial.printf("reset reason: %s, boot #%d (NVS)\n", bootReason, resetCount);
  } else if (line == "restart") {           // Day 60：软件复位，制造一次 ESP_RST_SW（填空 C）
    Serial.println("restarting by esp_restart()...");
    // ---- Day 60 填空 C（1 行）：软件复位 ----
    //   写法：esp_restart();
    //   调用后程序立刻从头跑 setup，届时 esp_reset_reason() 会返回 ESP_RST_SW
    // ---- 在这里写填空 C ----
    esp_restart();
  } else if (line == "hang") {              // Day 61：故意卡死，让看门狗来救（填空 C）
    Serial.println("hanging on purpose, watchdog will reboot in ~5s...");
    Serial.flush();
    // ---- Day 61 填空 C（1 行）：卡住不返回，让 loop 回不到喂狗那行 ----
    //   写法：while (true) delay(10);
    //   delay 会让出 CPU，但 handleCmd 永远不返回 → loop 里的喂狗执行不到
    //   5 秒后看门狗超时 → 自动重启 → 开机打印 WDT/PANIC
    // ---- 在这里写填空 C ----
    while (true) delay(10);
  } else if (line == "auto on") {
    // Day 55：开自动循环（我写好）
    autoLoop = true;
    lastWorkMs = millis();
    Serial.println("auto loop ON: work 8s -> sleep 5s -> repeat");
  } else if (line == "auto off") {
    autoLoop = false;                       // Day 55：关掉，板子就不再自己睡
    Serial.println("auto loop OFF");
  } else if (line == "ver") {
    // ==========================================================
    // Day 45 填空 B（1 行）：打印固件版本标记
    //   直接用 Serial.printf 打印 FW_TAG，照 setup() 里那行 "FW: %s" 写
    // ==========================================================
    // ---- 在这里写填空 B ----
    Serial.printf("\nver: %s\n", FW_TAG);
  } else {
    Serial.println("unknown cmd. try: show / th <num> / idle <ms> / sleep <sec> / reboot / ver");
  }
}
void refreshOled() {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0);

  if (oledPage == 0) {                       // 页 1/3：大字温度
    oled.println("== TEMP ==");
    oled.setTextSize(2);
    oled.printf("%.1f C\n", temperatureRead());
    oled.setTextSize(1);
    oled.printf("th    %.1f C\n", threshold);
    oled.println(alert ? "!! ALERT !!" : "status OK");
    oled.println("BOOT -> next page");

    // ==========================================================
    // Day 26 填空（共 4 行）：在温度页底部画一条"空闲计时条"
    //   条越长 = 距离回首页越近（elapsed 越大，条越长）
    //   屏幕底部 y=56 起还有 8 像素，x 从 0 到 127
    //
    // 已给你：elapsed = millis() - lastBtnMs（距上次按键过了多久）
    // 填空 1（3 行）：把 elapsed 换算成 0~127 的像素宽 w
    //   - 先算比例：elapsed / idleMs（整数相除会得到 0，要先转成 float）
    //   - 比例超过 1 就当 1（别让 w 超出屏幕）
    //   - w = 比例 * 127，转成 int
    // 填空 2（1 行）：oled.fillRect(0, 56, w, 6, SSD1306_WHITE)
    //
    // idleEnabled 为 false 时不画 —— 已经用 if 包好了，不用管
    // 验收技巧：按 RST 后 millis() 从 0 走，条会从空慢慢涨满
    // ==========================================================
    if (idleEnabled) {
      unsigned long elapsed = millis() - lastBtnMs;
      // ---- 在这里写填空 1（3 行）和填空 2（1 行）----
      int w = (elapsed / (float)idleMs) * 127.0f;
      if (w > 127) w = 127;
      oled.fillRect(0, 56, w, 6, SSD1306_WHITE);

    }

  } else if (oledPage == 1) {               // 页 2/3：全屏曲线
    oled.println("== CHART / 2min ==");
    if (histCount > 1) {
      float mn = 200, mx = -50;
      for (int i = 0; i < histCount; i++) {
        float v = hist[(histPos - histCount + i + HIST_N) % HIST_N];
        if (v < mn) mn = v;
        if (v > mx) mx = v;
      }
      if (mx - mn < 0.5) mx = mn + 0.5;
      int lastX = 0, lastY = 0;
      for (int i = 0; i < histCount; i++) {
        int k = (histPos - histCount + i + HIST_N) % HIST_N;
        int x = 2 + i * 124 / (histCount - 1);
        int y = 63 - (int)((hist[k] - mn) / (mx - mn) * 50);
        if (i > 0) oled.drawLine(lastX, lastY, x, y, SSD1306_WHITE);
        lastX = x; lastY = y;
      }
    }

  } else {                                  // 页 3/3：系统信息
    oled.println("== SYSTEM ==");
    oled.println(WiFi.status() == WL_CONNECTED ? "WiFi connected" : "WiFi offline");
    oled.printf("IP   %s\n", WiFi.localIP().toString().c_str());
    oled.printf("up   %u s\n", (millis() - bootMs) / 1000);
    oled.printf("idle %lu ms\n", idleMs);
    oled.printf("idle %s\n", idleEnabled ? "ON" : "OFF");
    // Day 35：删掉了 RSSI / heap 两行（串口仍能查），腾出 2 行给灯状态

    // ==========================================================
    // Day 35 填空 A（2 行）：把灯的状态也搬上屏幕
    //   第 1 行：模式名从全局表取 —— MODE_NAMES[rgbMode]
    //   第 2 行：ledOn / demoMode 都是 bool，照上面 idle 那行变 ON/OFF 字符串
    //   标签自己定，比如 "light %s\n" 和 "led %s demo %s\n"
    // ==========================================================
    oled.printf("light %s\n", MODE_NAMES[rgbMode]);
    oled.printf("led %s demo %s\n", ledOn ? "ON" : "OFF", demoMode ? "ON" : "OFF");

    // ==========================================================
    // Day 25 填空 A（1 行）：在系统页显示空闲时间 idleMs
    //   照串口那行写 oled.printf，格式符用 %lu（idleMs 是 unsigned long）
    //   标签自己定，比如 "idle %lu ms\n"
    // ==========================================================
    oled.printf("idle %lu ms\n", idleMs);
    // ==========================================================
    // Day 25 填空 B（1 行）：在系统页显示开关状态 idleEnabled
    //   串口昨天用 idleEnabled ? "ON" : "OFF" 把 bool 变成字符串，这里照抄
    //   字符串用 %s 接
    // ==========================================================
  }

  oled.setTextSize(1);
  oled.setCursor(104, 0);
  oled.printf("%d/3", oledPage + 1);
  oled.display();
}



void handleApi() {
  String j = "{";
  j += "\"uptime\":"    + String((millis() - bootMs) / 1000);
  j += ",\"heap\":"     + String(ESP.getFreeHeap());
  j += ",\"rssi\":"     + String(WiFi.RSSI());
  j += ",\"temp\":"     + String(temperatureRead(), 1);
  j += ",\"th\":"       + String(threshold, 1);
  j += ",\"alert\":"    + String(alert ? 1 : 0);
  j += ",\"color\":\""  + String(NAMES[colorIdx]) + "\"";
  j += ",\"breathing\":" + String(breathing ? 1 : 0);
  // ==========================================================
  // Day 42 填空 A（3 行）：把灯模式 / 总开关 / 演示状态加进 API
  //   照上面 "breathing" 那行的写法：
  //   1. mode  → 字符串，用 MODE_NAMES[rgbMode]（今天新增的灯模式名）
  //   2. led   → 数字，ledOn 为 true 给 1 否则 0（照 alert 那行三元）
  //   3. demo  → 数字，demoMode 为 true 给 1 否则 0
  //   注意：JSON 字符串值要加引号，数字不用 —— 看 color 和 breathing 的区别
  // ==========================================================
  // ---- 在这里写填空 A ----
  j += ",\"mode\":\"" + String(MODE_NAMES[rgbMode]) + "\"";
  j += ",\"led\":" + String(ledOn ? 1 : 0);
  j += ",\"demo\":" + String(demoMode ? 1 : 0);
  // ---- Day 46 填空 B（1 行）：把 clockBuf 加进 API ----
  //   照上面 color 那行写：key 是 "clock"，值是 clockBuf（字符串，要带引号）
  //   j += ",\"clock\":\"" + String(???) + "\"";
  // ---- 在这里写填空 B ----
  j += ",\"clock\":\"" + String(clockBuf) + "\"";
  // ---- Day 47 填空 C（4 行）：把闹钟状态加进 API ----
  //   设了闹钟 → 字符串 "07:30"；没设 → 字符串 "off"
  //   写法：先 String a = "off"; if (alarmH >= 0) { a = String(alarmH) + ":" + String(alarmM); }
  //   再照 clock 那行：j += ",\"alarm\":\"" + a + "\"";
  // ---- 在这里写填空 C ----
  String a = "off";
  if (alarmH >= 0) {
    a = String(alarmH) + ":" + String(alarmM);
    // ---- Day 48 填空 E（1 行）：设了闹钟时，把模式拼到时间后面 ----
    //   照这个形状：a += alarmOnce ? " (once)" : " (daily)";
    // ---- 在这里写填空 E ----
    a += alarmOnce ? " (once)" : " (daily)";
  }
  j += ",\"alarm\":\"" + a + "\"";  
  // ---- Day 49 填空 E（4 行）：把最近一条告警日志加进 API ----
  //   有日志 → 字符串 "12-13 20:55:30 39.2C ON"；没日志 → "none"
  //   最近一条下标 = (logPos - 1 + LOG_N) % LOG_N
  //   写法：String lg = "none"; if (logCount>0) { int k=(logPos-1+LOG_N)%LOG_N; lg = String(logs[k].time) + " " + String(logs[k].temp,1) + "C"; }
  //   再 j += ",\"lastLog\":\"" + lg + "\"";
  // ---- 在这里写填空 E ----
  String lg = "none";
  if (logCount > 0) {
    int k = (logPos - 1 + LOG_N) % LOG_N;
    lg = String(logs[k].time) + " " + String(logs[k].temp, 1) + "C " + (logs[k].alertOn ? "ON" : "OFF");
  }
  j += ",\"lastLog\":\"" + lg + "\"";
  // ---- Day 53 填空 C（1 行）：把唤醒次数加进 API ----
  //   照 "demo" 那行写：key 是 "wake"，值是 wakeCount（数字，不用引号）
  // ---- 在这里写填空 C ----
  j += ",\"wake\":" + String(wakeCount);
  // ==========================================================
  // Day 62 填空 B（3 行）：把复位原因、复位次数、已攒样本数加进 /api
  //   1. boot   → 字符串 bootReason（照 "clock" 那行，要带引号）
  //   2. boots  → 数字 resetCount（照 "wake" 那行，不用引号）
  //   3. sample → 数字 sampleCount（同上）
  //   ⚠️ 字段 key 名要跟填空 C 里 j.xxx 对得上
  // ==========================================================
  // ---- 在这里写填空 B ----
  j += ",\"boot\":\"" + String(bootReason) + "\"";
  j += ",\"boots\":" + String(resetCount);
  j += ",\"sample\":" + String(sampleCount);
  j += ",\"hist\":[";
  for (int i = 0; i < histCount; i++) {
    int k = (histPos - histCount + i + HIST_N) % HIST_N;
    if (i) j += ",";
    j += String(hist[k], 1);
  }
  j += "]}";
  server.send(200, "application/json", j);
}

void sendHome() {
  server.sendHeader("Location", "/");
  server.send(303);
}

// ==========================================================
// Day 51：handleLogCsv() —— 把告警日志导成 CSV 文件让浏览器下载
//   CSV 就是逗号分隔的纯文本，每行一条记录，Excel 直接能开
//   跟 /api 一样是环形遍历，但输出成 CSV 而不是 JSON
// ==========================================================
void handleLogCsv() {
  // ---- Day 51 填空 C（1 行）：告诉浏览器"这是个要下载的文件" ----
  //   server.sendHeader("名字", "值") —— 照下面提示里的写
  //   让浏览器把响应存成 alog.csv，而不是直接显示在页面上
  // ---- 在这里写填空 C ----
  server.sendHeader("Content-Disposition", "attachment; filename=\"alog.csv\"");

  String csv = "time,temp,state\n";   // 表头行

  // ---- Day 51 填空 B（核心，5 行）：按时间顺序把日志拼成 CSV ----
  //   环形遍历，跟串口 log 命令那套一样：
  //   第 1 行：int start = (logPos - logCount + LOG_N) % LOG_N;
  //   第 2 行：for (int i = 0; i < logCount; i++) {
  //   第 3 行：  int k = (start + i) % LOG_N;
  //   第 4 行：  csv += String(logs[k].time) + "," + String(logs[k].temp, 1) + "," + (logs[k].alertOn ? "ON" : "OFF") + "\n"; }
  //   提示：三条数据用逗号隔开，末尾 \n 换行；temp 保留 1 位小数
  // ---- 在这里写填空 B ----
  int start = (logPos - logCount + LOG_N) % LOG_N;
  for (int i = 0; i < logCount; i++) {
    int k = (start + i) % LOG_N;
    csv += String(logs[k].time) + "," + String(logs[k].temp, 1) + "," + (logs[k].alertOn ? "ON" : "OFF") + "\n";
  }

  server.send(200, "text/csv", csv);   // 我写好了，不用填
}

// ==========================================================
// Day 58：handleSamplesCsv() —— 把采样数据导成 CSV 下载
//   跟 Day51 的日志 CSV 一个套路，但采样数组不是环形：
//   样本就存在 samples[0..sampleCount-1]，顺序遍历即可，不用环形换算
//   每条 = 时间 + 温度，正好是 Day57 配对好的两个数组
// ==========================================================
void handleSamplesCsv() {
  // ---- Day 58 填空 C（1 行）：告诉浏览器下载成 samples.csv ----
  //   照 Day51 的 server.sendHeader(...) 那行写，文件名换成 samples.csv
  // ---- 在这里写填空 C ----
  server.sendHeader("Content-Disposition", "attachment; filename=\"samples.csv\"");

  String csv = "time,temp\n";   // 表头：两列

  // ---- Day 58 填空 B（3 行）：把攒的样本拼成 CSV 行 ----
  //   第 1 行：for (int i = 0; i < sampleCount; i++) {
  //   第 2 行：  csv += String(sampleTimes[i]) + "," + String(samples[i], 1) + "\n"; }
  //   提示：时间 + 逗号 + 温度(1位小数) + 换行；两个数组同下标 i
  // ---- 在这里写填空 B ----
  for (int i = 0; i < sampleCount; i++) {
    csv += String(sampleTimes[i]) + "," + String(samples[i], 1) + "\n";
  }

  server.send(200, "text/csv", csv);   // 我写好了，不用填
}

// ==========================================================
// Day 48 核心：checkAlarm(struct tm &ti)
//   在 Day47 基础上加"一次性"模式：alarmOnce=true 时，响过就清掉闹钟
//   ti.tm_hour / ti.tm_min 是当前的时和分（0-23 / 0-59）
// ==========================================================
void checkAlarm(struct tm &ti) {
  if (alarmH < 0) return;                 // 没设闹钟，直接退出
  if (ti.tm_hour == alarmH && ti.tm_min == alarmM && !alarmFired) {
    alarmFired = true;
    setLedOn(true);                        // 走统一入口开灯
    Serial.println("ALARM! light ON");
    // ---- Day 48 填空 A（4 行）：一次性闹钟响过后，清掉闹钟并存盘 ----
    //   昨天思考题的答案就在这儿：
    //   第 1 行：if (alarmOnce) {
    //   第 2 行：  alarmH = -1; alarmM = -1;   // 清掉，checkAlarm 开头会直接退出
    //   第 3 行：  saveAlarm();                // 走统一入口存盘（填空 B 写好它就生效）
    //   第 4 行：  Serial.println("alarm cleared (once)"); }
    // ---- 在这里写填空 A ----
    if (alarmOnce) {
      alarmH = -1; alarmM = -1;   // 清掉，checkAlarm 开头会直接退出
      saveAlarm();                // 走统一入口存盘（填空 B 写好它就生效）
      Serial.println("alarm cleared (once)");
    }
  }

  // 分钟数变了就重置"已响"标记（我写好，不用填）
  if (ti.tm_min != alarmLastMin) { alarmFired = false; alarmLastMin = ti.tm_min; }
}

// Day 46 核心：refreshClock() —— 把网络时间写进 clockBuf
//   每 1 秒刷一次就够（没必要每个 loop 都刷，NTP 时间本来就是秒级）
//   getLocalTime(&ti)：把 NTP 同步好的时间填进 struct tm
//     返回 true  = 同步成功了，能用
//     返回 false = 还没对上时（刚开机），保持 "syncing..."
//   strftime：把 struct tm 按格式打成字符串，跟 printf 类似的写法
//     %Y 年  %m 月  %d 日  %H 时  %M 分  %S 秒
// ==========================================================
void refreshClock() {
  if (millis() - lastClockMs < 1000) return;
  lastClockMs = millis();
  struct tm ti;
  // ---- Day 46 填空 A（2 行）：对上时间就格式化进 clockBuf ----
  //   第 1 行：if (getLocalTime(&ti)) {
  //   第 2 行：  strftime(clockBuf, sizeof(clockBuf), "%Y-%m-%d %H:%M:%S", &ti); }
  //   花括号别漏；格式串照抄上面那个，双引号别丢
  // ---- 在这里写填空 A ----
  if (getLocalTime(&ti)) {
    strftime(clockBuf, sizeof(clockBuf), "%Y-%m-%d %H:%M:%S", &ti);
    checkAlarm(ti);   // Day 47：对上时间后每秒查一次闹钟
  }
}

// ---- Day 20：把「连上 WiFi 之后才能做的事」单独装进一个函数 ----
// 这个函数我写好了，你不用改。今天你只负责在 loop() 里决定：
//   什么时候调用它、以及调用几次。
void startOta() {
  Serial.print(">>> open: http://");
  Serial.println(WiFi.localIP());
  ArduinoOTA.setHostname("esp32-s3-ota");
  ArduinoOTA.onStart([]() { Serial.println("OTA start"); });
  ArduinoOTA.onEnd([]()   { Serial.println("\nOTA done, rebooting"); });
  ArduinoOTA.onProgress([](unsigned int p, unsigned int t) {
    Serial.printf("OTA: %u%%\r", p * 100 / t);
  });
  ArduinoOTA.onError([](ota_error_t e) { Serial.printf("OTA Error[%u]\n", e); });
  ArduinoOTA.begin();
  Serial.println("OTA ready");
}

void setup() {
  Serial.begin(115200);
  delay(500);
  prefs.begin("cfg", false);   // Day 59：NVS 要提前打开，后面读回/保存样本都要用

  // ==========================================================
  // Day 60 填空 A（5 行）：开机先问芯片「这次是怎么重启的？」
  //   新函数 esp_reset_reason() 返回复位原因，跟前几天的
  //   esp_sleep_get_wakeup_cause()（谁叫醒的）不是一回事：
  //   第 1 行：esp_reset_reason_t rr = esp_reset_reason();
  //   第 2 行：if (rr == ESP_RST_POWERON) bootReason = "POWERON";   ← 上电/掉电重插
  //   第 3 行：else if (rr == ESP_RST_EXT) bootReason = "EXT(RST)";  ← 按 RST 键
  //   第 4 行：else if (rr == ESP_RST_SW) bootReason = "SW";         ← esp_restart() 软件复位
  //   第 5 行：else if (rr == ESP_RST_DEEPSLEEP) bootReason = "DEEPSLEEP"; ← 深睡醒来重启
  //   最后再补一行 else bootReason = "OTHER";（看门狗 WDT 等归这类）
  //   ⚠️ 下面填空 B 要用 bootReason 打印，先赋值再打印
  // ==========================================================
  // ---- 在这里写填空 A ----
  esp_reset_reason_t rr = esp_reset_reason();
  if (rr == ESP_RST_POWERON) bootReason = "POWERON";
  else if (rr == ESP_RST_EXT) bootReason = "EXT(RST)";
  else if (rr == ESP_RST_SW) bootReason = "SW";
  else if (rr == ESP_RST_DEEPSLEEP) bootReason = "DEEPSLEEP";
  else if (rr == ESP_RST_TASK_WDT || rr == ESP_RST_INT_WDT || rr == ESP_RST_WDT || rr == ESP_RST_PANIC) bootReason = "WDT/PANIC";  // Day 61：把看门狗/异常重启单独认出来（我写好）
  else bootReason = "OTHER";

  // ==========================================================
  // Day 60 填空 B（2 行）：复位次数 +1 并存进 NVS
  //   放 prefs.begin 之后：先读上次的次数，+1，再存回去
  //   第 1 行：resetCount = prefs.getInt("resetCount", 0) + 1;
  //   第 2 行：prefs.putInt("resetCount", resetCount);
  //   ⚠️ 上次 Day59 的 putInt 就是这么写的，只是 key 换个名字
  // ==========================================================
  // ---- 在这里写填空 B ----
  resetCount = prefs.getInt("resetCount", 0) + 1;
  prefs.putInt("resetCount", resetCount);
  Serial.printf("=== boot #%d, reset reason: %s ===\n", resetCount, bootReason);

  // ==========================================================
  // Day 61 填空 A（1 行）：把当前 loop 任务纳入看门狗监控名单
  //   这块板子的 Arduino core 默认已开 5 秒超时 + 超时重启，
  //   所以不用自己 init，只需把 loop 任务登记进去：
  //   写法：esp_task_wdt_add(NULL);   ← NULL = 当前任务
  //   ⚠️ 登记之后必须在 loop() 里定时喂狗，不然正常跑着也会被咬
  // ==========================================================
  // ---- 在这里写填空 A ----
  esp_task_wdt_add(NULL);

  // ==========================================================
  // Day 52 填空 B（3 行）：判断是"正常开机"还是"Deep Sleep 睡醒"
  //   Deep Sleep 唤醒后程序从头跑 setup（像重启），但内存变量全丢
  //   靠 esp_sleep_get_wakeup_cause() 读唤醒原因区分：
  //   第 1 行：esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  //   第 2 行：if (cause == ESP_SLEEP_WAKEUP_TIMER) Serial.println("=== WAKE from deep sleep ===");
  //   第 3 行：else Serial.println("=== cold boot ===");
  //   （唤醒原因还有 ESP_SLEEP_WAKEUP_EXT0 等，今天只用定时器这一种）
  // ==========================================================
  // ---- 在这里写填空 B ----
  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();  

  // ==========================================================
  // Day 54 填空 B（3 行）：三种唤醒原因分开打印
  //   今天多了一种按键唤醒，所以不能再用 else 一锅端了
  //   第 1 行：if (cause == ESP_SLEEP_WAKEUP_TIMER) Serial.println("=== WAKE by timer ===");
  //   第 2 行：else if (cause == ESP_SLEEP_WAKEUP_EXT0) Serial.println("=== WAKE by BOOT key ===");
  //   第 3 行：else Serial.println("=== cold boot ===");
  //   ⚠️ 顺序：TIMER 和 EXT0 都要写在 cold boot 的 else 前面
  // ==========================================================
  // ---- 在这里写填空 B ----
  if (cause == ESP_SLEEP_WAKEUP_TIMER) Serial.println("=== WAKE by timer ===");
  else if (cause == ESP_SLEEP_WAKEUP_EXT0) Serial.println("=== WAKE by BOOT key ===");
  else Serial.println("=== cold boot ==="); 

  // ==========================================================
  // Day 54 填空 C（1 行）：把按键唤醒也计入 wakeCount
  //   昨天只数定时器唤醒：if (cause == ESP_SLEEP_WAKEUP_TIMER) wakeCount++;
  //   今天多了按键唤醒，两种都该 +1 → 用 || 把两个条件连起来
  //   冷启动（cold boot）不能加
  //   写法：if (cause == ... || cause == ...) wakeCount++;
  // ==========================================================
  // ---- 在这里写填空 C ----
  if (cause == ESP_SLEEP_WAKEUP_TIMER || cause == ESP_SLEEP_WAKEUP_EXT0) wakeCount++;

  Serial.printf("wake count: %d\n", wakeCount);

  // ==========================================================
  // Day 59 填空 B（3 行）：开机/睡醒先从 NVS 把上次的样本读回来
  //   放在采样之前：先恢复，再采新的一条，才不会把刚采的覆盖掉
  //   照 Day 50 的 getBytes 写，把填空 A 的 put 全换成 get：
  //   第 1 行：prefs.getBytes("samples", samples, sizeof(samples));
  //   第 2 行：prefs.getBytes("sampleTimes", sampleTimes, sizeof(sampleTimes));
  //   第 3 行：sampleCount = prefs.getInt("sampleCount", 0);   ← 没存过默认 0
  //   ⚠️ 冷启动时 RTC 数组是空的，靠这三行把数据救回来；
  //      深睡醒来 RTC 里本来就有，读回同样的值也无害
  // ==========================================================
  // ---- 在这里写填空 B ----
  prefs.getBytes("samples", samples, sizeof(samples));
  prefs.getBytes("sampleTimes", sampleTimes, sizeof(sampleTimes));
  sampleCount = prefs.getInt("sampleCount", 0);
  Serial.printf("samples restored from NVS: %d/%d\n", sampleCount, BATCH_N);

  // ==========================================================
  // Day 57 填空 B（1 行）：存温度的同时，把当前时间也存进去
  //   温度采样和打印我写好了，你只填存时间那一行
  //   写法：strcpy(sampleTimes[sampleCount], clockBuf);
  //   strcpy 是 <cstring> 的字符串复制，把 clockBuf 拷进第 sampleCount 行
  //   ⚠️ 这行要放在 sampleCount++ 之前，不然下标就错位了
  // ==========================================================
  samples[sampleCount] = temperatureRead();   // ---- 采温度（我写好）----
  // ---- 在这里写填空 B ----
  strcpy(sampleTimes[sampleCount], clockBuf);
  sampleCount++;                              // ---- 计数 +1（我写好）----
  Serial.printf("sample %d/%d: %s  %.1f C\n", sampleCount, BATCH_N, sampleTimes[sampleCount-1], samples[sampleCount-1]);  // ---- 打印（我写好）----

  // ==========================================================
  // Day 57 填空 C（1 行）：把上报那行 printf 改成带时间
  //   照抄这个写法，在 %.1f 前加 %s，参数多传一个 sampleTimes[i]：
  //   for (int i = 0; i < BATCH_N; i++) Serial.printf("  #%d: %s  %.1f C\n", i+1, sampleTimes[i], samples[i]);
  //   ⚠️ %s 对应字符串 sampleTimes[i]，%.1f 对应浮点数 samples[i]，顺序别反
  //   下面 if 框架我写好了，你只改 for 那一行
  // ==========================================================
  if (sampleCount >= BATCH_N) {
    Serial.println("=== BATCH UPLOAD ===");
    // ---- 在这里写填空 C ----
    for (int i = 0; i < BATCH_N; i++) {
      Serial.printf("  #%d: %s  %.1f C\n", i+1, sampleTimes[i], samples[i]);
    }
    sampleCount = 0;   // 发完清零，下一批从头攒
  }

  // ==========================================================
  // Day 59 填空 C（1 行）：把当前样本状态存进 NVS
  //   这一行放在「采样 + 可能上报清零」都做完之后：
  //   采了新样本 → 存新的；攒满清零了 → 存 0。两种结果都落盘
  //   写法：saveSamples();
  // ==========================================================
  // ---- 在这里写填空 C ----
  saveSamples();

  Wire.begin(8, 9);                      // SDA=GPIO8, SCL=GPIO9
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println("OLED init failed");
  else Serial.println("OLED ready");
  Serial.printf("\nFW: %s\n", FW_TAG);
  Serial.println("(OTA env: platformio run -e ota -t upload)");
  pinMode(0, INPUT_PULLUP);   // BOOT 键：GPIO0，按下为低
  // Day 37：把 BOOT 键的「下降沿」接到中断服务函数
  //   下降沿 = 电平从高变低 = 按键按下的那一瞬间（INPUT_PULLUP 平时是高）
  //   填空 A（1 行）：attachInterrupt(digitalPinToInterrupt(0), 中断函数名, FALLING);
  // ---- 在这里写填空 A ----
  attachInterrupt(digitalPinToInterrupt(0), onBootPress, FALLING);
  threshold = prefs.getFloat("th", 38.0);  // 有存过就读，没存过用 38.0
  Serial.printf("threshold restored: %.1f C\n", threshold);
  idleMs = prefs.getULong("idle", 5000);
  Serial.printf("idle restored: %lu ms\n", idleMs);
  // ---- Day 24 TODO 填空 A（1 行）：开机把开关状态读回来 ----
  // 照 getULong 那行写：动作 get + 类型 Bool，key 用 "idleOn"，默认值 true
  // 打印我写好了，在下面
  idleEnabled = prefs.getBool("idleOn", true);
  Serial.printf("idle switch: %s\n", idleEnabled ? "ON" : "OFF");

  // ==========================================================
  // Day 30 填空 B（2 行）：开机把灯模式读回来，并让灯立刻按它亮
  //   第 1 行：照 idleMs = prefs.getULong("idle", 5000) 写，
  //            动作 get + 类型 Int，key 用 "rgbMode"，没存过默认 0
  //   第 2 行：调 applyRgbMode() —— 光有编号没用，得让它翻译成三个开关灯才会动
  //   顺序不能反：先读编号，再翻译成开关
  // ==========================================================
  rgbMode = prefs.getInt("rgbMode", 0);
  applyRgbMode();

  // ==========================================================
  // Day 33 填空 C（1 行）：开机把灯总开关读回来
  //   照 idleEnabled = prefs.getBool("idleOn", true) 写：
  //   动作 get + 类型 Bool，key 用 "ledOn"，没存过默认 true（开机亮）
  //   注意：这里直接给 ledOn 赋值就行，不用调 setLedOn()（那样开机又会写一遍 Flash）
  // ==========================================================
  // ---- 在这里写填空 C ----
  ledOn = prefs.getBool("ledOn", true);
  Serial.printf("led switch: %s\n", ledOn ? "ON" : "OFF");

  // ---- Day 48 填空 D（3 行）：开机把闹钟读回来 ----
  //   照上面 getInt / getBool 的写法，key 跟填空 B 存的对应：
  //   alarmH    = prefs.getInt ("alarmH", -1);     ← 没存过默认 -1（没设）
  //   alarmM    = prefs.getInt ("alarmM", -1);
  //   alarmOnce = prefs.getBool("alarmOnce", false);
  // ---- 在这里写填空 D ----
  alarmH    = prefs.getInt ("alarmH", -1);
  alarmM    = prefs.getInt ("alarmM", -1);
  alarmOnce = prefs.getBool("alarmOnce", false);
  Serial.printf("alarm restored: %s\n", alarmH < 0 ? "off" : "set");

  // ---- Day 50 填空 C（3 行）：开机把日志读回来 ----
  //   getBytes 用法：prefs.getBytes(key, 内存地址, 最多读多少字节)
  //   跟填空 A 的 putBytes 三个参数一模一样，只是 put→get
  //   第 1 行：prefs.getBytes("logs", logs, sizeof(logs));
  //   第 2 行：logCount = prefs.getInt("logCount", 0);     ← 没存过默认 0
  //   第 3 行：logPos   = prefs.getInt("logPos", 0);
  // ---- 在这里写填空 C ----
  prefs.getBytes("logs", logs, sizeof(logs));
  logCount = prefs.getInt("logCount", 0);
  logPos   = prefs.getInt("logPos", 0);
  Serial.printf("logs restored: %d\n", logCount);

   // ---- WiFi 凭据优先用 NVS 存的，没有才用 wifi_secrets.h ----
  String ssid = prefs.getString("ssid", WIFI_SSID_NAME);
  String pass = prefs.getString("pass", WIFI_PASSWORD);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  Serial.print("connecting to ");
  Serial.println(ssid);

  // ---- Day 20：这里原来是 while 死等最多 20 秒 ----
  // WiFi.begin() 是异步的：调用完就返回，真正的连接在后台自己跑。
  // setup() 只做「开机一次性」的事，一旦卡住，这 20 秒里 loop() 完全不执行，
  // 于是按键没反应、串口命令也没回显 —— 就是昨天那个坑。
  // 现在删掉等待，setup() 立刻结束，连没连上交给 loop() 每轮去查。
  server.on("/",      []() { server.send(200, "text/html; charset=utf-8", page()); });
  server.on("/api",   handleApi);
  // ---- Day 51 填空 D（1 行）：注册 /log.csv 路由，指向 handleLogCsv ----
  //   照上面 server.on("/api", handleApi); 那行写，路径换成 "/log.csv"
  // ---- 在这里写填空 D ----
  server.on("/log.csv", handleLogCsv);
  // ---- Day 58 填空 A（1 行）：注册 /samples.csv 路由，指向 handleSamplesCsv ----
  //   照上面 server.on("/log.csv", handleLogCsv); 那行写，路径换成 "/samples.csv"
  // ---- 在这里写填空 A ----
  server.on("/samples.csv", handleSamplesCsv);

  server.on("/set",   []() {                 // 网页下发新阈值
    if (server.hasArg("th")) {
      // Day 36 填空 B（1 行）：跟串口那条路一样，调统一入口 setThreshold()
      //   参数就是 server.arg("th").toFloat()
      // ---- 在这里写填空 B ----
      setThreshold(server.arg("th").toFloat());
    }
    sendHome();
  });
  server.on("/color", []() {
    if (server.hasArg("i")) {
      colorIdx = server.arg("i").toInt() % 6;
      breathing = true; level = 0; step = 1; applyLevel();
    }
    sendHome();
  });
  // ==========================================================
  // Day 32：老按钮改造 —— 只动总开关 ledOn，不再直接改 breathing
  //   以前 /breath?on=0 和 /off 直接写 breathing=false，绕开 rgbMode，
  //   于是点 OFF 后按一下 BOOT，applyRgbMode() 又把 breathing 设回 true，灯莫名又亮。
  //   现在统一：亮灭只归 ledOn 管，模式只归 rgbMode 管，互不干涉。
  // ==========================================================
  server.on("/breath", []() {
    if (server.hasArg("on")) {
      // Day 32 填空 A（1 行）：on=1 就点亮，on=0 就熄灭 —— 都只改 ledOn
      // 提示：把参数 on 转成 int 判断是不是 1，结果直接赋给 ledOn（跟 Day 24 那个填空题一个套路）
      // ---- 在这里写填空 A ----
      setLedOn(server.arg("on").toInt() == 1);   // Day 33：走统一入口，顺带存盘
    }
    sendHome();
  });
  server.on("/off", []() {
    // Day 32 填空 B（1 行）：点 OFF 按钮 = 关总开关，别碰 breathing
    // ---- 在这里写填空 B ----
    setLedOn(false);   // Day 33：走统一入口，顺带存盘
    sendHome();
  });

  // ==========================================================
  // Day 43 填空 D（3 行）：网页 demo 按钮的处理路由 /demo?on=1|0
  //   照 /breath 路由的形状写：
  //   1. if (server.hasArg("on")) {
  //   2.   setDemo(server.arg("on").toInt() == 1);   ← 一行搞定，比较本身就是 bool
  //   3. }
  //   sendHome() 下面已经有，不用重复写
  // ==========================================================
  server.on("/demo", []() {
    // ---- 在这里写填空 D ----
    if (server.hasArg("on")) {
      setDemo(server.arg("on").toInt() == 1);
    }
    sendHome();
  });

  // ==========================================================
  // Day 31 填空 B（3 行）：网页按钮的处理路由 /mode?m=编号
  //   照上面 /color 路由的形状写：
  //   1. if (server.hasArg("m")) 判断有没有 m 参数（这行我写好了）
  //   2. 填空第 1 行：读参数 m 转成 int，% 3 防越界，赋给 rgbMode
  //   3. 填空第 2 行：调 applyRgbMode() —— 翻译成三个开关 + 顺带存 NVS
  //   4. sendHome() 跳回首页（这行我写好了）
  //   关键：这里只改 rgbMode 这一个变量，不碰 breathing/rgbGradMode 那些 bool
  // ==========================================================
  

  server.on("/mode", []() {
    if (server.hasArg("m")) {
      rgbMode = server.arg("m").toInt() % MODE_COUNT;   // Day 41 填空 B②：3 → MODE_COUNT
      applyRgbMode();
    }
    sendHome();
  });
  server.begin();
  Serial.println("HTTP server started");
  // Day 20：OTA 不在这儿开了。连上 WiFi 之后由 loop() 调用 startOta()，
  // 具体什么时候调用、调用几次，是今天留给你的那几行。
  bootMs = millis();
}

void loop() {
  // ==========================================================
  // Day 61 填空 B（1 行）：每轮 loop 喂一次狗，告诉看门狗「我还活着」
  //   写法：esp_task_wdt_reset();
  //   ⚠️ 放在 loop 最前面：只要 loop 还在正常转，就不会超时
  // ==========================================================
  // ---- 在这里写填空 B ----
  esp_task_wdt_reset();

  // ---- Day 20（已完成）：连上 WiFi 后只初始化一次 OTA ----
  if (WiFi.status() == WL_CONNECTED) {
    static bool otaStarted = false;
    if (!otaStarted) {
      startOta();
      otaStarted = true;
    }
    // ---- Day 46 填空 D（2 行）：连上网后只启动一次 NTP 对时 ----
    //   跟上面 otaStarted 一个套路：判断没启动过 → configTime → 置标志
    //   第 1 行：if (!ntpStarted) {
    //   第 2 行：  configTime(8 * 3600, 0, "pool.ntp.org"); ntpStarted = true; }
    //   8*3600 = 东八区 UTC+8 的秒偏移，0 = 无夏令时
    // ---- 在这里写填空 D ----
    static bool ntpStarted = false;
    if (!ntpStarted) {
      configTime(8 * 3600, 0, "pool.ntp.org");
      ntpStarted = true;
    }
  }
  refreshClock();   // 每秒把网络时间刷进 clockBuf（Day 46）

    // ---- Day 11：读串口命令（非阻塞）----
    // ---- Day 17：BOOT 按键切页 ----
   // ---- Day 17: short press = next page ----
  static bool lastBtn = HIGH;
  bool btn = digitalRead(0);

  // ---- Day 18: long press = back to page 1 ----
  static unsigned long pressMs = 0;   // 0 means: not pressed, or already handled
  if (lastBtn == HIGH && btn == LOW) pressMs = millis();  // press edge
  if (lastBtn == LOW && btn == HIGH) pressMs = 0;         // release edge

  if (lastBtn == HIGH && btn == LOW && millis() - lastBtnMs > 200) {  // short press
    lastBtnMs = millis();
    oledPage = (oledPage + 1) % 3;
    Serial.printf("OLED page -> %d\n", oledPage + 1);
    pressCount++;

    // ==========================================================
    // Day 29 填空（2 行）：BOOT 短按切换灯模式
    //   照上面 oledPage 那行写 —— 把 rgbMode 也循环 +1 取模 3：
    //   0(呼吸) → 1(状态灯) → 2(温度渐变) → 0 …
    //   改完编号后，调用 applyRgbMode() 把编号翻译成三个开关
    //   （串口 rgb 命令已经走这套了，别自己去改 rgbGradMode 那些 bool）
    // ==========================================================
    // ---- 在这里写填空 ----
    rgbMode = (rgbMode + 1) % MODE_COUNT;   // Day 41 填空 B③：3 → MODE_COUNT
    applyRgbMode();

  }

  // ---- Day 18（已完成）：长按 1 秒回首页，pressMs 清零防重复 ----
  if (millis() - pressMs >= 1000 && pressMs != 0) {
    oledPage = 0;
    Serial.println("long press -> home");
    pressCount = 0;
    pressMs = 0;
  }

  // ---- Day 24 TODO 填空 C（1 行）：开关关掉时，别自动回首页 ----
  // 在下面 if 的条件里加一个判断：idleEnabled 得是 true 才回首页
  if (millis() - lastBtnMs >= idleMs && oledPage != 0 && idleEnabled) {
    oledPage = 0;
    lastBtnMs = millis();
    Serial.println("idle -> home");
  }

  // ==========================================================
  // Day 40 填空 B（3 行）：主循环处理双击标志
  //   中断只置了标志，慢活（切灯 + 写 NVS）在这里做
  //   1. if (doublePending) {
  //   2.   doublePending = false;          // 先清标志，否则会一直切
  //   3.   setLedOn(!ledOn);               // 取反：亮→灭，灭→亮（走统一入口，自动存 NVS）
  //   }
  // ==========================================================
  // ---- 在这里写填空 B ----
  if (doublePending) {
    doublePending = false;
    setLedOn(!ledOn);
  }

  lastBtn = btn;
                  // 把「这次」存起来，下轮它就成了「上次」
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n')      { handleCmd(cmdBuf); cmdBuf = ""; }
    else if (c != '\r') { cmdBuf += c; }
  }
  server.handleClient();    
  ArduinoOTA.handle();
  static unsigned long lastOled = 0;
  if (millis() - lastOled >= 500) { lastOled = millis(); refreshOled(); }

  // ---- 掉线自动重连：每 10 秒查一次，不用 delay ----
  static unsigned long lastWifiCheck = 0;
  if (millis() - lastWifiCheck >= 10000) {
    lastWifiCheck = millis();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("WiFi lost, reconnecting...");
      WiFi.reconnect();
    }
  }

  // ==========================================================
  // Day 34 填空 B（3 行）：自动演示 —— 每 DEMO_MS 换一种灯模式
  //   照 Day 21 那个「空闲回首页」的 millis() 非阻塞写法：
  //   第 1 行：if (demoMode && millis() - lastDemoMs >= DEMO_MS) {
  //   第 2 行：更新计时基准 lastDemoMs = millis();
  //   第 3 行：切模式 —— 照 Day 29 的 rgbMode = (rgbMode + 1) % 3; 再调 applyRgbMode();
  //           （要写两行也行，核心是取模循环 + 走统一入口翻译成开关）
  //   提示：这里跟 BOOT 短按切模式是同一套，只是触发条件从按键变成定时器
  // ==========================================================
  // ---- 在这里写填空 B ----
  if (demoMode && millis() - lastDemoMs >= DEMO_MS) {
    lastDemoMs = millis();
    rgbMode = (rgbMode + 1) % MODE_COUNT;   // Day 41 填空 B④：3 → MODE_COUNT
    applyRgbMode();
  }

  // ---- 每 2 秒采样 + 阈值判断 ----
  if (millis() - lastSample >= SAMPLE_MS) {
    lastSample = millis();
    float t = temperatureRead();
    hist[histPos] = t;
    histPos = (histPos + 1) % HIST_N;
    if (histCount < HIST_N) histCount++;

    // 状态机：只在"状态变化"的那一刻打印，不每轮刷屏
    if (!alert && t >= threshold) {
      alert = true;
      Serial.printf("ALERT ON : %.1f >= %.1f\n", t, threshold);
      // ---- Day 49 填空 B（2 行）：越阈值记一条日志 ----
      //   调 logEvent(温度, 是不是告警)  —— 告警开始，第二个参数给 true
      // ---- 在这里写填空 B ----
      logEvent(t, true);
    } else if (alert && t <= threshold - HYST) {
      alert = false;
      Serial.printf("ALERT OFF: %.1f <= %.1f\n", t, threshold - HYST);
      // ---- Day 49 填空 C（1 行）：恢复正常也记一条 ----
      //   第二个参数给 false（告警结束）
      // ---- 在这里写填空 C ----
      logEvent(t, false);
    }
    //Serial.printf("temp %.1f C | th %.1f | %s\n", t, threshold, alert ? "ALERT" : "OK");
  }

  // ---- 灯输出：先看总开关，再看模式优先级 ----
  //   渐变(Day28) > 状态灯(Day27) > 告警快闪 > 呼吸(Day1)
  // Day 32：整个模式链包在 if (ledOn) 里 —— 开关关了，下面一个分支都不跑
  if (ledOn) {
    if (rgbGradMode) {
      showTempGradient();
    } else if (rgbStatusMode) {
      showRgbStatus();
    // ==========================================================
    // Day 41 填空 C（2 行）：加彩虹分支，放在告警前面
    //   1. } else if (rainbowMode) {
    //   2.   showRainbow();
    // ==========================================================
    // ---- 在这里写填空 C ----
    } else if (rainbowMode) {
      showRainbow();
    } else if (alert) {
      bool on = (millis() / 300) % 2 == 0;
      neopixelWrite(RGB_PIN, on ? MAX_LEVEL : 0, 0, 0);
    } else if (breathing && millis() - lastBreath >= BREATH_INTERVAL) {
      lastBreath = millis();
      level += step;
      if (level >= MAX_LEVEL) { level = MAX_LEVEL; step = -1; }
      if (level <= 0) { level = 0; step = 1; colorIdx = (colorIdx + 1) % 6; }
      applyLevel();
    }
  } else {
    // ==========================================================
    // Day 32 填空 C（1 行）：总开关关了 → 把灯灭掉
    //   提示：neopixelWrite(RGB_PIN, 0, 0, 0); —— 三个通道全给 0 就是灭
    // ==========================================================
    // ---- 在这里写填空 C ----
    neopixelWrite(RGB_PIN, 0, 0, 0);
  }

  // ==========================================================
  // Day 55 填空 B（4 行）：干满 8 秒就自己睡 5 秒，醒来再干，循环
  //   这个判断放在 loop() 末尾：每轮把该干的活干完，再看要不要睡
  //   第 1 行：if (autoLoop && millis() - lastWorkMs >= WORK_INTERVAL) {
  //   第 2 行：  Serial.println("auto: sleep 5s, see you soon...");
  //   第 3 行：  esp_sleep_enable_timer_wakeup(SLEEP_SEC * 1000000ULL);
  //   第 4 行：  esp_deep_sleep_start(); }
  //   ⚠️ 醒来后 setup() 从头跑、millis() 归零、lastWorkMs 也归零
  //      → 所以醒来又是"干满 8 秒再睡"，自动循环就转起来了
  // ==========================================================
  // ---- 在这里写填空 B ----
  if (autoLoop && millis() - lastWorkMs >= WORK_INTERVAL) {
    Serial.println("auto: sleep 5s, see you soon...");
    esp_sleep_enable_timer_wakeup(SLEEP_SEC * 1000000ULL);
    esp_deep_sleep_start();
  }
}

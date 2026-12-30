#include <Arduino.h>

#define RGB_PIN 48
#define BTN_PIN 0        // BOOT 键：按下接地，从高变低
const char* FW_TAG = "Day 66 - binary semaphore";

SemaphoreHandle_t btnSem;
volatile int isrCount = 0;     // ISR 里改、任务里读，加 volatile
int handledCount = 0;
bool ledRed = false;

// ==========================================================
// 中断服务函数：只做两件小事 —— 记个数、发信号
//   ⚠️ 中断里绝不打印串口、绝不点灯，重活交给任务干
// ==========================================================
void IRAM_ATTR onBtn() {
  static uint32_t lastMs = 0;
  if (millis() - lastMs < 200) return;   // 简单消抖：200ms 内只认一次按下
  lastMs = millis();
  isrCount++;

  // ==========================================================
  // Day 66 填空 B（1 行）：从中断里给信号量发信号
  //   写法：xSemaphoreGiveFromISR(btnSem, NULL);
  //   ⚠️ 中断里必须用带 FromISR 结尾的版本，不能用 xSemaphoreGive
  //   ⚠️ 第 2 个参数是「是否需要立刻切换任务」的标志，这里传 NULL 即可
  // ==========================================================
  // ---- 在这里写填空 B ----
  xSemaphoreGiveFromISR(btnSem, NULL);
}

// ==========================================================
// 按键任务：平时阻塞睡着，收到信号才醒过来干活
// ==========================================================
void btnTask(void *param) {
  for (;;) {
    // ==========================================================
    // Day 66 填空 C（1 行）：阻塞等信号量，拿到就往下走
    //   写法：xSemaphoreTake(btnSem, portMAX_DELAY);
    //   没信号时任务睡着不占 CPU，按一下 BOOT 才被唤醒一次
    // ==========================================================
    // ---- 在这里写填空 C ----
    xSemaphoreTake(btnSem, portMAX_DELAY);
    handledCount++;
    ledRed = !ledRed;
    if (ledRed) neopixelWrite(RGB_PIN, 32, 0, 0);
    else        neopixelWrite(RGB_PIN, 0, 0, 0);
    Serial.printf("btn handled #%d (isr=%d), LED %s\n",
                  handledCount, isrCount, ledRed ? "RED" : "OFF");
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("=== %s ===\n", FW_TAG);
  Serial.println("press BOOT to toggle LED");

  // ==========================================================
  // Day 66 填空 A（1 行）：创建二值信号量
  //   写法：btnSem = xSemaphoreCreateBinary();
  //   二值信号量只有 0 / 1 两种状态，最适合「来了一个事件」
  //   ⚠️ 必须在 attachInterrupt 之前建好，不然中断一触发就往空句柄发信号
  // ==========================================================
  // ---- 在这里写填空 A ----
  btnSem = xSemaphoreCreateBinary();
  pinMode(BTN_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN_PIN), onBtn, FALLING);
  xTaskCreate(btnTask, "btn", 4096, NULL, 2, NULL);   // 栈 4096，避免串口格式化爆栈
}

void loop() {
  // 活全交给中断 + 任务了，主循环只管让出 CPU 喂看门狗
  delay(1000);
}

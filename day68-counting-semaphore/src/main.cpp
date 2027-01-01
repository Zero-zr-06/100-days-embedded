#include <Arduino.h>

#define RGB_PIN 48
#define BTN_PIN 0        // BOOT 键：按下接地，从高变低
const char* FW_TAG = "Day 68 - counting semaphore";

SemaphoreHandle_t keySem;
volatile int isrCount = 0;     // 中断里记下的真实按键次数
int handledCount = 0;          // 任务实际消费的次数

// ==========================================================
// 中断服务函数：只记数 + 给计数信号量 +1，几微秒走人
//   ⚠️ 中断里不打印、不点灯，也不调用会阻塞的普通 API
// ==========================================================
void IRAM_ATTR onBtn() {
  static uint32_t lastMs = 0;
  if (millis() - lastMs < 50) return;   // 只滤机械抖动，连按依然能攒起来
  lastMs = millis();
  isrCount++;

  // ==========================================================
  // Day 68 填空 B（1 行）：从中断里给计数信号量 +1
  //   写法：xSemaphoreGiveFromISR(keySem, NULL);
  //   ⚠️ 和 Day66 一样，中断里必须用 FromISR 结尾的版本
  // ==========================================================
  // ---- 在这里写填空 B ----
  xSemaphoreGiveFromISR(keySem, NULL);
}

// ==========================================================
// 按键任务：消费计数信号量，每取到一次就处理一次
// ==========================================================
void keyTask(void *param) {
  for (;;) {
    // ==========================================================
    // Day 68 填空 C（1 行）：取走一个计数，没攒到就阻塞睡着等
    //   写法：xSemaphoreTake(keySem, portMAX_DELAY);
    //   每 Take 一次计数减一，连按 N 次就能被取 N 次，不会合并
    // ==========================================================
    // ---- 在这里写填空 C ----
    xSemaphoreTake(keySem, portMAX_DELAY);
    handledCount++;
    Serial.printf("taken #%d (isr=%d)\n", handledCount, isrCount);
    // 每凑满 5 次亮蓝灯，第 6 次灭、第 10 次再亮
    neopixelWrite(RGB_PIN, 0, 0, (handledCount % 5 == 0) ? 32 : 0);
    vTaskDelay(pdMS_TO_TICKS(400));   // 故意慢处理，让连按的计数攒起来看得见
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("=== %s ===\n", FW_TAG);
  Serial.println("press BOOT 5 times quickly");

  // ==========================================================
  // Day 68 填空 A（1 行）：创建计数信号量
  //   写法：keySem = xSemaphoreCreateCounting(8, 0);
  //   第 1 个参数 = 最多能攒 8 次，第 2 个参数 = 初始计数 0
  //   ⚠️ 必须在 attachInterrupt 之前建好
  // ==========================================================
  // ---- 在这里写填空 A ----
  keySem = xSemaphoreCreateCounting(8, 0);
  pinMode(BTN_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN_PIN), onBtn, FALLING);
  xTaskCreate(keyTask, "key", 4096, NULL, 2, NULL);   // 栈 4096，避免串口格式化爆栈
}

void loop() {
  // 活全交给中断 + 任务了，主循环只管让出 CPU 喂看门狗
  delay(1000);
}

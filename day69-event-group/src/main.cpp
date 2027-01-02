#include <Arduino.h>

#define RGB_PIN 48
#define BTN_PIN 0        // BOOT 键：按下接地，从高变低
const char* FW_TAG = "Day 69 - event group";

#define BIT_KEY    (1 << 0)   // 条件 1：BOOT 按键按下
#define BIT_SAMPLE (1 << 1)   // 条件 2：采样就绪（启动 3 秒后模拟）

EventGroupHandle_t eg;
volatile int isrCount = 0;
int workCount = 0;

// ==========================================================
// 中断服务函数：只记数 + 置位 BIT_KEY，几微秒走人
//   ⚠️ 中断里不打印、不点灯，也不直接干活
// ==========================================================
void IRAM_ATTR onBtn() {
  static uint32_t lastMs = 0;
  if (millis() - lastMs < 200) return;   // 简单消抖
  lastMs = millis();
  isrCount++;

  // ==========================================================
  // Day 69 填空 B（1 行）：从中断里置位「按键已到」这个条件
  //   写法：xEventGroupSetBitsFromISR(eg, BIT_KEY, NULL);
  //   ⚠️ 同样是中断上下文，必须带 FromISR 结尾
  // ==========================================================
  // ---- 在这里写填空 B ----
  xEventGroupSetBitsFromISR(eg, BIT_KEY, NULL);
}

// ==========================================================
// 工作任务：必须等两个条件都齐了才干活
// ==========================================================
void workTask(void *param) {
  for (;;) {
    // ==========================================================
    // Day 69 填空 C（1 行）：等 BIT_KEY 和 BIT_SAMPLE 同时为 1
    //   写法：xEventGroupWaitBits(eg, BIT_KEY | BIT_SAMPLE, pdTRUE, pdTRUE, portMAX_DELAY);
    //   第 3 个参数 pdTRUE = 等到后自动清位，方便下一轮重新凑条件
    //   第 4 个参数 pdTRUE = 全部条件都要满足（AND），不是任意一个（OR）
    // ==========================================================
    // ---- 在这里写填空 C ----
    xEventGroupWaitBits(eg, BIT_KEY | BIT_SAMPLE, pdTRUE, pdTRUE, portMAX_DELAY);
    workCount++;
    Serial.printf("ALL READY -> work #%d (isr=%d)\n", workCount, isrCount);
    neopixelWrite(RGB_PIN, 0, 32, 0);   // 绿灯 = 两个条件都齐、活干完了
    vTaskDelay(pdMS_TO_TICKS(300));
    neopixelWrite(RGB_PIN, 0, 0, 0);
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("=== %s ===\n", FW_TAG);
  Serial.println("press BOOT, sample ready after 3s");

  // ==========================================================
  // Day 69 填空 A（1 行）：创建事件组
  //   写法：eg = xEventGroupCreate();
  //   ⚠️ 必须在 attachInterrupt 和创建任务之前建好
  // ==========================================================
  // ---- 在这里写填空 A ----
  eg = xEventGroupCreate(); 
  pinMode(BTN_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN_PIN), onBtn, FALLING);
  xTaskCreate(workTask, "work", 4096, NULL, 2, NULL);   // 栈 4096，避免串口格式化爆栈
}

void loop() {
  // 每 3 秒模拟一次「采样就绪」，用普通 xEventGroupSetBits（此处是任务上下文）
  static uint32_t lastSampleMs = 0;
  delay(1000);
  if (millis() - lastSampleMs >= 3000) {
    lastSampleMs = millis();
    Serial.println("set BIT_SAMPLE (sample ready)");
    xEventGroupSetBits(eg, BIT_SAMPLE);
  }
}

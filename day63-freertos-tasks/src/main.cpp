#include <Arduino.h>

#define RGB_PIN 48
const char* FW_TAG = "Day 63 - freertos tasks";

bool ledRed = false;
int tickNum = 0;

// ==========================================================
// 任务 1：彩灯每 500ms 红 / 灭翻转一次
// ==========================================================
void blinkTask(void *param) {
  for (;;) {
    ledRed = !ledRed;
    if (ledRed) neopixelWrite(RGB_PIN, 32, 0, 0);
    else        neopixelWrite(RGB_PIN, 0, 0, 0);

    // ==========================================================
    // Day 63 填空 A（1 行）：睡 500ms 再来一轮，同时让出 CPU 给别的任务
    //   写法：vTaskDelay(pdMS_TO_TICKS(500));
    //   pdMS_TO_TICKS 把毫秒换成 FreeRTOS 的「节拍数」
    //   ⚠️ 任务里用 vTaskDelay，不用 delay —— 它明确把 CPU 让给其他任务
    // ==========================================================
    // ---- 在这里写填空 A ----
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

// ==========================================================
// 任务 2：每 1000ms 串口打印一次计数
// ==========================================================
void tickTask(void *param) {
  for (;;) {
    tickNum++;
    Serial.printf("tick %d (core %d)\n", tickNum, xPortGetCoreID());

    // ==========================================================
    // Day 63 填空 B（1 行）：睡 1000ms 再来一轮
    //   照填空 A 写，把 500 换成 1000
    // ==========================================================
    // ---- 在这里写填空 B ----
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("=== %s ===\n", FW_TAG);
  Serial.println("two tasks running: blink 500ms, tick 1000ms");

  // ==========================================================
  // Day 63 填空 C（2 行）：把上面两个任务交给 FreeRTOS 调度
  //   写法：xTaskCreate(blinkTask, "blink", 4096, NULL, 1, NULL);
  //         xTaskCreate(tickTask,  "tick",  4096, NULL, 1, NULL);
  //   参数依次：任务函数、任务名、栈大小(字节)、传参、优先级、句柄(不要就 NULL)
  // ==========================================================
  // ---- 在这里写填空 C ----
  xTaskCreate(blinkTask, "blink", 4096, NULL, 1, NULL);
  xTaskCreate(tickTask,  "tick",  4096, NULL, 1, NULL);
}

void loop() {
  // 活全交给两个任务了，主循环只管让出 CPU（顺便让 Arduino 核心喂看门狗）
  delay(1000);
}

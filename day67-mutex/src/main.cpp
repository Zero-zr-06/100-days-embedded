#include <Arduino.h>

#define RGB_PIN 48
const char* FW_TAG = "Day 67 - mutex";

SemaphoreHandle_t mux;
volatile int sharedCount = 0;     // 两个任务共同改的共享计数器
const int LOOPS = 200;            // 每个任务加 200 次，总共应该是 400
bool reported = false;

// ==========================================================
// 两个任务跑同一份代码：各自把 sharedCount 加 LOOPS 次
//   「读 → 让出 CPU → 写回」三步中间最容易被另一个任务插进来
// ==========================================================
void counterTask(void *param) {
  const char* name = (const char*)param;

  for (int i = 0; i < LOOPS; i++) {
    // ==========================================================
    // Day 67 填空 B（1 行）：进入临界区，拿到锁才准改 sharedCount
    //   写法：xSemaphoreTake(mux, portMAX_DELAY);
    //   锁被别人拿着就阻塞睡着等，不空转；临界区尽量只包住这几行
    // ==========================================================
    // ---- 在这里写填空 B ----
    xSemaphoreTake(mux, portMAX_DELAY);

    int v = sharedCount;      // 读
    taskYIELD();              // 主动让出 CPU，把「读改写」竞态放大
    sharedCount = v + 1;      // 写回

    // ==========================================================
    // Day 67 填空 C（1 行）：离开临界区，把锁还回去
    //   写法：xSemaphoreGive(mux);
    //   ⚠️ Take 和 Give 必须成对，少了 Give 另一个任务会永远等下去
    // ==========================================================
    // ---- 在这里写填空 C ----
    xSemaphoreGive(mux);    
  }

  Serial.printf("%s done\n", name);
  vTaskDelete(NULL);   // FreeRTOS 任务不能 return，干完活必须自己删掉自己
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("=== %s ===\n", FW_TAG);
  Serial.printf("two tasks x %d increments, expect %d\n", LOOPS, 2 * LOOPS);

  // ==========================================================
  // Day 67 填空 A（1 行）：创建互斥锁
  //   写法：mux = xSemaphoreCreateMutex();
  //   ⚠️ 必须在创建任务之前建好
  // ==========================================================
  // ---- 在这里写填空 A ----
  mux = xSemaphoreCreateMutex();
  xTaskCreate(counterTask, "A", 4096, (void*)"taskA", 1, NULL);
  xTaskCreate(counterTask, "B", 4096, (void*)"taskB", 1, NULL);
}

void loop() {
  // 继续让出 CPU 喂看门狗，别用 vTaskSuspend(NULL) 把 loop 任务挂死
  delay(1000);
  if (!reported && sharedCount >= 2 * LOOPS) {
    reported = true;
    int lost = 2 * LOOPS - sharedCount;
    Serial.printf("FINAL sharedCount=%d (expect %d, lost=%d)\n",
                  sharedCount, 2 * LOOPS, lost);
    neopixelWrite(RGB_PIN, 0, 32, 0);   // 绿灯 = 一次没丢
  }
}

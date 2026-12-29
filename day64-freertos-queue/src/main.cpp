#include <Arduino.h>

#define RGB_PIN 48
const char* FW_TAG = "Day 64 - freertos queue";

QueueHandle_t q;      // 队列句柄：两个任务靠这条「传送带」传数据
int prodNum = 0;

// ==========================================================
// 生产者任务：每 500ms 造一条模拟温度，塞进队列
// ==========================================================
void producerTask(void *param) {
  for (;;) {
    prodNum++;
    float t = 25.0 + (prodNum % 5) * 0.6;   // 25.0 ~ 27.4 循环，模拟传感器读数
    Serial.printf("produced #%d: %.1f C\n", prodNum, t);

    // ==========================================================
    // Day 64 填空 B（1 行）：把 t 塞进队列
    //   写法：xQueueSend(q, &t, 0);
    //   第 2 个参数要传「地址」&t，不是 t 本身 —— 队列按字节拷贝数据
    //   第 3 个参数 0 = 队列满了就立刻返回，不原地等
    // ==========================================================
    // ---- 在这里写填空 B ----
    xQueueSend(q, &t, 0);

    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

// ==========================================================
// 消费者任务：等队列里来数据，拿到就判断、点灯、打印
// ==========================================================
void consumerTask(void *param) {
  for (;;) {
    float t;

    // ==========================================================
    // Day 64 填空 C（1 行）：从队列取一条数据放进 t
    //   写法：xQueueReceive(q, &t, portMAX_DELAY);
    //   portMAX_DELAY = 没数据就一直阻塞睡着等，不占 CPU（不是空转！）
    // ==========================================================
    // ---- 在这里写填空 C ----
    xQueueReceive(q, &t, portMAX_DELAY);
    if (t >= 27.0) {
      Serial.printf("  -> ALERT! consumed %.1f C\n", t);
      neopixelWrite(RGB_PIN, 32, 0, 0);
    } else {
      Serial.printf("  -> consumed %.1f C, OK\n", t);
      neopixelWrite(RGB_PIN, 0, 0, 0);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("=== %s ===\n", FW_TAG);
  Serial.println("producer -> queue -> consumer");

  // ==========================================================
  // Day 64 填空 A（1 行）：创建队列，能装 4 个 float
  //   写法：q = xQueueCreate(4, sizeof(float));
  //   参数依次：队列能装几条、每条占多少字节
  //   ⚠️ 必须在创建任务之前建好，不然任务一跑就往空句柄里塞数据
  // ==========================================================
  // ---- 在这里写填空 A ----
  q = xQueueCreate(4, sizeof(float));
  xTaskCreate(producerTask, "prod", 4096, NULL, 1, NULL);
  xTaskCreate(consumerTask, "cons", 4096, NULL, 1, NULL);
}

void loop() {
  // 让出 CPU，顺便让 Arduino 核心喂看门狗
  delay(1000);
}

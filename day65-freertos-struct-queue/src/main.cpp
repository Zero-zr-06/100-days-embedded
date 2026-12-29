#include <Arduino.h>

#define RGB_PIN 48
const char* FW_TAG = "Day 65 - struct queue";

// 一条采样消息：一次打包 4 个字段，通过队列整条传过去
typedef struct {
  int seq;       // 采样序号
  float temp;    // 模拟温度
  int hum;       // 模拟湿度
  bool alert;    // 是否超阈值
} Sample;

QueueHandle_t q;
int prodNum = 0;

// ==========================================================
// 生产者任务：每 500ms 造一条 Sample，整条塞进队列
// ==========================================================
void producerTask(void *param) {
  for (;;) {
    prodNum++;
    Sample s;
    s.seq   = prodNum;
    s.temp  = 25.0 + (prodNum % 5) * 0.6;   // 25.0 ~ 27.4 循环
    s.hum   = 40 + (prodNum % 4) * 5;       // 40 ~ 55 循环
    s.alert = (s.temp >= 27.0);
    Serial.printf("produced #%d: %.1f C, %d%%\n", s.seq, s.temp, s.hum);

    // ==========================================================
    // Day 65 填空 B（1 行）：把整个结构体 s 塞进队列
    //   写法：xQueueSend(q, &s, 0);
    //   s 有 4 个字段，但依然只传首地址 &s —— 队列按 sizeof(Sample) 逐字节拷贝
    //   拷完这行后局部变量 s 就随下一轮被覆盖，队列里那份不会变
    // ==========================================================
    // ---- 在这里写填空 B ----
    xQueueSend(q, &s, 0);

    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

// ==========================================================
// 消费者任务：阻塞等一条 Sample，取出后按字段判断、点灯、打印
// ==========================================================
void consumerTask(void *param) {
  for (;;) {
    Sample s;

    // ==========================================================
    // Day 65 填空 C（1 行）：从队列取一条完整 Sample 放进 s
    //   写法：xQueueReceive(q, &s, portMAX_DELAY);
    //   队列按 FIFO 顺序交数据，所以消费者拿到的 #N 和生产者发的 #N 一一对应
    //   portMAX_DELAY = 没数据就阻塞睡着等，不占 CPU
    // ==========================================================
    // ---- 在这里写填空 C ----
    xQueueReceive(q, &s, portMAX_DELAY);
    if (s.alert) {
      Serial.printf("  -> ALERT #%d: %.1f C, %d%%\n", s.seq, s.temp, s.hum);
      neopixelWrite(RGB_PIN, 32, 0, 0);
    } else {
      Serial.printf("  -> OK #%d: %.1f C, %d%%\n", s.seq, s.temp, s.hum);
      neopixelWrite(RGB_PIN, 0, 0, 0);
    }
    vTaskDelay(pdMS_TO_TICKS(300));   // 模拟处理耗时，仍比生产者快，队列不会满
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("=== %s ===\n", FW_TAG);
  Serial.println("producer -> struct queue -> consumer");

  // ==========================================================
  // Day 65 填空 A（1 行）：创建队列，能装 4 个 Sample
  //   写法：q = xQueueCreate(4, sizeof(Sample));
  //   ⚠️ 第 2 个参数不再是 sizeof(float)，而是整个结构体的字节数
  //   ⚠️ 必须在创建任务之前建好
  // ==========================================================
  // ---- 在这里写填空 A ----
  q = xQueueCreate(4, sizeof(Sample));
  xTaskCreate(producerTask, "prod", 4096, NULL, 1, NULL);
  xTaskCreate(consumerTask, "cons", 4096, NULL, 1, NULL);
}

void loop() {
  // 让出 CPU，顺便让 Arduino 核心喂看门狗
  delay(1000);
}

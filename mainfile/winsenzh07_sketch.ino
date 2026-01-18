#include <SoftwareSerial.h>

#define SENSOR_RX 8
#define SENSOR_TX 9   // unused (TX-only wiring)

#define FRAME_LEN 32
#define WARMUP_TIME_MS 120000UL   // 2 minutes
#define AVG_WINDOW 10             // moving average samples

SoftwareSerial sensor(SENSOR_RX, SENSOR_TX);

uint8_t frame[FRAME_LEN];
uint8_t index = 0;

unsigned long startTime;

// rolling averages
uint16_t pm25Buffer[AVG_WINDOW];
uint8_t avgIndex = 0;
uint8_t avgCount = 0;

uint16_t averagePM25(uint16_t value) {
  pm25Buffer[avgIndex++] = value;
  if (avgIndex >= AVG_WINDOW) avgIndex = 0;
  if (avgCount < AVG_WINDOW) avgCount++;

  uint32_t sum = 0;
  for (uint8_t i = 0; i < avgCount; i++) sum += pm25Buffer[i];
  return sum / avgCount;
}

bool validChecksum(uint8_t *buf) {
  uint16_t sum = 0;
  for (int i = 0; i < FRAME_LEN - 2; i++) {
    sum += buf[i];
  }
  uint16_t checksum = (buf[30] << 8) | buf[31];
  return sum == checksum;
}

void setup() {
  Serial.begin(9600);
  sensor.begin(9600);

  startTime = millis();

  Serial.println(F("PM Sensor Initialized"));
  Serial.println(F("Protocol: PMS (0x42 0x4D)"));
  Serial.println(F("Warming up..."));
}

void loop() {
  while (sensor.available()) {
    uint8_t b = sensor.read();

    // Frame sync
    if (index == 0 && b != 0x42) continue;
    if (index == 1 && b != 0x4D) {
      index = 0;
      continue;
    }

    frame[index++] = b;

    if (index == FRAME_LEN) {
      index = 0;

      if (!validChecksum(frame)) {
        Serial.println(F("Checksum error"));
        return;
      }

      // Atmospheric values
      uint16_t pm1  = (frame[10] << 8) | frame[11];
      uint16_t pm25 = (frame[12] << 8) | frame[13];
      uint16_t pm10 = (frame[14] << 8) | frame[15];

      // Warm-up handling
      if (millis() - startTime < WARMUP_TIME_MS) {
        Serial.print(F("Warming up... PM2.5="));
        Serial.println(pm25);
        return;
      }

      uint16_t pm25Avg = averagePM25(pm25);

      Serial.print(F("PM1.0: "));
      Serial.print(pm1);
      Serial.print(F(" ug/m3 | "));

      Serial.print(F("PM2.5: "));
      Serial.print(pm25Avg);
      Serial.print(F(" ug/m3 | "));

      Serial.print(F("PM10: "));
      Serial.print(pm10);
      Serial.println(F(" ug/m3"));
    }
  }
}

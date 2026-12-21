#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error "Bluetooth не увімкнено! Перевірте налаштування плати в Arduino IDE."
#endif

BluetoothSerial SerialBT;

const unsigned long interval = 1000;
unsigned long previousMillis = 0;

void setup() {
  Serial.begin(115200);
  delay(500);

  // Назва пристрою, яку ви побачите в налаштуваннях Bluetooth
  if (!SerialBT.begin("ESP32_Random_BT")) {
    Serial.println("Помилка запуску Bluetooth!");
    while (true) {
      delay(1000);
    }
  }

  Serial.println("Bluetooth готовий. Підключіться до пристрою ESP32_Random_BT");
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    long randomNumber = random(0, 51);

    // Передаємо число по Bluetooth (з перенесенням рядка)
    SerialBT.println(randomNumber);

    // Дублюємо в USB Serial для налагодження
    Serial.print("BT sent: ");
    Serial.println(randomNumber);
  }
}

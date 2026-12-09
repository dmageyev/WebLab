#include "BluetoothSerial.h"
#include <ESP32Servo.h>
#include <Preferences.h>
#include "esp_spp_api.h"
#include "esp_gap_bt_api.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled!
#endif

BluetoothSerial SerialBT;
Servo myServo;
Preferences preferences;

// Піни та налаштування
const int servoPin = 13;
const int touchPin = 4;  // GPIO 4 (Touch0)
const int ledPin = 2;    // GPIO 2 (вбудований світлодіод на більшості плат ESP32)

const String CORRECT_PIN = "1234";
const int TOUCH_THRESHOLD = 400;

String currentClientMAC = "";
String authorizedMAC = "";
esp_bd_addr_t authorizedBDA;
bool hasAuthorizedMAC = false;
bool isClientConnected = false;

volatile bool deviceFoundNearby = false;
volatile bool scanFinished = false;

// Перетворення рядка MAC у байти
bool stringToBDA(String macStr, esp_bd_addr_t bda) {
  if (macStr.length() != 17) return false;
  int values[6];
  if (sscanf(macStr.c_str(), "%x:%x:%x:%x:%x:%x",
             &values[0], &values[1], &values[2],
             &values[3], &values[4], &values[5]) == 6) {
    for (int i = 0; i < 6; ++i) {
      bda[i] = (uint8_t)values[i];
    }
    return true;
  }
  return false;
}

// Колбек GAP: відповідь телефона на запит за MAC-адресою
void gapCallback(esp_bt_gap_cb_event_t event, esp_bt_gap_cb_param_t *param) {
  if (event == ESP_BT_GAP_READ_REMOTE_NAME_EVT) {
    if (param->read_rmt_name.stat == ESP_BT_STATUS_SUCCESS) {
      deviceFoundNearby = true;
    }
    scanFinished = true;
  }
}

// Колбек SPP: підключення термінала
void btCallback(esp_spp_cb_event_t event, esp_spp_cb_param_t *param) {
  if (event == ESP_SPP_SRV_OPEN_EVT) {
    isClientConnected = true;
    char macStr[18];
    sprintf(macStr, "%02X:%02X:%02X:%02X:%02X:%02X",
            param->srv_open.rem_bda[0], param->srv_open.rem_bda[1],
            param->srv_open.rem_bda[2], param->srv_open.rem_bda[3],
            param->srv_open.rem_bda[4], param->srv_open.rem_bda[5]);
    currentClientMAC = String(macStr);
    Serial.println("Підключено термінал: " + currentClientMAC);
  } 
  else if (event == ESP_SPP_CLOSE_EVT) {
    isClientConnected = false;
    currentClientMAC = "";
    Serial.println("Термінал відключився.");
  }
}

// Перевірка присутності з блиманням світлодіода під час пошуку
bool isAuthorizedDeviceNearby() {
  if (!hasAuthorizedMAC) return false;

  // Якщо термінал вже підключений
  if (isClientConnected && currentClientMAC == authorizedMAC) {
    return true;
  }

  Serial.println("Пошук зареєстрованого пристрою поруч...");
  deviceFoundNearby = false;
  scanFinished = false;

  esp_bt_gap_read_remote_name(authorizedBDA);

  unsigned long startWait = millis();
  unsigned long lastBlink = 0;
  bool ledState = false;

  // Чекаємо відповідь до 2.5 секунд і паралельно блимаємо світлодіодом
  while (!scanFinished && (millis() - startWait < 2500)) {
    if (millis() - lastBlink >= 150) { // Інтервал блимання 150 мс
      lastBlink = millis();
      ledState = !ledState;
      digitalWrite(ledPin, ledState);
    }
    delay(10);
  }

  // Обов'язково вимикаємо світлодіод після завершення пошуку
  digitalWrite(ledPin, LOW);

  return deviceFoundNearby;
}

// Сигнал відмови (3 швидкі спалахи)
void blinkDenied() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(ledPin, HIGH);
    delay(100);
    digitalWrite(ledPin, LOW);
    delay(100);
  }
}

void openLock() {
  Serial.println("Доступ дозволено! Відкриваю замок...");
  if (isClientConnected) SerialBT.println("Unlocking...");

  digitalWrite(ledPin, HIGH); // Світлодіод світиться, поки замок відкритий
  myServo.write(90);
  delay(5000);
  myServo.write(0);
  digitalWrite(ledPin, LOW);  // Вимикаємо після закриття

  Serial.println("Замок закрито.");
  if (isClientConnected) SerialBT.println("Locked.");
}

void setup() {
  Serial.begin(115200);

  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  myServo.attach(servoPin);
  myServo.write(0);

  preferences.begin("lock-auth", false);
  authorizedMAC = preferences.getString("saved_mac", "");
  
  if (authorizedMAC != "" && stringToBDA(authorizedMAC, authorizedBDA)) {
    hasAuthorizedMAC = true;
    Serial.println("Завантажено довірений MAC: " + authorizedMAC);
  } else {
    Serial.println("Довірений MAC відсутній. Підключіться та введіть ПІН.");
  }

  SerialBT.register_callback(btCallback);
  SerialBT.begin("ESP32_Proximity_Lock");
  esp_bt_gap_register_callback(gapCallback);
}

void loop() {
  // 1. Прив'язка MAC через ПІН-код
  if (SerialBT.available()) {
    String receivedData = SerialBT.readStringUntil('\n');
    receivedData.trim();

    if (receivedData == CORRECT_PIN && currentClientMAC != "") {
      authorizedMAC = currentClientMAC;
      hasAuthorizedMAC = stringToBDA(authorizedMAC, authorizedBDA);
      preferences.putString("saved_mac", authorizedMAC);

      Serial.println("Збережено новий MAC: " + authorizedMAC);
      SerialBT.println("PIN OK! MAC saved: " + authorizedMAC);
      
      // Підтвердження збереження: 1 довгий спалах
      digitalWrite(ledPin, HIGH);
      delay(500);
      digitalWrite(ledPin, LOW);
    } else {
      SerialBT.println("Wrong PIN.");
      blinkDenied();
    }
  }
//Serial.println(touchRead(touchPin));
  // 2. Перевірка дотику до сенсора
  if (touchRead(touchPin) < TOUCH_THRESHOLD) {
    delay(50);
    if (touchRead(touchPin) < TOUCH_THRESHOLD) {
      Serial.println("Зафіксовано дотик!");

      if (isAuthorizedDeviceNearby()) {
        openLock();
      } else {
        Serial.println("Відмова: зареєстрований телефон не знайдено поруч.");
        blinkDenied();
      }

      // Чекаємо відпускання пальця
      while (touchRead(touchPin) < TOUCH_THRESHOLD) {
        delay(50);
      }
    }
  }

  delay(20);
}

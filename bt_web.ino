#include <WiFi.h>
#include <WebServer.h>
#include "BluetoothSerial.h"

// Перевірка підтримки Bluetooth
#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth не увімкнено! Перевірте налаштування плати.
#endif

// Налаштування вашої Wi-Fi мережі
const char* ssid = "ВАШ_WIFI_SSID";
const char* password = "ВАШ_WIFI_ПАРОЛЬ";

BluetoothSerial SerialBT;
WebServer server(80);

// Змінна для збереження останнього повідомлення
String currentMessage = "З Новим Роком! Очікування повідомлення через Bluetooth... 🎄";

// HTML-сторінка з новорічним дизайном та анімацією снігу
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html lang="uk">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Новорічний ESP32 Bluetooth Монітор</title>
  <style>
    * {
      box-sizing: border-box;
    }
    body {
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
      background: radial-gradient(circle at top, #1b3b5c 0%, #09131f 100%);
      color: #ffffff;
      display: flex;
      justify-content: center;
      align-items: center;
      height: 100vh;
      margin: 0;
      overflow: hidden;
    }
    #snow-canvas {
      position: fixed;
      top: 0;
      left: 0;
      width: 100%;
      height: 100%;
      pointer-events: none;
      z-index: 1;
    }
    .card {
      position: relative;
      z-index: 2;
      background: rgba(18, 34, 54, 0.85);
      backdrop-filter: blur(8px);
      padding: 35px 40px;
      border-radius: 20px;
      border: 2px solid rgba(255, 215, 0, 0.45);
      box-shadow: 0 12px 32px rgba(0, 0, 0, 0.65), 0 0 20px rgba(255, 215, 0, 0.15);
      text-align: center;
      max-width: 520px;
      width: 90%;
    }
    .garland {
      font-size: 1.5rem;
      letter-spacing: 6px;
      margin-bottom: 10px;
      animation: twinkle 2s infinite alternate;
    }
    @keyframes twinkle {
      0% { opacity: 0.7; text-shadow: 0 0 5px #ffd700; }
      100% { opacity: 1; text-shadow: 0 0 15px #ff4d4d, 0 0 25px #ffd700; }
    }
    h1 {
      font-size: 1.5rem;
      color: #ffd700;
      margin: 0 0 22px 0;
      text-shadow: 0 2px 4px rgba(0, 0, 0, 0.5);
    }
    .message-box {
      background: linear-gradient(145deg, rgba(192, 57, 43, 0.25), rgba(39, 174, 96, 0.2));
      padding: 24px;
      border-radius: 14px;
      font-size: 1.55rem;
      font-weight: 500;
      word-wrap: break-word;
      border: 1px solid rgba(255, 255, 255, 0.2);
      border-left: 6px solid #e74c3c;
      border-right: 6px solid #2ecc71;
      min-height: 50px;
      box-shadow: inset 0 2px 10px rgba(0, 0, 0, 0.3);
    }
    .status {
      margin-top: 18px;
      font-size: 0.85rem;
      color: #a8c7e0;
    }
  </style>
</head>
<body>
  <canvas id="snow-canvas"></canvas>

  <div class="card">
    <div class="garland">❄️ ✨ 🎄 ✨ ❄️</div>
    <h1>Святковий Bluetooth Монітор</h1>
    <div class="message-box" id="msg">Завантаження...</div>
    <div class="status">Оновлюється автоматично кожні 2 сек</div>
  </div>

  <script>
    // --- 1. Оновлення повідомлення з ESP32 ---
    setInterval(function() {
      fetch('/message')
        .then(response => response.text())
        .then(data => {
          document.getElementById('msg').innerText = data;
        })
        .catch(err => console.error('Помилка отримання даних:', err));
    }, 2000);

    // --- 2. Анімація падаючого снігу ---
    const canvas = document.getElementById('snow-canvas');
    const ctx = canvas.getContext('2d');
    let width = canvas.width = window.innerWidth;
    let height = canvas.height = window.innerHeight;

    window.addEventListener('resize', () => {
      width = canvas.width = window.innerWidth;
      height = canvas.height = window.innerHeight;
    });

    const snowflakes = [];
    const maxFlakes = 90;

    for (let i = 0; i < maxFlakes; i++) {
      snowflakes.push({
        x: Math.random() * width,
        y: Math.random() * height,
        r: Math.random() * 3.5 + 1.5,
        d: Math.random() * maxFlakes,
        speed: Math.random() * 1.2 + 0.5
      });
    }

    let angle = 0;

    function drawSnow() {
      ctx.clearRect(0, 0, width, height);
      ctx.fillStyle = 'rgba(255, 255, 255, 0.85)';
      ctx.beginPath();

      for (let i = 0; i < maxFlakes; i++) {
        const f = snowflakes[i];
        ctx.moveTo(f.x, f.y);
        ctx.arc(f.x, f.y, f.r, 0, Math.PI * 2, true);
      }
      ctx.fill();
      updateSnow();
      requestAnimationFrame(drawSnow);
    }

    function updateSnow() {
      angle += 0.01;
      for (let i = 0; i < maxFlakes; i++) {
        const f = snowflakes[i];
        f.y += f.speed;
        f.x += Math.sin(angle + f.d) * 0.7;

        if (f.y > height) {
          snowflakes[i] = { x: Math.random() * width, y: -5, r: f.r, d: f.d, speed: f.speed };
        }
        if (f.x > width + 5) f.x = -5;
        if (f.x < -5) f.x = width + 5;
      }
    }

    drawSnow();
  </script>
</body>
</html>
)rawliteral";

// Обробник головної сторінки
void handleRoot() {
  server.send(200, "text/html", index_html);
}

// Обробник для передачі тексту через Fetch
void handleMessage() {
  server.send(200, "text/plain; charset=utf-8", currentMessage);
}

void setup() {
  Serial.begin(115200);

  // 1. Запуск Bluetooth
  SerialBT.begin("ESP32_Message_Board");
  Serial.println("Bluetooth запущено! Можна підключатися до 'ESP32_Message_Board'");

  // 2. Підключення до Wi-Fi
  Serial.print("Підключення до Wi-Fi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWi-Fi підключено!");
  Serial.print("Відкрийте в браузері адресу: http://");
  Serial.println(WiFi.localIP());

  // 3. Налаштування маршрутів веб-сервера
  server.on("/", handleRoot);
  server.on("/message", handleMessage);
  server.begin();
  Serial.println("HTTP сервер запущено.");
}

void loop() {
  server.handleClient();

  if (SerialBT.available()) {
    String incoming = SerialBT.readStringUntil('\n');
    incoming.trim();

    if (incoming.length() > 0) {
      currentMessage = incoming;
      Serial.print("Отримано по BT: ");
      Serial.println(currentMessage);
      SerialBT.println("Отримано: " + currentMessage);
    }
  }
}

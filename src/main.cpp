#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "Yaroslav";
const char* password = "password";

WebServer server(80);

const int LED1 = 2;      // Жовтий світлодіод (D2)
const int LED2 = 15;      // Червоний світлодіод (D4)
const int BUTTON = 5;    // Кнопка (D5)

void handleRoot() {
  String html = R"rawliteral(
  <!DOCTYPE html>
  <html>
  <head>
    <meta charset="UTF-8">
    <title>ESP32 Control</title> 
    <style>
      body { font-family: Arial; text-align:center; margin-top:40px; }
      .switch { position: relative; display: inline-block; width: 60px; height: 34px; }
      .switch input { display:none; }
      .slider {
        position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0;
        background-color: #ccc; transition: .4s; border-radius: 34px;
      }
      .slider:before {
        position: absolute; content: ""; height: 26px; width: 26px; left: 4px; bottom: 4px;
        background-color: white; transition: .4s; border-radius: 50%;
      }
      input:checked + .slider { background-color: #ff0000; } 
      input:checked + .slider.yellow { background-color: #39b417ff; } /* Жовтий для LED1 */
      input:checked + .slider.red { background-color: #ff0000; }    /* Червоний для LED2 */
      input:checked + .slider:before { transform: translateX(26px); }
      #status { margin-top:20px; font-size:18px; }
    </style>
  </head>
  <body>
    <h1>ESP32 Web Control</h1>
    
    <p>LED 1</p>
    <label class="switch">
      <input type="checkbox" id="led1" onchange="toggleLED(1)">
      <span class="slider yellow"></span>
    </label>

    <p>LED 2</p>
    <label class="switch">
      <input type="checkbox" id="led2" onchange="toggleLED(2)">
      <span class="slider red"></span>
    </label>

    <div id="status">Button: ...</div>

    <script>
      function toggleLED(num) {
        var state = document.getElementById("led"+num).checked ? "on" : "off";
        fetch("/led"+num+"/"+state);
      }
      async function updateStatus() {
        try {
            let res = await fetch("/status");
            let data = await res.text();
            let obj = JSON.parse(data);
            // Оновлюємо стан перемикачів, якщо змінили кнопкою або зовнішньо
            // (Можна закоментувати, якщо ви хочете керувати тільки з вебу)
            // document.getElementById("led1").checked = obj.led1;
            // document.getElementById("led2").checked = obj.led2;
            
            document.getElementById("status").innerText = "Button (D5): " + (obj.button ? "Released" : "Pressed");
        } catch (e) {
            console.log("Connection error");
        }
      }
      setInterval(updateStatus, 1000);
      updateStatus();
    </script>
  </body>
  </html>
  )rawliteral";

  server.send(200, "text/html", html);
}

void handleLed(int num, bool state) {
  int pin = (num == 1) ? LED1 : LED2;
  digitalWrite(pin, state ? HIGH : LOW);
  server.send(200, "text/plain", "OK");
}

void handleStatus() {
  bool b = digitalRead(BUTTON); // INPUT_PULLUP: 1 = відпущена, 0 = натиснута
  bool l1 = ! digitalRead(LED1);
  bool l2 = !digitalRead(LED2);
  String json = "{\"button\":" + String(b) + ",\"led1\":" + String(l1) + ",\"led2\":" + String(l2) + "}";
  server.send(200, "application/json", json);
}

void setup() {
  // Важливо: D2 (GPIO2) також керує синім світлодіодом на самій платі.
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  
  // Ваша кнопка підключена до GND, тому використовуємо INPUT_PULLUP
  pinMode(BUTTON, INPUT);

  Serial.begin(115200);
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) { 
    delay(500); 
    Serial.print("."); 
  }
  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());
  server.on("/", handleRoot);
  server.on("/led1/on", [](){ handleLed(1,true); });
  server.on("/led1/off", [](){ handleLed(1,false); });
  server.on("/led2/on", [](){ handleLed(2,true); });
  server.on("/led2/off", [](){ handleLed(2,false); });
  server.on("/status", handleStatus);

  server.begin();
}

void loop() {
  server.handleClient();
}

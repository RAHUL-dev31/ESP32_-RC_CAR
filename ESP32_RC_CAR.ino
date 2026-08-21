/*
  ESP32 WiFi RC Car
  -----------------
  Creates a WiFi Access Point and hosts a web page (control panel)
  that works in any mobile browser. Buttons on the page send HTTP
  requests to the ESP32, which drives two DC motors through an
  L298N (or similar) motor driver.

  WIRING (L298N -> ESP32):
    ENA -> GPIO 14
    IN1 -> GPIO 27
    IN2 -> GPIO 26
    IN3 -> GPIO 25
    IN4 -> GPIO 33
    ENB -> GPIO 32
    GND -> GND (shared with ESP32)
*/

#include <WiFi.h>
#include <WebServer.h>

const char* AP_SSID = "ESP32-RC-Car";
const char* AP_PASSWORD = "rccar123";

const int ENA = 14;
const int IN1 = 27;
const int IN2 = 26;
const int IN3 = 25;
const int IN4 = 33;
const int ENB = 32;

const int PWM_FREQ = 1000;
const int PWM_RES  = 8;
const int PWM_CH_A = 0;
const int PWM_CH_B = 1;

int currentSpeed = 200;

WebServer server(80);

void setLeftMotor(int speed, bool forward) {
  digitalWrite(IN1, forward ? HIGH : LOW);
  digitalWrite(IN2, forward ? LOW : HIGH);
  ledcWrite(PWM_CH_A, speed);
}

void setRightMotor(int speed, bool forward) {
  digitalWrite(IN3, forward ? HIGH : LOW);
  digitalWrite(IN4, forward ? LOW : HIGH);
  ledcWrite(PWM_CH_B, speed);
}

void stopMotors() {
  ledcWrite(PWM_CH_A, 0);
  ledcWrite(PWM_CH_B, 0);
}

void moveForward() {
  setLeftMotor(currentSpeed, true);
  setRightMotor(currentSpeed, true);
}

void moveBackward() {
  setLeftMotor(currentSpeed, false);
  setRightMotor(currentSpeed, false);
}

void turnLeft() {
  setLeftMotor(currentSpeed, false);
  setRightMotor(currentSpeed, true);
}

void turnRight() {
  setLeftMotor(currentSpeed, true);
  setRightMotor(currentSpeed, false);
}

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1, user-scalable=no">
  <title>ESP32 RC Car</title>
  <style>
    * { box-sizing: border-box; -webkit-user-select: none; user-select: none; touch-action: manipulation; }
    body {
      margin: 0; height: 100vh; background: #111827;
      color: #f9fafb; font-family: Arial, Helvetica, sans-serif;
      display: flex; flex-direction: column; align-items: center; justify-content: center;
    }
    h1 { font-size: 1.2rem; margin: 10px 0; color: #93c5fd; }
    .pad {
      display: grid;
      grid-template-columns: 80px 80px 80px;
      grid-template-rows: 80px 80px 80px;
      gap: 10px;
      margin: 20px 0;
    }
    button {
      font-size: 1.8rem; border: none; border-radius: 14px;
      background: #2563eb; color: white; touch-action: manipulation;
    }
    button:active { background: #1d4ed8; }
    #stopBtn { background: #dc2626; }
    #stopBtn:active { background: #b91c1c; }
    .speed { width: 80%; max-width: 300px; margin-top: 20px; text-align: center; }
    input[type=range] { width: 100%; }
    .status { margin-top: 10px; font-size: 0.9rem; color: #9ca3af; }
  </style>
</head>
<body>
  <h1>ESP32 RC Car</h1>
  <div class="pad">
    <div></div>
    <button ontouchstart="send('F')" ontouchend="send('S')" onmousedown="send('F')" onmouseup="send('S')">&#8593;</button>
    <div></div>

    <button ontouchstart="send('L')" ontouchend="send('S')" onmousedown="send('L')" onmouseup="send('S')">&#8592;</button>
    <button id="stopBtn" onclick="send('S')">&#9632;</button>
    <button ontouchstart="send('R')" ontouchend="send('S')" onmousedown="send('R')" onmouseup="send('S')">&#8594;</button>

    <div></div>
    <button ontouchstart="send('B')" ontouchend="send('S')" onmousedown="send('B')" onmouseup="send('S')">&#8595;</button>
    <div></div>
  </div>

  <div class="speed">
    Speed: <span id="speedVal">200</span>
    <input type="range" min="80" max="255" value="200" id="speedSlider" oninput="setSpeed(this.value)">
  </div>
  <div class="status" id="status">Ready</div>

  <script>
    function send(cmd) {
      fetch('/cmd?dir=' + cmd)
        .then(r => r.text())
        .then(t => { document.getElementById('status').innerText = 'Command: ' + cmd; })
        .catch(e => { document.getElementById('status').innerText = 'Connection error'; });
    }
    function setSpeed(val) {
      document.getElementById('speedVal').innerText = val;
      fetch('/speed?value=' + val);
    }
  </script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleCmd() {
  if (server.hasArg("dir")) {
    String dir = server.arg("dir");
    if (dir == "F") moveForward();
    else if (dir == "B") moveBackward();
    else if (dir == "L") turnLeft();
    else if (dir == "R") turnRight();
    else if (dir == "S") stopMotors();
  }
  server.send(200, "text/plain", "OK");
}

void handleSpeed() {
  if (server.hasArg("value")) {
    currentSpeed = constrain(server.arg("value").toInt(), 0, 255);
  }
  server.send(200, "text/plain", "OK");
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  ledcSetup(PWM_CH_A, PWM_FREQ, PWM_RES);
  ledcAttachPin(ENA, PWM_CH_A);
  ledcSetup(PWM_CH_B, PWM_FREQ, PWM_RES);
  ledcAttachPin(ENB, PWM_CH_B);

  stopMotors();

  WiFi.softAP(AP_SSID, AP_PASSWORD);
  IPAddress ip = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(ip);

  server.on("/", handleRoot);
  server.on("/cmd", handleCmd);
  server.on("/speed", handleSpeed);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}

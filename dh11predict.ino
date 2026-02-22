#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>

#define DHTPIN 4
#define DHTTYPE DHT11

#define HISTORY 5

#define TEMP_THRESHOLD 3.0
#define HUM_THRESHOLD 8.0

const char* ssid = "ssid";
const char* password = "pswd";

WebServer server(80);
DHT dht(DHTPIN, DHTTYPE);

float tempHistory[HISTORY];
float humHistory[HISTORY];

int indexPos = 0;
bool bufferFilled = false;

float currentTemp = 0;
float currentHum = 0;

float predictedTemp = 0;
float predictedHum = 0;

String anomalyStatus = "Collecting data";

float predict(float arr[]) {
  float sum = 0;
  for (int i = 0; i < HISTORY; i++)
    sum += arr[i];
  return sum / HISTORY;
}

void updateSensor() {

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) return;

  currentTemp = t;
  currentHum = h;

  tempHistory[indexPos] = t;
  humHistory[indexPos] = h;

  indexPos++;

  if (indexPos >= HISTORY) {
    indexPos = 0;
    bufferFilled = true;
  }

  if (bufferFilled) {

    predictedTemp = predict(tempHistory);
    predictedHum = predict(humHistory);

    float tempDiff = abs(currentTemp - predictedTemp);
    float humDiff = abs(currentHum - predictedHum);

    if (tempDiff > TEMP_THRESHOLD || humDiff > HUM_THRESHOLD)
      anomalyStatus = "ANOMALY DETECTED";
    else
      anomalyStatus = "NORMAL";
  }
}

String getHTML() {

  String color = anomalyStatus == "ANOMALY DETECTED" ? "#ff4444" : "#00c853";

  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="refresh" content="2">
<title>ESP32 Edge AI Dashboard</title>
<style>

body{
font-family: Arial;
background:#0f172a;
color:white;
text-align:center;
}

.card{
background:#1e293b;
padding:20px;
margin:20px;
border-radius:10px;
display:inline-block;
width:250px;
}

.value{
font-size:32px;
font-weight:bold;
}

.status{
font-size:24px;
font-weight:bold;
padding:10px;
border-radius:8px;
}

</style>
</head>
<body>

<h1>ESP32 Edge AI Monitor</h1>

<div class="card">
<h2>Current Temp</h2>
<div class="value">)rawliteral";

  html += String(currentTemp);

  html += R"rawliteral( °C</div>
</div>

<div class="card">
<h2>Predicted Temp</h2>
<div class="value">)rawliteral";

  html += String(predictedTemp);

  html += R"rawliteral( °C</div>
</div>

<div class="card">
<h2>Current Humidity</h2>
<div class="value">)rawliteral";

  html += String(currentHum);

  html += R"rawliteral( %</div>
</div>

<div class="card">
<h2>Predicted Humidity</h2>
<div class="value">)rawliteral";

  html += String(predictedHum);

  html += R"rawliteral( %</div>
</div>

<div class="card">
<h2>Status</h2>
<div class="status" style="background:)rawliteral";

  html += color;

  html += R"rawliteral(;">)rawliteral";

  html += anomalyStatus;

  html += R"rawliteral(</div>
</div>

</body>
</html>
)rawliteral";

  return html;
}

void handleRoot() {
  server.send(200, "text/html", getHTML());
}

void setup() {

  Serial.begin(115200);
  dht.begin();

  WiFi.begin(ssid, password);

  Serial.print("Connecting");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Connected");

  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.begin();

}

void loop() {

  server.handleClient();

  static unsigned long lastUpdate = 0;

  if (millis() - lastUpdate > 2000) {
    updateSensor();
    lastUpdate = millis();
  }
}

#include <WiFi.h>
#include <WebServer.h>

// --- Network Configuration ---
const char* ssid = "XXXXXX";
const char* password = "XXXXXXX";

// --- Hardware Configuration ---
#define POWER_PIN 32
#define SIGNAL_PIN 34

// --- Calibration & Logic ---
const int VAL_DRY = 0;
const int VAL_WET = 1630;
const int ALERT_THRESHOLD_PERCENT = 90; // Trigger alert at 90% capacity

WebServer server(80);

// --- Embedded HTML Frontend ---
// Stored in program memory (PROGMEM) to save RAM
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Tank Alert System</title>
  <style>
    body { font-family: Arial, sans-serif; background-color: #121212; color: white; text-align: center; padding: 20px; }
    .tank-wrapper { margin: 30px auto; width: 120px; height: 300px; border: 4px solid #555; border-radius: 10px; position: relative; background-color: #222; overflow: hidden; }
    #water-level { position: absolute; bottom: 0; left: 0; width: 100%; height: 0%; background-color: #2196F3; transition: height 0.5s ease-out, background-color 0.5s; }
    #alert-banner { display: none; background-color: #f44336; color: white; padding: 15px; margin-bottom: 20px; border-radius: 5px; font-weight: bold; font-size: 1.2em; animation: flash 1s infinite; }
    .data-box { background-color: #1e1e1e; padding: 15px; border-radius: 8px; border: 1px solid #333; display: inline-block; min-width: 200px; }
    .value { font-size: 2em; font-weight: bold; color: #4CAF50; }
    @keyframes flash { 0% { opacity: 1; } 50% { opacity: 0.5; } 100% { opacity: 1; } }
  </style>
</head>
<body>
  <h2>Edge Sensor Telemetry</h2>
  
  <div id="alert-banner">WARNING: TANK CAPACITY THRESHOLD EXCEEDED</div>

  <div class="tank-wrapper">
    <div id="water-level"></div>
  </div>

  <div class="data-box">
    <div>Level: <span id="percent-val" class="value">0</span>%</div>
    <div style="font-size: 0.8em; color: #888; margin-top: 5px;">Raw ADC: <span id="raw-val">0</span></div>
  </div>

  <script>
    setInterval(function() {
      fetch('/api/data')
        .then(response => response.json())
        .then(data => {
          document.getElementById('raw-val').innerText = data.raw;
          document.getElementById('percent-val').innerText = data.percent;
          
          let waterDiv = document.getElementById('water-level');
          waterDiv.style.height = data.percent + '%';
          
          let alertBanner = document.getElementById('alert-banner');
          
          if(data.alert) {
            waterDiv.style.backgroundColor = '#f44336'; // Turn red
            alertBanner.style.display = 'block';
          } else {
            waterDiv.style.backgroundColor = '#2196F3'; // Turn blue
            alertBanner.style.display = 'none';
          }
        });
    }, 1000); // Poll every 1000ms
  </script>
</body>
</html>
)rawliteral";

// --- Sensor Reading Function ---
void readSensorData(int &raw, int &percent, bool &alert) {
  digitalWrite(POWER_PIN, HIGH);
  delay(10); 
  raw = analogRead(SIGNAL_PIN);
  digitalWrite(POWER_PIN, LOW); 

  percent = map(raw, VAL_DRY, VAL_WET, 0, 100);
  percent = constrain(percent, 0, 100);
  
  alert = (percent >= ALERT_THRESHOLD_PERCENT);
}

// --- Server Handlers ---
void handleRoot() {
  server.send(200, "text/html", index_html);
}

void handleApiData() {
  int raw, percent;
  bool alert;
  readSensorData(raw, percent, alert);

  String json = "{";
  json += "\"raw\":" + String(raw) + ",";
  json += "\"percent\":" + String(percent) + ",";
  json += "\"alert\":" + (alert ? String("true") : String("false"));
  json += "}";
  
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  
  pinMode(POWER_PIN, OUTPUT);
  digitalWrite(POWER_PIN, LOW);
  analogSetAttenuation(ADC_11db);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected. IP Address: ");
  Serial.println(WiFi.localIP());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/data", HTTP_GET, handleApiData);
  server.begin();
}

void loop() {
  server.handleClient();
  delay(2);
}

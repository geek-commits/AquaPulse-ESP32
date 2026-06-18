# ESP32 Water Level Monitoring System

A lightweight, browser-based water level monitoring solution built with an **ESP32** and an **analog water level sensor**. The ESP32 reads the sensor, converts the raw ADC value into a calibrated percentage, and hosts a responsive web dashboard over the local Wi-Fi network.

The dashboard displays the current tank level, raw sensor reading, a visual tank indicator, and a warning when the configured capacity threshold is reached.

## Features

- Real-time water level monitoring through a web browser
- Responsive, mobile-friendly dashboard hosted directly on the ESP32
- Visual tank level animation
- Raw ADC and percentage readings
- Configurable high-level alert threshold
- JSON API for external integrations
- Sensor power switching to reduce continuous sensor exposure and unnecessary power use
- No third-party Arduino libraries required

## System Architecture

```mermaid
flowchart LR
    A[Analog Water Level Sensor] -->|ADC signal| B[ESP32]
    B -->|Wi-Fi / HTTP| C[Embedded Web Server]
    C --> D[Browser Dashboard]
    C --> E[JSON API /api/data]
```

## Hardware Requirements

- ESP32 development board
- Analog water level sensor
- Jumper wires
- USB cable for programming and power
- Access to a 2.4 GHz Wi-Fi network

> Ensure the sensor output voltage remains within the ESP32 ADC input range. Do not apply 5 V directly to an ESP32 GPIO pin.

## Wiring

| Sensor connection | ESP32 pin | Purpose |
|---|---:|---|
| VCC / Power | GPIO 32 | Sensor power control |
| Signal / Analog output | GPIO 34 | ADC input |
| GND | GND | Common ground |

GPIO 34 is input-only on the ESP32, making it suitable for the analog sensor signal. GPIO 32 is switched on only while a reading is being taken.

## Software Requirements

- [Arduino IDE](https://www.arduino.cc/en/software) or another compatible Arduino development environment
- ESP32 board support installed in the Arduino IDE
- An ESP32 board profile matching your development board

The project uses `WiFi.h` and `WebServer.h`, both included with the ESP32 Arduino core.

## Getting Started

### 1. Clone the repository

```bash
git clone <your-repository-url>
cd <your-repository-directory>
```

Alternatively, download the project as a ZIP file and extract it.

### 2. Open the sketch

Open the following file in the Arduino IDE:

```text
Water_level_sensing_Esp32.ino
```

### 3. Configure Wi-Fi

Update the network credentials near the top of the sketch:

```cpp
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";
```

For a public repository, avoid committing real credentials. A separate, ignored secrets file is recommended for production use.

### 4. Select the board and port

In the Arduino IDE:

1. Select the correct ESP32 board under **Tools > Board**.
2. Select the connected device under **Tools > Port**.
3. Confirm the Serial Monitor baud rate is set to `115200`.

### 5. Upload and connect

Compile and upload the sketch, then open the Serial Monitor. After the ESP32 connects to Wi-Fi, it prints its local IP address:

```text
WiFi Connected. IP Address:
192.168.x.x
```

Open that address in a browser connected to the same network.

## Dashboard Behavior

The ESP32 serves the dashboard at:

```text
http://<esp32-ip-address>/
```

The browser requests fresh data every second. The interface displays:

- Water level as a percentage
- Raw ADC sensor value
- Animated tank fill level
- Red warning state when the threshold is reached

The default warning threshold is **90%**.

## API Reference

### Get sensor data

```http
GET /api/data
```

Example response:

```json
{
  "raw": 1260,
  "percent": 77,
  "alert": false
}
```

| Field | Type | Description |
|---|---|---|
| `raw` | Integer | Raw ESP32 ADC reading |
| `percent` | Integer | Calibrated water level from 0 to 100 |
| `alert` | Boolean | `true` when the alert threshold is reached |

This endpoint can be consumed by dashboards, automation tools, mobile applications, or other services on the same network.

## Calibration

Sensor readings vary by sensor model, supply voltage, tank geometry, water conductivity, and installation position. Calibration is therefore essential.

The current calibration values are:

```cpp
const int VAL_DRY = 0;
const int VAL_WET = 1630;
```

To calibrate:

1. Keep the sensor dry and record the raw ADC value.
2. Place the sensor at the intended maximum water level and record the raw ADC value.
3. Replace `VAL_DRY` and `VAL_WET` with the measured values.
4. Upload the updated sketch and verify the displayed percentage.

The percentage is calculated using:

```cpp
percent = map(raw, VAL_DRY, VAL_WET, 0, 100);
percent = constrain(percent, 0, 100);
```

## Configuration

The main settings are located near the top of the sketch:

```cpp
#define POWER_PIN 32
#define SIGNAL_PIN 34

const int VAL_DRY = 0;
const int VAL_WET = 1630;
const int ALERT_THRESHOLD_PERCENT = 90;
```

| Setting | Default | Description |
|---|---:|---|
| `POWER_PIN` | 32 | GPIO used to power the sensor during readings |
| `SIGNAL_PIN` | 34 | ADC pin connected to the sensor output |
| `VAL_DRY` | 0 | Calibrated dry reading |
| `VAL_WET` | 1630 | Calibrated full-level reading |
| `ALERT_THRESHOLD_PERCENT` | 90 | Percentage that activates the warning state |

## How It Works

1. The ESP32 sets the sensor power pin high.
2. It waits briefly for the signal to stabilize.
3. It reads the analog value from GPIO 34.
4. It switches the sensor power off.
5. It maps the raw ADC value to a percentage.
6. It returns the result through `/api/data`.
7. The browser updates the dashboard every second.

The sketch configures the ADC with `ADC_11db` attenuation to support a wider measurable voltage range on compatible ESP32 boards.

## Project Structure

```text
.
├── Water_level_sensing_Esp32.ino  # Firmware, web server, API, and dashboard
└── README.md                      # Project documentation
```

## Troubleshooting

### The ESP32 does not connect to Wi-Fi

- Confirm the SSID and password are correct.
- Verify the network supports 2.4 GHz Wi-Fi.
- Move the ESP32 closer to the router.
- Restart the board and inspect the Serial Monitor at `115200` baud.

### The dashboard does not open

- Confirm the computer or phone is connected to the same network as the ESP32.
- Use the exact IP address printed in the Serial Monitor.
- Check whether client isolation is enabled on the router or guest network.
- Confirm that port 80 is not blocked on the local network.

### The reading remains at 0% or 100%

- Verify the signal wire is connected to GPIO 34.
- Confirm the sensor and ESP32 share a common ground.
- Recalibrate `VAL_DRY` and `VAL_WET`.
- Check that the sensor output is compatible with the ESP32 ADC voltage range.

### Readings are unstable

- Keep sensor wiring short and secure.
- Use a stable power source.
- Add software averaging or a median filter.
- Increase the stabilization delay before `analogRead()` if required.

## Security and Deployment Notes

This project is designed primarily for trusted local networks. The current implementation:

- Uses unencrypted HTTP
- Stores Wi-Fi credentials in the firmware source
- Does not require authentication to view the dashboard or API
- Blocks in `setup()` until Wi-Fi is connected

For a production deployment, consider adding credential isolation, authentication, connection timeout handling, over-the-air updates, and encrypted communication through an appropriate gateway or network architecture.

## Potential Enhancements

- Moving-average or median filtering for smoother readings
- Historical data logging
- MQTT, Home Assistant, or cloud integration
- Email, SMS, Telegram, or push notifications
- Wi-Fi configuration portal
- Over-the-air firmware updates
- Multiple tank support
- Automatic pump or valve control with safety interlocks
- Low-level and sensor-fault alerts

## Contributing

Contributions are welcome. Create a feature branch, make focused changes, test them on the target hardware, and submit a pull request with a clear description of the improvement.

## Disclaimer

This project is intended for monitoring and prototyping. Do not rely on it as the sole protection against flooding, overflow, pump damage, or other safety-critical failures. Use appropriate physical safeguards and independent protection systems where required.

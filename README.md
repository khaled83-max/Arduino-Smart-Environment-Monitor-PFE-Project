# Arduino Smart Environment Monitor

This Arduino project is a smart sensor node that monitors temperature, humidity, and gas levels. It communicates over an Ethernet network to publish real-time sensor data to an MQTT broker. Additionally, it uses a SIM900A module to send SMS alerts if environmental readings cross critical thresholds, and responds to incoming SMS status requests.

## Features
- **Temperature & Humidity Monitoring:** Utilizes a DHT22 sensor to capture accurate climate data.
- **Gas Detection:** Integrates an analog gas sensor to monitor harmful gas levels.
- **MQTT Integration:** Connects via an Ethernet shield to publish metrics and alerts to MQTT topics.
- **SMS Alerts:** Sends SMS notifications to a predefined administrator number during critical alerts.
- **SMS Commands:** Users can text `STATUS` to the device to get an instant reply with current readings.

## Requirements
- Arduino Uno / Mega (or compatible board)
- Ethernet Shield
- DHT22 Sensor
- Analog Gas Sensor (e.g., MQ-2)
- SIM900A GSM Module

## Setup & Configuration

1. **Clone the repository.**
2. **Configure Secrets:** 
   Because this is an Arduino (C++) project, `.env` files are not natively read at runtime. Instead, this project uses a `secrets.h` header file.
   * Rename `secrets.example.h` to `secrets.h`.
   * Open `secrets.h` and update your sensitive information (Phone number, MAC address, IPs).
   * Note: `secrets.h` and `.env` are excluded from version control via `.gitignore`.
3. **Open in Arduino IDE.**
4. **Install Required Libraries:**
   Make sure you have the following libraries installed in your Arduino IDE:
   - `PubSubClient` (by Nick O'Leary)
   - `DHT sensor library` (by Adafruit)
5. **Upload** the code to your Arduino.

## License
MIT License

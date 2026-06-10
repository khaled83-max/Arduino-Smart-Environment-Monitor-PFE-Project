#include <SPI.h>
#include <Ethernet.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <SoftwareSerial.h>

#define DHTPIN 3
#define DHTTYPE DHT22
#define GAS_ANALOG_PIN A0

DHT dht(DHTPIN, DHTTYPE);

byte mac[] = { 0x00, 0x1A, 0x2B, 0x3C, 0x4D, 0x5E };
IPAddress ip(192, 168, 0, 101);
IPAddress mqttServer(192, 168, 0, 100);

EthernetClient ethClient;
PubSubClient client(ethClient);

const char* mqttTopicTemp = "sensor/temperature";
const char* mqttTopicHumidity = "sensor/humidity";
const char* mqttTopicGasAnalog = "sensor/gasAnalog";
const char* mqttTopicAlertTemp = "alerts/temperature";
const char* mqttTopicAlertGas = "alerts/gas";
const char* mqttTopicAlertHumidite = "alerts/humidite";

// SIM900A configuration
SoftwareSerial sim900(7, 8); // TX, RX
const char* phoneNumber = "+21652800509"; // Remplace par ton numéro

// Flags pour éviter les envois multiples
bool tempAlertSent = false;
bool gasAlertSent = false;
bool coldAlertSent = false;
bool normalTempSent = false;
bool humidHighAlertSent = false;
bool humidLowAlertSent = false;
bool humidNormalAlertSent = false;
bool gasNormalAlertSent = false;
bool smsProcessed = false;

void sendSMS(String message) {
  

  Serial.println("📲 Envoi du SMS...");
  sim900.println("AT+CMGF=1");
  delay(1000);

  sim900.print("AT+CMGS=\"");
  sim900.print(phoneNumber);
  sim900.println("\"");
  delay(1000);

  sim900.print(message);
  delay(100);
  sim900.write(26); // CTRL+Z
  Serial.println("📨 Message envoyé : " + message);
  delay(5000);
}

void checkIncomingSMS(float temperature, float humidity, int gasValue) {
  sim900.println("AT+CMGL=\"REC UNREAD\"");
  delay(1000);

  String sms = "";
  while (sim900.available()) {
    sms += (char)sim900.read();
  }

  if (sms.indexOf("STATUS") >= 0 || sms.indexOf("status") >= 0) {
    if (!smsProcessed) {
      String response = String(temperature) + "C " +
                        String(humidity) + "% " +
                        "G:" + String(gasValue);
      sendSMS(response);
      delay(2000);
      sim900.println("AT+CMGD=0,1"); // Supprimer tous les messages
      delay(1000);
      smsProcessed = true;
    }
  } else {
    smsProcessed = false;
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Connexion au broker MQTT...");
    if (client.connect("ArduinoClient")) {
      Serial.println("Connecté au broker MQTT");
    } else {
      Serial.print("Échec, code erreur : ");
      Serial.println(client.state());
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(9600);
  sim900.begin(4800);
  dht.begin();
  Ethernet.begin(mac, ip);
  delay(1000);
  client.setServer(mqttServer, 1883);
  reconnect();
  Serial.print("connecté au réseau local avec l'IP: ");
  Serial.println(Ethernet.localIP());
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }

  float temperature = dht.readTemperature();
  float humidite = dht.readHumidity();
  int gas = analogRead(GAS_ANALOG_PIN);

  if (!isnan(temperature)) {
    client.publish(mqttTopicTemp, String(temperature).c_str());
    Serial.print("Température envoyée: ");
    Serial.println(temperature);

    if (temperature > 25 && !tempAlertSent) {
      String mqttMsg = "🌡️ ALERTE: Température élevée !";
      String smsMsg = "ALERTE: Temperature elevee !";
      client.publish(mqttTopicAlertTemp, mqttMsg.c_str());
      sendSMS(smsMsg);
      tempAlertSent = true;
      coldAlertSent = false;
      normalTempSent = false;
    } else if (temperature < 20 && !coldAlertSent) {
      String mqttMsg = "❄️ ALERTE: Température trop basse !";
      String smsMsg = "ALERTE: Temperature trop basse !";
      client.publish(mqttTopicAlertTemp, mqttMsg.c_str());
      sendSMS(smsMsg);
      coldAlertSent = true;
      tempAlertSent = false;
      normalTempSent = false;
    } else if (temperature >= 20 && temperature <= 25 && !normalTempSent) {
      String mqttMsg = "✅ Température normale";
      client.publish(mqttTopicAlertTemp, mqttMsg.c_str());
      tempAlertSent = false;
      coldAlertSent = false;
      normalTempSent = true;
    }
  }

  if (!isnan(humidite)) {
    client.publish(mqttTopicHumidity, String(humidite).c_str());
    Serial.print("Humidité envoyée: ");
    Serial.println(humidite);

    if (humidite > 55 && !humidHighAlertSent) {
      String mqttMsg = "📈 ALERTE: Humidité élevée !";
      String smsMsg = "ALERTE: Humidite elevee !";
      client.publish(mqttTopicAlertHumidite, mqttMsg.c_str());
      sendSMS(smsMsg);
      humidHighAlertSent = true;
      humidLowAlertSent = false;
      humidNormalAlertSent = false;
    } else if (humidite < 45 && !humidLowAlertSent) {
      String mqttMsg = "📉 ALERTE: Humidité trop basse !";
      String smsMsg = "ALERTE: Humidite trop basse !";
      client.publish(mqttTopicAlertHumidite, mqttMsg.c_str());
      sendSMS(smsMsg);
      humidLowAlertSent = true;
      humidHighAlertSent = false;
      humidNormalAlertSent = false;
    } else if (humidite >= 45 && humidite <= 55 && !humidNormalAlertSent) {
      String mqttMsg = "✅ Humidité normale";
      client.publish(mqttTopicAlertHumidite, mqttMsg.c_str());
      humidHighAlertSent = false;
      humidLowAlertSent = false;
      humidNormalAlertSent = true;
    }
  }

  client.publish(mqttTopicGasAnalog, String(gas).c_str());
  Serial.print("Gaz envoyé: ");
  Serial.println(gas);

  if (gas > 400 && !gasAlertSent) {
    String mqttMsg = "☠️ ALERTE: Niveau de gaz dangereux !";
    String smsMsg = "ALERTE: Niveau de gaz dangereux !";
    client.publish(mqttTopicAlertGas, mqttMsg.c_str());
    sendSMS(smsMsg);
    gasAlertSent = true;
    gasNormalAlertSent = false;
  } else if (gas <= 400 && !gasNormalAlertSent) {
    String mqttMsg = "🟢 Niveau de gaz normal";
    client.publish(mqttTopicAlertGas, mqttMsg.c_str());
    gasAlertSent = false;
    gasNormalAlertSent = true;
  }

  // ✅ Vérifie si un SMS de commande est reçu
  checkIncomingSMS(temperature, humidite, gas);

  delay(2000);
}

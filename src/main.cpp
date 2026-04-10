#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <LiquidCrystal.h>
#include <Servo.h>

// LCD: RS on 15 (avoiding Pin 2), E on 16, D4-D7 on 23, 27, 26, 25
LiquidCrystal lcd(15, 16, 23, 27, 26, 25);
Servo s1, s2, s3;
int buzzer = 4, led = 33, pir = 5, trig = 17, echo = 18;
int p1 = 34, p2 = 35, p3 = 32;

// MQTT Settings
const char* ssid = "Wokwi-GUEST";
const char* mqtt_server = "broker.hivemq.com";
const char* cmd_topic = "pillbox/yourname/commands";
const char* alert_topic = "pillbox/yourname/alerts";

WiFiClient espClient;
PubSubClient client(espClient);

// Logic Variables
bool isAlarmActive = false;
bool pendingCheck = false; // NEW: Flag to tell the loop to do the Pre-Flight Check
int pendingServo = 0;
String pendingPill = "";
unsigned long alarmStartTime = 0;
const unsigned long timeoutLimit = 30000; 

// Background Empty Alert Flags
bool emptyAlert1 = false;
bool emptyAlert2 = false;
bool emptyAlert3 = false;

void sendUpdate(String type, String msg) {
  JsonDocument doc;
  doc["type"] = type;
  doc["message"] = msg;
  char buffer[256];
  serializeJson(doc, buffer);
  client.publish(alert_topic, buffer);
  Serial.println("Sent to Backend: " + msg);
}

void callback(char* topic, byte* payload, unsigned int length) {
  JsonDocument doc;
  deserializeJson(doc, payload, length);
  
  if (doc["command"] == "dispense") {
    // 1. Grab the data from the cloud
    pendingServo = doc["servo"].as<int>();
    pendingPill = doc["pill"].as<String>();
    
    // 2. Flip the switch to trigger the check in the main loop!
    // We do NOT check weight or delay here anymore to keep the network alive.
    pendingCheck = true; 
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  lcd.begin(16, 2);
  s1.attach(14); s2.attach(12); s3.attach(13);
  pinMode(buzzer, OUTPUT); pinMode(led, OUTPUT); pinMode(pir, INPUT);
  pinMode(trig, OUTPUT); pinMode(echo, INPUT);
  
  WiFi.begin(ssid, "");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi Connected!");
  
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

long getDistance() {
  digitalWrite(trig, LOW); delayMicroseconds(2);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  return pulseIn(echo, HIGH) * 0.034 / 2;
}

void reconnect() {
  while (!client.connected()) {
    if (client.connect("ESP32_Pillbox_Pratyaksh")) {
      client.subscribe(cmd_topic);
      Serial.println("MQTT Connected");
    } else {
      delay(5000);
    }
  }
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop(); // Let MQTT breathe

  // --- THE PRE-FLIGHT CHECK ---
  if (pendingCheck) {
    pendingCheck = false; // Turn off the flag so this only runs once

    Serial.println("Alarm Triggered for: " + pendingPill);
    lcd.clear();
    lcd.print("TIME FOR MED:");
    lcd.setCursor(0, 1);
    lcd.print(pendingPill);

    // Read the weight safely
    int weight = (pendingServo == 1) ? analogRead(p1) : (pendingServo == 2) ? analogRead(p2) : analogRead(p3);

    if (weight < 500) {
      // It is empty! Wait 2 seconds so the user can read the LCD
      // (This delay is completely safe because we are in the main loop!)
      delay(2000); 

      lcd.clear();
      lcd.print("EMPTY! NO PILL");
      lcd.setCursor(0, 1);
      lcd.print("REFILL NEEDED");

      // Send the instant emergency notification
      sendUpdate("refill", "DISPENSE FAILED: " + pendingPill + " is empty!");
    } else {
      // Medicine is available. Start the alarm state!
      isAlarmActive = true;
      alarmStartTime = millis();
    }
  }

  // --- NORMAL ALARM LOGIC ---
  else if (isAlarmActive) {
    // Audio/Visual Cues
    digitalWrite(led, (millis() / 500) % 2); 
    if ((millis() / 500) % 2) tone(buzzer, 1000); else noTone(buzzer);

    // Presence Check
    bool userPresent = digitalRead(pir);
    long dist = getDistance();

    if (userPresent && dist < 10) {
      noTone(buzzer); digitalWrite(led, LOW);
      lcd.clear(); lcd.print("DISPENSING...");
      
      if(pendingServo == 1) { s1.write(90); delay(1000); s1.write(0); }
      else if(pendingServo == 2) { s2.write(90); delay(1000); s2.write(0); }
      else { s3.write(90); delay(1000); s3.write(0); }
      
      sendUpdate("success", "User collected: " + pendingPill);
      lcd.clear(); lcd.print("PILL TAKEN!");
      delay(3000);
      
      isAlarmActive = false;
    }

    // Timeout Check (Missed Dose)
    if (millis() - alarmStartTime > timeoutLimit) {
      noTone(buzzer); digitalWrite(led, LOW);
      sendUpdate("missed", "MISS: Patient ignored " + pendingPill);
      lcd.clear(); lcd.print("DOSE MISSED!");
      delay(3000);
      isAlarmActive = false;
    }
  } 
  
  // --- BACKGROUND IDLE LOGIC ---
  else {
    int w1 = analogRead(p1);
    int w2 = analogRead(p2);
    int w3 = analogRead(p3);

    if (w1 < 500 && !emptyAlert1) {
        sendUpdate("refill", "ALERT: Container 1 is empty!");
        lcd.clear(); lcd.print("REFILL CONT. 1  ");
        delay(2000);
        emptyAlert1 = true;
    } else if (w1 >= 500) emptyAlert1 = false; 

    if (w2 < 500 && !emptyAlert2) {
        sendUpdate("refill", "ALERT: Container 2 is empty!");
        lcd.clear(); lcd.print("REFILL CONT. 2  ");
        delay(2000);
        emptyAlert2 = true;
    } else if (w2 >= 500) emptyAlert2 = false;

    if (w3 < 500 && !emptyAlert3) {
        sendUpdate("refill", "ALERT: Container 3 is empty!");
        lcd.clear(); lcd.print("REFILL CONT. 3  ");
        delay(2000);
        emptyAlert3 = true;
    } else if (w3 >= 500) emptyAlert3 = false;

    if (w1 >= 500 && w2 >= 500 && w3 >= 500) {
        lcd.setCursor(0, 0); lcd.print("SYSTEM READY    ");
    }
  }
}
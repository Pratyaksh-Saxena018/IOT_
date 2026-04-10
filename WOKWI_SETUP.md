# 🔌 Wokwi Simulation Setup Guide

This guide explains how to set up and run the Smart Pill Dispenser in Wokwi simulator.

## What is Wokwi?

**Wokwi** is an online simulator for Arduino, ESP32, STM32, and other microcontrollers. It allows you to:
- Test code without physical hardware
- Simulate sensors and actuators
- Debug issues safely
- Prototype quickly

## Prerequisites

- ✅ VS Code with PlatformIO Plugin
- ✅ Active Wokwi account (free at https://wokwi.com)
- ✅ Flask backend running (see TELEGRAM_SETUP.md)

---

## Step 1: Access Wokwi Project

### **Option A: Using VS Code PlatformIO**

1. Open the Smart Pill Dispenser project in VS Code
2. In the toolbar, click the **Wokwi icon** (or use the command palette: `Wokwi: Start Simulator`)
3. A Wokwi tab will open with the simulation

### **Option B: Using Browser (Direct Link)**

1. Go to https://wokwi.com
2. Create a new ESP32 project
3. Upload the code from `src/main.ino`

---

## Step 2: Configure Wokwi for Your Project

### **Check `wokwi.toml`:**

```toml
[wokwi]
version = 1
firmware = ".pio/build/esp32dev/firmware.bin"
elf = ".pio/build/esp32dev/firmware.elf"

[wokwi.auth]
token = "guest"
```

The current config uses a "guest" token. For persistent projects, you may need:
- Create a Wokwi account
- Link your VS Code to Wokwi
- Use your personal token instead of "guest"

---

## Step 3: Configure Network Communication

### **ESP32 WiFi in Wokwi:**

Wokwi provides a special WiFi network called **"Wokwi-GUEST"** that connects to your local machine.

### **Important: Server IP Configuration**

Your Arduino code needs to know where to send requests. When using Wokwi:

```cpp
// DO NOT USE: 127.0.0.1 or localhost from Wokwi!
// Wokwi can't reach these from the simulator

// CORRECT - Use your actual local IP:
// Windows: Run `ipconfig` in PowerShell to find your IPv4 Address
// Linux/Mac: Run `ifconfig` to find your IP

const char* serverURL = "http://192.168.X.X:5000/event";
```

### **Finding Your Local IP:**

**Windows (PowerShell):**
```powershell
ipconfig /all
```
Look for IPv4 Address under your active network (usually starts with `192.168.` or `10.`)

**Linux/Mac (Terminal):**
```bash
ifconfig
```
Look for `inet` or `inet addr` value

---

## Step 4: Update Arduino Code for Simulation

### **Key changes needed in `src/main.ino`:**

```cpp
#include <WiFi.h>
#include <HTTPClient.h>

// Wokwi WiFi network (always available in simulator)
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// Your server address - CHANGE THIS TO YOUR IP!
// Example: http://192.168.1.100:5000/event
const char* serverURL = "http://192.168.X.X:5000/event";

// Device identifier (helps when testing multiple devices)
const char* deviceID = "ESP32-WOKWI-01";

void sendEvent(String type) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverURL);
    http.addHeader("Content-Type", "application/json");
    
    // Create JSON payload
    String payload = "{\"type\":\"" + type + "\",\"device_id\":\"" + String(deviceID) + "\"}";
    
    int httpCode = http.POST(payload);
    Serial.println("Event: " + type + " | Response: " + String(httpCode));
    
    http.end();
  } else {
    Serial.println("WiFi not connected!");
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  
  Serial.println("\n=== Smart Pill Dispenser ===");
  Serial.println("Connecting to WiFi: " + String(ssid));
  
  WiFi.begin(ssid, password);
  
  int maxTries = 20;
  while (WiFi.status() != WL_CONNECTED && maxTries--) {
    delay(500);
    Serial.print(".");
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi Connected!");
    Serial.println("IP: " + WiFi.localIP().toString());
    Serial.println("Server: " + String(serverURL));
  } else {
    Serial.println("\n❌ WiFi Connection Failed!");
  }
}

void loop() {
  // Test event every 10 seconds (for simulation)
  static unsigned long lastEvent = 0;
  
  if (millis() - lastEvent > 10000) {
    lastEvent = millis();
    
    // Simulate different events
    static int counter = 0;
    counter++;
    
    if (counter % 3 == 0) {
      sendEvent("dispense");
    } else if (counter % 3 == 1) {
      sendEvent("missed");
    } else {
      sendEvent("refill");
    }
  }
}
```

---

## Step 5: Build & Simulate

### **Build the Project:**

```bash
# Terminal in VS Code
pio build -e esp32dev
```

### **Run in Wokwi Simulator:**

1. Click the **▶️ Start** button in Wokwi
2. Watch the Serial Monitor for connection status
3. Check your Flask server logs for incoming events

### **Expected Output:**

**Wokwi Serial Monitor:**
```
=== Smart Pill Dispenser ===
Connecting to WiFi: Wokwi-GUEST
.
✅ WiFi Connected!
IP: 10.0.0.2
Server: http://192.168.1.100:5000/event
Event: dispense | Response: 200
```

**Flask Backend Console:**
```
📩 EVENT RECEIVED [2024-01-15T10:30:45.123456]:
{
  "type": "dispense",
  "device_id": "ESP32-WOKWI-01"
}
✅ Telegram message sent: 💊 Time to take medicine! (Device: ESP32-WOKWI-01)
```

---

## Step 6: Configure Wokwi Circuit (Optional)

If you want to add hardware simulation:

1. Click **+** button in Wokwi to add components
2. Available components for Smart Pill Dispenser:
   - **Servo Motor** (x3) - For pill dispensing
   - **LCD Display 16x2** - For user interface
   - **PIR Motion Sensor** - For presence detection
   - **Ultrasonic Sensor** - For container level detection
   - **Buzzer** - For alerts
   - **LED Indicators** - For status display

### **Example Wokwi diagram.json structure:**

```json
{
  "version": 1,
  "author": "Your Name",
  "title": "Smart Pill Dispenser",
  "desc": "IoT-based medication dispenser with Telegram alerts",
  "parts": [
    { "type": "wokwi-esp32-devkit-v1", "id": "esp", "top": 0, "left": 0 },
    { "type": "wokwi-servo", "id": "servo1", "top": 100, "left": 250 },
    { "type": "wokwi-servo", "id": "servo2", "top": 150, "left": 250 },
    { "type": "wokwi-servo", "id": "servo3", "top": 200, "left": 250 },
    { "type": "wokwi-pir-motion-sensor", "id": "pir", "top": 100, "left": 500 }
  ],
  "connections": [
    [ "esp:D14", "servo1:PWM", "black" ],
    [ "esp:D12", "servo2:PWM", "black" ],
    [ "esp:D13", "servo3:PWM", "black" ]
  ]
}
```

---

## 📊 Testing Checklist

- [ ] Flask server is running
- [ ] `.env` file is configured with Telegram credentials
- [ ] Arduino code has correct server IP address
- [ ] Wokwi simulator starts without errors
- [ ] PlatformIO build succeeds
- [ ] Serial monitor shows WiFi connection
- [ ] Flask logs show incoming events
- [ ] Telegram receives notifications

---

## 🐛 Troubleshooting

### **"Firmware not found" error:**
```bash
# Clear and rebuild
pio clean
pio build -e esp32dev
```

### **Wokwi can't connect to server:**
1. Check you're using correct local IP (NOT 127.0.0.1)
2. Verify Flask server is running
3. Check Windows Firewall allows port 5000
4. Try from the Wokwi serial monitor: `telnet 192.168.X.X 5000`

### **WiFi connection fails in simulator:**
- Wokwi-GUEST network may need time to initialize
- Add delays in setup: `delay(2000)` before WiFi.begin()
- Check Wokwi Settings→Network configuration

### **Events not received on Flask:**
- Verify HTTP endpoint is `/event` (POST method)
- Check Content-Type header is `application/json`
- Monitor network traffic: `Ctrl+F12` in browser → Network tab

---

## 🚀 Next Steps

1. ✅ Get your local IP address
2. ✅ Update Arduino code with correct server URL
3. ✅ Configure `.env` with Telegram credentials
4. ✅ Start Flask backend: `python app.py`
5. ✅ Build and run Wokwi simulation
6. ✅ Verify events in Flask server logs
7. ✅ Receive Telegram notifications


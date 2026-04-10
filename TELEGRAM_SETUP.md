# 🤖 Telegram Bot Integration Setup Guide

This guide will help you set up Telegram notifications for the Smart Pill Dispenser project.

## Step 1: Create a Telegram Bot with BotFather

1. **Open Telegram** and search for `@BotFather`
2. **Start a chat** and send the command `/newbot`
3. **Choose a name** for your bot (e.g., "SmartPillDispenser")
4. **Choose a username** for your bot (must end with `_bot`, e.g., `smartpilldispenser_bot`)
5. **Copy the token** that BotFather provides (looks like: `123456:ABC-DEF1234ghIkl-zyx57W2v1u123ew11`)

**⚠️ Keep this token private!** Anyone with this token can control your bot.

---

## Step 2: Get Your Telegram Chat ID

### Option A: Using a Bot (Easiest)

1. **Open Telegram** and search for `@userinfobot`
2. **Start a chat** with this bot
3. The bot will show you your **Chat ID** (a number like: `123456789`)

### Option B: Using Your Bot (If you have one running)

1. Send a message to your bot (any message)
2. Visit: `https://api.telegram.org/bot<YOUR_TOKEN>/getUpdates` in your browser
3. Replace `<YOUR_TOKEN>` with your actual bot token
4. Look for `"chat"` with `"id"` value

### Option C: Manual Method

1. Send a message to your bot
2. Use this URL in your browser: `https://api.telegram.org/botYOUR_TOKEN/getUpdates`
3. Find your `"id"` in the response JSON

---

## Step 3: Configure Your Backend

### 1. **Navigate to backend directory**
```bash
cd backend
```

### 2. **Create `.env` file** (copy from `.env.example`)
```bash
# Windows (PowerShell)
Copy-Item .env.example .env

# Linux/Mac
cp .env.example .env
```

### 3. **Edit `.env` file** with your credentials
```env
TELEGRAM_BOT_TOKEN=123456:ABC-DEF1234ghIkl-zyx57W2v1u123ew11
TELEGRAM_CHAT_ID=123456789
SIMULATION_MODE=true
```

### 4. **Install Python dependencies**
```bash
pip install -r requirements.txt
```

---

## Step 4: Test the Setup

### **Start the Flask server**
```bash
python app.py
```

You should see:
```
==================================================
🏥 Smart Pill Dispenser Backend
==================================================
📡 Simulation Mode: True
📱 Telegram Configured: True
🌐 Starting server on http://0.0.0.0:5000
==================================================
```

### **Test in another terminal** (or use Postman/curl):

```bash
# Test event endpoint
curl -X POST http://localhost:5000/event \
  -H "Content-Type: application/json" \
  -d '{"type": "dispense", "device_id": "TEST-DEVICE"}'

# Check event history
curl http://localhost:5000/events

# Health check
curl http://localhost:5000/health
```

---

## Step 5: ESP32/Wokwi Integration

### **Update your Arduino code** to send events:

```cpp
#include <WiFi.h>
#include <HTTPClient.h>

const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* serverURL = "http://192.168.1.X:5000/event"; // Change X to your IP

void sendEvent(String type) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverURL);
    http.addHeader("Content-Type", "application/json");
    
    String body = "{\"type\":\"" + type + "\",\"device_id\":\"ESP32-001\"}";
    int httpCode = http.POST(body);
    
    Serial.println("Event sent: " + String(httpCode));
    http.end();
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
}

void loop() {
  // When it's time to dispense medicine:
  sendEvent("dispense");
  
  // When dose is missed:
  sendEvent("missed");
  
  // When refill is needed:
  sendEvent("refill");
  
  delay(10000);
}
```

---

## Step 6: Running with Flask

### **For Development (Wokwi Simulation)**
```bash
set SIMULATION_MODE=true  # Windows PowerShell
export SIMULATION_MODE=true  # Linux/Mac

python app.py
```

### **For Production (Real Device)**
```bash
set SIMULATION_MODE=false
export SIMULATION_MODE=false

python app.py
```

---

## 📱 Available Endpoints

| Endpoint | Method | Purpose |
|----------|--------|---------|
| `/` | GET | Server status & config check |
| `/health` | GET | Health check |
| `/event` | POST | Receive events from device |
| `/events` | GET | View event history (limit query param) |
| `/test` | POST | Simulate events (simulation mode only) |
| `/clear-events` | POST | Clear event log (simulation mode only) |

---

## 🧪 Test Events

### **Send a test dispense event:**
```bash
curl -X POST http://localhost:5000/event \
  -H "Content-Type: application/json" \
  -d '{"type": "dispense", "device_id": "WOKWI-SIM"}'
```

### **Send a missed dose alert:**
```bash
curl -X POST http://localhost:5000/event \
  -H "Content-Type: application/json" \
  -d '{"type": "missed", "device_id": "WOKWI-SIM"}'
```

### **Send a refill alert:**
```bash
curl -X POST http://localhost:5000/event \
  -H "Content-Type: application/json" \
  -d '{"type": "refill", "device_id": "WOKWI-SIM"}'
```

---

## ❓ Troubleshooting

### **Telegram messages not sending?**
- ✅ Check that `TELEGRAM_BOT_TOKEN` is correct
- ✅ Check that `TELEGRAM_CHAT_ID` is correct
- ✅ Ensure `.env` file is in the same directory as `app.py`
- ✅ Check internet connection

### **Connection refused errors?**
- ✅ Make sure Flask server is running
- ✅ Check firewall settings
- ✅ Verify correct IP address (use `ipconfig` on Windows or `ifconfig` on Linux/Mac)

### **Wokwi can't connect to server?**
- ✅ Check if you're using the correct local IP (NOT `127.0.0.1` from Wokwi)
- ✅ Use `192.168.X.X` format for Wokwi connections
- ✅ Ensure both Wokwi and backend are on the same network

---

## 🔒 Security Tips

⚠️ **Never commit `.env` file to git!**

Add to `.gitignore`:
```
.env
__pycache__/
*.pyc
.DS_Store
```

✅ **Keep your tokens private**
- Use environment variables, not hardcoded values
- Regenerate token if accidentally exposed
- Use `.env.example` to show structure without secrets

---

## 📚 Next Steps

1. ✅ Set up Telegram bot credentials
2. ✅ Configure `.env` file  
3. ✅ Install Python dependencies
4. ✅ Update ESP32 Arduino code with server URL
5. ✅ Test with curl commands
6. ✅ Deploy to Wokwi/Real device


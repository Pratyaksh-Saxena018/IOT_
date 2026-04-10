# 🏥 Smart Pill Dispenser - Backend Setup

A Flask-based IoT backend for the Smart Pill Dispenser with **Wokwi simulation support** and **Telegram notifications**.

## 📋 Quick Start

### 1️⃣ **Clone/Setup Repository**
```bash
cd backend
pip install -r requirements.txt
cp .env.example .env
```

### 2️⃣ **Configure Telegram** (5 minutes)
Follow [TELEGRAM_SETUP.md](./TELEGRAM_SETUP.md) to:
- Create a Telegram bot via @BotFather
- Get your Chat ID
- Add credentials to `.env`

### 3️⃣ **Start Backend Server**
```bash
# Simulation mode (for Wokwi testing)
set SIMULATION_MODE=true
python app.py

# Production mode (real device)
set SIMULATION_MODE=false
python app.py
```

### 4️⃣ **Run Wokwi Simulator**
Follow [WOKWI_SETUP.md](./WOKWI_SETUP.md) to:
- Build project with PlatformIO
- Launch Wokwi simulator
- Update Arduino code with your IP
- Verify events in Flask logs

---

## 🗂️ Project Structure

```
backend/
├── app.py                 # Main Flask application
├── requirements.txt       # Python dependencies
├── .env.example          # Template for environment variables
└── .env                  # (Create this) Your configuration

../
├── TELEGRAM_SETUP.md     # Telegram integration guide
├── WOKWI_SETUP.md        # Wokwi simulation guide
├── platformio.ini        # PlatformIO config
├── wokwi.toml            # Wokwi simulator config
├── src/
│   └── main.ino          # Arduino firmware
└── diagram.json          # Wokwi circuit diagram
```

---

## 🚀 Features

### ✅ **Wokwi Simulation**
- Test without real hardware
- Simulate multiple devices
- Debug easily with serial monitor

### ✅ **Telegram Notifications**
- Real-time alerts for:
  - 💊 Medicine dispensing reminders
  - ⚠️ Missed doses
  - 🔁 Refill alerts
  - 🔋 Battery low warnings

### ✅ **Event Management**
- RESTful API for device events
- Event history tracking
- Health monitoring endpoints

### ✅ **Development Friendly**
- Environment-based configuration
- Comprehensive error handling
- Detailed logging
- Test endpoints with simulation mode

---

## 📡 API Endpoints

### **Status & Health**
```bash
# Server status
GET /
# Returns: status, simulation mode, telegram config

# Health check
GET /health
# Returns: healthy status and timestamp
```

### **Event Management**
```bash
# Receive event from device
POST /event
# Body: {"type": "dispense|missed|refill|low_battery", "device_id": "ESP32-001"}

# Get event history
GET /events?limit=50
# Returns: last 50 events (configurable)

# Clear event log (simulation only)
POST /clear-events
```

### **Testing**
```bash
# Send test event (simulation mode only)
POST /test
# Body: {"type": "dispense"}
```

---

## 🔧 Configuration

### **Environment Variables (.env)**

```env
# Telegram Bot Token (from @BotFather)
TELEGRAM_BOT_TOKEN=123456:ABC-DEF1234ghIkl-zyx57W2v1u123ew11

# Your Telegram Chat ID (get from @userinfobot)
TELEGRAM_CHAT_ID=123456789

# Enable simulation mode for testing
SIMULATION_MODE=true|false

# Flask settings
FLASK_ENV=development|production
DEBUG=false
```

---

## 🧪 Testing Examples

### **Send Test Events**
```bash
# Test dispense event
curl -X POST http://localhost:5000/event \
  -H "Content-Type: application/json" \
  -d '{"type": "dispense", "device_id": "TEST-01"}'

# Test missed dose
curl -X POST http://localhost:5000/event \
  -H "Content-Type: application/json" \
  -d '{"type": "missed", "device_id": "TEST-01"}'

# Test refill alert
curl -X POST http://localhost:5000/event \
  -H "Content-Type: application/json" \
  -d '{"type": "refill", "device_id": "TEST-01"}'
```

### **Check Events**
```bash
# Get all events
curl http://localhost:5000/events

# Get last 10 events
curl http://localhost:5000/events?limit=10

# Check server health
curl http://localhost:5000/health
```

---

## 📱 Arduino Integration

### **WiFi Configuration:**
```cpp
const char* ssid = "Wokwi-GUEST";      // For Wokwi simulator
const char* password = "";              // No password needed
const char* serverURL = "http://192.168.X.X:5000/event";  // Your IP!
```

### **Sending Events:**
```cpp
void sendEvent(String type) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverURL);
    http.addHeader("Content-Type", "application/json");
    
    String payload = "{\"type\":\"" + type + "\",\"device_id\":\"ESP32-001\"}";
    int response = http.POST(payload);
    
    Serial.println("Response: " + String(response));
    http.end();
  }
}
```

---

## ⚡ Installation & Setup

### **Prerequisites**
- Python 3.7+
- pip (Python package manager)
- Internet connection (for Telegram API)

### **Step-by-Step**

1. **Install dependencies:**
   ```bash
   cd backend
   pip install -r requirements.txt
   ```

2. **Set up environment:**
   ```bash
   cp .env.example .env
   # Edit .env with your Telegram credentials
   ```

3. **Verify configuration:**
   ```bash
   python app.py
   ```
   Look for:
   ```
   📱 Telegram Configured: True
   🌐 Starting server on http://0.0.0.0:5000
   ```

---

## 🔍 Troubleshooting

### **"ModuleNotFoundError: No module named 'flask'"**
```bash
pip install -r requirements.txt
```

### **"Telegram credentials not configured"**
- Check `.env` file exists in `backend/` directory
- Verify `TELEGRAM_BOT_TOKEN` and `TELEGRAM_CHAT_ID` are set
- Restart the Flask server after editing `.env`

### **"Connection refused" from Wokwi**
- Use your actual local IP (NOT 127.0.0.1)
- Check Windows Firewall: Allow Python through firewall
- Verify Flask server is running in another terminal

### **No Telegram messages received**
- Test bot with: `curl -X POST https://api.telegram.org/bot<TOKEN>/sendMessage -d "chat_id=<ID>&text=Test"`
- Check token and chat ID are correct
- Verify bot has permission to send messages

---

## 📚 Documentation

- **[TELEGRAM_SETUP.md](./TELEGRAM_SETUP.md)** - Complete Telegram integration guide
- **[WOKWI_SETUP.md](./WOKWI_SETUP.md)** - Wokwi simulator setup and troubleshooting
- **[platformio.ini](../platformio.ini)** - PlatformIO configuration
- **[wokwi.toml](../wokwi.toml)** - Wokwi simulator settings

---

## 📊 Architecture

```
┌─────────────────┐
│   Wokwi / ESP32 │
└────────┬────────┘
         │ HTTP POST
         ▼
┌─────────────────┐
│   Flask Backend │◄────────┐
│   (app.py)      │         │
└────────┬────────┘         │
         │ REST API         │ Queries
         ▼                  │
┌──────────────────────────┘
│  Event Log / Database
└──────────────────────────┘
         │
         │ HTTP (Telegram API)
         ▼
┌─────────────────────┐
│  Telegram Bot API   │
└──────────┬──────────┘
           │
           ▼
      📱 User Chat
```

---

## 🛠️ Development

### **Run in Debug Mode**
```bash
set FLASK_ENV=development
set DEBUG=true
python app.py
```

### **View Live Events**
```bash
curl http://localhost:5000/events | python -m json.tool
```

### **Monitor Server Logs**
```bash
# Terminal 1: Run server
python app.py

# Terminal 2: Send test events
curl -X POST http://localhost:5000/event \
  -H "Content-Type: application/json" \
  -d '{"type": "test", "device_id": "CLI"}'
```

---

## 🔐 Security

⚠️ **Keep your `.env` file private!**

```bash
# Prevent accidental commits
echo ".env" >> .gitignore
git add .gitignore
```

✅ **Best practices:**
- Never commit `.env` or credentials
- Use `.env.example` as a template
- Regenerate tokens if exposed
- Use strong, unique tokens

---

## 📞 Support

For issues or questions:
1. Check the troubleshooting section above
2. Review [TELEGRAM_SETUP.md](./TELEGRAM_SETUP.md)
3. Review [WOKWI_SETUP.md](./WOKWI_SETUP.md)
4. Check Flask server logs for detailed errors

---

## 📝 License

[Your License Here]

---

**Made with ❤️ for the Smart Pill Dispenser Project**


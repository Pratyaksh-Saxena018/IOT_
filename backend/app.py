import sqlite3, json, requests, os, time
import paho.mqtt.client as mqtt
from flask import Flask, render_template, request, redirect, url_for
from flask_socketio import SocketIO
from datetime import datetime
from apscheduler.schedulers.background import BackgroundScheduler

# Use absolute path for templates to avoid TemplateNotFound errors
base_dir = os.path.abspath(os.path.dirname(__file__))
app = Flask(__name__, template_folder=os.path.join(base_dir, 'templates'))
socketio = SocketIO(app, cors_allowed_origins="*")

# --- SETTINGS ---
MQTT_BROKER = "broker.hivemq.com"
COMMAND_TOPIC = "pillbox/yourname/commands"
ALERTS_TOPIC = "pillbox/yourname/alerts"
NTFY_TOPIC = "saxena_p_2025"

def log_event(event_type, message):
    try:
        conn = sqlite3.connect('pillbox.db')
        c = conn.cursor()
        ts = datetime.now().strftime("%H:%M:%S")
        c.execute("INSERT INTO logs (timestamp, event_type, message) VALUES (?, ?, ?)", (ts, event_type, message))
        conn.commit()
        conn.close()
        
        socketio.emit('new_data', {'time': ts, 'type': event_type, 'msg': message})
        
        # Push to ntfy app
        requests.post(f"https://ntfy.sh/{NTFY_TOPIC}", 
                      data=message.encode('utf-8'), 
                      headers={"Title": f"PILLBOX {event_type.upper()}"})
    except Exception as e:
        print(f"Log Error: {e}")

def check_schedule():
    now = datetime.now().strftime("%H:%M")
    conn = sqlite3.connect('pillbox.db')
    c = conn.cursor()
    c.execute("SELECT pill_name, servo_id FROM schedule WHERE scheduled_time = ?", (now,))
    due_pills = c.fetchall()
    conn.close()
    
    for i, pill in enumerate(due_pills):
        msg = {"command": "dispense", "servo": int(pill[1]), "pill": pill[0]}
        mqtt_client.publish(COMMAND_TOPIC, json.dumps(msg))
        log_event("alert", f"Medication Reminder: It is time for {pill[0]}")
        
        if i < len(due_pills) - 1:
            time.sleep(35) 

def on_message(client, userdata, msg):
    try:
        data = json.loads(msg.payload.decode())
        log_event(data.get("type"), data.get("message"))
    except Exception as e:
        print(f"MQTT Data Error: {e}")

mqtt_client = mqtt.Client()
mqtt_client.on_message = on_message
mqtt_client.connect(MQTT_BROKER, 1883, 60)
mqtt_client.subscribe(ALERTS_TOPIC)
mqtt_client.loop_start()

@app.route('/')
def index():
    conn = sqlite3.connect('pillbox.db')
    c = conn.cursor()
    c.execute("SELECT * FROM schedule")
    sched = c.fetchall()
    c.execute("SELECT * FROM logs ORDER BY id DESC LIMIT 20")
    hist = c.fetchall()
    conn.close()
    return render_template('index.html', schedule=sched, history=hist)

@app.route('/add_schedule', methods=['POST'])
def add_schedule():
    conn = sqlite3.connect('pillbox.db')
    c = conn.cursor()
    c.execute("INSERT INTO schedule (pill_name, servo_id, scheduled_time) VALUES (?, ?, ?)", 
              (request.form.get('pill_name'), request.form.get('servo_id'), request.form.get('time')))
    conn.commit()
    conn.close()
    return redirect(url_for('index'))

if __name__ == '__main__':
    # Initial DB setup
    conn = sqlite3.connect('pillbox.db')
    conn.execute('CREATE TABLE IF NOT EXISTS logs (id INTEGER PRIMARY KEY AUTOINCREMENT, timestamp TEXT, event_type TEXT, message TEXT)')
    conn.execute('CREATE TABLE IF NOT EXISTS schedule (id INTEGER PRIMARY KEY AUTOINCREMENT, pill_name TEXT, servo_id INTEGER, scheduled_time TEXT)')
    conn.close()
    
    scheduler = BackgroundScheduler()
    scheduler.add_job(check_schedule, 'cron', minute='*')
    scheduler.start()
    socketio.run(app, debug=True, use_reloader=False)
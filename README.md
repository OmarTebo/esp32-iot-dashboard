# ESP32 IoT Dashboard

A simple IoT dashboard that collects temperature and humidity data from an ESP32 sensor and displays it on a web interface.

## Components

- **ESP32 Client**: Arduino code that reads DHT11 sensor data
- **C Server**: HTTP server that receives sensor data and serves web dashboard
- **Web Dashboard**: HTML page displaying real-time sensor readings

## Quick Start

### 1. Configure ESP32

Edit `esp32-client/src/main.cpp`:
```cpp
const char* ssid        = "YOUR_WIFI_NAME";
const char* password    = "YOUR_WIFI_PASSWORD";
const char* serverURL   = "http://YOUR_SERVER_IP/api/v1/ingest/dht";
```

### 2. Compile and Run Server

```bash
gcc -o server_app test/test.c server/server.c server/handlers.c -lpthread
sudo ./server_app
```

### 3. Test Server

```bash
./test_server.sh
```

### 4. Access Dashboard

Open browser to `http://YOUR_SERVER_IP/`

## Hardware

- ESP32 development board
- DHT11 temperature/humidity sensor (connected to pin 25)

## Endpoints

- `GET /` - Web dashboard
- `GET /data` - JSON sensor data
- `POST /api/v1/ingest/dht` - Receive sensor data from ESP32

# IoT Dashboard Tutorial: Building a Real-Time Sensor Monitor

## Table of Contents
1. [Project Overview](#project-overview)
2. [System Architecture](#system-architecture)
3. [Prerequisites](#prerequisites)
4. [Building the Server](#building-the-server)
5. [Understanding the Code](#understanding-the-code)
6. [ESP32 Setup](#esp32-setup)
7. [Testing and Troubleshooting](#testing-and-troubleshooting)
8. [How It All Works Together](#how-it-all-works-together)

---

## Project Overview

This project creates a **real-time IoT dashboard** that displays temperature and humidity data from an ESP32 sensor. Here's what we're building:

- **ESP32 (NodeMCU-32S)** with DHT11 sensor reads environmental data
- **Linux server** receives sensor data via HTTP POST requests
- **Web dashboard** displays real-time updates every 5 seconds
- **Local network access** - anyone on your network can view the dashboard

**End Result:** A professional-looking web page showing live temperature and humidity readings that updates automatically!

---

## System Architecture

```
┌─────────────┐    HTTP POST    ┌─────────────┐    HTTP GET     ┌─────────────┐
│   ESP32     │ ──────────────→ │   Server    │ ──────────────→ │   Browser   │
│  + DHT11    │   Sensor Data   │  (Port 80)  │   Dashboard    │   Dashboard  │
└─────────────┘                 └─────────────┘                 └─────────────┘
```

**Data Flow:**
1. ESP32 reads sensor every 5 seconds
2. Sends data to server via HTTP POST
3. Server stores the latest reading
4. Browser fetches data every 5 seconds via HTTP GET
5. Dashboard displays current values

---

## Prerequisites

### Hardware
- **ESP32 (NodeMCU-32S)** - The microcontroller
- **DHT11 sensor** - Temperature and humidity sensor
- **Breadboard and wires** - For connections
- **USB cable** - To program the ESP32

### Software
- **Arduino IDE** with ESP32 board package
- **Linux/WSL environment** - For the server
- **GCC compiler** - To build the server
- **Web browser** - To view the dashboard

### Network
- **WiFi network** - Both ESP32 and server must be on same network
- **Local IP addresses** - Server and ESP32 need fixed IPs

---

## Building the Server

### Step 1: Create the Project Structure
```bash
mkdir mvp-server
cd mvp-server
mkdir server
mkdir test
```

### Step 2: Create the Header File (`server/server.h`)
```c
#ifndef Server_h
#define Server_h

#include <sys/socket.h>
#include <stdio.h>
#include <netinet/in.h>

// Server configuration structure
struct Server
{
    int domain;           // AF_INET for IPv4
    int service;          // SOCK_STREAM for TCP
    int protocol;         // 0 for default TCP
    unsigned long interface; // INADDR_ANY for all interfaces
    int port;             // 80 for HTTP
    int backlog;          // Max pending connections
    
    struct sockaddr_in address;  // Socket address
    int socket;           // Socket file descriptor
    
    void (*launch)(struct Server *server);  // Function pointer
};

// Sensor data structure
struct reading {
    float temperature;
    float humidity;
};

// Global variable for latest sensor reading
extern struct reading latest_reading;

// Function declarations
struct Server server_constructor(int domain, int service, int protocol, 
                               unsigned long interface, int port, int backlog, 
                               void (*launch)(struct Server *server));

#endif
```

**What This Does:**
- Defines the blueprint for our server
- Creates a structure to hold sensor data
- Declares functions we'll implement

### Step 3: Create the Server Constructor (`server/server.c`)
```c
#include "server.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

// Initialize with default sensor values
struct reading latest_reading = {25.0f, 60.0f};

struct Server server_constructor(int domain, int service, int protocol, 
                               unsigned long interface, int port, int backlog, 
                               void (*launch)(struct Server *server))
{
    struct Server server;
    memset(&server, 0, sizeof(server)); // Clear all fields

    // Set server properties
    server.domain = domain;
    server.service = service;
    server.protocol = protocol;
    server.interface = interface;
    server.port = port;
    server.backlog = backlog;

    // Configure socket address
    server.address.sin_family = domain;
    server.address.sin_port = htons(port);        // Convert port to network byte order
    server.address.sin_addr.s_addr = htonl(interface); // Convert IP to network byte order

    // Create the socket
    server.socket = socket(domain, service, protocol);
    if (server.socket == -1) {
        perror("Failed to create socket");
        exit(EXIT_FAILURE);
    }

    // Bind socket to address and port
    if (bind(server.socket, (const struct sockaddr *)&server.address, 
             sizeof(server.address)) < 0) {
        perror("Failed to bind socket");
        close(server.socket);
        exit(EXIT_FAILURE);
    }

    // Start listening for connections
    if (listen(server.socket, server.backlog) < 0) {
        perror("Failed to start listening");
        close(server.socket);
        exit(EXIT_FAILURE);
    }

    server.launch = launch;
    return server;
}
```

**What This Does:**
- Creates a socket (like opening a phone line)
- Binds it to port 80 (like assigning a phone number)
- Starts listening for incoming calls
- Sets up the server to be ready for connections

### Step 4: Create Request Handlers (`server/handlers.h`)
```c
#ifndef HANDLERS_H
#define HANDLERS_H

#include "server.h"

// Send current sensor reading as JSON
void handle_get_data(int client_socket);

// Handle POST request from ESP32
void handle_post_dht(int client_socket, const char *request_body);

#endif
```

### Step 5: Implement Request Handlers (`server/handlers.c`)
```c
#include "handlers.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

// Send sensor data as JSON response
void handle_get_data(int client_socket) {
    // Create JSON response
    char body[128];
    snprintf(body, sizeof(body),
             "{\"temperature\": %.2f, \"humidity\": %.2f}",
             latest_reading.temperature, latest_reading.humidity);

    // Create HTTP response headers
    char header[256];
    snprintf(header, sizeof(header),
             "HTTP/1.1 200 OK\r\n"
             "Content-Type: application/json\r\n"
             "Content-Length: %zu\r\n"
             "Connection: close\r\n\r\n",
             strlen(body));

    // Send response
    write(client_socket, header, strlen(header));
    write(client_socket, body, strlen(body));
}

// Parse JSON from ESP32 and update sensor readings
void handle_post_dht(int client_socket, const char *request_body) {
    printf("Received POST body: %s\n", request_body);
    
    float temp = 0.0f, hum = 0.0f;
    int parsed = 0;
    
    // Find and parse temperature value
    const char *temp_start = strstr(request_body, "\"temperature\":");
    if (temp_start) {
        temp_start = strchr(temp_start, ':');
        if (temp_start) {
            temp_start++; // Move past ':'
            // Skip whitespace
            while (*temp_start == ' ' || *temp_start == '\t') temp_start++;
            temp = atof(temp_start);
            parsed++;
        }
    }
    
    // Find and parse humidity value
    const char *hum_start = strstr(request_body, "\"humidity\":");
    if (hum_start) {
        hum_start = strchr(hum_start, ':');
        if (hum_start) {
            hum_start++; // Move past ':'
            // Skip whitespace
            while (*hum_start == ' ' || *hum_start == '\t') hum_start++;
            hum = atof(hum_start);
            parsed++;
        }
    }
    
    // Update global readings if parsing successful
    if (parsed == 2) {
        latest_reading.temperature = temp;
        latest_reading.humidity = hum;
        printf("Updated readings - Temp: %.2f, Humidity: %.2f\n", temp, hum);
    } else {
        printf("Failed to parse JSON properly. Parsed %d values\n", parsed);
    }

    // Send success response
    const char *body = "{\"status\":\"ok\"}";
    char header[256];
    snprintf(header, sizeof(header),
             "HTTP/1.1 200 OK\r\n"
             "Content-Type: application/json\r\n"
             "Content-Length: %zu\r\n"
             "Connection: close\r\n\r\n",
             strlen(body));

    write(client_socket, header, strlen(header));
    write(client_socket, body, strlen(body));
}
```

**What This Does:**
- `handle_get_data`: Converts sensor data to JSON and sends it to browsers
- `handle_post_dht`: Parses JSON from ESP32 and updates stored sensor values

### Step 6: Create the Main Server (`test/test.c`)
```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "server.h"
#include "handlers.h"

// Serve static HTML files
void serve_html(int client_socket, const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("Error opening file");
        const char *body = "<h1>500 Internal Server Error</h1>";
        char header[256];
        snprintf(header, sizeof(header),
                 "HTTP/1.1 500 Internal Server Error\r\n"
                 "Content-Type: text/html\r\n"
                 "Content-Length: %zu\r\n"
                 "Connection: close\r\n\r\n",
                 strlen(body));
        write(client_socket, header, strlen(header));
        write(client_socket, body, strlen(body));
        return;
    }

    char buffer[4096];
    size_t bytes_read;

    // Send HTTP response headers
    const char *response_header =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/html\r\n"
        "Connection: close\r\n\r\n";
    write(client_socket, response_header, strlen(response_header));

    // Send file content
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        if (write(client_socket, buffer, bytes_read) < 0) {
            perror("Error writing to socket");
            break;
        }
    }

    fclose(file);
}

// Main server loop
void launch(struct Server *server) {
    char buffer[30000];

    while (1) {
        printf("===== WAITING FOR CONNECTION =====\n");
        
        // Accept new connection
        int addrlen = sizeof(server->address);
        int new_socket = accept(server->socket,
                                (struct sockaddr*)&server->address,
                                (socklen_t *)&addrlen);
        if (new_socket < 0) {
            perror("Accept failed");
            continue;
        }

        memset(buffer, 0, sizeof(buffer));
        
        // Read HTTP request (headers + body for POST)
        int bytes_read = read(new_socket, buffer, sizeof(buffer) - 1);
        if (bytes_read <= 0) {
            close(new_socket);
            continue;
        }
        
        // For POST requests, read the complete body
        if (strstr(buffer, "POST") == buffer) {
            char *content_length_ptr = strstr(buffer, "Content-Length:");
            if (content_length_ptr) {
                int content_length = atoi(content_length_ptr + 15);
                
                if (content_length > 0) {
                    char *body_start = strstr(buffer, "\r\n\r\n");
                    if (body_start && (body_start + 4 - buffer + content_length) > bytes_read) {
                        int remaining = content_length - (bytes_read - (body_start + 4 - buffer));
                        if (remaining > 0) {
                            read(new_socket, buffer + bytes_read, remaining);
                        }
                    }
                }
            }
        }
        
        printf("Received HTTP request:\n%s\n", buffer);
        
        // Extract first line for debugging
        char *first_line_end = strchr(buffer, '\n');
        if (first_line_end) {
            printf("First line: %.*s\n", (int)(first_line_end - buffer), buffer);
        }

        // Route requests to appropriate handlers
        if (strncmp(buffer, "GET / ", 6) == 0) {
            serve_html(new_socket, "home.html");
        }
        else if (strncmp(buffer, "GET /data", 9) == 0) {
            handle_get_data(new_socket);
        }
        else if (strstr(buffer, "POST /api/v1/ingest/dht") == buffer) {
            // Extract JSON body from POST request
            char *body = strstr(buffer, "\r\n\r\n");
            if (body) {
                body += 4; // Move past \r\n\r\n
                handle_post_dht(new_socket, body);
            } else {
                const char *resp = "HTTP/1.1 400 Bad Request\r\n\r\n";
                write(new_socket, resp, strlen(resp));
            }
        }
        else {
            // 404 for unmatched routes
            printf("404 - Unmatched request: %.*s\n", 100, buffer);
            
            const char *body = "<h1>404 Not Found</h1>";
            char header[256];
            snprintf(header, sizeof(header),
                     "HTTP/1.1 404 Not Found\r\n"
                     "Content-Type: text/html\r\n"
                     "Content-Length: %zu\r\n"
                     "Connection: close\r\n\r\n",
                     strlen(body));
            write(new_socket, header, strlen(header));
            write(new_socket, body, strlen(body));
        }

        close(new_socket);
    }
}

int main() {
    // Create and launch server
    struct Server server = server_constructor(
        AF_INET, SOCK_STREAM, 0,
        INADDR_ANY, 80, 10,
        launch
    );

    server.launch(&server);
}
```

**What This Does:**
- Main server loop that accepts connections
- Routes different HTTP requests to appropriate handlers
- Handles GET requests for HTML and data
- Handles POST requests from ESP32
- Serves 404 for unknown routes

### Step 7: Create the Dashboard (`home.html`)
```html
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8" />
    <title>IoT Dashboard</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            margin: 2em;
            background-color: #f4f4f4;
            color: #333;
        }
        h1 {
            color: #2c3e50;
        }
        .card {
            background: white;
            padding: 1em 2em;
            margin-top: 1em;
            border-radius: 8px;
            box-shadow: 0 0 6px rgba(0,0,0,0.1);
            max-width: 320px;
        }
        .label {
            font-weight: bold;
            margin-right: 0.5em;
        }
        .value {
            font-size: 1.4em;
        }
    </style>
</head>
<body>
    <h1>IoT Dashboard</h1>
    <div class="card">
        <div><span class="label">Temperature:</span> <span id="temp" class="value">--</span> °C</div>
        <div><span class="label">Humidity:</span> <span id="hum" class="value">--</span> %</div>
    </div>

    <script>
        // Fetch sensor data from server
        async function fetchData() {
            try {
                const response = await fetch('/data');
                if (!response.ok) throw new Error("Network response was not ok");
                const data = await response.json();
                
                // Update dashboard values
                document.getElementById('temp').textContent = data.temperature.toFixed(2);
                document.getElementById('hum').textContent = data.humidity.toFixed(2);
            } catch (err) {
                console.error('Error fetching /data:', err);
            }
        }

        // Initial data fetch
        fetchData();
        
        // Update every 5 seconds
        setInterval(fetchData, 5000);
    </script>
</body>
</html>
```

**What This Does:**
- Creates a beautiful web interface
- Automatically fetches sensor data every 5 seconds
- Updates the display with current values
- Responsive design that works on any device

---

## Understanding the Code

### How HTTP Works
HTTP (HyperText Transfer Protocol) is like a conversation between a client and server:

**Client Request:**
```
POST /api/v1/ingest/dht HTTP/1.1
Host: 192.168.100.115
Content-Type: application/json
Content-Length: 38

{"temperature":29.30,"humidity":63.20}
```

**Server Response:**
```
HTTP/1.1 200 OK
Content-Type: application/json
Content-Length: 17

{"status":"ok"}
```

### Socket Programming Basics
Think of sockets like phone lines:

1. **Create socket** = Install a phone line
2. **Bind** = Assign a phone number (port 80)
3. **Listen** = Turn on the answering machine
4. **Accept** = Pick up an incoming call
5. **Read/Write** = Talk on the phone
6. **Close** = Hang up

### JSON Parsing
JSON (JavaScript Object Notation) is a way to structure data:

```json
{
    "temperature": 29.30,
    "humidity": 63.20
}
```

Our parser finds the `"temperature":` and `"humidity":` parts and extracts the numbers after the colons.

---

## ESP32 Setup

### Hardware Connections
```
DHT11 Pin  →  ESP32 Pin
VCC        →  3.3V
GND        →  GND
DATA       →  GPIO 25
```

### Arduino Code (`esp32-client/src/main.cpp`)
```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>

// Configuration
const char* ssid        = "YOUR_WIFI_NAME";
const char* password    = "YOUR_WIFI_PASSWORD";
const char* serverURL   = "http://YOUR_SERVER_IP/api/v1/ingest/dht";

#define DHTPIN 25
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

void setup() {
    Serial.begin(115200);
    Serial.println("Booting...");

    // Connect to WiFi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nConnected to WiFi");

    dht.begin();
}

void loop() {
    if (WiFi.status() == WL_CONNECTED) {
        // Read sensor
        float humidity = dht.readHumidity();
        float temperature = dht.readTemperature();

        if (!isnan(humidity) && !isnan(temperature)) {
            Serial.printf("Temp: %.2f °C  Humidity: %.2f %%\n", temperature, humidity);

            // Send to server
            HTTPClient http;
            http.begin(serverURL);
            http.addHeader("Content-Type", "application/json");

            String payload = String("{\"temperature\":") + String(temperature, 2) +
                            String(",\"humidity\":") + String(humidity, 2) + "}";

            int httpResponseCode = http.POST(payload);
            Serial.printf("POST /api/v1/ingest/dht -> %d\n", httpResponseCode);

            http.end();
        }
    }

    delay(5000); // Wait 5 seconds
}
```

**What This Does:**
- Connects to WiFi
- Reads DHT11 sensor every 5 seconds
- Sends data to server via HTTP POST
- Reports success/failure

---

## Testing and Troubleshooting

### Build the Server
```bash
gcc server/server.c server/handlers.c test/test.c -o server_app -Iserver
```

### Test Locally
```bash
# Test all endpoints
./test_server.sh

# Expected output:
# 1. GET / → HTML dashboard
# 2. GET /data → {"temperature": 25.00, "humidity": 60.00}
# 3. POST /api/v1/ingest/dht → {"status":"ok"}
# 4. GET /data → {"temperature": 23.50, "humidity": 65.20}
```

### Run the Server
```bash
sudo ./server_app
```

### Common Issues and Solutions

#### 1. Permission Denied (Port 80)
```bash
sudo ./server_app  # Port 80 requires root privileges
```

#### 2. ESP32 Getting 404 Errors
- Check server is running
- Verify URL in ESP32 code matches server IP
- Ensure both devices on same network

#### 3. Dashboard Not Updating
- Check browser console for errors
- Verify `/data` endpoint returns JSON
- Check server logs for POST requests

#### 4. Compilation Errors
- Ensure all includes are present
- Check for typos in function names
- Verify file paths in gcc command

---

## How It All Works Together

### 1. Startup Sequence
```
1. Server starts and binds to port 80
2. ESP32 connects to WiFi
3. ESP32 begins reading sensor every 5 seconds
4. Server waits for connections
```

### 2. Data Flow
```
ESP32 → Server → Browser
  ↓        ↓       ↓
Sensor  Process  Display
Data    JSON     Values
```

### 3. Real-Time Updates
```
Every 5 seconds:
1. ESP32 reads sensor
2. Sends POST to server
3. Server updates stored values
4. Browser fetches new data
5. Dashboard refreshes
```

### 4. Network Communication
```
ESP32 (192.168.100.241) → Server (192.168.100.115:80)
Browser → Server (192.168.100.115:80)
```

---

## Next Steps and Improvements

### Add More Sensors
- Light sensor
- Motion detector
- Air quality sensor

### Enhanced Dashboard
- Graphs and charts
- Historical data
- Multiple sensor views

### Security Features
- Authentication
- HTTPS encryption
- Rate limiting

### Database Storage
- Log all readings
- Generate reports
- Trend analysis

---

## Summary

You've built a complete IoT system that:
- ✅ **Reads sensor data** from ESP32
- ✅ **Processes data** on a Linux server
- ✅ **Displays real-time updates** on a web dashboard
- ✅ **Works over local network** for easy access
- ✅ **Updates automatically** every 5 seconds

**Key Learning Points:**
- HTTP protocol and JSON parsing
- Socket programming and server architecture
- ESP32 sensor integration
- Real-time web development
- System integration and troubleshooting

This foundation can be extended to build much larger IoT systems with multiple sensors, advanced analytics, and cloud integration!

---

*Happy coding! 🚀*

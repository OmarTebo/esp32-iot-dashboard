#include "handlers.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>   // for write()
#include <stdlib.h>   // for atof()

// Serve the latest reading as JSON
void handle_get_data(int client_socket) {
    char body[128];
    snprintf(body, sizeof(body),
             "{\"temperature\": %.2f, \"humidity\": %.2f}",
             latest_reading.temperature, latest_reading.humidity);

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

// Handle incoming POST from ESP32 (improved JSON parsing)
void handle_post_dht(int client_socket, const char *request_body) {
    printf("Received POST body: %s\n", request_body);
    
    // Improved JSON parsing - look for the actual values
    float temp = 0.0f, hum = 0.0f;
    int parsed = 0;
    
    // Find temperature value
    const char *temp_start = strstr(request_body, "\"temperature\":");
    if (temp_start) {
        temp_start = strchr(temp_start, ':');
        if (temp_start) {
            temp_start++; // move past ':'
            // Skip whitespace
            while (*temp_start == ' ' || *temp_start == '\t') temp_start++;
            temp = atof(temp_start);
            parsed++;
        }
    }
    
    // Find humidity value
    const char *hum_start = strstr(request_body, "\"humidity\":");
    if (hum_start) {
        hum_start = strchr(hum_start, ':');
        if (hum_start) {
            hum_start++; // move past ':'
            // Skip whitespace
            while (*hum_start == ' ' || *hum_start == '\t') hum_start++;
            hum = atof(hum_start);
            parsed++;
        }
    }
    
    if (parsed == 2) {
        latest_reading.temperature = temp;
        latest_reading.humidity = hum;
        printf("Updated readings - Temp: %.2f, Humidity: %.2f\n", temp, hum);
    } else {
        printf("Failed to parse JSON properly. Parsed %d values\n", parsed);
    }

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

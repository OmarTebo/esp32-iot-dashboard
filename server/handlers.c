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

// Handle incoming POST from ESP32 (very basic JSON parsing)
void handle_post_dht(int client_socket, const char *request_body) {
    // Naive parsing — expects: {"temperature": XX, "humidity": YY}
    const char *t_ptr = strstr(request_body, "\"temperature\"");
    const char *h_ptr = strstr(request_body, "\"humidity\"");

    if (t_ptr) {
        latest_reading.temperature = atof(strchr(t_ptr, ':') + 1);
    }
    if (h_ptr) {
        latest_reading.humidity = atof(strchr(h_ptr, ':') + 1);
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

#ifndef HANDLERS_H
#define HANDLERS_H

#include "server.h"  // for struct Server and latest_reading

// Sends current sensor reading as JSON to client
void handle_get_data(int client_socket);

// Handles POST request from ESP32 to update latest_reading
void handle_post_dht(int client_socket, const char *request_body);

#endif // HANDLERS_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "server.h"
#include "handlers.h"

// Serve a static HTML file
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

    const char *response_header =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/html\r\n"
        "Connection: close\r\n\r\n";
    write(client_socket, response_header, strlen(response_header));

    while ((bytes_read = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        if (write(client_socket, buffer, bytes_read) < 0) {
            perror("Error writing to socket");
            break;
        }
    }

    fclose(file);
}

void launch(struct Server *server) {
    char buffer[30000];

    while (1) {
        printf("===== WAITING FOR CONNECTION =====\n");
        int addrlen = sizeof(server->address);
        int new_socket = accept(server->socket,
                                (struct sockaddr*)&server->address,
                                (socklen_t *)&addrlen);
        if (new_socket < 0) {
            perror("Accept failed");
            continue;
        }

        memset(buffer, 0, sizeof(buffer));
        
        // Read HTTP headers first
        int bytes_read = read(new_socket, buffer, sizeof(buffer) - 1);
        if (bytes_read <= 0) {
            close(new_socket);
            continue;
        }
        
        // For POST requests, we need to read the body as well
        if (strstr(buffer, "POST") == buffer) {
            // Find Content-Length header
            char *content_length_ptr = strstr(buffer, "Content-Length:");
            if (content_length_ptr) {
                int content_length = atoi(content_length_ptr + 15); // Skip "Content-Length: "
                
                // Read the body if it wasn't included in the first read
                if (content_length > 0) {
                    char *body_start = strstr(buffer, "\r\n\r\n");
                    if (body_start && (body_start + 4 - buffer + content_length) > bytes_read) {
                        // Need to read more data for the body
                        int remaining = content_length - (bytes_read - (body_start + 4 - buffer));
                        if (remaining > 0) {
                            read(new_socket, buffer + bytes_read, remaining);
                        }
                    }
                }
            }
        }
        
        printf("Received HTTP request:\n%s\n", buffer);
        
        // Extract the first line for debugging
        char *first_line_end = strchr(buffer, '\n');
        if (first_line_end) {
            printf("First line: %.*s\n", (int)(first_line_end - buffer), buffer);
        }

        // Simple routing based on method/path
        if (strncmp(buffer, "GET / ", 6) == 0) {
            serve_html(new_socket, "home.html");
        }
        else if (strncmp(buffer, "GET /data", 9) == 0) {
            handle_get_data(new_socket);
        }
        else if (strstr(buffer, "POST /api/v1/ingest/dht") == buffer) {
            // Find start of HTTP body (after \r\n\r\n)
            char *body = strstr(buffer, "\r\n\r\n");
            if (body) {
                body += 4; // move past the \r\n\r\n
                handle_post_dht(new_socket, body);
            } else {
                const char *resp = "HTTP/1.1 400 Bad Request\r\n\r\n";
                write(new_socket, resp, strlen(resp));
            }
        }
        else {
            // Debug: print what we received for troubleshooting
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
    struct Server server = server_constructor(
        AF_INET, SOCK_STREAM, 0,
        INADDR_ANY, 80, 10,
        launch
    );

    server.launch(&server);
}

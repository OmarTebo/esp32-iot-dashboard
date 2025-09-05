#include "server.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h> // for memset

// Define the global latest_reading here
struct reading latest_reading = {25.0f, 60.0f}; // Initialize with default values for testing

struct Server server_constructor(
    int domain,
    int service,
    int protocol,
    unsigned long interface,
    int port,
    int backlog,
    void (*launch)(struct Server *server))
{
    struct Server server;
    memset(&server, 0, sizeof(server)); // clear all fields

    server.domain = domain;
    server.service = service;
    server.protocol = protocol;
    server.interface = interface;
    server.port = port;
    server.backlog = backlog;

    server.address.sin_family = domain;
    server.address.sin_port = htons(port);
    server.address.sin_addr.s_addr = htonl(interface);

    server.socket = socket(domain, service, protocol);
    if (server.socket == -1)
    {
        perror("Failed to create socket");
        exit(EXIT_FAILURE);
    }

    if (bind(server.socket,
             (const struct sockaddr *)&server.address,
             sizeof(server.address)) < 0)
    {
        perror("Failed to bind socket");
        close(server.socket);
        exit(EXIT_FAILURE);
    }

    if (listen(server.socket, server.backlog) < 0)
    {
        perror("Failed to start listening");
        close(server.socket);
        exit(EXIT_FAILURE);
    }

    server.launch = launch;

    return server;
}

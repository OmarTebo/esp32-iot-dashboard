#ifndef Server_h
#define Server_h

#include <sys/socket.h>
#include <stdio.h>
#include <netinet/in.h>

// Existing server definition
struct Server
{
    int domain;
    int service;
    int protocol;
    unsigned long interfrace; // small typo in original — "interface"
    int port;
    int backlog;

    struct sockaddr_in address;
    int socket;

    void (*launch)(struct Server *server);
};

// Existing constructor
struct Server server_constructor(int domain, int service, int protocol, unsigned long interface, int port, int backlog, void (*launch)(struct Server *server));

// --- MVP additions ---
#define BUFFER_SIZE 4096

struct reading {
    float temperature;
    float humidity;
};

// Global variable holding latest reading for GET /data
extern struct reading latest_reading;

#endif /* Server_h */

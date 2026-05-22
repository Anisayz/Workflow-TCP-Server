#include "tcp_server.h"
#include "client_handler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#ifdef _WIN32
#  include <winsock2.h>
#  include <ws2tcpip.h>
   typedef int socklen_t;
#  define CLOSE_SOCKET(s) closesocket(s)
#else
#  include <sys/socket.h>
#  include <netinet/in.h>
#  include <arpa/inet.h>
#  include <unistd.h>
#  define CLOSE_SOCKET(s) close(s)
   typedef int SOCKET;
#  define INVALID_SOCKET (-1)
#  define SOCKET_ERROR   (-1)
#endif

/* ── Global running flag (mirrors: volatile boolean running) ─────────────── */
static volatile int g_running = 0;
static SOCKET       g_server_fd = INVALID_SOCKET;

 
typedef struct {
    SOCKET client_fd;
} ClientArg;

static void *client_thread(void *arg) {
    ClientArg *ca = (ClientArg *)arg;
    SOCKET     fd = ca->client_fd;
    free(ca);

    /* Detach so the OS reclaims resources on thread exit —
       mirrors the cached thread pool discarding finished threads */
    pthread_detach(pthread_self());

    /* Hand off to ClientHandler — mirrors: new ClientHandler(client) */
    client_handler_run(fd);

    CLOSE_SOCKET(fd);
    return NULL;
}

/* ══════════════════════════════════════════════════════════════════════════
   tcp_server_start
   Mirrors: TcpServer.start()
   ══════════════════════════════════════════════════════════════════════════ */
void tcp_server_start(int port) {
    g_running = 1;

    /* ── Create server socket ─────────────────────────────────────────────
       Mirrors: new ServerSocket(port)                                      */
    g_server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (g_server_fd == INVALID_SOCKET) {
        fprintf(stderr, "[TcpServer] socket() failed\n");
        return;
    }

    /* Allow fast restart — mirrors SO_REUSEADDR default on Java ServerSocket */
    int opt = 1;
    setsockopt(g_server_fd, SOL_SOCKET, SO_REUSEADDR,
               (const char *)&opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port        = htons((unsigned short)port);

    if (bind(g_server_fd, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        fprintf(stderr, "[TcpServer] bind() failed on port %d\n", port);
        CLOSE_SOCKET(g_server_fd);
        return;
    }

    if (listen(g_server_fd, SOMAXCONN) == SOCKET_ERROR) {
        fprintf(stderr, "[TcpServer] listen() failed\n");
        CLOSE_SOCKET(g_server_fd);
        return;
    }

    printf("[TcpServer] Listening on port %d\n", port);
 
    while (g_running) {
        struct sockaddr_in client_addr;
        socklen_t          client_len = sizeof(client_addr);

        SOCKET client_fd = accept(g_server_fd,
                                  (struct sockaddr *)&client_addr,
                                  &client_len);

        if (client_fd == INVALID_SOCKET) {
            
            if (g_running)
                fprintf(stderr, "[TcpServer] accept() failed\n");
            break;
        }

        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));
        printf("[TcpServer] New connection from %s\n", client_ip);

        /* Mirrors: pool.execute(new ClientHandler(client)) */
        ClientArg *arg = malloc(sizeof(ClientArg));
        if (!arg) {
            fprintf(stderr, "[TcpServer] OOM — dropping connection\n");
            CLOSE_SOCKET(client_fd);
            continue;
        }
        arg->client_fd = client_fd;

        pthread_t tid;
        if (pthread_create(&tid, NULL, client_thread, arg) != 0) {
            fprintf(stderr, "[TcpServer] pthread_create() failed\n");
            free(arg);
            CLOSE_SOCKET(client_fd);
        }
        
    }

  
    CLOSE_SOCKET(g_server_fd);
    g_server_fd = INVALID_SOCKET;
    printf("[TcpServer] Stopped\n");
}

 
void tcp_server_stop(void) {
    g_running = 0;
    if (g_server_fd != INVALID_SOCKET) {
        CLOSE_SOCKET(g_server_fd);
        g_server_fd = INVALID_SOCKET;
    }
}
#include "./session/session_manager.h"
#include "./state/state_loader.h"
#include "./utils/password_utils.h"
#include "tcp_server.h"
#include "./chat/chat_service.h"
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#  include <winsock2.h>
#  include <ws2tcpip.h>
   typedef int socklen_t;
#else
#  include <sys/socket.h>
#  include <netinet/in.h>
#  include <arpa/inet.h>
#  include <unistd.h>
#  define closesocket close
#endif

#include <pthread.h>
#include <string.h>

/* ══════════════════════════════════════════════════════════════════════════
   Entry point
   Mirrors: TcpServerApp.main()
     StateLoader.load();
     new TcpServer(PORT).start();
   ══════════════════════════════════════════════════════════════════════════ */

#define PORT 5000

int main(void) {

#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "[Main] WSAStartup failed\n");
        return 1;
    }
#endif

    /* Mirrors: password_utils init (libsodium) — must be first */
    if (password_utils_init() != 0) {
        fprintf(stderr, "[Main] Failed to initialise libsodium\n");
        return 1;
    }

    /* Mirrors: SessionManager.getInstance() lazy init */
    session_manager_init();
    chat_service_init();

    /* Mirrors: StateLoader.load() */
    state_loader_load();

    /* Mirrors: new TcpServer(PORT).start() */
    printf("[Main] Starting TCP server on port %d\n", PORT);
    tcp_server_start(PORT);

#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
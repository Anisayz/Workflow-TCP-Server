#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#ifdef _WIN32
#  include <winsock2.h>
   typedef SOCKET client_fd_t;
#else
   typedef int client_fd_t;
#endif

 
void client_handler_run(client_fd_t fd);

#endif  
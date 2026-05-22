#ifndef CHAT_SERVICE_H
#define CHAT_SERVICE_H

#include "./../session/session_manager.h"

void            chat_service_init(void);

ResponsePacket *chat_service_handle_send   (const char *payload, int sender_fd);
ResponsePacket *chat_service_handle_history(const char *payload, int client_fd);
void            chat_service_join_room     (const char *team_id, int client_fd);
void            chat_service_leave_room    (const char *team_id, int client_fd);

#endif 
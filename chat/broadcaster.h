#ifndef BROADCASTER_H
#define BROADCASTER_H

#include "../models.h"

 

#define MAX_ROOMS          128
#define MAX_ROOM_MEMBERS   256
 
void broadcaster_init(void);
 
 
void broadcaster_join (const char *team_id, int client_fd);
 
void broadcaster_leave(const char *team_id, int client_fd);

 
void broadcaster_send_all   (const char *team_id, const char *msg_json);
 
void broadcaster_send_except(const char *team_id, const char *msg_json,
                              int exclude_fd);
 
int  broadcaster_member_count(const char *team_id);

#endif 
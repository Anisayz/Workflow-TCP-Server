#ifndef SESSION_MANAGER_H
#define SESSION_MANAGER_H

#include "../models.h"
#include <stddef.h>
 
 
#define PKT_SUCCESS          "SUCCESS"
#define PKT_ERROR            "ERROR"
#define PKT_CHAT_MESSAGE     "CHAT_MESSAGE"
 
 
typedef struct {
    const char *type;   /* e.g. "SUCCESS", "ERROR", "CHAT_MESSAGE" */
    char *message;
    char *data;
    char *token;
} ResponsePacket;
 
ResponsePacket *response_success(const char *type, const char *message,
                                 const char *data, const char *token);
ResponsePacket *response_success_str(const char *type, const char *message,
                                     const char *data, const char *token);
ResponsePacket *response_error  (const char *type, const char *message);
void            response_packet_free(ResponsePacket *pkt);
 

void generate_uuid(char *buf);   /* buf must be UUID_STR_LEN bytes */
 
 
void session_manager_init(void);
 
 
int  session_manager_create(const char *user_id, int client_fd,
                             char *token_out);
 
 
void session_manager_invalidate(const char *token);
 
 
void session_manager_on_disconnect(const char *token);
 
 
int  session_manager_is_valid(const char *token);
 
 
int  session_manager_get_user_id(const char *token, char *out);
 
 
int  session_manager_get_fd(const char *token);
 
 
int  session_manager_active_count(void);
 
#endif  
 
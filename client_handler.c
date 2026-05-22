#include "client_handler.h"
#include "./auth/auth_service.h"
#include "chat/chat_service.h"
#include "./team/team_service.h"
#include "./session/session_manager.h"
#include "cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#  include <winsock2.h>
#  define READ_SOCKET(fd, buf, len)  recv((fd), (buf), (int)(len), 0)
#  define WRITE_SOCKET(fd, buf, len) send((fd), (buf), (int)(len), 0)
#  define CLOSE_SOCKET(fd)           closesocket(fd)
#else
#  include <unistd.h>
#  include <sys/socket.h>
#  define READ_SOCKET(fd, buf, len)  read((fd),  (buf), (len))
#  define WRITE_SOCKET(fd, buf, len) write((fd), (buf), (len))
#  define CLOSE_SOCKET(fd)           close(fd)
#endif
  
#define PT_LOGIN            "LOGIN"
#define PT_REGISTER         "REGISTER"
#define PT_LOGOUT           "LOGOUT"
#define PT_CHAT_SEND        "CHAT_SEND"
#define PT_CHAT_HISTORY     "CHAT_HISTORY"
#define PT_GET_TEAM_MEMBERS "GET_TEAM_MEMBERS"
 
typedef struct {
    client_fd_t fd;
    char        session_token  [UUID_STR_LEN];
    char        current_team_id[UUID_STR_LEN];
} ClientState;
 
static void send_response(client_fd_t fd, ResponsePacket *resp) {
    if (!resp) return;
 
    cJSON *root = cJSON_CreateObject();
 
    /* type — string, e.g. "SUCCESS", matches Java PacketType.name() */
    cJSON_AddStringToObject(root, "type", resp->type ? resp->type : "ERROR");
 
    /* success — boolean, mirrors: this.success = (type == PacketType.SUCCESS) */
    int is_success = resp->type && strcmp(resp->type, PKT_SUCCESS) == 0;
    cJSON_AddBoolToObject(root, "success", is_success);
 
    /* message */
    cJSON_AddStringToObject(root, "message", resp->message ? resp->message : "");
 
    /* data — raw JSON string embedded as a string field, matching Java's String data */
    if (resp->data)
        cJSON_AddStringToObject(root, "data", resp->data);
 
   
    if (resp->token)
        cJSON_AddStringToObject(root, "sessionToken", resp->token);
 
    char *out = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (!out) return;
 
    WRITE_SOCKET(fd, out, strlen(out));
    WRITE_SOCKET(fd, "\n", 1);   
    free(out);
}
 
 
static ResponsePacket *dispatch(ClientState *cs, const char *type,
                                const char *payload) {
    /* LOGIN */
    if (strcmp(type, PT_LOGIN) == 0) {
        ResponsePacket *resp = auth_service_login(payload);
        if (resp && resp->type && strcmp(resp->type, PKT_SUCCESS) == 0 && resp->token)
            strncpy(cs->session_token, resp->token, UUID_STR_LEN - 1);
        return resp;
    }
 
    
    if (strcmp(type, PT_REGISTER) == 0)
        return auth_service_register(payload);
 
    /* LOGOUT */
    if (strcmp(type, PT_LOGOUT) == 0) {
        ResponsePacket *resp = auth_service_logout(payload);
        if (resp && resp->type && strcmp(resp->type, PKT_SUCCESS) == 0)
            cs->session_token[0] = '\0';
        return resp;
    }
 
   /
    if (strcmp(type, PT_CHAT_SEND) == 0)
        return chat_service_handle_send(payload, (int)cs->fd);
 
    
    if (strcmp(type, PT_CHAT_HISTORY) == 0) {
        cJSON *json = cJSON_Parse(payload);
        if (json) {
            cJSON *tid = cJSON_GetObjectItemCaseSensitive(json, "teamId");
            if (cJSON_IsString(tid)) {
                strncpy(cs->current_team_id, tid->valuestring, UUID_STR_LEN - 1);
                chat_service_join_room(cs->current_team_id, (int)cs->fd);
            }
            cJSON_Delete(json);
        }
        return chat_service_handle_history(payload, (int)cs->fd);
    }
 
    
    if (strcmp(type, PT_GET_TEAM_MEMBERS) == 0) {
        if (cs->session_token[0] == '\0' ||
            !session_manager_is_valid(cs->session_token))
            return response_error(PKT_ERROR, "Unauthorized — please log in first");
        return team_service_get_members(payload);
    }
 
    return response_error(PKT_ERROR, "Unknown packet type");
}
 
 
void client_handler_run(client_fd_t fd) {
    ClientState cs;
    memset(&cs, 0, sizeof(cs));
    cs.fd = fd;
 
    printf("[ClientHandler] Client connected fd=%d\n", (int)fd);
 
    char buf[65536];
    int  buf_len = 0;
 
    while (1) {
        int n = (int)READ_SOCKET(fd, buf + buf_len,
                                 sizeof(buf) - (size_t)buf_len - 1);
        if (n <= 0) break;
        buf_len += n;
        buf[buf_len] = '\0';
 
        /* Process every complete newline-delimited line
           mirrors: while ((line = reader.readLine()) != null) */
        char *line_start = buf;
        char *newline;
        while ((newline = strchr(line_start, '\n')) != NULL) {
            *newline = '\0';
 
            if (line_start[0] != '\0') {
                cJSON *root = cJSON_Parse(line_start);
                if (!root) {
                    ResponsePacket *err = response_error(PKT_ERROR, "Malformed packet");
                    send_response(fd, err);
                    response_packet_free(err);
                } else {
                    cJSON *type_node    = cJSON_GetObjectItemCaseSensitive(root, "type");
                    cJSON *payload_node = cJSON_GetObjectItemCaseSensitive(root, "payload");
 
                    const char *type    = cJSON_IsString(type_node)
                                          ? type_node->valuestring : NULL;
                    const char *payload = cJSON_IsString(payload_node)
                                          ? payload_node->valuestring : "{}";
 
                    ResponsePacket *resp = type
                        ? dispatch(&cs, type, payload)
                        : response_error(PKT_ERROR, "Malformed packet");
 
                    if (resp) {
                        send_response(fd, resp);
                        response_packet_free(resp);
                    }
                    cJSON_Delete(root);
                }
            }
            line_start = newline + 1;
        }
 
        /* Compact — shift leftover partial line to front of buffer */
        buf_len = (int)strlen(line_start);
        if (buf_len > 0 && line_start != buf)
            memmove(buf, line_start, (size_t)buf_len + 1);
        else if (buf_len == 0)
            buf[0] = '\0';
 
        if (buf_len >= (int)sizeof(buf) - 1) {
            fprintf(stderr, "[ClientHandler] Oversized packet — closing fd=%d\n", (int)fd);
            break;
        }
    }
 
 
    if (cs.current_team_id[0] != '\0')
        chat_service_leave_room(cs.current_team_id, (int)fd);
 
    session_manager_on_disconnect(cs.session_token);
    printf("[ClientHandler] Client disconnected fd=%d\n", (int)fd);
}
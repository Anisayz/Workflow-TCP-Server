#include "chat_service.h"
#include "./../state/app_state.h"
#include "./../state/state_saver.h"
#include "broadcaster.h"
#include "./../session/session_manager.h"
#include "../cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

 
#define HISTORY_LIMIT 50    
 
void chat_service_init(void) {
    broadcaster_init();
}
 
static void iso_now(char *buf, size_t len) {
    time_t t = time(NULL);
    struct tm *tm = gmtime(&t);
    strftime(buf, len, "%Y-%m-%dT%H:%M:%SZ", tm);
}
 
ResponsePacket *chat_service_handle_send(const char *payload, int sender_fd __attribute__((unused))) {
    if (!payload) return response_error(PKT_ERROR, "Empty payload");
 
    cJSON *json = cJSON_Parse(payload);
    if (!json) return response_error(PKT_ERROR, "Invalid JSON");
 
    /* Extract fields — mirrors json.get("sessionToken") etc. */
    cJSON *token_node   = cJSON_GetObjectItemCaseSensitive(json, "sessionToken");
    cJSON *team_id_node = cJSON_GetObjectItemCaseSensitive(json, "teamId");
    cJSON *content_node = cJSON_GetObjectItemCaseSensitive(json, "content");
 
    if (!cJSON_IsString(token_node)   ||
        !cJSON_IsString(team_id_node) ||
        !cJSON_IsString(content_node)) {
        cJSON_Delete(json);
        return response_error(PKT_ERROR, "Missing sessionToken, teamId, or content");
    }
 
    const char *token_str   = token_node->valuestring;
    const char *team_id     = team_id_node->valuestring;
    const char *content     = content_node->valuestring;
 
    
    const char *p = content;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    if (*p == '\0') {
        cJSON_Delete(json);
        return response_error(PKT_ERROR, "Message cannot be empty");
    }
 
     
    char user_id[UUID_STR_LEN] = {0};
    if (app_state_get_user_by_session(token_str, user_id) != 0) {
        cJSON_Delete(json);
        return response_error(PKT_ERROR, "Invalid session");
    }
 
    User *user = app_state_get_user(user_id);
    if (!user) {
        cJSON_Delete(json);
        return response_error(PKT_ERROR, "User not found");
    }
 
    /* Build and persist message — mirrors new Message(...) + msgRepo.save() */
    Message msg;
    memset(&msg, 0, sizeof(msg));
    generate_uuid(msg.id);
    strncpy(msg.sender_id,   user->id,       UUID_STR_LEN - 1);
    strncpy(msg.sender_name, user->username, sizeof(msg.sender_name) - 1);
    strncpy(msg.team_id,     team_id,        UUID_STR_LEN - 1);
    strncpy(msg.content,     content,        sizeof(msg.content) - 1);
    iso_now(msg.sent_at, sizeof(msg.sent_at));
 
    app_state_put_message(&msg);
    state_saver_save_messages();   /* persist to messages.json */
 
    printf("[ChatService] Message from %s in team %s\n", user->username, team_id);
 
    /* Serialise message for broadcast — mirrors JsonMapper.toJson(message) */
    cJSON *msg_json = cJSON_CreateObject();
    cJSON_AddStringToObject(msg_json, "id",         msg.id);
    cJSON_AddStringToObject(msg_json, "senderId",   msg.sender_id);
    cJSON_AddStringToObject(msg_json, "senderName", msg.sender_name);
    cJSON_AddStringToObject(msg_json, "teamId",     msg.team_id);
    cJSON_AddStringToObject(msg_json, "content",    msg.content);
    cJSON_AddStringToObject(msg_json, "sentAt",     msg.sent_at);
 
    /* Wrap in response envelope — mirrors new ResponsePacket(CHAT_MESSAGE, ...) */
    cJSON *push_pkt = cJSON_CreateObject();
    cJSON_AddStringToObject(push_pkt, "type",    "CHAT_MESSAGE");
    cJSON_AddBoolToObject  (push_pkt, "success", 1);
    cJSON_AddStringToObject(push_pkt, "message", "New message");
    cJSON_AddStringToObject(push_pkt, "data",    cJSON_PrintUnformatted(msg_json));
    cJSON_Delete(msg_json);
 
    char *push_str = cJSON_PrintUnformatted(push_pkt);
    cJSON_Delete(push_pkt);
    cJSON_Delete(json);
 
    /* Broadcast to all room members — mirrors broadcaster.getOrCreate(teamId).broadcast(push) */
    broadcaster_send_all(team_id, push_str);
    free(push_str);
 
    return response_success(PKT_SUCCESS, "Message sent", NULL, NULL);
}
 
 
ResponsePacket *chat_service_handle_history(const char *payload, int client_fd) {
    (void)client_fd;  
 
    if (!payload) return response_error(PKT_ERROR, "Empty payload");
 
    cJSON *json = cJSON_Parse(payload);
    if (!json) return response_error(PKT_ERROR, "Invalid JSON");
 
    cJSON *token_node   = cJSON_GetObjectItemCaseSensitive(json, "sessionToken");
    cJSON *team_id_node = cJSON_GetObjectItemCaseSensitive(json, "teamId");
 
    if (!cJSON_IsString(token_node) || !cJSON_IsString(team_id_node)) {
        cJSON_Delete(json);
        return response_error(PKT_ERROR, "Missing sessionToken or teamId");
    }
 
    const char *token_str = token_node->valuestring;
    const char *team_id   = team_id_node->valuestring;
  
    if (!app_state_session_valid(token_str)) {
        cJSON_Delete(json);
        return response_error(PKT_ERROR, "Invalid session");
    }
 
   
    cJSON *arr   = cJSON_CreateArray();
    int    count = 0;
 
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->messages_lock);
 
  
    for (int i = MAX_MESSAGES - 1; i >= 0 && count < HISTORY_LIMIT; i--) {
        Message *m = &s->messages[i];
        if (m->id[0] == '\0') continue;
        if (strncmp(m->team_id, team_id, UUID_STR_LEN) != 0) continue;
 
        cJSON *mj = cJSON_CreateObject();
        cJSON_AddStringToObject(mj, "id",         m->id);
        cJSON_AddStringToObject(mj, "senderId",   m->sender_id);
        cJSON_AddStringToObject(mj, "senderName", m->sender_name);
        cJSON_AddStringToObject(mj, "teamId",     m->team_id);
        cJSON_AddStringToObject(mj, "content",    m->content);
        cJSON_AddStringToObject(mj, "sentAt",     m->sent_at);
        cJSON_AddItemToArray(arr, mj);
        count++;
    }
 
    pthread_mutex_unlock(&s->messages_lock);
 
    char *history_str = cJSON_PrintUnformatted(arr);
    cJSON_Delete(arr);
    cJSON_Delete(json);
 
    printf("[ChatService] History for team %s — %d messages\n", team_id, count);
 
    ResponsePacket *resp = response_success(PKT_SUCCESS, "History loaded",
                                            history_str, NULL);
    free(history_str);
    return resp;
}
 
 
void chat_service_join_room(const char *team_id, int client_fd) {
    broadcaster_join(team_id, client_fd);
    printf("[ChatService] Client fd=%d joined room %s\n", client_fd, team_id);
}
  
void chat_service_leave_room(const char *team_id, int client_fd) {
    broadcaster_leave(team_id, client_fd);
}
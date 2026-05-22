#include "session_manager.h"
#include "../state/app_state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#ifdef _WIN32
#  include <winsock2.h>
#  include <windows.h>
#  include <stdlib.h>
    
   static unsigned int _rnd(void) {
       unsigned int r = 0;
       HCRYPTPROV prov = 0;
       if (CryptAcquireContext(&prov, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
           CryptGenRandom(prov, sizeof(r), (BYTE *)&r);
           CryptReleaseContext(prov, 0);
       } else {
           /* last-resort fallback */
           r = (unsigned int)rand();
       }
       return r;
   }
#else
#  include <sodium.h>
   static unsigned int _rnd(void) { return randombytes_random(); }
#endif
 
void generate_uuid(char *buf) {
    /* Format: xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx  (RFC 4122 v4) */
    unsigned int a = _rnd();
    unsigned int b = _rnd();
    unsigned int c = _rnd();
    unsigned int d = _rnd();
 
    snprintf(buf, UUID_STR_LEN,
             "%08x-%04x-4%03x-%04x-%04x%08x",
             a,
             b        & 0xffff,
             (b >> 16) & 0x0fff,
             ((c & 0x3fff) | 0x8000),
             (c >> 16) & 0xffff,
             d);
}
 
 
ResponsePacket *response_success(const char *type, const char *message,
                                 const char *data, const char *token) {
    return response_success_str(type, message, data, token);
}
 
ResponsePacket *response_success_str(const char *type, const char *message,
                                     const char *data, const char *token) {
    ResponsePacket *p = calloc(1, sizeof(ResponsePacket));
    if (!p) return NULL;
    p->type    = type;
    p->message = message ? strdup(message) : NULL;
    p->data    = data    ? strdup(data)    : NULL;
    p->token   = token   ? strdup(token)   : NULL;
    return p;
}
 
ResponsePacket *response_error(const char *type, const char *message) {
    return response_success_str(type, message, NULL, NULL);
}
 
void response_packet_free(ResponsePacket *pkt) {
    if (!pkt) return;
    free(pkt->message);
    free(pkt->data);
    free(pkt->token);
    free(pkt);
}
 
#define MAX_HANDLERS  256   /* matches MAX_SESSIONS in app_state.h */
 
typedef struct {
    int  used;
    char token[UUID_STR_LEN];
    int  client_fd;
} HandlerEntry;
 
static HandlerEntry  g_handlers[MAX_HANDLERS];
static pthread_mutex_t g_handlers_lock;
static int           g_initialized = 0;
 
 
void session_manager_init(void) {
    if (g_initialized) return;
    memset(g_handlers, 0, sizeof(g_handlers));
    pthread_mutex_init(&g_handlers_lock, NULL);
    g_initialized = 1;
}
 
 
int session_manager_create(const char *user_id, int client_fd, char *token_out) {
   
    if (app_state_create_session(user_id, token_out) != 0) return -1;
    app_state_set_online(user_id);
 
     
    pthread_mutex_lock(&g_handlers_lock);
    for (int i = 0; i < MAX_HANDLERS; i++) {
        if (!g_handlers[i].used) {
            g_handlers[i].used = 1;
            strncpy(g_handlers[i].token, token_out, UUID_STR_LEN - 1);
            g_handlers[i].client_fd = client_fd;
            pthread_mutex_unlock(&g_handlers_lock);
            return 0;
        }
    }
    pthread_mutex_unlock(&g_handlers_lock);
    fprintf(stderr, "[SessionManager] Handler map full!\n");
    return -1;
}
 
 
static void _invalidate(const char *token) {
  
    pthread_mutex_lock(&g_handlers_lock);
    for (int i = 0; i < MAX_HANDLERS; i++) {
        if (g_handlers[i].used &&
            strncmp(g_handlers[i].token, token, UUID_STR_LEN) == 0) {
            memset(&g_handlers[i], 0, sizeof(HandlerEntry));
            break;
        }
    }
    pthread_mutex_unlock(&g_handlers_lock);
 
     
    app_state_invalidate_session(token);
}
 
 
void session_manager_invalidate(const char *token) {
    if (!token || token[0] == '\0') return;
    _invalidate(token);
}
 
 
void session_manager_on_disconnect(const char *token) {
    if (!token || token[0] == '\0') return;
    _invalidate(token);
}
 
 
int session_manager_is_valid(const char *token) {
    return app_state_session_valid(token);
}
 
 
int session_manager_get_user_id(const char *token, char *out) {
    return app_state_get_user_by_session(token, out);
}
 
int session_manager_get_fd(const char *token) {
    pthread_mutex_lock(&g_handlers_lock);
    for (int i = 0; i < MAX_HANDLERS; i++) {
        if (g_handlers[i].used &&
            strncmp(g_handlers[i].token, token, UUID_STR_LEN) == 0) {
            int fd = g_handlers[i].client_fd;
            pthread_mutex_unlock(&g_handlers_lock);
            return fd;
        }
    }
    pthread_mutex_unlock(&g_handlers_lock);
    return -1;
}
 
 
int session_manager_active_count(void) {
    pthread_mutex_lock(&g_handlers_lock);
    int count = 0;
    for (int i = 0; i < MAX_HANDLERS; i++)
        if (g_handlers[i].used) count++;
    pthread_mutex_unlock(&g_handlers_lock);
    return count;
}
 
#ifndef APP_STATE_H
#define APP_STATE_H

#include "../models.h"
#include <pthread.h>
 
#define MAX_USERS     512
#define MAX_TEAMS     128
#define MAX_TASKS     1024
#define MAX_MESSAGES  4096
#define MAX_SESSIONS  256
#define MAX_ONLINE    256
 
typedef struct {
    int  used;
    char id[UUID_STR_LEN];   
} Slot;
 
typedef struct {
    int  used;
    char token  [UUID_STR_LEN];
    char user_id[UUID_STR_LEN];
} SessionEntry; 


typedef struct {
    int      used;
    char     user_id       [UUID_STR_LEN];
    long long last_heartbeat;   
} OnlineEntry;



typedef struct {
 
    User     users   [MAX_USERS];
    int      user_count;
    pthread_mutex_t users_lock;

    Team     teams   [MAX_TEAMS];
    int      team_count;
    pthread_mutex_t teams_lock;

    Task     tasks   [MAX_TASKS];
    int      task_count;
    pthread_mutex_t tasks_lock;

    Message  messages[MAX_MESSAGES];
    int      message_count;
    pthread_mutex_t messages_lock;

    
    SessionEntry sessions[MAX_SESSIONS];
    pthread_mutex_t sessions_lock;

    
    OnlineEntry online[MAX_ONLINE];
    pthread_mutex_t online_lock;
} AppState;

 
AppState *app_state_get(void);

 
void  app_state_put_user   (const User *u);
User *app_state_get_user   (const char *id);          
User *app_state_find_by_email   (const char *email);
User *app_state_find_by_username(const char *username);
int   app_state_username_exists (const char *username);
int   app_state_email_exists    (const char *email);
void  app_state_remove_user(const char *id);

/* ── Team CRUD ───────────────────────────────────────────────────────────── */
void  app_state_put_team   (const Team *t);
Team *app_state_get_team   (const char *id);
void  app_state_remove_team(const char *id);

/* ── Task CRUD ───────────────────────────────────────────────────────────── */
void  app_state_put_task   (const Task *t);
Task *app_state_get_task   (const char *id);
void  app_state_remove_task(const char *id);

/* ── Message CRUD ────────────────────────────────────────────────────────── */
void     app_state_put_message   (const Message *m);
Message *app_state_get_message   (const char *id);
void     app_state_remove_message(const char *id);

/* ── Session management ──────────────────────────────────────────────────── */
 
int  app_state_create_session    (const char *user_id, char *token_out);
int  app_state_session_valid     (const char *token);
int  app_state_get_user_by_session(const char *token, char *user_id_out);
void app_state_invalidate_session(const char *token);
void app_state_invalidate_all_sessions_for_user(const char *user_id);

/* ── Presence management ─────────────────────────────────────────────────── */
void app_state_set_online (const char *user_id);
void app_state_set_offline(const char *user_id);
int  app_state_is_online  (const char *user_id);
/* Evicts users whose last heartbeat is older than threshold_ms.
   Writes evicted user_ids into out_ids[MAX_ONLINE], returns count. */
int  app_state_evict_stale(long long threshold_ms,
                            char out_ids[][UUID_STR_LEN]);

/* ── Diagnostics ─────────────────────────────────────────────────────────── */
void app_state_print_summary(void);

#endif /* APP_STATE_H */
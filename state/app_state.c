#include "../state/app_state.h"
#include "./../session/session_manager.h"  
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
 
static AppState  g_state;
static int       g_initialized = 0;

AppState *app_state_get(void) {
    if (!g_initialized) {
        memset(&g_state, 0, sizeof(g_state));
        pthread_mutex_init(&g_state.users_lock,    NULL);
        pthread_mutex_init(&g_state.teams_lock,    NULL);
        pthread_mutex_init(&g_state.tasks_lock,    NULL);
        pthread_mutex_init(&g_state.messages_lock, NULL);
        pthread_mutex_init(&g_state.sessions_lock, NULL);
        pthread_mutex_init(&g_state.online_lock,   NULL);
        g_initialized = 1;
    }
    return &g_state;
}
 
static long long now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (long long)ts.tv_sec * 1000LL + ts.tv_nsec / 1000000LL;
}

static void iso_now(char *buf, size_t len) __attribute__((unused));
static void iso_now(char *buf, size_t len) {
    time_t t = time(NULL);
    struct tm *tm = gmtime(&t);
    strftime(buf, len, "%Y-%m-%dT%H:%M:%SZ", tm);
}
 
void app_state_put_user(const User *u) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->users_lock);

   
    for (int i = 0; i < MAX_USERS; i++) {
        if (s->users[i].id[0] != '\0' &&
            strncmp(s->users[i].id, u->id, UUID_STR_LEN) == 0) {
            s->users[i] = *u;
            pthread_mutex_unlock(&s->users_lock);
            return;
        }
    }

  
    for (int i = 0; i < MAX_USERS; i++) {
        if (s->users[i].id[0] == '\0') {
            s->users[i] = *u;
            s->user_count++;
            pthread_mutex_unlock(&s->users_lock);
            return;
        }
    }

    pthread_mutex_unlock(&s->users_lock);
    fprintf(stderr, "[AppState] User store full!\n");
}

User *app_state_get_user(const char *id) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->users_lock);
    User *found = NULL;
    for (int i = 0; i < MAX_USERS; i++) {
        if (s->users[i].id[0] != '\0' &&
            strncmp(s->users[i].id, id, UUID_STR_LEN) == 0) {
            found = &s->users[i];
            break;
        }
    }
    pthread_mutex_unlock(&s->users_lock);
    return found;
}

User *app_state_find_by_email(const char *email) {
    if (!email) return NULL;
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->users_lock);
    User *found = NULL;
    for (int i = 0; i < MAX_USERS; i++) {
        if (s->users[i].id[0] != '\0' &&
            strncmp(s->users[i].email, email, MAX_STR) == 0) {
            found = &s->users[i];
            break;
        }
    }
    pthread_mutex_unlock(&s->users_lock);
    return found;
}

User *app_state_find_by_username(const char *username) {
    if (!username) return NULL;
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->users_lock);
    User *found = NULL;
    for (int i = 0; i < MAX_USERS; i++) {
        if (s->users[i].id[0] != '\0' &&
            strncmp(s->users[i].username, username, MAX_STR) == 0) {
            found = &s->users[i];
            break;
        }
    }
    pthread_mutex_unlock(&s->users_lock);
    return found;
}

int app_state_username_exists(const char *username) {
    return app_state_find_by_username(username) != NULL;
}

int app_state_email_exists(const char *email) {
    return app_state_find_by_email(email) != NULL;
}

void app_state_remove_user(const char *id) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->users_lock);
    for (int i = 0; i < MAX_USERS; i++) {
        if (s->users[i].id[0] != '\0' &&
            strncmp(s->users[i].id, id, UUID_STR_LEN) == 0) {
            memset(&s->users[i], 0, sizeof(User));
            s->user_count--;
            break;
        }
    }
    pthread_mutex_unlock(&s->users_lock);
}

 
void app_state_put_team(const Team *t) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->teams_lock);

    for (int i = 0; i < MAX_TEAMS; i++) {
        if (s->teams[i].id[0] != '\0' &&
            strncmp(s->teams[i].id, t->id, UUID_STR_LEN) == 0) {
            s->teams[i] = *t;
            pthread_mutex_unlock(&s->teams_lock);
            return;
        }
    }
    for (int i = 0; i < MAX_TEAMS; i++) {
        if (s->teams[i].id[0] == '\0') {
            s->teams[i] = *t;
            s->team_count++;
            pthread_mutex_unlock(&s->teams_lock);
            return;
        }
    }
    pthread_mutex_unlock(&s->teams_lock);
    fprintf(stderr, "[AppState] Team store full!\n");
}

Team *app_state_get_team(const char *id) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->teams_lock);
    Team *found = NULL;
    for (int i = 0; i < MAX_TEAMS; i++) {
        if (s->teams[i].id[0] != '\0' &&
            strncmp(s->teams[i].id, id, UUID_STR_LEN) == 0) {
            found = &s->teams[i];
            break;
        }
    }
    pthread_mutex_unlock(&s->teams_lock);
    return found;
}

void app_state_remove_team(const char *id) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->teams_lock);
    for (int i = 0; i < MAX_TEAMS; i++) {
        if (s->teams[i].id[0] != '\0' &&
            strncmp(s->teams[i].id, id, UUID_STR_LEN) == 0) {
            memset(&s->teams[i], 0, sizeof(Team));
            s->team_count--;
            break;
        }
    }
    pthread_mutex_unlock(&s->teams_lock);
}
 
void app_state_put_task(const Task *t) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->tasks_lock);

    for (int i = 0; i < MAX_TASKS; i++) {
        if (s->tasks[i].id[0] != '\0' &&
            strncmp(s->tasks[i].id, t->id, UUID_STR_LEN) == 0) {
            s->tasks[i] = *t;
            pthread_mutex_unlock(&s->tasks_lock);
            return;
        }
    }
    for (int i = 0; i < MAX_TASKS; i++) {
        if (s->tasks[i].id[0] == '\0') {
            s->tasks[i] = *t;
            s->task_count++;
            pthread_mutex_unlock(&s->tasks_lock);
            return;
        }
    }
    pthread_mutex_unlock(&s->tasks_lock);
    fprintf(stderr, "[AppState] Task store full!\n");
}

Task *app_state_get_task(const char *id) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->tasks_lock);
    Task *found = NULL;
    for (int i = 0; i < MAX_TASKS; i++) {
        if (s->tasks[i].id[0] != '\0' &&
            strncmp(s->tasks[i].id, id, UUID_STR_LEN) == 0) {
            found = &s->tasks[i];
            break;
        }
    }
    pthread_mutex_unlock(&s->tasks_lock);
    return found;
}

void app_state_remove_task(const char *id) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->tasks_lock);
    for (int i = 0; i < MAX_TASKS; i++) {
        if (s->tasks[i].id[0] != '\0' &&
            strncmp(s->tasks[i].id, id, UUID_STR_LEN) == 0) {
            memset(&s->tasks[i], 0, sizeof(Task));
            s->task_count--;
            break;
        }
    }
    pthread_mutex_unlock(&s->tasks_lock);
}

 
void app_state_put_message(const Message *m) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->messages_lock);

    for (int i = 0; i < MAX_MESSAGES; i++) {
        if (s->messages[i].id[0] != '\0' &&
            strncmp(s->messages[i].id, m->id, UUID_STR_LEN) == 0) {
            s->messages[i] = *m;
            pthread_mutex_unlock(&s->messages_lock);
            return;
        }
    }
    for (int i = 0; i < MAX_MESSAGES; i++) {
        if (s->messages[i].id[0] == '\0') {
            s->messages[i] = *m;
            s->message_count++;
            pthread_mutex_unlock(&s->messages_lock);
            return;
        }
    }
    pthread_mutex_unlock(&s->messages_lock);
    fprintf(stderr, "[AppState] Message store full!\n");
}

Message *app_state_get_message(const char *id) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->messages_lock);
    Message *found = NULL;
    for (int i = 0; i < MAX_MESSAGES; i++) {
        if (s->messages[i].id[0] != '\0' &&
            strncmp(s->messages[i].id, id, UUID_STR_LEN) == 0) {
            found = &s->messages[i];
            break;
        }
    }
    pthread_mutex_unlock(&s->messages_lock);
    return found;
}

void app_state_remove_message(const char *id) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->messages_lock);
    for (int i = 0; i < MAX_MESSAGES; i++) {
        if (s->messages[i].id[0] != '\0' &&
            strncmp(s->messages[i].id, id, UUID_STR_LEN) == 0) {
            memset(&s->messages[i], 0, sizeof(Message));
            s->message_count--;
            break;
        }
    }
    pthread_mutex_unlock(&s->messages_lock);
}

 
int app_state_create_session(const char *user_id, char *token_out) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->sessions_lock);

    /* Find free slot */
    int slot = -1;
    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (!s->sessions[i].used) { slot = i; break; }
    }
    if (slot == -1) {
        pthread_mutex_unlock(&s->sessions_lock);
        fprintf(stderr, "[AppState] Session store full!\n");
        return -1;
    }

    generate_uuid(token_out);
    s->sessions[slot].used = 1;
    strncpy(s->sessions[slot].token,   token_out, UUID_STR_LEN - 1);
    strncpy(s->sessions[slot].user_id, user_id,   UUID_STR_LEN - 1);

    pthread_mutex_unlock(&s->sessions_lock);
    return 0;
}

int app_state_session_valid(const char *token) {
    if (!token || token[0] == '\0') return 0;
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->sessions_lock);
    int valid = 0;
    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (s->sessions[i].used &&
            strncmp(s->sessions[i].token, token, UUID_STR_LEN) == 0) {
            valid = 1; break;
        }
    }
    pthread_mutex_unlock(&s->sessions_lock);
    return valid;
}

int app_state_get_user_by_session(const char *token, char *user_id_out) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->sessions_lock);
    int found = 0;
    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (s->sessions[i].used &&
            strncmp(s->sessions[i].token, token, UUID_STR_LEN) == 0) {
            strncpy(user_id_out, s->sessions[i].user_id, UUID_STR_LEN - 1);
            found = 1; break;
        }
    }
    pthread_mutex_unlock(&s->sessions_lock);
    return found ? 0 : -1;
}

void app_state_invalidate_session(const char *token) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->sessions_lock);
    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (s->sessions[i].used &&
            strncmp(s->sessions[i].token, token, UUID_STR_LEN) == 0) {
           
            app_state_set_offline(s->sessions[i].user_id);
            memset(&s->sessions[i], 0, sizeof(SessionEntry));
            break;
        }
    }
    pthread_mutex_unlock(&s->sessions_lock);
}

void app_state_invalidate_all_sessions_for_user(const char *user_id) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->sessions_lock);
    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (s->sessions[i].used &&
            strncmp(s->sessions[i].user_id, user_id, UUID_STR_LEN) == 0) {
            memset(&s->sessions[i], 0, sizeof(SessionEntry));
        }
    }
    pthread_mutex_unlock(&s->sessions_lock);
    app_state_set_offline(user_id);
}

 
void app_state_set_online(const char *user_id) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->online_lock);

    /* Update existing */
    for (int i = 0; i < MAX_ONLINE; i++) {
        if (s->online[i].used &&
            strncmp(s->online[i].user_id, user_id, UUID_STR_LEN) == 0) {
            s->online[i].last_heartbeat = now_ms();
            pthread_mutex_unlock(&s->online_lock);
            return;
        }
    }
    /* Insert new */
    for (int i = 0; i < MAX_ONLINE; i++) {
        if (!s->online[i].used) {
            s->online[i].used = 1;
            strncpy(s->online[i].user_id, user_id, UUID_STR_LEN - 1);
            s->online[i].last_heartbeat = now_ms();
            pthread_mutex_unlock(&s->online_lock);
            return;
        }
    }
    pthread_mutex_unlock(&s->online_lock);
}

void app_state_set_offline(const char *user_id) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->online_lock);
    for (int i = 0; i < MAX_ONLINE; i++) {
        if (s->online[i].used &&
            strncmp(s->online[i].user_id, user_id, UUID_STR_LEN) == 0) {
            memset(&s->online[i], 0, sizeof(OnlineEntry));
            break;
        }
    }
    pthread_mutex_unlock(&s->online_lock);
}

int app_state_is_online(const char *user_id) {
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->online_lock);
    int online = 0;
    for (int i = 0; i < MAX_ONLINE; i++) {
        if (s->online[i].used &&
            strncmp(s->online[i].user_id, user_id, UUID_STR_LEN) == 0) {
            online = 1; break;
        }
    }
    pthread_mutex_unlock(&s->online_lock);
    return online;
}

int app_state_evict_stale(long long threshold_ms, char out_ids[][UUID_STR_LEN]) {
    AppState  *s      = app_state_get();
    long long  cutoff = now_ms() - threshold_ms;
    int        count  = 0;

    pthread_mutex_lock(&s->online_lock);
    for (int i = 0; i < MAX_ONLINE; i++) {
        if (s->online[i].used &&
            s->online[i].last_heartbeat < cutoff) {
            if (out_ids)
                strncpy(out_ids[count], s->online[i].user_id, UUID_STR_LEN - 1);
            count++;
            memset(&s->online[i], 0, sizeof(OnlineEntry));
        }
    }
    pthread_mutex_unlock(&s->online_lock);
    return count;
}

 
void app_state_print_summary(void) {
    AppState *s = app_state_get();
    int online_count = 0;
    pthread_mutex_lock(&s->online_lock);
    for (int i = 0; i < MAX_ONLINE; i++)
        if (s->online[i].used) online_count++;
    pthread_mutex_unlock(&s->online_lock);

    int session_count = 0;
    pthread_mutex_lock(&s->sessions_lock);
    for (int i = 0; i < MAX_SESSIONS; i++)
        if (s->sessions[i].used) session_count++;
    pthread_mutex_unlock(&s->sessions_lock);

    printf("[AppState] users=%d teams=%d tasks=%d messages=%d sessions=%d online=%d\n",
           s->user_count, s->team_count, s->task_count,
           s->message_count, session_count, online_count);
}
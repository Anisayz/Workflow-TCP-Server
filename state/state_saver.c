#include "state_saver.h"
#include "app_state.h"
#include "../cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

 #ifdef _WIN32
#  include <windows.h>
#else
#  include <sys/stat.h>
#endif
#include <string.h>
 
 
static char g_data_dir[512] = "data/";
 
void state_saver_set_data_dir(const char *dir) {
    if (dir) strncpy(g_data_dir, dir, sizeof(g_data_dir) - 1);
}
 
 
static int write_atomic(const char *path, const char *content) {
    char tmp_path[600];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);
 
    FILE *f = fopen(tmp_path, "w");
    if (!f) {
        fprintf(stderr, "[StateSaver] Cannot open for writing: %s\n", tmp_path);
        return -1;
    }
    fputs(content, f);
    fclose(f);
  
    remove(path);
    if (rename(tmp_path, path) != 0) {
        fprintf(stderr, "[StateSaver] rename failed: %s -> %s\n", tmp_path, path);
        return -1;
    }
    return 0;
}
 
static void build_path(char *out, size_t out_len, const char *filename) {
    snprintf(out, out_len, "%s%s", g_data_dir, filename);
}
 
 
static void ensure_data_dir(void) {
#ifdef _WIN32
    CreateDirectoryA(g_data_dir, NULL);
#else
    mkdir(g_data_dir, 0755);
#endif
}
 
 
void state_saver_save_users(void) {
    ensure_data_dir();
 
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->users_lock);
 
    cJSON *arr = cJSON_CreateArray();
    for (int i = 0; i < MAX_USERS; i++) {
        User *u = &s->users[i];
        if (u->id[0] == '\0') continue;
 
        cJSON *obj = cJSON_CreateObject();
        cJSON_AddStringToObject(obj, "id",             u->id);
        cJSON_AddStringToObject(obj, "username",       u->username);
        cJSON_AddStringToObject(obj, "email",          u->email);
        cJSON_AddStringToObject(obj, "hashedPassword", u->hashed_password);
        cJSON_AddStringToObject(obj, "role",           role_to_str(u->role));
        if (u->team_id[0] != '\0')
            cJSON_AddStringToObject(obj, "teamId", u->team_id);
        else
            cJSON_AddStringToObject(obj, "teamId", "");
 
        cJSON_AddItemToArray(arr, obj);
    }
 
    pthread_mutex_unlock(&s->users_lock);
 
    char *json_str = cJSON_Print(arr);   /* pretty-printed for readability */
    cJSON_Delete(arr);
 
    char path[512];
    build_path(path, sizeof(path), "users.json");
 
    if (write_atomic(path, json_str) == 0)
        printf("[StateSaver] Saved users -> %s\n", path);
 
    free(json_str);
}
 
 
void state_saver_save_teams(void) {
    ensure_data_dir();
 
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->teams_lock);
 
    cJSON *arr = cJSON_CreateArray();
    for (int i = 0; i < MAX_TEAMS; i++) {
        Team *t = &s->teams[i];
        if (t->id[0] == '\0') continue;
 
        cJSON *obj = cJSON_CreateObject();
        cJSON_AddStringToObject(obj, "id",          t->id);
        cJSON_AddStringToObject(obj, "name",        t->name);
        cJSON_AddStringToObject(obj, "description", t->description);
        cJSON_AddStringToObject(obj, "inviteCode",  t->invite_code);
        cJSON_AddStringToObject(obj, "leaderId",    t->leader_id);
        cJSON_AddStringToObject(obj, "createdAt",   t->created_at);
 
        cJSON *members = cJSON_CreateArray();
        for (int j = 0; j < t->member_count; j++)
            cJSON_AddItemToArray(members, cJSON_CreateString(t->member_ids[j]));
        cJSON_AddItemToObject(obj, "members", members);
 
        cJSON_AddItemToArray(arr, obj);
    }
 
    pthread_mutex_unlock(&s->teams_lock);
 
    char *json_str = cJSON_Print(arr);
    cJSON_Delete(arr);
 
    char path[512];
    build_path(path, sizeof(path), "teams.json");
 
    if (write_atomic(path, json_str) == 0)
        printf("[StateSaver] Saved teams -> %s\n", path);
 
    free(json_str);
}
 
 
void state_saver_save_tasks(void) {
    ensure_data_dir();
 
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->tasks_lock);
 
    cJSON *arr = cJSON_CreateArray();
    for (int i = 0; i < MAX_TASKS; i++) {
        Task *t = &s->tasks[i];
        if (t->id[0] == '\0') continue;
 
        cJSON *obj = cJSON_CreateObject();
        cJSON_AddStringToObject(obj, "id",           t->id);
        cJSON_AddStringToObject(obj, "title",        t->title);
        cJSON_AddStringToObject(obj, "description",  t->description);
        cJSON_AddStringToObject(obj, "assigneeId",   t->assignee_id);
        cJSON_AddStringToObject(obj, "assigneeName", t->assignee_name);
        cJSON_AddStringToObject(obj, "teamId",       t->team_id);
        cJSON_AddStringToObject(obj, "status",       status_to_str(t->status));
        cJSON_AddStringToObject(obj, "priority",     priority_to_str(t->priority));
        cJSON_AddStringToObject(obj, "dueDate",      t->due_date);
        cJSON_AddStringToObject(obj, "createdAt",    t->created_at);
        cJSON_AddStringToObject(obj, "updatedAt",    t->updated_at);
 
        cJSON_AddItemToArray(arr, obj);
    }
 
    pthread_mutex_unlock(&s->tasks_lock);
 
    char *json_str = cJSON_Print(arr);
    cJSON_Delete(arr);
 
    char path[512];
    build_path(path, sizeof(path), "tasks.json");
 
    if (write_atomic(path, json_str) == 0)
        printf("[StateSaver] Saved tasks -> %s\n", path);
 
    free(json_str);
}
 
 
void state_saver_save_messages(void) {
    ensure_data_dir();
 
    AppState *s = app_state_get();
    pthread_mutex_lock(&s->messages_lock);
 
    cJSON *arr = cJSON_CreateArray();
    for (int i = 0; i < MAX_MESSAGES; i++) {
        Message *m = &s->messages[i];
        if (m->id[0] == '\0') continue;
 
        cJSON *obj = cJSON_CreateObject();
        cJSON_AddStringToObject(obj, "id",         m->id);
        cJSON_AddStringToObject(obj, "senderId",   m->sender_id);
        cJSON_AddStringToObject(obj, "senderName", m->sender_name);
        cJSON_AddStringToObject(obj, "teamId",     m->team_id);
        cJSON_AddStringToObject(obj, "content",    m->content);
        cJSON_AddStringToObject(obj, "sentAt",     m->sent_at);
 
        cJSON_AddItemToArray(arr, obj);
    }
 
    pthread_mutex_unlock(&s->messages_lock);
 
    char *json_str = cJSON_Print(arr);
    cJSON_Delete(arr);
 
    char path[512];
    build_path(path, sizeof(path), "messages.json");
 
    if (write_atomic(path, json_str) == 0)
        printf("[StateSaver] Saved messages -> %s\n", path);
 
    free(json_str);
}
 
 
void state_saver_save_all(void) {
    state_saver_save_users();
    state_saver_save_teams();
    state_saver_save_tasks();
    state_saver_save_messages();
}
 
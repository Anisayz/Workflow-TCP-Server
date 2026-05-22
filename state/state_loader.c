#include "../state/state_loader.h"
#include "../state/app_state.h"
#include "../cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

 
static char g_data_dir[512] = "data/";

void state_loader_set_data_dir(const char *dir) {
    if (dir) strncpy(g_data_dir, dir, sizeof(g_data_dir) - 1);
}

 
static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "[StateLoader] Cannot open: %s\n", path);
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);

    char *buf = malloc(size + 1);
    if (!buf) { fclose(f); return NULL; }
    fread(buf, 1, size, f);
    buf[size] = '\0';
    fclose(f);
    return buf;
}

static void build_path(char *out, size_t out_len, const char *filename) {
    snprintf(out, out_len, "%s%s", g_data_dir, filename);
}

 
static void copy_str(char *dst, size_t dst_len, cJSON *obj, const char *key) {
    cJSON *n = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (cJSON_IsString(n) && n->valuestring)
        strncpy(dst, n->valuestring, dst_len - 1);
}

 
static void load_users(void) {
    char path[512];
    build_path(path, sizeof(path), "users.json");

    char *raw = read_file(path);
    if (!raw) return;

    cJSON *arr = cJSON_Parse(raw);
    free(raw);
    if (!cJSON_IsArray(arr)) {
        fprintf(stderr, "[StateLoader] users.json is not a JSON array\n");
        cJSON_Delete(arr);
        return;
    }

    int count = 0;
    cJSON *item;
    cJSON_ArrayForEach(item, arr) {
        User u;
        memset(&u, 0, sizeof(u));

        copy_str(u.id,              sizeof(u.id),              item, "id");
        copy_str(u.username,        sizeof(u.username),        item, "username");
        copy_str(u.email,           sizeof(u.email),           item, "email");
        copy_str(u.hashed_password, sizeof(u.hashed_password), item, "hashedPassword");
        copy_str(u.team_id,         sizeof(u.team_id),         item, "teamId");

        cJSON *role_node = cJSON_GetObjectItemCaseSensitive(item, "role");
        u.role = cJSON_IsString(role_node)
                 ? role_from_str(role_node->valuestring)
                 : ROLE_MEMBER;

        if (u.id[0] != '\0') {
            app_state_put_user(&u);
            count++;
        }
    }
    cJSON_Delete(arr);
    printf("[StateLoader] Loaded %d users\n", count);
}

 
static void load_teams(void) {
    char path[512];
    build_path(path, sizeof(path), "teams.json");

    char *raw = read_file(path);
    if (!raw) return;

    cJSON *arr = cJSON_Parse(raw);
    free(raw);
    if (!cJSON_IsArray(arr)) {
        fprintf(stderr, "[StateLoader] teams.json is not a JSON array\n");
        cJSON_Delete(arr);
        return;
    }

    int count = 0;
    cJSON *item;
    cJSON_ArrayForEach(item, arr) {
        Team t;
        memset(&t, 0, sizeof(t));

        copy_str(t.id,          sizeof(t.id),          item, "id");
        copy_str(t.name,        sizeof(t.name),        item, "name");
        copy_str(t.description, sizeof(t.description), item, "description");
        copy_str(t.invite_code, sizeof(t.invite_code), item, "inviteCode");
        copy_str(t.leader_id,   sizeof(t.leader_id),   item, "leaderId");
        copy_str(t.created_at,  sizeof(t.created_at),  item, "createdAt");

     
        cJSON *members = cJSON_GetObjectItemCaseSensitive(item, "members");
        if (cJSON_IsArray(members)) {
            cJSON *mid;
            cJSON_ArrayForEach(mid, members) {
                if (cJSON_IsString(mid) && t.member_count < MAX_MEMBERS) {
                    strncpy(t.member_ids[t.member_count],
                            mid->valuestring, UUID_STR_LEN - 1);
                    t.member_count++;
                }
            }
        }

        if (t.id[0] != '\0') {
            app_state_put_team(&t);
            count++;
        }
    }
    cJSON_Delete(arr);
    printf("[StateLoader] Loaded %d teams\n", count);
}

 
static void load_tasks(void) {
    char path[512];
    build_path(path, sizeof(path), "tasks.json");

    char *raw = read_file(path);
    if (!raw) return;

    cJSON *arr = cJSON_Parse(raw);
    free(raw);
    if (!cJSON_IsArray(arr)) {
        fprintf(stderr, "[StateLoader] tasks.json is not a JSON array\n");
        cJSON_Delete(arr);
        return;
    }

    int count = 0;
    cJSON *item;
    cJSON_ArrayForEach(item, arr) {
        Task t;
        memset(&t, 0, sizeof(t));
        t.status   = TASK_PENDING;
        t.priority = PRIORITY_MEDIUM;

        copy_str(t.id,            sizeof(t.id),            item, "id");
        copy_str(t.title,         sizeof(t.title),         item, "title");
        copy_str(t.description,   sizeof(t.description),   item, "description");
        copy_str(t.assignee_id,   sizeof(t.assignee_id),   item, "assigneeId");
        copy_str(t.assignee_name, sizeof(t.assignee_name), item, "assigneeName");
        copy_str(t.team_id,       sizeof(t.team_id),       item, "teamId");
        copy_str(t.due_date,      sizeof(t.due_date),      item, "dueDate");
        copy_str(t.created_at,    sizeof(t.created_at),    item, "createdAt");
        copy_str(t.updated_at,    sizeof(t.updated_at),    item, "updatedAt");

        cJSON *status_node   = cJSON_GetObjectItemCaseSensitive(item, "status");
        cJSON *priority_node = cJSON_GetObjectItemCaseSensitive(item, "priority");
        if (cJSON_IsString(status_node))
            t.status = status_from_str(status_node->valuestring);
        if (cJSON_IsString(priority_node))
            t.priority = priority_from_str(priority_node->valuestring);

        if (t.id[0] != '\0') {
            app_state_put_task(&t);
            count++;
        }
    }
    cJSON_Delete(arr);
    printf("[StateLoader] Loaded %d tasks\n", count);
}

 
static void load_messages(void) {
    char path[512];
    build_path(path, sizeof(path), "messages.json");

    char *raw = read_file(path);
    if (!raw) {
        
        printf("[StateLoader] No messages.json found (non-fatal)\n");
        return;
    }

    cJSON *arr = cJSON_Parse(raw);
    free(raw);
    if (!cJSON_IsArray(arr)) {
        fprintf(stderr, "[StateLoader] messages.json is not a JSON array (non-fatal)\n");
        cJSON_Delete(arr);
        return;
    }

    int count = 0;
    cJSON *item;
    cJSON_ArrayForEach(item, arr) {
        Message m;
        memset(&m, 0, sizeof(m));

        copy_str(m.id,          sizeof(m.id),          item, "id");
        copy_str(m.sender_id,   sizeof(m.sender_id),   item, "senderId");
        copy_str(m.sender_name, sizeof(m.sender_name), item, "senderName");
        copy_str(m.team_id,     sizeof(m.team_id),     item, "teamId");
        copy_str(m.content,     sizeof(m.content),     item, "content");
        copy_str(m.sent_at,     sizeof(m.sent_at),     item, "sentAt");

        if (m.id[0] != '\0') {
            app_state_put_message(&m);
            count++;
        }
    }
    cJSON_Delete(arr);
    printf("[StateLoader] Loaded %d messages\n", count);
}

 
void state_loader_load(void) {
    printf("[StateLoader] Starting state load from '%s'...\n", g_data_dir);
    clock_t start = clock();

    load_users();
    load_teams();
    load_tasks();
    load_messages();

    double elapsed = (double)(clock() - start) / CLOCKS_PER_SEC * 1000.0;
    printf("[StateLoader] Done in %.1f ms — ", elapsed);
    app_state_print_summary();
}

void state_loader_reload(void) {
    printf("[StateLoader] Reloading state...\n");
    AppState *s = app_state_get();
 
    pthread_mutex_lock(&s->users_lock);
    memset(s->users, 0, sizeof(s->users));
    s->user_count = 0;
    pthread_mutex_unlock(&s->users_lock);

    pthread_mutex_lock(&s->teams_lock);
    memset(s->teams, 0, sizeof(s->teams));
    s->team_count = 0;
    pthread_mutex_unlock(&s->teams_lock);

    pthread_mutex_lock(&s->tasks_lock);
    memset(s->tasks, 0, sizeof(s->tasks));
    s->task_count = 0;
    pthread_mutex_unlock(&s->tasks_lock);

    state_loader_load();
}
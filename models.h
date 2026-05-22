#ifndef MODELS_H
#define MODELS_H

#include <time.h>
#include <string.h>

/* ── Common sizes ────────────────────────────────────────────────────────── */
#define UUID_STR_LEN   37   /* "xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx\0" */
#define MAX_STR        256
#define MAX_CONTENT    4096
#define MAX_MEMBERS    64
#define MAX_TASK_IDS   256

/* ── Role ────────────────────────────────────────────────────────────────── */
typedef enum { ROLE_MEMBER, ROLE_LEADER } Role;

static inline const char *role_to_str(Role r) {
    return r == ROLE_LEADER ? "LEADER" : "MEMBER";
}
static inline Role role_from_str(const char *s) {
    if (s && strcmp(s, "LEADER") == 0) return ROLE_LEADER;
    return ROLE_MEMBER;
}

/* ── TaskStatus ──────────────────────────────────────────────────────────── */
typedef enum { TASK_PENDING, TASK_IN_PROGRESS, TASK_DONE } TaskStatus;

static inline const char *status_to_str(TaskStatus s) {
    switch (s) {
        case TASK_IN_PROGRESS: return "IN_PROGRESS";
        case TASK_DONE:        return "DONE";
        default:                 return "PENDING";
    }
}
static inline TaskStatus status_from_str(const char *s) {
    if (!s) return TASK_PENDING;
    if (strcmp(s, "IN_PROGRESS") == 0) return TASK_IN_PROGRESS;
    if (strcmp(s, "DONE")        == 0) return TASK_DONE;
    return TASK_PENDING;
}

/* ── Priority ────────────────────────────────────────────────────────────── */
typedef enum { PRIORITY_LOW, PRIORITY_MEDIUM, PRIORITY_HIGH } Priority;

static inline const char *priority_to_str(Priority p) {
    switch (p) {
        case PRIORITY_HIGH: return "HIGH";
        case PRIORITY_LOW:  return "LOW";
        default:            return "MEDIUM";
    }
}
static inline Priority priority_from_str(const char *s) {
    if (!s) return PRIORITY_MEDIUM;
    if (strcmp(s, "HIGH") == 0) return PRIORITY_HIGH;
    if (strcmp(s, "LOW")  == 0) return PRIORITY_LOW;
    return PRIORITY_MEDIUM;
}

/* ── User ────────────────────────────────────────────────────────────────── */
typedef struct {
    char id             [UUID_STR_LEN];
    char username       [MAX_STR];
    char email          [MAX_STR];
    char hashed_password[MAX_STR];  /* bcrypt — never sent to client */
    Role role;
    char team_id        [UUID_STR_LEN]; /* empty string if not in a team */
} User;

/* ── Team ────────────────────────────────────────────────────────────────── */
typedef struct {
    char id         [UUID_STR_LEN];
    char name       [MAX_STR];
    char description[MAX_STR];
    char invite_code[MAX_STR];
    char leader_id  [UUID_STR_LEN];
    char member_ids [MAX_MEMBERS][UUID_STR_LEN];
    int  member_count;
    char created_at [MAX_STR];
} Team;

/* ── Task ────────────────────────────────────────────────────────────────── */
typedef struct {
    char       id           [UUID_STR_LEN];
    char       title        [MAX_STR];
    char       description  [MAX_CONTENT];
    char       assignee_id  [UUID_STR_LEN]; /* empty if unassigned */
    char       assignee_name[MAX_STR];
    char       team_id      [UUID_STR_LEN];
    TaskStatus status;
    Priority   priority;
    char       due_date     [MAX_STR];      /* ISO date string "YYYY-MM-DD" */
    char       created_at   [MAX_STR];
    char       updated_at   [MAX_STR];
} Task;

/* ── Message ─────────────────────────────────────────────────────────────── */
typedef struct {
    char id         [UUID_STR_LEN];
    char sender_id  [UUID_STR_LEN];
    char sender_name[MAX_STR];
    char team_id    [UUID_STR_LEN];
    char content    [MAX_CONTENT];
    char sent_at    [MAX_STR];      /* ISO datetime string */
} Message;

#endif /* MODELS_H */
#include "broadcaster.h"
#include <stdio.h>
#include <string.h>
#include <pthread.h>

#ifdef _WIN32
#  include <winsock2.h>
#  define SEND(fd, buf, len) send((fd), (buf), (int)(len), 0)
#else
#  include <unistd.h>
#  include <sys/socket.h>
#  define SEND(fd, buf, len) send((fd), (buf), (len), 0)
#endif

 
typedef struct {
    int  used;
    int  fds[MAX_ROOM_MEMBERS];   
    int  fd_count;
    char team_id[UUID_STR_LEN];
} Room;

static Room            g_rooms[MAX_ROOMS];
static pthread_mutex_t g_lock;
static int             g_initialized = 0;

 
void broadcaster_init(void) {
    if (g_initialized) return;
    memset(g_rooms, 0, sizeof(g_rooms));
    pthread_mutex_init(&g_lock, NULL);
    g_initialized = 1;
}

  
static Room *find_or_create(const char *team_id) {
    
    for (int i = 0; i < MAX_ROOMS; i++) {
        if (g_rooms[i].used &&
            strncmp(g_rooms[i].team_id, team_id, UUID_STR_LEN) == 0)
            return &g_rooms[i];
    }
 
    for (int i = 0; i < MAX_ROOMS; i++) {
        if (!g_rooms[i].used) {
            g_rooms[i].used     = 1;
            g_rooms[i].fd_count = 0;
            strncpy(g_rooms[i].team_id, team_id, UUID_STR_LEN - 1);
            return &g_rooms[i];
        }
    }
    fprintf(stderr, "[Broadcaster] Room table full!\n");
    return NULL;
}

 
void broadcaster_join(const char *team_id, int client_fd) {
    pthread_mutex_lock(&g_lock);

    Room *room = find_or_create(team_id);
    if (!room) { pthread_mutex_unlock(&g_lock); return; }

  
    for (int i = 0; i < room->fd_count; i++) {
        if (room->fds[i] == client_fd) {
            pthread_mutex_unlock(&g_lock);
            return;
        }
    }

    if (room->fd_count < MAX_ROOM_MEMBERS) {
        room->fds[room->fd_count++] = client_fd;
        printf("[Broadcaster] fd=%d joined room %s (members=%d)\n",
               client_fd, team_id, room->fd_count);
    } else {
        fprintf(stderr, "[Broadcaster] Room %s is full!\n", team_id);
    }

    pthread_mutex_unlock(&g_lock);
}
 
void broadcaster_leave(const char *team_id, int client_fd) {
    pthread_mutex_lock(&g_lock);

    for (int i = 0; i < MAX_ROOMS; i++) {
        if (!g_rooms[i].used ||
            strncmp(g_rooms[i].team_id, team_id, UUID_STR_LEN) != 0)
            continue;

        Room *room = &g_rooms[i];
        for (int j = 0; j < room->fd_count; j++) {
            if (room->fds[j] == client_fd) {
             
                room->fds[j] = room->fds[--room->fd_count];
                printf("[Broadcaster] fd=%d left room %s (members=%d)\n",
                       client_fd, team_id, room->fd_count);
                break;
            }
        }
        break;
    }

    pthread_mutex_unlock(&g_lock);
}

 
static void send_to_fd(int fd, const char *msg_json) {
    size_t len = strlen(msg_json);

    /* Send the JSON */
    if (SEND(fd, msg_json, len) < 0) return;

    
    SEND(fd, "\n", 1);
}

 
void broadcaster_send_all(const char *team_id, const char *msg_json) {
    pthread_mutex_lock(&g_lock);

    for (int i = 0; i < MAX_ROOMS; i++) {
        if (!g_rooms[i].used ||
            strncmp(g_rooms[i].team_id, team_id, UUID_STR_LEN) != 0)
            continue;

        Room *room = &g_rooms[i];
        for (int j = 0; j < room->fd_count; j++)
            send_to_fd(room->fds[j], msg_json);
        break;
    }

    pthread_mutex_unlock(&g_lock);
}


void broadcaster_send_except(const char *team_id, const char *msg_json,
                              int exclude_fd) {
    pthread_mutex_lock(&g_lock);

    for (int i = 0; i < MAX_ROOMS; i++) {
        if (!g_rooms[i].used ||
            strncmp(g_rooms[i].team_id, team_id, UUID_STR_LEN) != 0)
            continue;

        Room *room = &g_rooms[i];
        for (int j = 0; j < room->fd_count; j++) {
            if (room->fds[j] != exclude_fd)
                send_to_fd(room->fds[j], msg_json);
        }
        break;
    }

    pthread_mutex_unlock(&g_lock);
}


int broadcaster_member_count(const char *team_id) {
    pthread_mutex_lock(&g_lock);
    int count = 0;
    for (int i = 0; i < MAX_ROOMS; i++) {
        if (g_rooms[i].used &&
            strncmp(g_rooms[i].team_id, team_id, UUID_STR_LEN) == 0) {
            count = g_rooms[i].fd_count;
            break;
        }
    }
    pthread_mutex_unlock(&g_lock);
    return count;
}
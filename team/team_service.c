#include "team_service.h"
#include "./../state/app_state.h"
#include "../cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ResponsePacket *team_service_get_members(const char *payload) {
    if (!payload) return response_error(PKT_ERROR, "Empty team members payload");

    cJSON *json = cJSON_Parse(payload);
    if (!json)   return response_error(PKT_ERROR, "Invalid JSON in team members payload");

    cJSON *team_id_node = cJSON_GetObjectItemCaseSensitive(json, "teamId");
    if (!cJSON_IsString(team_id_node)) {
        cJSON_Delete(json);
        return response_error(PKT_ERROR, "Missing teamId");
    }

    const char *team_id = team_id_node->valuestring;

    /* Look up team */
    Team *team = app_state_get_team(team_id);
    if (!team) {
        char err[128];
        snprintf(err, sizeof(err), "Team not found: %s", team_id);
        cJSON_Delete(json);
        return response_error(PKT_ERROR, err);
    }

     
    cJSON *members_array = cJSON_CreateArray();
    for (int i = 0; i < team->member_count; i++) {
        User *u = app_state_get_user(team->member_ids[i]);
        if (!u) continue;

       
        cJSON *uj = cJSON_CreateObject();
        cJSON_AddStringToObject(uj, "id",       u->id);
        cJSON_AddStringToObject(uj, "username", u->username);
        cJSON_AddStringToObject(uj, "email",    u->email);
        cJSON_AddStringToObject(uj, "role",     role_to_str(u->role));
        if (u->team_id[0] != '\0')
            cJSON_AddStringToObject(uj, "teamId", u->team_id);
        cJSON_AddBoolToObject(uj, "online", app_state_is_online(u->id));

        cJSON_AddItemToArray(members_array, uj);
    }

    cJSON *resp_json = cJSON_CreateObject();
    cJSON_AddItemToObject(resp_json, "members", members_array);

    char *resp_str = cJSON_PrintUnformatted(resp_json);
    cJSON_Delete(resp_json);
    cJSON_Delete(json);

    printf("[TeamService] GET_TEAM_MEMBERS team=%s members=%d\n",
           team_id, team->member_count);

    ResponsePacket *resp = response_success(PKT_SUCCESS, "OK", resp_str, NULL);
    free(resp_str);
    return resp;
}
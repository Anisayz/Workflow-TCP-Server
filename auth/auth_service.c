#include "auth_service.h"
#include "../state/app_state.h"
#include "../state/state_saver.h"
#include "../utils/password_utils.h"
#include "../session/session_manager.h"
#include "../utils/password_utils.h"
#include "../cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int verify_password(const char *plain, const char *hashed) {
    return password_verify(plain, hashed);
}

static void hash_password(const char *plain, char *out, size_t out_len) {
    if (password_hash(plain, out, out_len) != 0)
        out[0] = '\0';   /* on failure leave empty — caller must check */
}

 

ResponsePacket *auth_service_login(const char *payload) {
    if (!payload) return response_error(PKT_ERROR, "Empty login payload");

    cJSON *json = cJSON_Parse(payload);
    if (!json)   return response_error(PKT_ERROR, "Invalid JSON in login payload");

    cJSON *email_node = cJSON_GetObjectItemCaseSensitive(json, "email");
    cJSON *pass_node  = cJSON_GetObjectItemCaseSensitive(json, "password");

    if (!cJSON_IsString(email_node) || !cJSON_IsString(pass_node)) {
        cJSON_Delete(json);
        return response_error(PKT_ERROR, "Missing email or password");
    }

    const char *email    = email_node->valuestring;
    const char *password = pass_node->valuestring;

    if (!email || strlen(email) < 3)    { cJSON_Delete(json); return response_error(PKT_ERROR, "Invalid email"); }
    if (!password || strlen(password) < 6) { cJSON_Delete(json); return response_error(PKT_ERROR, "Password too short"); }

    User *user = app_state_find_by_email(email);
    if (!user) { cJSON_Delete(json); return response_error(PKT_ERROR, "No account found for that email"); }

    if (!verify_password(password, user->hashed_password)) {
        
        int bcrypt_result = 0;
        if (password_is_bcrypt(user->hashed_password)) {
            bcrypt_result = password_verify_bcrypt(password, user->hashed_password);
            if (bcrypt_result == -1) {
              
                cJSON_Delete(json);
                return response_error(PKT_ERROR,
                    "Your account was created with the old server. "
                    "Please re-register to continue.");
            }
        }
        if (!bcrypt_result) {
            cJSON_Delete(json);
            return response_error(PKT_ERROR, "Incorrect password");
        }
       
        char new_hash[crypto_pwhash_STRBYTES];
        if (password_hash(password, new_hash, sizeof(new_hash)) == 0) {
            strncpy(user->hashed_password, new_hash, sizeof(user->hashed_password) - 1);
            printf("[AuthService] Migrated BCrypt hash to Argon2id for user %s\n",
                   user->email);
        }
    }

    char token[UUID_STR_LEN] = {0};
    if (app_state_create_session(user->id, token) != 0) {
        cJSON_Delete(json);
        return response_error(PKT_ERROR, "Could not create session");
    }
    app_state_set_online(user->id);

   
    cJSON *uj = cJSON_CreateObject();
    cJSON_AddStringToObject(uj, "id",       user->id);
    cJSON_AddStringToObject(uj, "username", user->username);
    cJSON_AddStringToObject(uj, "email",    user->email);
    cJSON_AddStringToObject(uj, "role",     role_to_str(user->role));
    if (user->team_id[0] != '\0')
        cJSON_AddStringToObject(uj, "teamId", user->team_id);

    char *user_str = cJSON_PrintUnformatted(uj);
    cJSON_Delete(uj);
    cJSON_Delete(json);

    printf("[AuthService] LOGIN success — email=%s\n", email);
    ResponsePacket *resp = response_success(PKT_SUCCESS, "Login successful", user_str, token);
    free(user_str);
    return resp;
}

 
ResponsePacket *auth_service_register(const char *payload) {
    if (!payload) return response_error(PKT_ERROR, "Empty register payload");

    cJSON *json = cJSON_Parse(payload);
    if (!json)   return response_error(PKT_ERROR, "Invalid JSON in register payload");

    cJSON *uname_node = cJSON_GetObjectItemCaseSensitive(json, "username");
    cJSON *email_node = cJSON_GetObjectItemCaseSensitive(json, "email");
    cJSON *pass_node  = cJSON_GetObjectItemCaseSensitive(json, "password");
    cJSON *role_node  = cJSON_GetObjectItemCaseSensitive(json, "role");

    if (!cJSON_IsString(uname_node) || !cJSON_IsString(email_node) ||
        !cJSON_IsString(pass_node)  || !cJSON_IsString(role_node)) {
        cJSON_Delete(json);
        return response_error(PKT_ERROR, "Missing required registration fields");
    }

    const char *username = uname_node->valuestring;
    const char *email    = email_node->valuestring;
    const char *password = pass_node->valuestring;
    const char *role_str = role_node->valuestring;

    if (strlen(username) < 3) { cJSON_Delete(json); return response_error(PKT_ERROR, "Username too short"); }
    if (strlen(password) < 6) { cJSON_Delete(json); return response_error(PKT_ERROR, "Password too short"); }
    if (strcmp(role_str, "LEADER") != 0 && strcmp(role_str, "MEMBER") != 0) {
        cJSON_Delete(json);
        return response_error(PKT_ERROR, "Invalid role — must be LEADER or MEMBER");
    }

    if (app_state_username_exists(username)) { cJSON_Delete(json); return response_error(PKT_ERROR, "Username already taken"); }
    if (app_state_email_exists(email))       { cJSON_Delete(json); return response_error(PKT_ERROR, "Email already registered"); }

    User u;
    memset(&u, 0, sizeof(u));
    generate_uuid(u.id);
    strncpy(u.username, username, sizeof(u.username) - 1);
    strncpy(u.email,    email,    sizeof(u.email)    - 1);
    u.role = role_from_str(role_str);
    hash_password(password, u.hashed_password, sizeof(u.hashed_password));
    if (u.hashed_password[0] == '\0') {
        cJSON_Delete(json);
        return response_error(PKT_ERROR, "Failed to hash password");
    }

    app_state_put_user(&u);
    state_saver_save_users();    

    printf("[AuthService] REGISTER success — username=%s role=%s\n", username, role_str);
    cJSON_Delete(json);
    return response_success(PKT_SUCCESS, "Registration successful", NULL, NULL);
}

 
ResponsePacket *auth_service_logout(const char *payload) {
    if (!payload) return response_error(PKT_ERROR, "Empty logout payload");

    cJSON *json = cJSON_Parse(payload);
    if (!json)   return response_error(PKT_ERROR, "Invalid JSON in logout payload");

    cJSON *token_node = cJSON_GetObjectItemCaseSensitive(json, "sessionToken");
    if (!cJSON_IsString(token_node)) {
        cJSON_Delete(json);
        return response_error(PKT_ERROR, "Missing sessionToken");
    }

    app_state_invalidate_session(token_node->valuestring);
    printf("[AuthService] LOGOUT — token=%s\n", token_node->valuestring);
    cJSON_Delete(json);
    return response_success(PKT_SUCCESS, "Logged out", NULL, NULL);
}
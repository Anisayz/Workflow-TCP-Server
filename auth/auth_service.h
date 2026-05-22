#ifndef AUTH_SERVICE_H
#define AUTH_SERVICE_H

#include "./../session/session_manager.h"

ResponsePacket *auth_service_login   (const char *payload);
ResponsePacket *auth_service_register(const char *payload);
ResponsePacket *auth_service_logout  (const char *payload);

#endif  
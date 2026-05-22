#ifndef TEAM_SERVICE_H
#define TEAM_SERVICE_H

#include "./../session/session_manager.h"

ResponsePacket *team_service_get_members(const char *payload);

#endif  
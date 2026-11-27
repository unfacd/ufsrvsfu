/**
 * @file protocol_rest_routes.c
 * @brief REST route registration.
 *
 * Copyright (C) 2015-2026  unfacd works
 *
 * This file is part of ufsrvsfu source code.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include "protocol_rest_routes.h"

#include "api_endpoint_v1.h"

bool
RestProtocolAddRoutes(ProtocolHttp *http)
{
  return HttpProtocolAddRoute(http, "^v1/sfu/transport/*", SFU_TRANSPORT) &&
         HttpProtocolAddRoute(http, "v1/sfu/signalling/grant", CONFERENCE_GRANT) &&
         HttpProtocolAddRoute(http, "^v1/sfu/signaling/conferences/[A-Za-z0-9_-]{1,128}/sessions$",
                              CONFERENCE_OPEN_SESSION) &&
         HttpProtocolAddRoute(http, "^v1/sfu/signaling/conferences/[A-Za-z0-9_-]{1,128}/publications$",
                              CONFERENCE_PUBLICATIONS) &&
         HttpProtocolAddRoute(http, "^v1/sfu/signaling/sessions/[0-9a-f]{32}/offers$",
                              CONFERENCE_SESSION_OFFER) &&
         HttpProtocolAddRoute(http, "^v1/sfu/signaling/sessions/[0-9a-f]{32}$",
                              CONFERENCE_CLOSE_SESSION) &&
         HttpProtocolAddRoute(http, "v1/sfu/peer", SFU_PEER_CREATE) &&
         HttpProtocolAddRoute(http, "v1/sfu/ice-restart", SFU_ICE_RESTART) &&
         HttpProtocolAddRoute(http, "v1/sfu/peer-config", SFU_PEER_CONFIG) &&
         HttpProtocolAddRoute(http, "v1/sfu/room", SFU_ROOM_CREATE) &&
         HttpProtocolAddRoute(http, "v1/sfu/join", SFU_JOIN_CREATE) &&
         HttpProtocolAddRoute(http, "v1/sfu/track", SFU_TRACK_CREATE) &&
         HttpProtocolAddRoute(http, "v1/sfu/subscribe", SFU_SUBSCRIBE_CREATE) &&
         HttpProtocolAddRoute(http, "v1/sfu/peer-status", SFU_PEER_STATUS) &&
         HttpProtocolAddRoute(http, "v1/sfu/peer-release", SFU_PEER_RELEASE) &&
         HttpProtocolAddRoute(http, "v1/sfu/leave", SFU_LEAVE);
}

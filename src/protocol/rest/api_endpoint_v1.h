/**
 * @file api_endpoint_v1.h
 * @brief The naming convention every v1 REST endpoint in this host follows.
 *
 * The api repository names its handlers API_ENDPOINT_V1(NAME); the SFU's are
 * REST_ENDPOINT_V1(NAME), declared here once so a route table cannot register a
 * handler with a signature it does not have. Parameter names are fixed by the
 * macro, which is the point: a definition is one line and cannot drift.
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

#ifndef UFSRVSFU_API_ENDPOINT_V1_H
#define UFSRVSFU_API_ENDPOINT_V1_H

#include <ufsrvcorelib/ufsrv_core/http/h_handler.h>

#define REST_ENDPOINT_V1(x)                                                                    \
  onion_connection_status x(InstanceHolderForSession *holder, void *priv, onion_request *request, \
                            onion_response *response)

REST_ENDPOINT_V1(CONFERENCE_PEEK);
REST_ENDPOINT_V1(CONFERENCE_GRANT);
REST_ENDPOINT_V1(CONFERENCE_OPEN_SESSION);
REST_ENDPOINT_V1(CONFERENCE_PUBLICATIONS);
REST_ENDPOINT_V1(CONFERENCE_SESSION_OFFER);
REST_ENDPOINT_V1(CONFERENCE_CLOSE_SESSION);
REST_ENDPOINT_V1(SFU_TRANSPORT);
REST_ENDPOINT_V1(SFU_PEER_CREATE);
REST_ENDPOINT_V1(SFU_ICE_RESTART);
REST_ENDPOINT_V1(SFU_PEER_CONFIG);
REST_ENDPOINT_V1(SFU_ROOM_CREATE);
REST_ENDPOINT_V1(SFU_JOIN_CREATE);
REST_ENDPOINT_V1(SFU_TRACK_CREATE);
REST_ENDPOINT_V1(SFU_SUBSCRIBE_CREATE);
REST_ENDPOINT_V1(SFU_LEAVE);
REST_ENDPOINT_V1(SFU_PEER_STATUS);
REST_ENDPOINT_V1(SFU_PEER_RELEASE);

#endif /* UFSRVSFU_API_ENDPOINT_V1_H */

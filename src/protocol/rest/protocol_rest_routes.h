/**
 * @file protocol_rest_routes.h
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

#ifndef UFSRVSFU_PROTOCOL_REST_ROUTES_H
#define UFSRVSFU_PROTOCOL_REST_ROUTES_H

#include <stdbool.h>

#include <ufsrvcorelib/ufsrv_core/http/utils_protocol_http.h>

bool RestProtocolAddRoutes(ProtocolHttp *http);

#endif

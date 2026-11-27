/**
 * @file protocol_rest.h
 * @brief REST protocol lifecycle. Init builds the route table and the per-worker sessions.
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

#ifndef UFSRVSFU_PROTOCOL_REST_H
#define UFSRVSFU_PROTOCOL_REST_H

#include <ufsrv_core/protocol/protocol_type.h>
#include <ufsrvcorelib/ufsrv_core/sfu_server/signalling/sfu_signaling_sessions.h>
#include <ufsrv_core/session/ufsrv_session_type.h>

struct SocketMessage;

SfuSignalingSessions *ConferenceSignalingSessionsCreate(void);
SfuSignalingSessions *RestProtocolSignalingSessions(InstanceHolderForSession *holder);

UFSRVResult *RestProtocolInit(const Protocol *protocol);
void RestProtocolStop(const Protocol *protocol);
UFSRVResult *RestProtocolMsgCallback(InstanceHolderForSession *holder, struct SocketMessage *message, unsigned flags, size_t extra);

#endif

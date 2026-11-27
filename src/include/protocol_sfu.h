/**
 * @file protocol_sfu.h
 * @brief SFU protocol lifecycle callbacks and process entry points.
 *
 * SfuProtocolInit() is registered as the protocol's init callback, so it runs
 * inside InitProtocolsForUfsrv() and is where the protocol activates: the
 * shard contexts are onboarded from the protocol's listener and launched.
 * SfuProtocolServer() exposes the handle the app-seam console routes to;
 * SfuProtocolStop() unwinds the server and its set.
 */

#ifndef UFSRVSFU_PROTOCOL_SFU_H
#define UFSRVSFU_PROTOCOL_SFU_H

#include <ufsrv_core/protocol/protocol_type.h>
#include <ufsrv_core/sfu_server/sfu_server.h>


UFSRVResult *SfuProtocolInit(const Protocol *protocol);
SfuServer *SfuProtocolServer(const Protocol *protocol);
void SfuProtocolStop(const Protocol *protocol);

#endif

/**
 * @file protocol_sfu.c
 * @brief SFU protocol lifecycle: prepare the shard set, launch it, tear it down.
 *
 * @copyright Copyright (C) 2015-2026  unfacd works
 *
 * This file is part of ufsrvsfu source code.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include <stdlib.h>
#include <syslog.h>

#include <ufsrvcorelib/ufsrv_core/ufsrv_utils.h>

#include "protocol_sfu.h"

#include "ufsrv_core/ufsrv_config/generated/ufsrv_config_accessor_decls_generated.h"

/**
 * The protocol owns exactly one declared listener: its shards bind a UDP port range from that endpoint, so a second declaration is a configuration error.
 */
static const UfsrvListenerDescriptor *
sProvideUfsrvConfigDefinedListener(const Protocol *protocol)
{
  CollectionDescriptor listeners = UfsrvConfigListeners();
  const UfsrvListenerDescriptor *match = NULL;
  size_t owned = 0;

  for (size_t i = 0; i < listeners.collection_sz; i++) {
    const UfsrvListenerDescriptor *listener = (const UfsrvListenerDescriptor *)listeners.collection[i];
    if (!listener || listener->protocol != protocol) continue;
    if (!match) match = listener;
    owned++;
  }

  if (owned != 1) {
    syslog(LOG_ERR, "%s: protocol '%s' needs exactly one declared listener, configured: %zu", __func__,
           protocol->protocol_name, owned);
    return NULL;
  }

  return match;
}

/** Runtime owned by this protocol's registry slot. */
typedef struct {
  SfuServer *server;
} SfuProtocolData;

static SfuProtocolData *
sProtocolData(const Protocol *protocol)
{
  return (SfuProtocolData *)protocol->protocol_data;
}

static bool
sResolveEventEgressSpec(SfuEventEgressSpec *events)
{
  if (!UfsrvConfigSfuEventsIsEnabled()) return true;

  const bool unix_socket = UfsrvConfigSfuEventsUnixSocketIsEnabled();
  const bool tcp_stream = UfsrvConfigSfuEventsTcpStreamIsEnabled();
  const bool webhook = UfsrvConfigSfuEventsHttpWebhookIsEnabled();
  const unsigned enabled_transports = unix_socket + tcp_stream + webhook;
  if (enabled_transports == 0) return true;
  if (enabled_transports > 1) {
    syslog(LOG_ERR, "%s: ufsrvsfu.events allows at most one enabled transport", __func__);
    return false;
  }

  *events = (SfuEventEgressSpec){
    .queue_capacity = UfsrvConfigSfuEventsQueueSpecsQueueCapacity(),
    .connect_timeout_ms = UfsrvConfigSfuEventsQueueSpecsConnectTimeoutMs(),
    .write_timeout_ms = UfsrvConfigSfuEventsQueueSpecsWriteTimeoutMs(),
    .reconnect_backoff_ms = UfsrvConfigSfuEventsQueueSpecsReconnectBackoffMs(),
    .emit_peer_connected = UfsrvConfigSfuEventsEventTriggersEmitPeerConnected(),
    .emit_peer_disconnected = UfsrvConfigSfuEventsEventTriggersEmitPeerDisconnected(),
    .emit_dominant_speaker = UfsrvConfigSfuEventsEventTriggersEmitDominantSpeaker(),
    .emit_publication_added = UfsrvConfigSfuEventsEventTriggersEmitPublicationAdded(),
    .emit_publication_removed = UfsrvConfigSfuEventsEventTriggersEmitPublicationRemoved(),
    .emit_ice_restart_succeeded = UfsrvConfigSfuEventsEventTriggersEmitIceRestartSucceeded(),
    .emit_ice_restart_failed = UfsrvConfigSfuEventsEventTriggersEmitIceRestartFailed(),
    .emit_room_idle = UfsrvConfigSfuEventsEventTriggersEmitRoomIdle(),
    .emit_event_delivery_gap = UfsrvConfigSfuEventsEventTriggersEmitEventDeliveryGap(),
    .ice_consent_timeout_ms = UfsrvConfigSfuEventsEventTriggersIceConsentTimeoutMs(),
    .dominant_speaker_hold_ms = UfsrvConfigSfuEventsEventTriggersDominantSpeakerHoldMs(),
    .dominant_speaker_min_interval_ms = UfsrvConfigSfuEventsEventTriggersDominantSpeakerMinIntervalMs(),
    .dominant_speaker_silence_dbov = UfsrvConfigSfuEventsEventTriggersDominantSpeakerSilenceDbov(),
  };

  if (unix_socket) {
    events->mode = SFU_EVENT_EGRESS_UNIX_SOCKET;
    events->unix_socket_path = UfsrvConfigSfuEventsUnixSocketSocketPath();
  } else if (tcp_stream) {
    events->mode = SFU_EVENT_EGRESS_TCP_STREAM;
  } else {
    events->mode = SFU_EVENT_EGRESS_HTTP_WEBHOOK;
    events->webhook_endpoint = UfsrvConfigSfuEventsHttpWebhookEndpoint();
    events->webhook_auth_token = UfsrvConfigSfuEventsHttpWebhookAuthToken();
    events->webhook_batch_max_events = UfsrvConfigSfuEventsHttpWebhookBatchMaxEvents();
    events->webhook_batch_linger_ms = UfsrvConfigSfuEventsHttpWebhookBatchLingerMs();
    events->webhook_timeout_ms = UfsrvConfigSfuEventsHttpWebhookHttpTimeoutMs();
    events->webhook_max_retries = UfsrvConfigSfuEventsHttpWebhookMaxRetries();
  }

  return true;
}

/**
 * A call back injected via Ufsrv protocol instrumentation.
 * @param protocol Application own protocol data
 */
UFSRVResult *
SfuProtocolInit(const Protocol *protocol)
{
  if (sProtocolData(protocol)) return _ufsrv_result_generic_success;

  const UfsrvListenerDescriptor *listener = sProvideUfsrvConfigDefinedListener(protocol);
  if (!listener) return _ufsrv_result_generic_error;

  /* The listener port is the bind contract; --base-port, when given, overrides it for the router range. */
  unsigned base_port = (unsigned)UfsrvConfigSfuBasePort();
  if (!base_port) base_port = listener->port;

  if (!listener->bind_address || !base_port) {
    syslog(LOG_ERR, "%s: listener '%s' has no bind contract", __func__, listener->name ? listener->name : "");
    return _ufsrv_result_generic_error;
  }

  size_t routers = UfsrvConfigSfuRouterCount();
  if (!routers || routers > (size_t)(65535 - base_port) + 1) {
    syslog(LOG_ERR, "%s: router_count and listener port do not fit in the UDP port range", __func__);
    return _ufsrv_result_generic_error;
  }

  //bootstrap server specs from config file context
  SfuServerSpec spec = {
    .router_count = routers,
    .bind_host = listener->bind_address,
    .base_port = base_port,
    .recv_batch = (unsigned)UfsrvConfigSfuIoRecvBatch(),
    .send_batch = (unsigned)UfsrvConfigSfuIoSendBatch(),
    .rcvbuf_bytes = (unsigned)UfsrvConfigSfuIoRcvbufBytes(),
    .sndbuf_bytes = (unsigned)UfsrvConfigSfuIoSndbufBytes(),
    .reuseport = UfsrvConfigSfuIoReuseport(),
    .path_mtu_discover = UfsrvConfigSfuIoPathMtuDiscover(),
    .busy_poll_us = (unsigned)UfsrvConfigSfuIoBusyPollUs(),
    .max_shards = UfsrvConfigSfuShardMax(),
    .poll_ms = (unsigned)UfsrvConfigSfuShardPollMs(),
    .command_pool = (unsigned)UfsrvConfigSfuShardCommandPool(),
    .slab_packets = (unsigned)UfsrvConfigSfuSlabPackets(),
    .peer_capacity = (unsigned)UfsrvConfigSfuPeersCapacity(),
    .rooms_max = (unsigned)UfsrvConfigSfuRoomsMax(),
    .rtcp_interval_seconds = (unsigned)UfsrvConfigSfuRtcpIntervalSeconds(),
    .rtcp_pli_min_interval_ms = (unsigned)UfsrvConfigSfuRtcpPliMinIntervalMs(),
    .nack_retransmit_per_second = (unsigned)UfsrvConfigSfuNackRetransmitPerSecond(),
    .queue_depth = (unsigned)UfsrvConfigSfuQueuesDepth(),
    .peers_idle_timeout_seconds = (unsigned)UfsrvConfigSfuPeersIdleTimeoutSeconds(),
    .ice_consent_timeout_seconds = (unsigned)UfsrvConfigSfuIceConsentTimeoutSeconds(),
  };

  if (!sResolveEventEgressSpec(&spec.events)) return _ufsrv_result_generic_error;

  SfuProtocolData *data = calloc(1, sizeof(*data));
  if (!data) {
    syslog(LOG_ERR, "%s: could not allocate protocol data", __func__);
    return _ufsrv_result_generic_error;
  }

  SfuShardSet *shards = SfuShardOnboard(&spec);
  if (!shards) {
    syslog(LOG_ERR, "%s: COULD NOT onboard %zu shard(s) on %s:%u", __func__, spec.router_count, spec.bind_host, spec.base_port);
    free(data);
    return _ufsrv_result_generic_error;
  }

  /* The server takes the set: from here on it owns both the threads and the set. */
  data->server = SfuServerStart(shards);
  if (!data->server) {
    syslog(LOG_ERR, "%s: COULD NOT start %zu shard(s) on %s:%u", __func__, spec.router_count, spec.bind_host,
           spec.base_port);
    free(data);
    return _ufsrv_result_generic_error;
  }

  _ASSIGN_PROTOCOL_TYPE_DATA((Protocol *)protocol, data);
  syslog(LOG_INFO, "%s: protocol:'%s', shards:'%zu', base_port:'%u'", __func__, protocol->protocol_name,
         spec.router_count, spec.base_port);
  return _ufsrv_result_generic_success;
}

SfuServer *
SfuProtocolServer(const Protocol *protocol)
{
  SfuProtocolData *data = sProtocolData(protocol);
  return data ? data->server : NULL;
}

void
SfuProtocolStop(const Protocol *protocol)
{
  SfuProtocolData *data = sProtocolData(protocol);
  if (!data) return;

  SfuServerStop(data->server);
  _ASSIGN_PROTOCOL_TYPE_DATA((Protocol *)protocol, NULL);
  free(data);
}

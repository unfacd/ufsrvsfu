/**
 * @file data_config_symbols_adjunct_priv.h
 * @brief Leaf (ufsrvsfu scope) symbol table for this host.
 */

#ifndef UFSRVSFU_DATA_CONFIG_SYMBOLS_ADJUNCT_PRIV_H
#define UFSRVSFU_DATA_CONFIG_SYMBOLS_ADJUNCT_PRIV_H

#include "ufsrv_core/configfile_processor/configfile_processor_symbol_table_type.h"
#include "ufsrv_core/configfile_processor/ufsrv_config_literals_defs.h"
#include "ufsrv_core/ufsrv_config/generated/ufsrv_config_field_enums_generated.h"

static ConfFileSymbolTableEntry g_app_config_symbols[] = {
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_IS_ENABLED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "SFU routers enabled"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_ROUTER_COUNT,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "router count"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_BASE_PORT,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "router base UDP port"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_SFU_SIGNALLING_IS_ENABLED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "enable conference-grant signalling"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_SFU_SIGNALLING_JWT_GRANT_KEY,
    .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "grant-signing Ed25519 PEM (enc:v1 envelope, decrypted once on first use)"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_SFU_SIGNALLING_GRANT_ISSUER,
    .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "JWT iss expected on conference grants"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_SFU_SIGNALLING_GRANT_AUDIENCE,
    .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "JWT aud expected on conference grants"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_SFU_SIGNALLING_GRANT_ORIGIN_URL,
    .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "HTTPS origin the client uses for SFU signalling"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_IO_RECV_BATCH,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "datagrams per recvmmsg"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_IO_SEND_BATCH,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "messages per sendmmsg"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_IO_RCVBUF_BYTES,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "socket receive buffer request"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_IO_SNDBUF_BYTES,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "socket send buffer request"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_IO_REUSEPORT,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "SO_REUSEPORT on shard sockets"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_IO_PATH_MTU_DISCOVER,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "set the DF bit on shard sockets"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_IO_BUSY_POLL_US,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "SO_BUSY_POLL microseconds"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_SHARD_MAX,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "hard ceiling on shard count"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_SHARD_POLL_MS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "shard idle wake granularity"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_SHARD_COMMAND_POOL,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "signaller commands in flight per shard"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_SLAB_PACKETS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "packets per shard slab"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_PEERS_CAPACITY,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "peer table entries per shard"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_ROOMS_MAX,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "concurrent rooms per shard"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_RTCP_INTERVAL_SECONDS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "receiver report cadence toward publishers"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_RTCP_PLI_MIN_INTERVAL_MS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "per-publisher PLI throttle window"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_NACK_RETRANSMIT_PER_SECOND,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "per-subscription NACK retransmit budget"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_QUEUES_DEPTH,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "cross-shard queue depth"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_PEERS_IDLE_TIMEOUT_SECONDS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "idle seconds before a peer is expired"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_ICE_CONSENT_TIMEOUT_SECONDS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "ICE consent freshness window in seconds"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_IS_ENABLED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "is enabled"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_HTTP_WEBHOOK_IS_ENABLED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "enable event publishing over http webhook"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_HTTP_WEBHOOK_ENDPOINT,
    .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "http webhook endpoint"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_HTTP_WEBHOOK_AUTH_TOKEN,
    .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "http webhook auth token"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_HTTP_WEBHOOK_BATCH_MAX_EVENTS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "http webhook batch max events"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_HTTP_WEBHOOK_BATCH_LINGER_MS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "http webhook batch linger ms"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_HTTP_WEBHOOK_HTTP_TIMEOUT_MS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "http webhook http timeout ms"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_HTTP_WEBHOOK_MAX_RETRIES,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "http webhook max retries"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_UNIX_SOCKET_IS_ENABLED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "enable event publishing over unix socket"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_UNIX_SOCKET_SOCKET_PATH,
    .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "event receiver Unix socket path"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_TCP_STREAM_IS_ENABLED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "enable event publishing over tcp stream"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_EVENT_TRIGGERS_EMIT_PEER_CONNECTED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "event triggers emit peer connected"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_EVENT_TRIGGERS_EMIT_PEER_DISCONNECTED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "event triggers emit peer disconnected"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_EVENT_TRIGGERS_EMIT_DOMINANT_SPEAKER,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "event triggers emit dominant speaker"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_EVENT_TRIGGERS_EMIT_PUBLICATION_ADDED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "emit publication added events"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_EVENT_TRIGGERS_EMIT_PUBLICATION_REMOVED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "emit publication removed events"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_EVENT_TRIGGERS_EMIT_ICE_RESTART_SUCCEEDED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "emit ice restart succeeded events"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_EVENT_TRIGGERS_EMIT_ICE_RESTART_FAILED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "emit ice restart failed events"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_EVENT_TRIGGERS_EMIT_ROOM_IDLE,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "emit room idle events"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_EVENT_TRIGGERS_EMIT_EVENT_DELIVERY_GAP,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "emit event delivery gap events"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_EVENT_TRIGGERS_ICE_CONSENT_TIMEOUT_MS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "event triggers ice consent timeout ms"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_EVENT_TRIGGERS_DOMINANT_SPEAKER_HOLD_MS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "event triggers dominant speaker hold ms"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_EVENT_TRIGGERS_DOMINANT_SPEAKER_MIN_INTERVAL_MS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "event triggers dominant speaker min interval ms"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_EVENT_TRIGGERS_DOMINANT_SPEAKER_SILENCE_DBOV,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "event triggers dominant speaker silence dbov"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_QUEUE_SPECS_QUEUE_CAPACITY,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "queue specs queue capacity"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_QUEUE_SPECS_CONNECT_TIMEOUT_MS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "queue specs connect timeout ms"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_QUEUE_SPECS_WRITE_TIMEOUT_MS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "queue specs write timeout ms"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_EVENTS_QUEUE_SPECS_RECONNECT_BACKOFF_MS,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "queue specs reconnect backoff ms"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_REST_SERVER_IS_ENABLED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "REST listener enabled"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_REST_SERVER_WORKERS_POOL,
    .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "REST server worker pool size"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_REST_SERVER_TLS_IS_ENABLED,
    .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "enable TLS on the REST listener"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_REST_SERVER_TLS_CERTIFICATE_FILE,
    .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "REST TLS certificate chain PEM file"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_REST_SERVER_TLS_PRIVATE_KEY,
    .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "REST TLS private-key PEM (enc:v1 envelope)"
  },
  { .scope = NULL, .key = NULL, .type = UFSRV_CONFIG_VALUE_TYPE_UNSPECIFIED,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = NULL }
};

#endif /* UFSRVSFU_DATA_CONFIG_SYMBOLS_ADJUNCT_PRIV_H */

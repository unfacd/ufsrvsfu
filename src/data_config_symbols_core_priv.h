/**
 * @file data_config_symbols_core_priv.h
 * @brief Core symbol table for this host — every ufsrvcorelib key the host
 *        links, plus this server's own ufsrvsfu keys.
 *
 * Copied from ufsrvapi's table and trimmed to the catalogue union this host
 * actually composes (ufsrvcorelib + ufsrvsfu); keys owned by other libraries
 * are omitted because their field indices do not exist in this store.
 *
 * IMPORTANT: keep this aligned with
 *   - ufsrv_config_literals_defs.h literals,
 *   - the composed key map (UFSRV_CONFIG_KEY_MAP_COUNT entries),
 *   - the ufsrv/ufsrvsfu Lua scopes.
 */

#ifndef UFSRVSFU_DATA_CONFIG_SYMBOLS_CORE_PRIV_H
#define UFSRVSFU_DATA_CONFIG_SYMBOLS_CORE_PRIV_H

#include "ufsrv_core/configfile_processor/configfile_processor_symbol_table_type.h"
#include "ufsrv_core/configfile_processor/ufsrv_config_literals_defs.h"
#include "ufsrv_core/ufsrv_config/generated/ufsrv_config_field_enums_generated.h"

static ConfFileSymbolTableEntry g_ufsrv_config_symbols[] = {

  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_SERVER_INSTANCE_ID, .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "server instance id (CLI -i)"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_SERVER_RUN_MODE, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "run mode: normal|shadow"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_SERVER_CPU_AFFINITY, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "CPU affinity policy"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_UFSRV_GEOGROUP, .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "geographic routing group"
  },
  {
    .scope = "ufsrv", .key = CONF_FILE_LITERAL_LISTENERS, .type = UFSRV_CONFIG_VALUE_COLLECTION, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "configured listeners"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_COMMAND_CONSOLE_PORT, .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "TCP port for command console"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_COMMAND_CONSOLE_BIND_ADDRESS, .type = UFSRV_CONFIG_VALUE_STR,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description                = "console bind address"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_SESSION_WORKERS_THREAD_POOL, .type = UFSRV_CONFIG_VALUE_INT,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description               = "session worker count"
  },
  {
    .scope = "ufsrv", .key = CONF_FILE_LITERAL_UFSRV_WORKERS_THREAD_POOL, .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "ufsrv worker count"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_LISTENER_WORKERS_THREAD_POOL, .type = UFSRV_CONFIG_VALUE_INT,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description                = "listener worker count"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_SSL_COMMAND_CONSOLE_IS_ENABLED, .type = UFSRV_CONFIG_VALUE_BOOL,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "SSL Command Console is enabled"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_SSL_COMMAND_CONSOLE_CERTIFICATE_FILE, .type = UFSRV_CONFIG_VALUE_STR,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "SSL Command Console cert file"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_SSL_COMMAND_CONSOLE_KEY_FILE, .type = UFSRV_CONFIG_VALUE_STR,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description                = "SSL Command Console key file"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_SSL_COMMAND_CONSOLE_ALLOW_LIST_GOD, .type = UFSRV_CONFIG_VALUE_ARRAY,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "SSL fingerprints for super admin access"
  },
  {
    .scope = "ufsrv", .key = CONF_FILE_LITERAL_SSL_COMMAND_CONSOLE_ALLOW_LIST_BROWSER, .type = UFSRV_CONFIG_VALUE_ARRAY,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "SSL fingerprints for read access"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_SSL_COMMAND_CONSOLE_DENY_LIST, .type = UFSRV_CONFIG_VALUE_ARRAY,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "SSL fingerprints for deined access"
  },
  {
    .scope = "ufsrv", .key = CONF_FILE_LITERAL_SSL_COMMAND_CONSOLE_CLIENT_IS_ENABLED, .type = UFSRV_CONFIG_VALUE_BOOL,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "SSL Command Console client is enabled"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_SSL_COMMAND_CONSOLE_IS_CLIENT_CERTIFICATE_REQUIRED,
    .type        = UFSRV_CONFIG_VALUE_BOOL, .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT,
    .description = "SSL Command Console client certificate required"
  },
  {
    .scope       = "ufsrv", .key                  = CONF_FILE_LITERAL_SSL_COMMAND_CONSOLE_CLIENT_CERTIFICATE_FILE,
    .type        = UFSRV_CONFIG_VALUE_STR, .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT,
    .description = "SSL cert Command Console client  cert file"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_SSL_COMMAND_CONSOLE_CLIENT_KEY_FILE, .type = UFSRV_CONFIG_VALUE_STR,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "SSL key  Command Console client key file"
  },
  {
    .scope = "ufsrv", .key = CONF_FILE_LITERAL_STATS_BACKEND_ADDRESS, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "StatsD server address"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_STATS_BACKEND_PORT, .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "StatsD server port"
  },
  {
    .scope = "ufsrv", .key = CONF_FILE_LITERAL_USER_TIMEOUTS_UNAUTHENTICATED_TIMEOUT, .type = UFSRV_CONFIG_VALUE_INT,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "unauthenticated timeout (s)"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_USER_TIMEOUTS_CONNECTED_TIMEOUT, .type = UFSRV_CONFIG_VALUE_INT,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description                   = "connected timeout (s)"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_USER_TIMEOUTS_SUSPENDED_TIMEOUT, .type = UFSRV_CONFIG_VALUE_INT,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description                   = "suspended timeout (s)"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_BUFFER_SIZES_INCOMING_BUFFER_SIZE, .type = UFSRV_CONFIG_VALUE_INT,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "incoming I/O buffer (bytes)"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_BUFFER_SIZES_INCOMING_BUFFER_MAXSIZE, .type = UFSRV_CONFIG_VALUE_INT,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "max incoming I/O buffer (bytes)"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_BUFFER_SIZES_OUTGOING_BUFFER_SIZE, .type = UFSRV_CONFIG_VALUE_INT,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "outgoing I/O buffer (bytes)"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_BUFFER_SIZES_HOLDING_BUFFER_SIZE, .type = UFSRV_CONFIG_VALUE_INT,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description                    = "holding buffer (bytes)"
  },
  {
    .scope = "ufsrv", .key = CONF_FILE_LITERAL_MEMORY_SPECS_SESSIONS_PER_ALLOC_GROUP, .type = UFSRV_CONFIG_VALUE_INT,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "sessions per allocation group"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_MEMORY_SPECS_ALLOCATION_GROUPS, .type = UFSRV_CONFIG_VALUE_INT,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description                  = "max allocation groups"
  },
  {
    .scope = "ufsrv", .key     = CONF_FILE_LITERAL_MEMORY_SPECS_ALLOCATION_THRESHOLD, .type = UFSRV_CONFIG_VALUE_STR,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "allocation threshold trigger (% string)"
  },
  {
    .scope = "ufsrv", .key = CONF_FILE_LITERAL_SYS_RUNTIME_RUN_AS_USER, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "user to drop privileges to"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_SYS_RUNTIME_CHROOT, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "chroot path"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_FILELOADER_ENABLED, .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "enable concurrent file loader"
  },
  {
    .scope = "ufsrv", .key = CONF_FILE_LITERAL_FILELOADER_REGISTRY_SIZE, .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "max files tracked (1..1048576)"
  },
  {
    .scope = "ufsrv", .key = CONF_FILE_LITERAL_FILELOADER_REGISTRY_HOT_LOADED_SIZE, .type = UFSRV_CONFIG_VALUE_INT,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT,
    .description = "max files mmap'd simultaneously (1..registry_size)"
  },
  {
    .scope = "ufsrv", .key = CONF_FILE_LITERAL_FILELOADER_BLACK_LISTED_FILES_REGISTRY, .type = UFSRV_CONFIG_VALUE_ARRAY,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "paths never to serve"
  },
  {
    .scope = "ufsrv", .key = CONF_FILE_LITERAL_FILELOADER_FILES_REGISTRY, .type = UFSRV_CONFIG_VALUE_ARRAY,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "paths to preload into the loader registry"
  },
{
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_LOGGER_DRIVER, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "logger driver: syslog|stderr|stdout|file"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_LOGGER_FORMAT, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "log pattern (zlog format)"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_LOGGER_PREFIX, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "category carried by log records"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_OAUTH_ACCESS_TOKEN_FORMAT, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "access-token representation: opaque|jwt"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_OAUTH_JWT_ISSUER, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "iss claim carried by minted JWTs"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_OAUTH_JWT_SIGNING_KEY, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "PEM private key used to sign access JWTs"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_OAUTH_JWT_ACTIVE_KID, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "kid written into minted JWT headers"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_RATELIMIT_IS_ENABLED, .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "enable request rate limiting"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_RATELIMIT_IS_BYPASS_PRIVATE_IP, .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "exempt private-range peers from rate limiting"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_EMAIL_API_KEY, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "provider API key (enc:v1 envelope, decrypted at use)"
  },
  {
    .scope       = "ufsrv", .key = CONF_FILE_LITERAL_EMAIL_API_URL, .type = UFSRV_CONFIG_VALUE_STR, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "provider API endpoint URL"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_IS_ENABLED, .type = UFSRV_CONFIG_VALUE_BOOL, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "SFU routers enabled"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_ROUTER_COUNT, .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "router count (one UDP port per router)"
  },
  {
    .scope = "ufsrvsfu", .key = CONF_FILE_LITERAL_UFSRVSFU_BASE_PORT, .type = UFSRV_CONFIG_VALUE_INT, .value = {0},
    .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = "first router UDP port"
  },
  { .scope = NULL, .key = NULL, .type = UFSRV_CONFIG_VALUE_TYPE_UNSPECIFIED,
    .value = {0}, .field_index = UFSRV_CONFIG_FIELD_COUNT, .description = NULL }
};

#endif /* UFSRVSFU_DATA_CONFIG_SYMBOLS_CORE_PRIV_H */

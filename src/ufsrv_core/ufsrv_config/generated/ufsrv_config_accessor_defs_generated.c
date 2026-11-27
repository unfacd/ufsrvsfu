/* JOINED BY ufsrv_config compose from:
 *   /home/devops/repos/1.ufsrv/ufsrvsfu/dev/scripts/ufsrv_config_generator/ufsrvcorelib/generated/ufsrv_config_accessor_defs_generated.c
 *   /home/devops/repos/1.ufsrv/ufsrvsfu/dev/scripts/ufsrv_config_generator/ufsrvsfu/generated/ufsrv_config_accessor_defs_generated.c
 */
/*
 * ufsrv_config_getters_setters_generated.c — GENERATED, DO NOT EDIT
 *
 * Version:    67
 * Generated:  Fri Nov 27 09:26:25 2026
 * Generator:  aa42f0acec8015b8cfd0669182be202dd836212c
 * Catalogue:  d4bb12e727d8ec36dff666a85d4d064353052fb3
 *   Config fields:   50
 *   Runtime fields:  31
 */

#include <stdlib.h>  /* malloc, free */
#include <string.h>  /* memcpy, strncpy */
#include <ufsrvcorelib/ufsrv_core/ufsrv_config/ufsrv_config.h>
#include "ufsrv_core/ufsrv_config/generated/ufsrv_config_field_enums_generated.h"
#include "ufsrv_core/ufsrv_config/generated/ufsrv_config_accessor_decls_generated.h"
#include "ufsrv_config_generic_callbacks_priv.h"
#include "ufsrv_config_stubs_as_string_priv.h"
#include <netinet/in.h>
#include <lua.h>
#include <ufsrvcorelib/ufsrv_core/ufsrv_config/ufsrv_config_field_descriptor.h>
#include <ufsrvcorelib/ufsrv_core/ufsrv_config/ufsrv_config_store_operating_state_enum.h>
#include <ufsrvcorelib/ufsrv_core/ufsrv_config/ufsrv_config_types.h>
#include <ufsrvcorelib/ufsrv_core/system/server_run_mode_enum.h>
#include <ufsrvcorelib/ufsrv_core/system/server_process_mode_enum.h>
#include <ufsrvcorelib/ufsrv_core/system/ufsrv_thread_cpu_affinity_descriptor_type.h>
#include <uflib/collection_descriptor_type.h>
#include <limits.h>
#include <sys/un.h>

// Config accessors

int
UfsrvConfigServerInstanceId(void)
{
    return (int)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SERVER_INSTANCE_ID)->stored_value.int_val;
}

void
UfsrvConfigSetServerInstanceId(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SERVER_INSTANCE_ID);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SERVER_INSTANCE_ID, &item->value, config_source);
}

int
UfsrvConfigUfsrvGeogroup(void)
{
    return (int)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_UFSRV_GEOGROUP)->stored_value.int_val;
}

void
UfsrvConfigSetUfsrvGeogroup(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_UFSRV_GEOGROUP);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_UFSRV_GEOGROUP, &item->value, config_source);
}

enum ServerRunMode
UfsrvConfigServerRunMode(void)
{
    return (enum ServerRunMode)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SERVER_RUN_MODE)->stored_value.int_val;
}

void
UfsrvConfigSetServerRunMode(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SERVER_RUN_MODE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SERVER_RUN_MODE, &item->value, config_source);
}

int
UfsrvConfigCommandConsolePort(void)
{
    return (int)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_COMMAND_CONSOLE_PORT)->stored_value.int_val;
}

int *
UfsrvConfigCommandConsolePortAsPtr(void)
{
    return &UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_COMMAND_CONSOLE_PORT)->stored_value.int_val;
}

void
UfsrvConfigSetCommandConsolePort(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_COMMAND_CONSOLE_PORT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_COMMAND_CONSOLE_PORT, &item->value, config_source);
}

char *
UfsrvConfigCommandConsoleAddress(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_COMMAND_CONSOLE_ADDRESS)->stored_value.str_val;
}

void
UfsrvConfigSetCommandConsoleAddress(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_COMMAND_CONSOLE_ADDRESS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_COMMAND_CONSOLE_ADDRESS, &item->value, config_source);
}

enum CpuAffinityPolicy
UfsrvConfigServerCpuAffinity(void)
{
    return (enum CpuAffinityPolicy)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SERVER_CPU_AFFINITY)->stored_value.int_val;
}

void
UfsrvConfigSetServerCpuAffinity(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SERVER_CPU_AFFINITY);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SERVER_CPU_AFFINITY, &item->value, config_source);
}

char *
UfsrvConfigSslCommandConsoleKeyFile(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_KEY_FILE)->stored_value.str_val;
}

void
UfsrvConfigSetSslCommandConsoleKeyFile(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_KEY_FILE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_KEY_FILE, &item->value, config_source);
}

char *
UfsrvConfigSslCommandConsoleCertificateFile(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_CERTIFICATE_FILE)->stored_value.str_val;
}

void
UfsrvConfigSetSslCommandConsoleCertificateFile(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_CERTIFICATE_FILE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_CERTIFICATE_FILE, &item->value, config_source);
}

bool
UfsrvConfigSslCommandConsoleIsEnabled(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_IS_ENABLED)->stored_value.int_val;
}

void
UfsrvConfigSetSslCommandConsoleIsEnabled(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_IS_ENABLED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_IS_ENABLED, &item->value, config_source);
}

DistinctArray
UfsrvConfigSslCommandConsoleAllowListGod(void)
{
    return *(const DistinctArray *)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_ALLOW_LIST_GOD)->stored_value.blob_val;
}

DistinctArray *
UfsrvConfigSslCommandConsoleAllowListGodAsPtr(void)
{
    return (DistinctArray *)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_ALLOW_LIST_GOD)->stored_value.blob_val;
}

void
UfsrvConfigSslCommandConsoleAllowListGodSetter(int field_index, const UfsrvConfigValue *value_ptr, UfsrvConfigSource source)
{
    (void)field_index;
    UfsrvConfigItem item = { .layer = source, .value = *value_ptr };
    UfsrvConfigSetSslCommandConsoleAllowListGod(&item, source);
}

DistinctArray
UfsrvConfigSslCommandConsoleAllowListBrowser(void)
{
    return *(const DistinctArray *)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_ALLOW_LIST_BROWSER)->stored_value.blob_val;
}

DistinctArray *
UfsrvConfigSslCommandConsoleAllowListBrowserAsPtr(void)
{
    return (DistinctArray *)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_ALLOW_LIST_BROWSER)->stored_value.blob_val;
}

void
UfsrvConfigSslCommandConsoleAllowListBrowserSetter(int field_index, const UfsrvConfigValue *value_ptr, UfsrvConfigSource source)
{
    (void)field_index;
    UfsrvConfigItem item = { .layer = source, .value = *value_ptr };
    UfsrvConfigSetSslCommandConsoleAllowListBrowser(&item, source);
}

DistinctArray
UfsrvConfigSslCommandConsoleDenyList(void)
{
    return *(const DistinctArray *)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_DENY_LIST)->stored_value.blob_val;
}

DistinctArray *
UfsrvConfigSslCommandConsoleDenyListAsPtr(void)
{
    return (DistinctArray *)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_DENY_LIST)->stored_value.blob_val;
}

void
UfsrvConfigSslCommandConsoleDenyListSetter(int field_index, const UfsrvConfigValue *value_ptr, UfsrvConfigSource source)
{
    (void)field_index;
    UfsrvConfigItem item = { .layer = source, .value = *value_ptr };
    UfsrvConfigSetSslCommandConsoleDenyList(&item, source);
}

char *
UfsrvConfigSslCommandConsoleClientKeyFile(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_CLIENT_KEY_FILE)->stored_value.str_val;
}

void
UfsrvConfigSetSslCommandConsoleClientKeyFile(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_CLIENT_KEY_FILE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_CLIENT_KEY_FILE, &item->value, config_source);
}

char *
UfsrvConfigSslCommandConsoleClientCertificateFile(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_CLIENT_CERTIFICATE_FILE)->stored_value.str_val;
}

void
UfsrvConfigSetSslCommandConsoleClientCertificateFile(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_CLIENT_CERTIFICATE_FILE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_CLIENT_CERTIFICATE_FILE, &item->value, config_source);
}

bool
UfsrvConfigSslCommandConsoleClientIsEnabled(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_CLIENT_IS_ENABLED)->stored_value.int_val;
}

void
UfsrvConfigSetSslCommandConsoleClientIsEnabled(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_CLIENT_IS_ENABLED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SSL_COMMAND_CONSOLE_CLIENT_IS_ENABLED, &item->value, config_source);
}

bool
UfsrvConfigSslConsoleIsClientCertificateRequired(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SSL_CONSOLE_IS_CLIENT_CERTIFICATE_REQUIRED)->stored_value.int_val;
}

void
UfsrvConfigSetSslConsoleIsClientCertificateRequired(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SSL_CONSOLE_IS_CLIENT_CERTIFICATE_REQUIRED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SSL_CONSOLE_IS_CLIENT_CERTIFICATE_REQUIRED, &item->value, config_source);
}

int
UfsrvConfigFileloaderEnabled(void)
{
    return (int)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_FILELOADER_ENABLED)->stored_value.int_val;
}

void
UfsrvConfigSetFileloaderEnabled(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_FILELOADER_ENABLED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_FILELOADER_ENABLED, &item->value, config_source);
}

size_t
UfsrvConfigFileloaderRegistrySize(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_FILELOADER_REGISTRY_SIZE)->stored_value.int_val;
}

void
UfsrvConfigSetFileloaderRegistrySize(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_FILELOADER_REGISTRY_SIZE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_FILELOADER_REGISTRY_SIZE, &item->value, config_source);
}

size_t
UfsrvConfigFileloaderRegistryHotLoadedSize(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_FILELOADER_REGISTRY_HOT_LOADED_SIZE)->stored_value.int_val;
}

void
UfsrvConfigSetFileloaderRegistryHotLoadedSize(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_FILELOADER_REGISTRY_HOT_LOADED_SIZE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_FILELOADER_REGISTRY_HOT_LOADED_SIZE, &item->value, config_source);
}

CollectionDescriptor
UfsrvConfigFileloaderBlackListedFilesRegistry(void)
{
    return *(const CollectionDescriptor *)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_FILELOADER_BLACK_LISTED_FILES_REGISTRY)->stored_value.blob_val;
}

CollectionDescriptor *
UfsrvConfigFileloaderBlackListedFilesRegistryAsPtr(void)
{
    return (CollectionDescriptor *)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_FILELOADER_BLACK_LISTED_FILES_REGISTRY)->stored_value.blob_val;
}

void
UfsrvConfigFileloaderBlackListedFilesRegistrySetter(int field_index, const UfsrvConfigValue *value_ptr, UfsrvConfigSource source)
{
    (void)field_index;
    UfsrvConfigItem item = { .layer = source, .value = *value_ptr };
    UfsrvConfigSetFileloaderBlackListedFilesRegistry(&item, source);
}

CollectionDescriptor
UfsrvConfigFileloaderFilesRegistry(void)
{
    return *(const CollectionDescriptor *)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_FILELOADER_FILES_REGISTRY)->stored_value.blob_val;
}

CollectionDescriptor *
UfsrvConfigFileloaderFilesRegistryAsPtr(void)
{
    return (CollectionDescriptor *)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_FILELOADER_FILES_REGISTRY)->stored_value.blob_val;
}

void
UfsrvConfigFileloaderFilesRegistrySetter(int field_index, const UfsrvConfigValue *value_ptr, UfsrvConfigSource source)
{
    (void)field_index;
    UfsrvConfigItem item = { .layer = source, .value = *value_ptr };
    UfsrvConfigSetFileloaderFilesRegistry(&item, source);
}

size_t
UfsrvConfigListenerWorkersThreadPool(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_LISTENER_WORKERS_THREAD_POOL)->stored_value.int_val;
}

void
UfsrvConfigSetListenerWorkersThreadPool(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_LISTENER_WORKERS_THREAD_POOL);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_LISTENER_WORKERS_THREAD_POOL, &item->value, config_source);
}

size_t
UfsrvConfigUfsrvWorkersThreadPool(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_UFSRV_WORKERS_THREAD_POOL)->stored_value.int_val;
}

void
UfsrvConfigSetUfsrvWorkersThreadPool(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_UFSRV_WORKERS_THREAD_POOL);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_UFSRV_WORKERS_THREAD_POOL, &item->value, config_source);
}

size_t
UfsrvConfigSessionWorkersThreadPool(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SESSION_WORKERS_THREAD_POOL)->stored_value.int_val;
}

void
UfsrvConfigSetSessionWorkersThreadPool(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SESSION_WORKERS_THREAD_POOL);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SESSION_WORKERS_THREAD_POOL, &item->value, config_source);
}

size_t
UfsrvConfigMemorySpecsSessionsPerAllocationGroup(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_MEMORY_SPECS_SESSIONS_PER_ALLOCATION_GROUP)->stored_value.int_val;
}

void
UfsrvConfigSetMemorySpecsSessionsPerAllocationGroup(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_MEMORY_SPECS_SESSIONS_PER_ALLOCATION_GROUP);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_MEMORY_SPECS_SESSIONS_PER_ALLOCATION_GROUP, &item->value, config_source);
}

size_t
UfsrvConfigMemorySpecsAllocationGroups(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_MEMORY_SPECS_ALLOCATION_GROUPS)->stored_value.int_val;
}

void
UfsrvConfigSetMemorySpecsAllocationGroups(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_MEMORY_SPECS_ALLOCATION_GROUPS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_MEMORY_SPECS_ALLOCATION_GROUPS, &item->value, config_source);
}

char *
UfsrvConfigMemorySpecsAllocationThresholdTrigger(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_MEMORY_SPECS_ALLOCATION_THRESHOLD_TRIGGER)->stored_value.str_val;
}

void
UfsrvConfigSetMemorySpecsAllocationThresholdTrigger(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_MEMORY_SPECS_ALLOCATION_THRESHOLD_TRIGGER);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_MEMORY_SPECS_ALLOCATION_THRESHOLD_TRIGGER, &item->value, config_source);
}

char *
UfsrvConfigStatsBackendAddress(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_STATS_BACKEND_ADDRESS)->stored_value.str_val;
}

void
UfsrvConfigSetStatsBackendAddress(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_STATS_BACKEND_ADDRESS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_STATS_BACKEND_ADDRESS, &item->value, config_source);
}

unsigned
UfsrvConfigStatsBackendPort(void)
{
    return (unsigned)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_STATS_BACKEND_PORT)->stored_value.int_val;
}

void
UfsrvConfigSetStatsBackendPort(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_STATS_BACKEND_PORT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_STATS_BACKEND_PORT, &item->value, config_source);
}

size_t
UfsrvConfigUserTimeoutsUnauthenticatedTimeout(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_USER_TIMEOUTS_UNAUTHENTICATED_TIMEOUT)->stored_value.int_val;
}

void
UfsrvConfigSetUserTimeoutsUnauthenticatedTimeout(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_USER_TIMEOUTS_UNAUTHENTICATED_TIMEOUT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_USER_TIMEOUTS_UNAUTHENTICATED_TIMEOUT, &item->value, config_source);
}

size_t
UfsrvConfigUserTimeoutsConnectedTimeout(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_USER_TIMEOUTS_CONNECTED_TIMEOUT)->stored_value.int_val;
}

void
UfsrvConfigSetUserTimeoutsConnectedTimeout(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_USER_TIMEOUTS_CONNECTED_TIMEOUT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_USER_TIMEOUTS_CONNECTED_TIMEOUT, &item->value, config_source);
}

size_t
UfsrvConfigUserTimeoutsSuspendedTimeout(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_USER_TIMEOUTS_SUSPENDED_TIMEOUT)->stored_value.int_val;
}

void
UfsrvConfigSetUserTimeoutsSuspendedTimeout(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_USER_TIMEOUTS_SUSPENDED_TIMEOUT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_USER_TIMEOUTS_SUSPENDED_TIMEOUT, &item->value, config_source);
}

size_t
UfsrvConfigBufferSizesIncomingBufferSize(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_BUFFER_SIZES_INCOMING_BUFFER_SIZE)->stored_value.int_val;
}

void
UfsrvConfigSetBufferSizesIncomingBufferSize(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_BUFFER_SIZES_INCOMING_BUFFER_SIZE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_BUFFER_SIZES_INCOMING_BUFFER_SIZE, &item->value, config_source);
}

size_t
UfsrvConfigBufferSizesIncomingBufferMaxsize(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_BUFFER_SIZES_INCOMING_BUFFER_MAXSIZE)->stored_value.int_val;
}

void
UfsrvConfigSetBufferSizesIncomingBufferMaxsize(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_BUFFER_SIZES_INCOMING_BUFFER_MAXSIZE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_BUFFER_SIZES_INCOMING_BUFFER_MAXSIZE, &item->value, config_source);
}

size_t
UfsrvConfigBufferSizesOutgoingBufferSize(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_BUFFER_SIZES_OUTGOING_BUFFER_SIZE)->stored_value.int_val;
}

void
UfsrvConfigSetBufferSizesOutgoingBufferSize(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_BUFFER_SIZES_OUTGOING_BUFFER_SIZE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_BUFFER_SIZES_OUTGOING_BUFFER_SIZE, &item->value, config_source);
}

size_t
UfsrvConfigBufferSizesHoldingBufferSize(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_BUFFER_SIZES_HOLDING_BUFFER_SIZE)->stored_value.int_val;
}

void
UfsrvConfigSetBufferSizesHoldingBufferSize(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_BUFFER_SIZES_HOLDING_BUFFER_SIZE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_BUFFER_SIZES_HOLDING_BUFFER_SIZE, &item->value, config_source);
}

char *
UfsrvConfigSysRuntimeRunAsUser(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SYS_RUNTIME_RUN_AS_USER)->stored_value.str_val;
}

void
UfsrvConfigSetSysRuntimeRunAsUser(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SYS_RUNTIME_RUN_AS_USER);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SYS_RUNTIME_RUN_AS_USER, &item->value, config_source);
}

char *
UfsrvConfigSysRuntimeChroot(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SYS_RUNTIME_CHROOT)->stored_value.str_val;
}

void
UfsrvConfigSetSysRuntimeChroot(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SYS_RUNTIME_CHROOT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SYS_RUNTIME_CHROOT, &item->value, config_source);
}

char *
UfsrvConfigLoggerDriver(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_LOGGER_DRIVER)->stored_value.str_val;
}

void
UfsrvConfigSetLoggerDriver(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_LOGGER_DRIVER);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_LOGGER_DRIVER, &item->value, config_source);
}

char *
UfsrvConfigLoggerFormat(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_LOGGER_FORMAT)->stored_value.str_val;
}

void
UfsrvConfigSetLoggerFormat(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_LOGGER_FORMAT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_LOGGER_FORMAT, &item->value, config_source);
}

char *
UfsrvConfigLoggerPrefix(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_LOGGER_PREFIX)->stored_value.str_val;
}

void
UfsrvConfigSetLoggerPrefix(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_LOGGER_PREFIX);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_LOGGER_PREFIX, &item->value, config_source);
}

bool
UfsrvConfigRatelimitIsEnabled(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_RATELIMIT_IS_ENABLED)->stored_value.int_val;
}

void
UfsrvConfigSetRatelimitIsEnabled(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_RATELIMIT_IS_ENABLED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_RATELIMIT_IS_ENABLED, &item->value, config_source);
}

bool
UfsrvConfigRatelimitIsBypassPrivateIp(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_RATELIMIT_IS_BYPASS_PRIVATE_IP)->stored_value.int_val;
}

void
UfsrvConfigSetRatelimitIsBypassPrivateIp(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_RATELIMIT_IS_BYPASS_PRIVATE_IP);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_RATELIMIT_IS_BYPASS_PRIVATE_IP, &item->value, config_source);
}

char *
UfsrvConfigOauthAccessTokenFormat(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_OAUTH_ACCESS_TOKEN_FORMAT)->stored_value.str_val;
}

void
UfsrvConfigSetOauthAccessTokenFormat(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_OAUTH_ACCESS_TOKEN_FORMAT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_OAUTH_ACCESS_TOKEN_FORMAT, &item->value, config_source);
}

char *
UfsrvConfigOauthJwtIssuer(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_OAUTH_JWT_ISSUER)->stored_value.str_val;
}

void
UfsrvConfigSetOauthJwtIssuer(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_OAUTH_JWT_ISSUER);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_OAUTH_JWT_ISSUER, &item->value, config_source);
}

char *
UfsrvConfigOauthJwtSigningKey(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_OAUTH_JWT_SIGNING_KEY)->stored_value.str_val;
}

void
UfsrvConfigSetOauthJwtSigningKey(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_OAUTH_JWT_SIGNING_KEY);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_OAUTH_JWT_SIGNING_KEY, &item->value, config_source);
}

char *
UfsrvConfigOauthJwtActiveKid(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_OAUTH_JWT_ACTIVE_KID)->stored_value.str_val;
}

void
UfsrvConfigSetOauthJwtActiveKid(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_OAUTH_JWT_ACTIVE_KID);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_OAUTH_JWT_ACTIVE_KID, &item->value, config_source);
}

char *
UfsrvConfigEmailApiKey(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_EMAIL_API_KEY)->stored_value.str_val;
}

void
UfsrvConfigSetEmailApiKey(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_EMAIL_API_KEY);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_EMAIL_API_KEY, &item->value, config_source);
}

char *
UfsrvConfigEmailApiUrl(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_EMAIL_API_URL)->stored_value.str_val;
}

void
UfsrvConfigSetEmailApiUrl(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_EMAIL_API_URL);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_EMAIL_API_URL, &item->value, config_source);
}

CollectionDescriptor
UfsrvConfigListeners(void)
{
    return *(const CollectionDescriptor *)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_LISTENERS)->stored_value.blob_val;
}

CollectionDescriptor *
UfsrvConfigListenersAsPtr(void)
{
    return (CollectionDescriptor *)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_LISTENERS)->stored_value.blob_val;
}

void
UfsrvConfigListenersSetter(int field_index, const UfsrvConfigValue *value_ptr, UfsrvConfigSource source)
{
    (void)field_index;
    UfsrvConfigItem item = { .layer = source, .value = *value_ptr };
    UfsrvConfigSetListeners(&item, source);
}

// Runtime accessors

enum UfsrvConfigStoreOperatingState
UfsrvConfigConfFileStoreOperatingState(void)
{
    return (enum UfsrvConfigStoreOperatingState)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_CONF_FILE_STORE_OPERATING_STATE)->stored_value.int_val;
}

void
UfsrvConfigSetConfFileStoreOperatingState(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_CONF_FILE_STORE_OPERATING_STATE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_CONF_FILE_STORE_OPERATING_STATE, &item->value, config_source);
}

enum UfsrvConfigStoreOperatingState
UfsrvConfigRuntimeStoreOperatingState(void)
{
    return (enum UfsrvConfigStoreOperatingState)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_RUNTIME_STORE_OPERATING_STATE)->stored_value.int_val;
}

void
UfsrvConfigSetRuntimeStoreOperatingState(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_RUNTIME_STORE_OPERATING_STATE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_RUNTIME_STORE_OPERATING_STATE, &item->value, config_source);
}

unsigned char
UfsrvConfigUfsrvSecretKey(void)
{
    return *(const unsigned char *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_UFSRV_SECRET_KEY)->stored_value.blob_val;
}

unsigned char *
UfsrvConfigUfsrvSecretKeyAsPtr(void)
{
    return (unsigned char *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_UFSRV_SECRET_KEY)->stored_value.blob_val;
}

void
UfsrvConfigSetUfsrvSecretKey(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_UFSRV_SECRET_KEY);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_UFSRV_SECRET_KEY, &item->value, config_source);
}

char *
UfsrvConfigUfsrvSecretKeyStore(void)
{
    return UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_UFSRV_SECRET_KEY_STORE)->stored_value.str_val;
}

void
UfsrvConfigSetUfsrvSecretKeyStore(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_UFSRV_SECRET_KEY_STORE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_UFSRV_SECRET_KEY_STORE, &item->value, config_source);
}

unsigned
UfsrvConfigServeridRuntimeRandom(void)
{
    return (unsigned)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_SERVERID_RUNTIME_RANDOM)->stored_value.int_val;
}

void
UfsrvConfigSetServeridRuntimeRandom(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_SERVERID_RUNTIME_RANDOM);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_SERVERID_RUNTIME_RANDOM, &item->value, config_source);
}

pid_t
UfsrvConfigServerpid(void)
{
    return (pid_t)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_SERVERPID)->stored_value.int_val;
}

void
UfsrvConfigSetServerpid(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_SERVERPID);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_SERVERPID, &item->value, config_source);
}

char *
UfsrvConfigServerClass(void)
{
    return UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_SERVER_CLASS)->stored_value.str_val;
}

void
UfsrvConfigSetServerClass(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_SERVER_CLASS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_SERVER_CLASS, &item->value, config_source);
}

char *
UfsrvConfigServerDescriptiveName(void)
{
    return UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_SERVER_DESCRIPTIVE_NAME)->stored_value.str_val;
}

void
UfsrvConfigSetServerDescriptiveName(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_SERVER_DESCRIPTIVE_NAME);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_SERVER_DESCRIPTIVE_NAME, &item->value, config_source);
}

time_t
UfsrvConfigWhen(void)
{
    return (time_t)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_WHEN)->stored_value.int_val;
}

void
UfsrvConfigSetWhen(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_WHEN);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_WHEN, &item->value, config_source);
}

struct timeval
UfsrvConfigUfsrvTime(void)
{
    return *(const struct timeval *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_UFSRV_TIME)->stored_value.blob_val;
}

struct timeval *
UfsrvConfigUfsrvTimeAsPtr(void)
{
    return (struct timeval *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_UFSRV_TIME)->stored_value.blob_val;
}

void
UfsrvConfigSetUfsrvTime(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_UFSRV_TIME);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_UFSRV_TIME, &item->value, config_source);
}

enum ServerProcessMode
UfsrvConfigServerProcessMode(void)
{
    return (enum ServerProcessMode)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_SERVER_PROCESS_MODE)->stored_value.int_val;
}

void
UfsrvConfigSetServerProcessMode(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_SERVER_PROCESS_MODE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_SERVER_PROCESS_MODE, &item->value, config_source);
}

unsigned
UfsrvConfigLogMode(void)
{
    return (unsigned)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_LOG_MODE)->stored_value.int_val;
}

void
UfsrvConfigSetLogMode(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_LOG_MODE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_LOG_MODE, &item->value, config_source);
}

unsigned
UfsrvConfigSslSupport(void)
{
    return (unsigned)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_SSL_SUPPORT)->stored_value.int_val;
}

void
UfsrvConfigSetSslSupport(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_SSL_SUPPORT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_SSL_SUPPORT, &item->value, config_source);
}

char *
UfsrvConfigConfigDir(void)
{
    return UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_CONFIG_DIR)->stored_value.str_val;
}

void
UfsrvConfigSetConfigDir(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_CONFIG_DIR);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_CONFIG_DIR, &item->value, config_source);
}

char *
UfsrvConfigConfigFile(void)
{
    return UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_CONFIG_FILE)->stored_value.str_val;
}

void
UfsrvConfigSetConfigFile(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_CONFIG_FILE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_CONFIG_FILE, &item->value, config_source);
}

lua_State *
UfsrvConfigLuaHandle(void)
{
    return (lua_State *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_LUA_HANDLE)->stored_value.ptr_val;
}

void
UfsrvConfigSetLuaHandle(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_LUA_HANDLE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_LUA_HANDLE, &item->value, config_source);
}

InstrumentationBackend *
UfsrvConfigInstrumentationBackend(void)
{
    return (InstrumentationBackend *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_INSTRUMENTATION_BACKEND)->stored_value.ptr_val;
}

void
UfsrvConfigSetInstrumentationBackend(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_INSTRUMENTATION_BACKEND);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_INSTRUMENTATION_BACKEND, &item->value, config_source);
}

struct sockaddr_in
UfsrvConfigInstrumentationBackendServer(void)
{
    return *(const struct sockaddr_in *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_INSTRUMENTATION_BACKEND_SERVER)->stored_value.blob_val;
}

struct sockaddr_in *
UfsrvConfigInstrumentationBackendServerAsPtr(void)
{
    return (struct sockaddr_in *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_INSTRUMENTATION_BACKEND_SERVER)->stored_value.blob_val;
}

void
UfsrvConfigSetInstrumentationBackendServer(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_INSTRUMENTATION_BACKEND_SERVER);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_INSTRUMENTATION_BACKEND_SERVER, &item->value, config_source);
}

SessionsDelegator *
UfsrvConfigSessionsDelegator(void)
{
    return (SessionsDelegator *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_SESSIONS_DELEGATOR)->stored_value.ptr_val;
}

void
UfsrvConfigSetSessionsDelegator(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_SESSIONS_DELEGATOR);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_SESSIONS_DELEGATOR, &item->value, config_source);
}

InstanceHolderForSession *
UfsrvConfigWorkDelegatorPipe(void)
{
    return (InstanceHolderForSession *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_WORK_DELEGATOR_PIPE)->stored_value.ptr_val;
}

InstanceHolderForSession * *
UfsrvConfigWorkDelegatorPipeAsPtr(void)
{
    return (InstanceHolderForSession * *)&UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_WORK_DELEGATOR_PIPE)->stored_value.ptr_val;
}

void
UfsrvConfigSetWorkDelegatorPipe(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_WORK_DELEGATOR_PIPE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_WORK_DELEGATOR_PIPE, &item->value, config_source);
}


void
UfsrvConfigSetPipefds(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_PIPEFDS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_PIPEFDS, &item->value, config_source);
}

SSL *
UfsrvConfigSslCommandConsole(void)
{
    return (SSL *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_SSL_COMMAND_CONSOLE)->stored_value.ptr_val;
}

void
UfsrvConfigSetSslCommandConsole(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_SSL_COMMAND_CONSOLE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_SSL_COMMAND_CONSOLE, &item->value, config_source);
}

SSL_CTX *
UfsrvConfigSslCtx(void)
{
    return (SSL_CTX *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_SSL_CTX)->stored_value.ptr_val;
}

void
UfsrvConfigSetSslCtx(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_SSL_CTX);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_SSL_CTX, &item->value, config_source);
}

SSL_CTX *
UfsrvConfigSslUserCtx(void)
{
    return (SSL_CTX *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_SSL_USER_CTX)->stored_value.ptr_val;
}

void
UfsrvConfigSetSslUserCtx(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_SSL_USER_CTX);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_SSL_USER_CTX, &item->value, config_source);
}

pthread_mutex_t *
UfsrvConfigSslMutexes(void)
{
    return (pthread_mutex_t *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_SSL_MUTEXES)->stored_value.ptr_val;
}

void
UfsrvConfigSetSslMutexes(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_SSL_MUTEXES);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_SSL_MUTEXES, &item->value, config_source);
}

pthread_t
UfsrvConfigThreadHandleTimerDelegator(void)
{
    return *(const pthread_t *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_THREAD_HANDLE_TIMER_DELEGATOR)->stored_value.blob_val;
}

pthread_t *
UfsrvConfigThreadHandleTimerDelegatorAsPtr(void)
{
    return (pthread_t *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_THREAD_HANDLE_TIMER_DELEGATOR)->stored_value.blob_val;
}

void
UfsrvConfigSetThreadHandleTimerDelegator(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_THREAD_HANDLE_TIMER_DELEGATOR);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_THREAD_HANDLE_TIMER_DELEGATOR, &item->value, config_source);
}

FileLoaderServiceDescriptor
UfsrvConfigFileLoaderService(void)
{
    return *(const FileLoaderServiceDescriptor *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_FILE_LOADER_SERVICE)->stored_value.blob_val;
}

FileLoaderServiceDescriptor *
UfsrvConfigFileLoaderServiceAsPtr(void)
{
    return (FileLoaderServiceDescriptor *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_FILE_LOADER_SERVICE)->stored_value.blob_val;
}

void
UfsrvConfigSetFileLoaderService(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_FILE_LOADER_SERVICE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_FILE_LOADER_SERVICE, &item->value, config_source);
}

UfsrvConfigOauth
UfsrvConfigOauthSettings(void)
{
    return *(const UfsrvConfigOauth *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_OAUTH_SETTINGS)->stored_value.blob_val;
}

UfsrvConfigOauth *
UfsrvConfigOauthSettingsAsPtr(void)
{
    return (UfsrvConfigOauth *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_OAUTH_SETTINGS)->stored_value.blob_val;
}

void
UfsrvConfigOauthSettingsSetter(int field_index, const UfsrvConfigValue *value_ptr, UfsrvConfigSource source)
{
    (void)field_index;
    UfsrvConfigItem item = { .layer = source, .value = *value_ptr };
    UfsrvConfigSetOauthSettings(&item, source);
}

UFSRVResult
UfsrvConfigUfsrvResult(void)
{
    return *(const UFSRVResult *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_UFSRV_RESULT)->stored_value.blob_val;
}

UFSRVResult *
UfsrvConfigUfsrvResultAsPtr(void)
{
    return (UFSRVResult *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_UFSRV_RESULT)->stored_value.blob_val;
}

void
UfsrvConfigSetUfsrvResult(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_UFSRV_RESULT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_UFSRV_RESULT, &item->value, config_source);
}

pthread_once_t
UfsrvConfigThreadsSubsystemUfsrvOnce(void)
{
    return *(const pthread_once_t *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_THREADS_SUBSYSTEM_UFSRV_ONCE)->stored_value.blob_val;
}

pthread_once_t *
UfsrvConfigThreadsSubsystemUfsrvOnceAsPtr(void)
{
    return (pthread_once_t *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_THREADS_SUBSYSTEM_UFSRV_ONCE)->stored_value.blob_val;
}

void
UfsrvConfigSetThreadsSubsystemUfsrvOnce(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_THREADS_SUBSYSTEM_UFSRV_ONCE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_THREADS_SUBSYSTEM_UFSRV_ONCE, &item->value, config_source);
}

UfLogger *
UfsrvConfigUfLogger(void)
{
    return (UfLogger *)UfsrvConfigRuntimeValuesInstance(
        UFSRV_RUNTIME_FIELD_UF_LOGGER)->stored_value.ptr_val;
}

void
UfsrvConfigSetUfLogger(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigRuntimeStoreInstance(
        UFSRV_RUNTIME_FIELD_UF_LOGGER);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_RUNTIME_FIELD_UF_LOGGER, &item->value, config_source);
}

// ── AsString marshallers — accessor per field ─────────────────────────

BufferDescriptor *
UfsrvConfigConfFileStoreOperatingStateAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigConfFileStoreOperatingStateAsString_enum_UfsrvConfigStoreOperatingState(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigRuntimeStoreOperatingStateAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigRuntimeStoreOperatingStateAsString_enum_UfsrvConfigStoreOperatingState(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigUfsrvSecretKeyAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericUnsignedCharAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigUfsrvSecretKeyStoreAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigServeridRuntimeRandomAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericUnsignedAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigServerInstanceIdAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericIntAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigServerpidAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericPidTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigServerClassAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigServerDescriptiveNameAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigUfsrvGeogroupAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericIntAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigWhenAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericTimeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigUfsrvTimeAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericTimevalAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigServerProcessModeAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigServerProcessModeAsString_enum_ServerProcessMode(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigServerRunModeAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigServerRunModeAsString_enum_ServerRunMode(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigLogModeAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericUnsignedAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslSupportAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericUnsignedAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigCommandConsolePortAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericIntAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigCommandConsoleAddressAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigConfigDirAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigConfigFileAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigServerCpuAffinityAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigServerCpuAffinityAsString_enum_CpuAffinityPolicy(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigLuaHandleAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigLuaHandleAsString_lua_State_pointer(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigInstrumentationBackendAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigInstrumentationBackendAsString_InstrumentationBackend_pointer(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigInstrumentationBackendServerAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigInstrumentationBackendServerAsString_struct_sockaddr_in(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSessionsDelegatorAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigSessionsDelegatorAsString_SessionsDelegator_pointer(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigWorkDelegatorPipeAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigWorkDelegatorPipeAsString_InstanceHolderForSession_pointer(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigPipefdsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigPipefdsAsString_int_pointer(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslCommandConsoleAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigSslCommandConsoleAsString_SSL_pointer(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslCommandConsoleKeyFileAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslCommandConsoleCertificateFileAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslCommandConsoleIsEnabledAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslCommandConsoleAllowListGodAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigSslCommandConsoleAllowListGodAsString_DistinctArray(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslCommandConsoleAllowListBrowserAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigSslCommandConsoleAllowListBrowserAsString_DistinctArray(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslCommandConsoleDenyListAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigSslCommandConsoleDenyListAsString_DistinctArray(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslCommandConsoleClientKeyFileAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslCommandConsoleClientCertificateFileAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslCommandConsoleClientIsEnabledAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslConsoleIsClientCertificateRequiredAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslCtxAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigSslCtxAsString_SSL_CTX_pointer(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslUserCtxAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigSslUserCtxAsString_SSL_CTX_pointer(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSslMutexesAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigSslMutexesAsString_pthread_mutex_t_pointer(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigThreadHandleTimerDelegatorAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigThreadHandleTimerDelegatorAsString_pthread_t(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigFileloaderEnabledAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericIntAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigFileloaderRegistrySizeAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigFileloaderRegistryHotLoadedSizeAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigFileloaderBlackListedFilesRegistryAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigFileloaderBlackListedFilesRegistryAsString_CollectionDescriptor(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigFileloaderFilesRegistryAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigFileloaderFilesRegistryAsString_CollectionDescriptor(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigFileLoaderServiceAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigFileLoaderServiceAsString_FileLoaderServiceDescriptor(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigListenerWorkersThreadPoolAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigUfsrvWorkersThreadPoolAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSessionWorkersThreadPoolAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigMemorySpecsSessionsPerAllocationGroupAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigMemorySpecsAllocationGroupsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigMemorySpecsAllocationThresholdTriggerAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigStatsBackendAddressAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigStatsBackendPortAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericUnsignedAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigUserTimeoutsUnauthenticatedTimeoutAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigUserTimeoutsConnectedTimeoutAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigUserTimeoutsSuspendedTimeoutAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigBufferSizesIncomingBufferSizeAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigBufferSizesIncomingBufferMaxsizeAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigBufferSizesOutgoingBufferSizeAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigBufferSizesHoldingBufferSizeAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSysRuntimeRunAsUserAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSysRuntimeChrootAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigLoggerDriverAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigLoggerFormatAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigLoggerPrefixAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigRatelimitIsEnabledAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigRatelimitIsBypassPrivateIpAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigOauthAccessTokenFormatAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigOauthJwtIssuerAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigOauthJwtSigningKeyAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigOauthJwtActiveKidAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigOauthSettingsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigOauthSettingsAsString_UfsrvConfigOauth(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigUfsrvResultAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigUfsrvResultAsString_UFSRVResult(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigThreadsSubsystemUfsrvOnceAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigThreadsSubsystemUfsrvOnceAsString_pthread_once_t(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigUfLoggerAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigUfLoggerAsString_UfLogger_pointer(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigEmailApiKeyAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigEmailApiUrlAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigListenersAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return UfsrvConfigListenersAsString_CollectionDescriptor(field_index, value_ptr, buffer_provided);
}

// Config accessors

bool
UfsrvConfigSfuIsEnabled(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_IS_ENABLED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuIsEnabled(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_IS_ENABLED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_IS_ENABLED, &item->value, config_source);
}

size_t
UfsrvConfigSfuRouterCount(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_ROUTER_COUNT)->stored_value.int_val;
}

void
UfsrvConfigSetSfuRouterCount(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_ROUTER_COUNT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_ROUTER_COUNT, &item->value, config_source);
}

size_t
UfsrvConfigSfuBasePort(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_BASE_PORT)->stored_value.int_val;
}

void
UfsrvConfigSetSfuBasePort(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_BASE_PORT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_BASE_PORT, &item->value, config_source);
}

bool
UfsrvConfigSfuSignallingIsEnabled(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_SIGNALLING_IS_ENABLED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuSignallingIsEnabled(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_SIGNALLING_IS_ENABLED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_SIGNALLING_IS_ENABLED, &item->value, config_source);
}


void
UfsrvConfigSetSfuSignallingJwtGrantKey(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_SIGNALLING_JWT_GRANT_KEY);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_SIGNALLING_JWT_GRANT_KEY, &item->value, config_source);
}

char *
UfsrvConfigSfuSignallingGrantIssuer(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_SIGNALLING_GRANT_ISSUER)->stored_value.str_val;
}

void
UfsrvConfigSetSfuSignallingGrantIssuer(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_SIGNALLING_GRANT_ISSUER);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_SIGNALLING_GRANT_ISSUER, &item->value, config_source);
}

char *
UfsrvConfigSfuSignallingGrantAudience(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_SIGNALLING_GRANT_AUDIENCE)->stored_value.str_val;
}

void
UfsrvConfigSetSfuSignallingGrantAudience(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_SIGNALLING_GRANT_AUDIENCE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_SIGNALLING_GRANT_AUDIENCE, &item->value, config_source);
}

char *
UfsrvConfigSfuSignallingGrantOriginUrl(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_SIGNALLING_GRANT_ORIGIN_URL)->stored_value.str_val;
}

void
UfsrvConfigSetSfuSignallingGrantOriginUrl(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_SIGNALLING_GRANT_ORIGIN_URL);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_SIGNALLING_GRANT_ORIGIN_URL, &item->value, config_source);
}

size_t
UfsrvConfigSfuIoRecvBatch(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_RECV_BATCH)->stored_value.int_val;
}

void
UfsrvConfigSetSfuIoRecvBatch(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_RECV_BATCH);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_IO_RECV_BATCH, &item->value, config_source);
}

size_t
UfsrvConfigSfuIoSendBatch(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_SEND_BATCH)->stored_value.int_val;
}

void
UfsrvConfigSetSfuIoSendBatch(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_SEND_BATCH);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_IO_SEND_BATCH, &item->value, config_source);
}

size_t
UfsrvConfigSfuIoRcvbufBytes(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_RCVBUF_BYTES)->stored_value.int_val;
}

void
UfsrvConfigSetSfuIoRcvbufBytes(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_RCVBUF_BYTES);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_IO_RCVBUF_BYTES, &item->value, config_source);
}

size_t
UfsrvConfigSfuIoSndbufBytes(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_SNDBUF_BYTES)->stored_value.int_val;
}

void
UfsrvConfigSetSfuIoSndbufBytes(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_SNDBUF_BYTES);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_IO_SNDBUF_BYTES, &item->value, config_source);
}

size_t
UfsrvConfigSfuIoBusyPollUs(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_BUSY_POLL_US)->stored_value.int_val;
}

void
UfsrvConfigSetSfuIoBusyPollUs(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_BUSY_POLL_US);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_IO_BUSY_POLL_US, &item->value, config_source);
}

size_t
UfsrvConfigSfuShardMax(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_SHARD_MAX)->stored_value.int_val;
}

void
UfsrvConfigSetSfuShardMax(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_SHARD_MAX);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_SHARD_MAX, &item->value, config_source);
}

size_t
UfsrvConfigSfuShardPollMs(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_SHARD_POLL_MS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuShardPollMs(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_SHARD_POLL_MS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_SHARD_POLL_MS, &item->value, config_source);
}

size_t
UfsrvConfigSfuShardCommandPool(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_SHARD_COMMAND_POOL)->stored_value.int_val;
}

void
UfsrvConfigSetSfuShardCommandPool(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_SHARD_COMMAND_POOL);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_SHARD_COMMAND_POOL, &item->value, config_source);
}

size_t
UfsrvConfigSfuSlabPackets(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_SLAB_PACKETS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuSlabPackets(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_SLAB_PACKETS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_SLAB_PACKETS, &item->value, config_source);
}

size_t
UfsrvConfigSfuPeersCapacity(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_PEERS_CAPACITY)->stored_value.int_val;
}

void
UfsrvConfigSetSfuPeersCapacity(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_PEERS_CAPACITY);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_PEERS_CAPACITY, &item->value, config_source);
}

size_t
UfsrvConfigSfuRoomsMax(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_ROOMS_MAX)->stored_value.int_val;
}

void
UfsrvConfigSetSfuRoomsMax(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_ROOMS_MAX);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_ROOMS_MAX, &item->value, config_source);
}

size_t
UfsrvConfigSfuRtcpIntervalSeconds(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_RTCP_INTERVAL_SECONDS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuRtcpIntervalSeconds(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_RTCP_INTERVAL_SECONDS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_RTCP_INTERVAL_SECONDS, &item->value, config_source);
}

size_t
UfsrvConfigSfuRtcpPliMinIntervalMs(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_RTCP_PLI_MIN_INTERVAL_MS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuRtcpPliMinIntervalMs(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_RTCP_PLI_MIN_INTERVAL_MS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_RTCP_PLI_MIN_INTERVAL_MS, &item->value, config_source);
}

size_t
UfsrvConfigSfuNackRetransmitPerSecond(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_NACK_RETRANSMIT_PER_SECOND)->stored_value.int_val;
}

void
UfsrvConfigSetSfuNackRetransmitPerSecond(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_NACK_RETRANSMIT_PER_SECOND);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_NACK_RETRANSMIT_PER_SECOND, &item->value, config_source);
}

size_t
UfsrvConfigSfuQueuesDepth(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_QUEUES_DEPTH)->stored_value.int_val;
}

void
UfsrvConfigSetSfuQueuesDepth(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_QUEUES_DEPTH);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_QUEUES_DEPTH, &item->value, config_source);
}

bool
UfsrvConfigSfuIoReuseport(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_REUSEPORT)->stored_value.int_val;
}

void
UfsrvConfigSetSfuIoReuseport(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_REUSEPORT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_IO_REUSEPORT, &item->value, config_source);
}

bool
UfsrvConfigSfuIoPathMtuDiscover(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_PATH_MTU_DISCOVER)->stored_value.int_val;
}

void
UfsrvConfigSetSfuIoPathMtuDiscover(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_IO_PATH_MTU_DISCOVER);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_IO_PATH_MTU_DISCOVER, &item->value, config_source);
}

size_t
UfsrvConfigSfuPeersIdleTimeoutSeconds(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_PEERS_IDLE_TIMEOUT_SECONDS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuPeersIdleTimeoutSeconds(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_PEERS_IDLE_TIMEOUT_SECONDS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_PEERS_IDLE_TIMEOUT_SECONDS, &item->value, config_source);
}

unsigned
UfsrvConfigSfuIceConsentTimeoutSeconds(void)
{
    return (unsigned)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_ICE_CONSENT_TIMEOUT_SECONDS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuIceConsentTimeoutSeconds(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_ICE_CONSENT_TIMEOUT_SECONDS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_ICE_CONSENT_TIMEOUT_SECONDS, &item->value, config_source);
}

bool
UfsrvConfigSfuEventsIsEnabled(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_IS_ENABLED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsIsEnabled(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_IS_ENABLED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_IS_ENABLED, &item->value, config_source);
}

bool
UfsrvConfigSfuEventsHttpWebhookIsEnabled(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_IS_ENABLED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsHttpWebhookIsEnabled(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_IS_ENABLED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_IS_ENABLED, &item->value, config_source);
}

char *
UfsrvConfigSfuEventsHttpWebhookEndpoint(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_ENDPOINT)->stored_value.str_val;
}

void
UfsrvConfigSetSfuEventsHttpWebhookEndpoint(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_ENDPOINT);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_ENDPOINT, &item->value, config_source);
}

char *
UfsrvConfigSfuEventsHttpWebhookAuthToken(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_AUTH_TOKEN)->stored_value.str_val;
}

void
UfsrvConfigSetSfuEventsHttpWebhookAuthToken(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_AUTH_TOKEN);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_AUTH_TOKEN, &item->value, config_source);
}

size_t
UfsrvConfigSfuEventsHttpWebhookBatchMaxEvents(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_BATCH_MAX_EVENTS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsHttpWebhookBatchMaxEvents(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_BATCH_MAX_EVENTS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_BATCH_MAX_EVENTS, &item->value, config_source);
}

size_t
UfsrvConfigSfuEventsHttpWebhookBatchLingerMs(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_BATCH_LINGER_MS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsHttpWebhookBatchLingerMs(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_BATCH_LINGER_MS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_BATCH_LINGER_MS, &item->value, config_source);
}

size_t
UfsrvConfigSfuEventsHttpWebhookHttpTimeoutMs(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_HTTP_TIMEOUT_MS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsHttpWebhookHttpTimeoutMs(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_HTTP_TIMEOUT_MS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_HTTP_TIMEOUT_MS, &item->value, config_source);
}

size_t
UfsrvConfigSfuEventsHttpWebhookMaxRetries(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_MAX_RETRIES)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsHttpWebhookMaxRetries(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_MAX_RETRIES);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_HTTP_WEBHOOK_MAX_RETRIES, &item->value, config_source);
}

bool
UfsrvConfigSfuEventsUnixSocketIsEnabled(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_UNIX_SOCKET_IS_ENABLED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsUnixSocketIsEnabled(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_UNIX_SOCKET_IS_ENABLED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_UNIX_SOCKET_IS_ENABLED, &item->value, config_source);
}

char *
UfsrvConfigSfuEventsUnixSocketSocketPath(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_UNIX_SOCKET_SOCKET_PATH)->stored_value.str_val;
}

void
UfsrvConfigSetSfuEventsUnixSocketSocketPath(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_UNIX_SOCKET_SOCKET_PATH);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_UNIX_SOCKET_SOCKET_PATH, &item->value, config_source);
}

bool
UfsrvConfigSfuEventsTcpStreamIsEnabled(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_TCP_STREAM_IS_ENABLED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsTcpStreamIsEnabled(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_TCP_STREAM_IS_ENABLED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_TCP_STREAM_IS_ENABLED, &item->value, config_source);
}

bool
UfsrvConfigSfuEventsEventTriggersEmitPeerConnected(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_PEER_CONNECTED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsEventTriggersEmitPeerConnected(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_PEER_CONNECTED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_PEER_CONNECTED, &item->value, config_source);
}

bool
UfsrvConfigSfuEventsEventTriggersEmitPeerDisconnected(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_PEER_DISCONNECTED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsEventTriggersEmitPeerDisconnected(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_PEER_DISCONNECTED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_PEER_DISCONNECTED, &item->value, config_source);
}

bool
UfsrvConfigSfuEventsEventTriggersEmitDominantSpeaker(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_DOMINANT_SPEAKER)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsEventTriggersEmitDominantSpeaker(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_DOMINANT_SPEAKER);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_DOMINANT_SPEAKER, &item->value, config_source);
}

bool
UfsrvConfigSfuEventsEventTriggersEmitPublicationAdded(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_PUBLICATION_ADDED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsEventTriggersEmitPublicationAdded(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_PUBLICATION_ADDED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_PUBLICATION_ADDED, &item->value, config_source);
}

bool
UfsrvConfigSfuEventsEventTriggersEmitPublicationRemoved(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_PUBLICATION_REMOVED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsEventTriggersEmitPublicationRemoved(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_PUBLICATION_REMOVED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_PUBLICATION_REMOVED, &item->value, config_source);
}

bool
UfsrvConfigSfuEventsEventTriggersEmitIceRestartSucceeded(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_ICE_RESTART_SUCCEEDED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsEventTriggersEmitIceRestartSucceeded(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_ICE_RESTART_SUCCEEDED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_ICE_RESTART_SUCCEEDED, &item->value, config_source);
}

bool
UfsrvConfigSfuEventsEventTriggersEmitIceRestartFailed(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_ICE_RESTART_FAILED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsEventTriggersEmitIceRestartFailed(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_ICE_RESTART_FAILED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_ICE_RESTART_FAILED, &item->value, config_source);
}

bool
UfsrvConfigSfuEventsEventTriggersEmitRoomIdle(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_ROOM_IDLE)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsEventTriggersEmitRoomIdle(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_ROOM_IDLE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_ROOM_IDLE, &item->value, config_source);
}

bool
UfsrvConfigSfuEventsEventTriggersEmitEventDeliveryGap(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_EVENT_DELIVERY_GAP)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsEventTriggersEmitEventDeliveryGap(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_EVENT_DELIVERY_GAP);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_EMIT_EVENT_DELIVERY_GAP, &item->value, config_source);
}

size_t
UfsrvConfigSfuEventsEventTriggersIceConsentTimeoutMs(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_ICE_CONSENT_TIMEOUT_MS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsEventTriggersIceConsentTimeoutMs(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_ICE_CONSENT_TIMEOUT_MS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_ICE_CONSENT_TIMEOUT_MS, &item->value, config_source);
}

size_t
UfsrvConfigSfuEventsEventTriggersDominantSpeakerHoldMs(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_DOMINANT_SPEAKER_HOLD_MS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsEventTriggersDominantSpeakerHoldMs(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_DOMINANT_SPEAKER_HOLD_MS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_DOMINANT_SPEAKER_HOLD_MS, &item->value, config_source);
}

size_t
UfsrvConfigSfuEventsEventTriggersDominantSpeakerMinIntervalMs(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_DOMINANT_SPEAKER_MIN_INTERVAL_MS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsEventTriggersDominantSpeakerMinIntervalMs(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_DOMINANT_SPEAKER_MIN_INTERVAL_MS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_DOMINANT_SPEAKER_MIN_INTERVAL_MS, &item->value, config_source);
}

int
UfsrvConfigSfuEventsEventTriggersDominantSpeakerSilenceDbov(void)
{
    return (int)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_DOMINANT_SPEAKER_SILENCE_DBOV)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsEventTriggersDominantSpeakerSilenceDbov(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_DOMINANT_SPEAKER_SILENCE_DBOV);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_EVENT_TRIGGERS_DOMINANT_SPEAKER_SILENCE_DBOV, &item->value, config_source);
}

size_t
UfsrvConfigSfuEventsQueueSpecsQueueCapacity(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_QUEUE_SPECS_QUEUE_CAPACITY)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsQueueSpecsQueueCapacity(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_QUEUE_SPECS_QUEUE_CAPACITY);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_QUEUE_SPECS_QUEUE_CAPACITY, &item->value, config_source);
}

size_t
UfsrvConfigSfuEventsQueueSpecsConnectTimeoutMs(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_QUEUE_SPECS_CONNECT_TIMEOUT_MS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsQueueSpecsConnectTimeoutMs(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_QUEUE_SPECS_CONNECT_TIMEOUT_MS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_QUEUE_SPECS_CONNECT_TIMEOUT_MS, &item->value, config_source);
}

size_t
UfsrvConfigSfuEventsQueueSpecsWriteTimeoutMs(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_QUEUE_SPECS_WRITE_TIMEOUT_MS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsQueueSpecsWriteTimeoutMs(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_QUEUE_SPECS_WRITE_TIMEOUT_MS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_QUEUE_SPECS_WRITE_TIMEOUT_MS, &item->value, config_source);
}

size_t
UfsrvConfigSfuEventsQueueSpecsReconnectBackoffMs(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_QUEUE_SPECS_RECONNECT_BACKOFF_MS)->stored_value.int_val;
}

void
UfsrvConfigSetSfuEventsQueueSpecsReconnectBackoffMs(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_EVENTS_QUEUE_SPECS_RECONNECT_BACKOFF_MS);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_EVENTS_QUEUE_SPECS_RECONNECT_BACKOFF_MS, &item->value, config_source);
}

bool
UfsrvConfigSfuRestServerIsEnabled(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_REST_SERVER_IS_ENABLED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuRestServerIsEnabled(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_REST_SERVER_IS_ENABLED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_REST_SERVER_IS_ENABLED, &item->value, config_source);
}

size_t
UfsrvConfigSfuRestServerWorkersPool(void)
{
    return (size_t)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_REST_SERVER_WORKERS_POOL)->stored_value.int_val;
}

void
UfsrvConfigSetSfuRestServerWorkersPool(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_REST_SERVER_WORKERS_POOL);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_REST_SERVER_WORKERS_POOL, &item->value, config_source);
}

bool
UfsrvConfigSfuRestServerTlsIsEnabled(void)
{
    return (bool)UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_REST_SERVER_TLS_IS_ENABLED)->stored_value.int_val;
}

void
UfsrvConfigSetSfuRestServerTlsIsEnabled(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_REST_SERVER_TLS_IS_ENABLED);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_REST_SERVER_TLS_IS_ENABLED, &item->value, config_source);
}

char *
UfsrvConfigSfuRestServerTlsCertificateFile(void)
{
    return UfsrvConfigConfFileValuesInstance(
        UFSRV_CONFIG_FIELD_SFU_REST_SERVER_TLS_CERTIFICATE_FILE)->stored_value.str_val;
}

void
UfsrvConfigSetSfuRestServerTlsCertificateFile(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_REST_SERVER_TLS_CERTIFICATE_FILE);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_REST_SERVER_TLS_CERTIFICATE_FILE, &item->value, config_source);
}


void
UfsrvConfigSetSfuRestServerTlsPrivateKey(UfsrvConfigItem *item, UfsrvConfigSource config_source)
{
    UfsrvConfigFieldEntry *_entry = UfsrvConfigConfFileStoreInstance(
        UFSRV_CONFIG_FIELD_SFU_REST_SERVER_TLS_PRIVATE_KEY);
    if (_entry->lifecycle.on_value_available)
        _entry->lifecycle.on_value_available(
            UFSRV_CONFIG_FIELD_SFU_REST_SERVER_TLS_PRIVATE_KEY, &item->value, config_source);
}

// Runtime accessors

// ── AsString marshallers — accessor per field ─────────────────────────

BufferDescriptor *
UfsrvConfigSfuIsEnabledAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuRouterCountAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuBasePortAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuSignallingIsEnabledAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuSignallingJwtGrantKeyAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuSignallingGrantIssuerAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuSignallingGrantAudienceAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuSignallingGrantOriginUrlAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuIoRecvBatchAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuIoSendBatchAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuIoRcvbufBytesAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuIoSndbufBytesAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuIoBusyPollUsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuShardMaxAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuShardPollMsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuShardCommandPoolAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuSlabPacketsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuPeersCapacityAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuRoomsMaxAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuRtcpIntervalSecondsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuRtcpPliMinIntervalMsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuNackRetransmitPerSecondAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuQueuesDepthAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuIoReuseportAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuIoPathMtuDiscoverAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuPeersIdleTimeoutSecondsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuIceConsentTimeoutSecondsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericUnsignedAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsIsEnabledAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsHttpWebhookIsEnabledAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsHttpWebhookEndpointAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsHttpWebhookAuthTokenAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsHttpWebhookBatchMaxEventsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsHttpWebhookBatchLingerMsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsHttpWebhookHttpTimeoutMsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsHttpWebhookMaxRetriesAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsUnixSocketIsEnabledAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsUnixSocketSocketPathAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsTcpStreamIsEnabledAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsEventTriggersEmitPeerConnectedAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsEventTriggersEmitPeerDisconnectedAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsEventTriggersEmitDominantSpeakerAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsEventTriggersEmitPublicationAddedAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsEventTriggersEmitPublicationRemovedAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsEventTriggersEmitIceRestartSucceededAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsEventTriggersEmitIceRestartFailedAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsEventTriggersEmitRoomIdleAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsEventTriggersEmitEventDeliveryGapAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsEventTriggersIceConsentTimeoutMsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsEventTriggersDominantSpeakerHoldMsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsEventTriggersDominantSpeakerMinIntervalMsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsEventTriggersDominantSpeakerSilenceDbovAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericIntAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsQueueSpecsQueueCapacityAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsQueueSpecsConnectTimeoutMsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsQueueSpecsWriteTimeoutMsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuEventsQueueSpecsReconnectBackoffMsAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuRestServerIsEnabledAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuRestServerWorkersPoolAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericSizeTAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuRestServerTlsIsEnabledAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericBoolAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuRestServerTlsCertificateFileAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

BufferDescriptor *
UfsrvConfigSfuRestServerTlsPrivateKeyAsString(int field_index, UfsrvConfigValue *value_ptr, BufferDescriptor *buffer_provided)
{
    return GenericCharPtrAsString(field_index, value_ptr, buffer_provided);
}

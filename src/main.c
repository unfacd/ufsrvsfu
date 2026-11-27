/**
 * @file main.c
 * @brief ufsrvsfu entry point — canonical ufsrv startup scaffolding.
 *
 * Config stores -> defaults -> CLI -> validator descriptor -> file processing ->
 * store population -> CLI overrides -> protocol startup. The generic helpers
 * come from ufsrvcorelib's main_utils; this file wires the host's symbols and
 * its single app-specific option (--base-port).
 */

#ifdef HAVE_CONFIG_UFSRVSFU_H
#include "config_ufsrvsfu.h"
#endif

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <time.h>

#include <uflib/buffer_descriptor/buffer_descriptor.h>
#include <uflib/version.h>
#include <ufsrv_core/command_console/command_console_thread.h>
#include <ufsrvcorelib/ufsrv_core/cli_configurator/ufsrv_cli_configurator.h>
#include <ufsrvcorelib/ufsrv_core/configfile_processor/configfile_processor.h>
#include <ufsrvcorelib/ufsrv_core/configfile_processor/configfile_validator_descriptor_type.h>
#include <ufsrvcorelib/ufsrv_console_script/ufsrv_console_script.h>
#include <ufsrvcorelib/ufsrv_core/main_utils.h>
#include <ufsrvcorelib/ufsrv_core/system/ufsrv_signals.h>
#include <ufsrvcorelib/ufsrv_core/ufsrv_utils.h>
#include <ufsrvcorelib/ufsrv_core/ufsrv_config/ufsrv_config.h>
#include <ufsrvcorelib/version.h>

#include "data_protocols.h"
#include "ufsrv_console_handlers.h"
#include <ufsrvcorelib/ufsrv_core/sfu_server/command/sfu_console_router.h>

#include "version.h"
#include "protocol_sfu.h"
#include "ufsrv_console_handlers.h"
#include "ufsrv_core/ufsrv_config/generated/ufsrv_config_accessor_decls_generated.h"
#include "ufsrv_core/ufsrv_config/ufsrv_config_host.h"
#include "generated/data_ufsrv_config_literal_to_field_map_priv_generated.h"

#include "data_config_symbols_core_priv.h"
#include "data_config_symbols_adjunct_priv.h"

#ifndef APP_NAME_INJECTED
# define APP_NAME_INJECTED "ufsrvsfu"
#endif

static void
sBootstrapConfigurationStores(void)
{
  BootstrapRuntimeConfigStore();
  BootstrapConfigurationFileConfiStore();
}

static void
sLoadConfigurationStoresDefaults(void)
{
  LoadConfigurationFileConfiStoreDefaults(false);
  LoadRuntimeConfigStoreDefaults(false);
}

static ConfFileSymbolTableEntry *
sProvideConfigFileCoreSymbolsMap(void)
{
  return &g_ufsrv_config_symbols[0];
}

static ConfFileSymbolTableEntry *
sProvideConfigFileAdjunctSymbolsMap(void)
{
  return &g_app_config_symbols[0];
}

static void
sTeardownConfigStores(void)
{
  UfsrvConfigRuntimeTeardown();

  for (int i = UFSRV_CONFIG_FIELD_COUNT; i-- > 0;) {
    UfsrvConfigFieldEntry *field = UfsrvConfigConfFileStoreInstance(i);
    if (field->lifecycle.on_teardown) field->lifecycle.on_teardown(i, &field->config);
  }
}

static UfsrvCommandConsole *s_console;

//  application seam before protocol runtime seam takes over
static bool
sBootstrapApplicationRuntimeContext(const CollectionDescriptor *listeners)
{
  if (!IsUfsrvListenersDescriptorValid(listeners, ProtocolsRegistry)) {
    syslog(LOG_ERR, "Invalid listener descriptor");
    return false;
  }

  InitSignals();

  if (!UfsrvConfigSslCommandConsoleIsEnabled()) return true;

  s_console = UfsrvCommandConsoleStart(UfsrvConsoleScriptResolve);
  if (!s_console) {
    syslog(LOG_ERR, "Could not start command console");
    return false;
  }

  return true;
}

/* Console routes need a running protocol, so they are attached after its init. */
static bool
sAttachConsoleRoutes(void)
{
  if (!s_console) return true;

  SfuConsoleRegisterHandlers();
  if (SfuCommandConsoleAttachResourceRouter(SfuProtocolServer(&ProtocolsRegistry[SFU_PROTOCOL_INDEX])) != 0) {
    syslog(LOG_ERR, "Could not start the /server console router");
    return false;
  }

  return true;
}

static bool
sParseSfuOptions(const UfsrvUnknownArgs *args, unsigned *base_port)
{
  for (size_t i = 0; i < args->count; i++) {
    const char *flag = args->args[i].flag;
    const char *value = args->args[i].value;
    if (strncmp(flag, "--base-port=", 12) == 0) {
      value = flag + 12;
    } else if (strcmp(flag, "--base-port") == 0 && !value && i + 1 < args->count) {
      value = args->args[++i].flag;
    }
    if (!value || *base_port || value[strspn(value, "0123456789")] != '\0') {
      fprintf(stderr, "Invalid SFU option: %s\n", flag);
      return false;
    }
    unsigned long parsed = strtoul(value, NULL, 10);
    if (parsed == 0 || parsed > 65535) {
      fputs("Base port must be between 1 and 65535\n", stderr);
      return false;
    }
    *base_port = (unsigned)parsed;
  }
  return true;
}

static void
sApplySfuCliOverrides(unsigned base_port)
{
  if (!base_port) return;

  UfsrvConfigFieldEntry *field = UfsrvConfigConfFileStoreInstance(UFSRV_CONFIG_FIELD_SFU_BASE_PORT);
  UfsrvConfigValue value = {.stored_value.int_val = base_port};
  field->lifecycle.on_value_available(UFSRV_CONFIG_FIELD_SFU_BASE_PORT, &value, UFSRV_CONFIG_SOURCE_CLI);
}

static int
sDumpConfiguration(const CommandLineArgsConfig *cli)
{
  BufferDescriptor runtime = {0};
  BufferDescriptor config = {0};
  int runtime_rc = JsonFormatRuntimeConfigStore(&runtime);
  int config_rc = JsonFormatConfigurationFileConfigStore(&config);
  int rc = EXIT_FAILURE;

  if (runtime_rc == 0 && config_rc == 0) {
    FILE *out = stdout;
    if (cli->dump_config_json_file && !cli->dump_config_json_path_is_default) {
      out = fopen(cli->dump_config_json_file, "w");
    }
    if (out && fprintf(out, "{\"runtime\":%s,\"config\":%s}\n", runtime.data, config.data) >= 0) {
      rc = EXIT_SUCCESS;
    }
    if (out && out != stdout && fclose(out) != 0) rc = EXIT_FAILURE;
  }
  if (rc != EXIT_SUCCESS) fputs("Could not dump configuration JSON\n", stderr);

  BufferDescriptorRelease(&config);
  BufferDescriptorRelease(&runtime);
  return rc;
}

static void
sStopProtocols(void)
{
  for (size_t i = HOST_PROTOCOL_COUNT; i-- > 0;) {
    const ProtocolCallbacks *callbacks = &ProtocolsRegistry[i].protocol_callbacks;
    if (callbacks->protocol_stop_callback) callbacks->protocol_stop_callback(&ProtocolsRegistry[i]);
  }
}

/* App run path: attach the console routes to the protocol that is now running,
 * wait for the shutdown signal, then unwind in reverse. */
static int
sRunApplication(void)
{
  int status = EXIT_SUCCESS;

  if (UfsrvConfigSfuIsEnabled() && !SfuProtocolServer(&ProtocolsRegistry[SFU_PROTOCOL_INDEX])) {
    syslog(LOG_ERR, "Could not start the SFU protocol");
    status = EXIT_FAILURE;
    goto cleanup;
  }

  if (UfsrvConfigSfuRestServerIsEnabled() && UfsrvConfigSfuRestServerTlsIsEnabled() &&
      !ProtocolsRegistry[REST_PROTOCOL_INDEX].protocol_data) {
    syslog(LOG_ERR, "Could not start the HTTPS REST listener");
    status = EXIT_FAILURE;
    goto cleanup;
  }

  if (!sAttachConsoleRoutes()) {
    status = EXIT_FAILURE;
    goto cleanup;
  }

  int received_signal;
  int wait_status = sigwait(UfsrvSignalControlSet(), &received_signal);
  if (wait_status != 0) {
    syslog(LOG_ERR, "Could not wait for shutdown signals: %s", strerror(wait_status));
    status = EXIT_FAILURE;
  }
cleanup:
  UfsrvConsoleScriptDestroy();
  UfsrvCommandConsoleStop(s_console);
  s_console = NULL;
  sStopProtocols();
  return status;
}

int
main(int argc, char *argv[])
{
  //IMPORTANT LOG_PERROR makes every syslog() write the same text to stderr as well causing double syslog entries: container's journald has an effective ForwardToSyslog=yes (/etc/systemd/journald.conf), so journald re-submits the stderr copy to /dev/log
  openlog(APP_NAME_INJECTED, LOG_NDELAY, LOG_DAEMON);

  sBootstrapConfigurationStores();
  sLoadConfigurationStoresDefaults();

  UfsrvConfigSetWhen(&(UfsrvConfigItem){.value.stored_value.int_val = (int64_t)time(NULL)}, UFSRV_CONFIG_SOURCE_RUNTIME);

  CommandLineArgsConfig cli = {0};
  cli.instance_id = -1;
  UfsrvConfigParseArgs(argc, argv, &cli);

  if (cli.help_requested) {
    UfsrvConfigPrintUsage(stdout, argv[0], "  --base-port PORT  Override the first router UDP port\n");
    UfsrvConfigArgsDestruct(&cli);
    sTeardownConfigStores();
    return EXIT_SUCCESS;
  }
  if (cli.version_requested) {
    printf("%s %s.%s (ufsrvcorelib %s)\nbuilt %s by %s\n",
           APP_NAME_INJECTED, UfsrvVersion(), UfsrvVersionInternal(), UfsrvCoreLibVersion(),
           UfsrvCompiledTimestamp(), UfsrvCompiledBy());
    UfsrvConfigArgsDestruct(&cli);
    sTeardownConfigStores();
    return EXIT_SUCCESS;
  }
  if (cli.result.state == UFSRV_ARGS_ERROR) {
    fprintf(stderr, "%s\n", cli.result.message);
    UfsrvConfigArgsDestruct(&cli);
    sTeardownConfigStores();
    return EXIT_FAILURE;
  }
  if (cli.sandbox_protocol || cli.cpu_affinity_verify_requested ||
      cli.server_process_mode == SERVER_PROCESS_MODE_DAEMON ||
      (cli.config_op_requested && cli.config_file_op == CLI_CONFIGFILE_OP_GENERATE)) {
    fputs("Requested option is unavailable for ufsrvsfu\n", stderr);
    UfsrvConfigArgsDestruct(&cli);
    sTeardownConfigStores();
    return EXIT_FAILURE;
  }

  unsigned base_port = 0;
  if (!sParseSfuOptions(&cli.unknown_args, &base_port)) {
    UfsrvConfigArgsDestruct(&cli);
    sTeardownConfigStores();
    return EXIT_FAILURE;
  }

  ConfigBootstrapCliDefaults(&cli);

  UfsrvConfigSetServerClass(&(UfsrvConfigItem){
      .value.stored_value.str_val = APP_NAME_INJECTED,
      .value.type_allocation_sz = sizeof(APP_NAME_INJECTED)},
      UFSRV_CONFIG_SOURCE_RUNTIME);

  ConfigFileValidatorDescriptor descriptor = {0};
  ConfigProvideValidatorDescriptor(&descriptor,
      cli.config_op_requested && cli.config_file_op == CLI_CONFIGFILE_OP_VERIFY_STRICT,
      CONFIG_UFSRVSFU_CONFIGFILE_ADJUNCT_SCHEMA,
      ConfigValidationFinding);
  descriptor.core_symbols              = sProvideConfigFileCoreSymbolsMap();
  descriptor.adjunct_symbols           = sProvideConfigFileAdjunctSymbolsMap();
  descriptor.associative_lookup_map    = ufsrv_config_key_map;
  descriptor.associative_lookup_map_sz = UFSRV_CONFIG_KEY_MAP_COUNT;
  ConfigProcessFile(&descriptor);

  if (cli.config_op_requested) {
    puts("Configuration valid");
    UfsrvConfigArgsDestruct(&cli);
    sTeardownConfigStores();
    return EXIT_SUCCESS;
  }

  ConfigPopulateConfFileStoreFromLua(sProvideConfigFileCoreSymbolsMap());
  ConfigPopulateConfFileStoreFromLua(sProvideConfigFileAdjunctSymbolsMap());

  ConfigInjectOverridingCliArguments(&cli);
  sApplySfuCliOverrides(base_port);

  if (cli.dump_config_json_requested) {
    const int dump_rc = sDumpConfiguration(&cli);
    UfsrvConfigArgsDestruct(&cli);
    sTeardownConfigStores();
    return dump_rc;
  }

  UfsrvConfigArgsDestruct(&cli);

  int result;
  CollectionDescriptor listeners = UfsrvConfigListeners();
  if (!sBootstrapApplicationRuntimeContext(&listeners)) {
    result = EXIT_FAILURE;
  } else {
    syslog(LOG_INFO, "Starting %s %s.%s (ufsrvcorelib %s), built %s by %s",
           APP_NAME_INJECTED, UfsrvVersion(), UfsrvVersionInternal(), UfsrvCoreLibVersion(), UfsrvCompiledTimestamp(), UfsrvCompiledBy());

    ProtocolsRegistry[SFU_PROTOCOL_INDEX].protocol_controls.is_enabled  = UfsrvConfigSfuIsEnabled() ? 1 : 0;
    ProtocolsRegistry[REST_PROTOCOL_INDEX].protocol_controls.is_enabled = UfsrvConfigSfuRestServerIsEnabled() ? 1 : 0;

    if (UfsrvConfigSfuRestServerIsEnabled() &&
        (UfsrvConfigSfuSignallingIsEnabled() || UfsrvConfigSfuRestServerTlsIsEnabled())) {
      ConfigFinalizeSensitiveConfig();
    }
    InitProtocolsForUfsrv(ProtocolsRegistry, HOST_PROTOCOL_COUNT);

    result = sRunApplication();
  }

  sTeardownConfigStores();
  closelog();
  return result;
}

/**
 * @file utils_console_handlers.c
 * @brief ufsrvsfu command-console handlers, registered with the corelib
 *        dispatch tree.
 */

#include "ufsrv_console_handlers.h"

#include <ufsrv_core/protocol/protocol.h>

#include "protocol_index_enum.h"
#include "protocol_sfu.h"

#include <stdio.h>
#include <stdlib.h>

#include <uflib/buffer_descriptor/buffer_descriptor.h>
#include <uflib/version.h>
#include <ufsrvcorelib/ufsrv_console_script/ufsrv_console_script.h>
#include <ufsrvcorelib/ufsrv_core/ufsrv_config/ufsrv_config_host.h>
#include <ufsrvcorelib/ufsrv_core/sfu_server/command/sfu_console_router.h>
#include <ufsrvcorelib/version.h>

#include "version.h"

#ifndef APP_NAME_INJECTED
# define APP_NAME_INJECTED "ufsrvsfu"
#endif

static BufferDescriptor *
sLiveBuffer(BufferDescriptor *buffer_provided)
{
  if (buffer_provided) return buffer_provided;

  buffer_provided = calloc(1, sizeof(BufferDescriptor));
  if (!buffer_provided) return NULL;

  BufferDescriptorInit(buffer_provided, 256);
  if (!buffer_provided->data) {
    free(buffer_provided);
    return NULL;
  }

  return buffer_provided;
}

/**
 * Shared body of the /internals/config handlers, following the ufsrvapi
 * pattern: format the store into the console's buffer, allocating a live one
 * only when the caller passed none.
 */
static BufferDescriptor *
sConfigStoreGet(ScriptHandlerContext *ctx, int (*formatter)(BufferDescriptor *))
{
  BufferDescriptor *out = sLiveBuffer(ctx->buffer);
  if (!out) return NULL;

  if (formatter(out) != 0) {
    if (out != ctx->buffer) {
      BufferDescriptorRelease(out);
      free(out);
    }
    return NULL;
  }
  return out;
}

static BufferDescriptor *
SfuConsoleConfigRuntimeOnGet(ScriptHandlerContext *ctx)
{
  return sConfigStoreGet(ctx, JsonFormatRuntimeConfigStore);
}

static BufferDescriptor *
SfuConsoleConfigConfigFileOnGet(ScriptHandlerContext *ctx)
{
  return sConfigStoreGet(ctx, JsonFormatConfigurationFileConfigStore);
}

static BufferDescriptor *
SfuConsoleVersionSelfOnGet(ScriptHandlerContext *ctx)
{
  BufferDescriptor *out = sLiveBuffer(ctx->buffer);
  if (!out) return NULL;

  BufferDescriptorAppendFormatted(out,
      "{\"name\":\"%s\",\"version\":\"%s\",\"internal\":\"%s\",\"compiled\":\"%s\",\"by\":\"%s\"}",
      APP_NAME_INJECTED, UfsrvVersion(), UfsrvVersionInternal(),
      UfsrvCompiledTimestamp(), UfsrvCompiledBy());
  return out;
}

static BufferDescriptor *
SfuConsoleLinkedLibsOnGet(ScriptHandlerContext *ctx)
{
  BufferDescriptor *out = sLiveBuffer(ctx->buffer);
  if (!out) return NULL;

  BufferDescriptorAppendFormatted(out, "{\"uflib\":\"%s\",\"ufsrvcorelib\":\"%s\"}",
      UfsrvUfLibVersion(), UfsrvCoreLibVersion());
  return out;
}

/**
 * /server owns everything past the stem and resolves it through the SFU
 * server's own resource router: /server/shards and /server/shard/<index>.
 */
static BufferDescriptor *
SfuConsoleServerOnGet(ScriptHandlerContext *ctx)
{
  BufferDescriptor *out = sLiveBuffer(ctx->buffer);
  if (!out) return NULL;

  return SfuCommandConsoleRouteResource(SfuProtocolServer(ProtocolGet(SFU_PROTOCOL_INDEX)), "GET",
                                 ctx->stemmed_path ? ctx->stemmed_path : "", out);
}

static BufferDescriptor *
SfuConsoleServerOnPut(ScriptHandlerContext *ctx)
{
  BufferDescriptor *out = sLiveBuffer(ctx->buffer);
  if (!out) return NULL;

  return SfuCommandConsoleRouteResource(SfuProtocolServer(ProtocolGet(SFU_PROTOCOL_INDEX)), "PUT",
                                 ctx->stemmed_path ? ctx->stemmed_path : "", out);
}

static BufferDescriptor *
SfuConsoleServerUnsupported(ScriptHandlerContext *ctx)
{
  BufferDescriptor *out = sLiveBuffer(ctx->buffer);
  if (!out) return NULL;

  BufferDescriptorAppendFormatted(out, "{\"error\":\"method not allowed\"}");
  return out;
}

void
SfuConsoleRegisterHandlers(void)
{
  UfsrvConsoleScriptHandler h = {0};

  h.on_get = SfuConsoleVersionSelfOnGet;
  h.methods = UFSRV_CONSOLE_METHOD_GET;
  UfsrvConsoleScriptRegister("/internals/version/self", "server binary version", &h);

  h.on_get = SfuConsoleLinkedLibsOnGet;
  h.methods = UFSRV_CONSOLE_METHOD_GET;
  UfsrvConsoleScriptRegister("/internals/version/linked_libs", "linked uf** library versions", &h);

  h.on_get = SfuConsoleConfigRuntimeOnGet;
  h.methods = UFSRV_CONSOLE_METHOD_GET;
  UfsrvConsoleScriptRegister("/internals/config/runtime", "runtime config", &h);

  h.on_get = SfuConsoleConfigConfigFileOnGet;
  h.methods = UFSRV_CONSOLE_METHOD_GET;
  UfsrvConsoleScriptRegister("/internals/config/config_file", "config file", &h);

  h.on_get = SfuConsoleServerOnGet;
  h.on_del = SfuConsoleServerUnsupported;
  h.on_put = SfuConsoleServerOnPut;
  h.methods = UFSRV_CONSOLE_METHOD_GET | UFSRV_CONSOLE_METHOD_DEL | UFSRV_CONSOLE_METHOD_PUT;
  h.options.is_stemmed = true; /* sub-router: owns everything past /server */
  UfsrvConsoleScriptRegister("/server", "sfu server shards", &h);
}

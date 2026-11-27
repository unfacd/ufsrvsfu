/**
 * @file protocol_rest.c
 * @brief REST protocol init: route table, one RestSession per worker, then the server.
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

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <unistd.h>

#include <ufsrvcorelib/ufsrv_core/http/h_handler.h>
#include <ufsrvcorelib/ufsrv_core/http/http_session.h>
#include <ufsrvcorelib/ufsrv_core/http/request.h>
#include <ufsrvcorelib/ufsrv_core/http/response.h>
#include <ufsrvcorelib/ufsrv_core/http/utils_protocol_http.h>
#include <ufsrvcorelib/ufsrv_core/rest_server/rest_protocol_data_type.h>
#include <ufsrvcorelib/ufsrv_core/rest_server/rest_server.h>
#include <ufsrvcorelib/ufsrv_core/session/session_io.h>
#include <ufsrvcorelib/ufsrv_core/session/sessions_utils.h>
#include <ufsrvcorelib/ufsrv_core/ufsrv_utils.h>

#include "protocol_rest.h"
#include "protocol_rest_routes.h"
#include "ufsrv_core/ufsrv_config/generated/ufsrv_config_accessor_decls_generated.h"

enum { REST_MAX_POST = 1024 * 1024, REST_MAX_FILE = 1024 * 1024 * 1024 };

typedef struct {
  RestProtocolData rest;
  SfuSignalingSessions *signaling;
} SfuRestProtocolData;

SfuSignalingSessions *
RestProtocolSignalingSessions(InstanceHolderForSession *holder)
{
  const UfsrvSession *session = GetInstance(holder);
  const Protocol *protocol = (const Protocol *)session->protocol_type_data;
  if (!protocol || !protocol->protocol_data) return NULL;
  return ((SfuRestProtocolData *)protocol->protocol_data)->signaling;
}

static RestProtocolData *
sProtocolData(const Protocol *protocol)
{
  return (RestProtocolData *)protocol->protocol_data;
}

static UfsrvRestServer *
sOnboardRestServer(const UfsrvRestServerSpecs *specs)
{
  if (!UfsrvConfigSfuRestServerTlsIsEnabled()) return UfsrvRestServerOnboard(specs);

  const char *certificate = UfsrvConfigSfuRestServerTlsCertificateFile();
  const char *key = UfsrvConfigSfuRestServerTlsPrivateKey();
  if (!certificate || !*certificate || !key || !*key) {
    syslog(LOG_ERR, "%s: REST TLS requires a certificate file and a decryptable private key", __func__);
    return NULL;
  }
  if (*certificate == '/') return UfsrvRestServerOnboardTls(specs, certificate, key);

  const char *config_dir = UfsrvConfigConfigDir();
  if (!config_dir || !*config_dir) return NULL;
  size_t length = strlen(config_dir) + sizeof("/etc/") + strlen(certificate);
  char *path = malloc(length);
  if (!path) return NULL;
  snprintf(path, length, "%s/etc/%s", config_dir, certificate);
  UfsrvRestServer *server = UfsrvRestServerOnboardTls(specs, path, key);
  free(path);
  return server;
}

static const UfsrvListenerDescriptor *
sListener(const Protocol *protocol)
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

static void
sFreeRoutes(void *routes)
{
  onion_handler_free(routes);
}

static onion_connection_status
sAuthInspect(InstanceHolderForSession *holder, void *priv, onion_request *request, onion_response *response)
{
  const char *path = onion_request_get_fullpath(request);

  syslog(LOG_NOTICE, "%s {pid:'%lu'}: method:'%u', path:'%s'", __func__, pthread_self(),
         (unsigned)(onion_request_get_flags(request) & OR_METHODS), path ? path : "*");

  return onion_handler_handle(holder, priv, request, response);
}

static onion_handler *
sRestAuth(void *context, onion_handler *next)
{
  (void)context;

  return onion_handler_new(sAuthInspect, next, sFreeRoutes);
}

static void
sDropSessions(RestSession *sessions, size_t count)
{
  for (size_t i = 0; i < count; ++i) RestSessionDeinit(&sessions[i]);
  free(sessions);
}

UFSRVResult *
RestProtocolMsgCallback(InstanceHolderForSession *holder, SocketMessage *message, unsigned flags, size_t extra)
{
  (void)extra;
  UfsrvSession *ufsrv = GetInstance(holder);
  RestSession *rest = (RestSession *)ufsrv;
  HttpSession *http = &rest->http;
  onion_request *request = HttpSessionGetRequest(http);
  onion_response *response = HttpSessionGetResponse(http);
  UFSRVResult *result = UFSRV_SESSION_RESULT_PTR(ufsrv);

  ssize_t amount = ReadFromSocketNonQueued(holder, message, flags);
  if (amount <= 0) {
    bool closed = amount == 0 || message->sm_errno == SOCKMSG_SMERRNO_PEERCLOSED;
    DestructSocketMessage(message);
    result->result_type = RESULT_TYPE_ERR;
    result->result_code = closed ? RESCODE_IO_CONNECTIONCLOSED : RESCODE_IO_POLLERROR;
    result->result_user_data = NULL;
    return result;
  }

  onion_connection_status status = onion_request_write(request, (const char *)message->_processed_msg,
                                                       message->processed_msg_size);
  DestructSocketMessage(message);
  if (status == OCS_NEED_MORE_DATA) {
    result->result_type = RESULT_TYPE_SUCCESS;
    result->result_code = RESCODE_IO_FRAGMENTATION;
    result->result_user_data = NULL;
    return result;
  }
  if (status != OCS_REQUEST_READY) {
    result->result_type = RESULT_TYPE_ERR;
    result->result_code = RESCODE_PROTOCOL_DATA;
    result->result_user_data = NULL;
    return result;
  }

  if (!onion_request_get_path(request) && onion_request_get_fullpath(request)) {
    onion_request_polish(request);
  }

  onion_response_initialise(holder);
  const Protocol *protocol = (const Protocol *)ufsrv->protocol_type_data;
  RestProtocolData *data = sProtocolData(protocol);
  HttpProtocolDispatch(data->http, holder, request, response);
  int kept = onion_response_free(holder, response);
  if (kept == OCS_KEEP_ALIVE && request->headers) {
    onion_request_clean(request);
    HttpSessionClearJson(http);
  }
  result->result_type = RESULT_TYPE_SUCCESS;
  result->result_code = RESCODE_IO_MSGPARSED;
  result->result_user_data = (void *)(intptr_t)kept;
  return result;
}

UFSRVResult *
RestProtocolInit(const Protocol *protocol)
{
  if (sProtocolData(protocol)) return _ufsrv_result_generic_success;

  const UfsrvListenerDescriptor *listener = sListener(protocol);
  if (!listener || !listener->bind_address || !listener->port) return _ufsrv_result_generic_error;

  size_t workers = UfsrvConfigSfuRestServerWorkersPool();
  size_t blocksz = UfsrvConfigBufferSizesIncomingBufferSize();
  if (!workers || !blocksz) {
    syslog(LOG_ERR, "%s: worker count or incoming buffer size is unset", __func__);
    return _ufsrv_result_generic_error;
  }

  ProtocolHttp *http = HttpProtocolCreate(REST_MAX_POST, REST_MAX_FILE);
  if (!http || !RestProtocolAddRoutes(http) || !HttpProtocolSetAuth(http, sRestAuth, NULL)) {
    syslog(LOG_ERR, "%s: could not build the route table", __func__);
    HttpProtocolDestroy(http);
    return _ufsrv_result_generic_error;
  }

  RestSession *sessions = calloc(workers, sizeof(*sessions));
  if (!sessions) {
    HttpProtocolDestroy(http);
    return _ufsrv_result_generic_error;
  }
  for (size_t i = 0; i < workers; ++i) {
    if (RestSessionInit(&sessions[i], protocol, blocksz, REST_MAX_POST, REST_MAX_FILE)) continue;
    sDropSessions(sessions, i);
    HttpProtocolDestroy(http);
    return _ufsrv_result_generic_error;
  }

  UfsrvRestServerSpecs specs = {
    .worker_count = workers,
    .bind_host = listener->bind_address,
    .port = listener->port,
    .protocol = protocol,
    .sessions = sessions,
  };
  UfsrvRestServer *server = sOnboardRestServer(&specs);
  SfuRestProtocolData *owned = calloc(1, sizeof *owned);
  if (!server || !owned) {
    UfsrvRestServerStop(server);
    sDropSessions(sessions, workers);
    HttpProtocolDestroy(http);
    free(owned);
    return _ufsrv_result_generic_error;
  }
  RestProtocolData *data = &owned->rest;
  if (UfsrvConfigSfuSignallingIsEnabled()) {
    owned->signaling = ConferenceSignalingSessionsCreate();
  }
  data->server = server;
  data->http = http;
  data->sessions = sessions;
  data->worker_count = workers;
  _ASSIGN_PROTOCOL_TYPE_DATA((Protocol *)protocol, data);

  if (!UfsrvRestServerStart(server)) {
    _ASSIGN_PROTOCOL_TYPE_DATA((Protocol *)protocol, NULL);
    UfsrvRestServerStop(server);
    sDropSessions(sessions, workers);
    HttpProtocolDestroy(http);
    SfuSignalingSessionsDestroy(owned->signaling);
    free(owned);

    return _ufsrv_result_generic_error;
  }

  syslog(LOG_INFO, "%s: protocol:'%s', workers:'%zu', port:'%u'", __func__, protocol->protocol_name, workers, listener->port);
  return _ufsrv_result_generic_success;
}

void
RestProtocolStop(const Protocol *protocol)
{
  RestProtocolData *data = sProtocolData(protocol);
  if (!data) return;

  UfsrvRestServerStop(data->server);
  HttpProtocolDestroy(data->http);
  sDropSessions(data->sessions, data->worker_count);
  _ASSIGN_PROTOCOL_TYPE_DATA((Protocol *)protocol, NULL);
  SfuRestProtocolData *owned = (SfuRestProtocolData *)data;
  SfuSignalingSessionsDestroy(owned->signaling);
  free(owned);
}

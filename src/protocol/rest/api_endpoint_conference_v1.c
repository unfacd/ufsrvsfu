/**
 * @file api_endpoint_conference_v1.c
 * @brief api_endpoint_conference_v1
 *
 * Copyright (C) 2015-2026  unfacd works
 *
 * This file is part of ufsrvsfu source code.
 * Created by ayman on 23/11/2026.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <syslog.h>
#include <time.h>

#include <openssl/rand.h>

#include <ufsrvcorelib/ufsrv_core/jwt/jwt.h>
#include <ufsrvcorelib/ufsrv_core/protocol/protocol.h>
#include <ufsrvcorelib/ufsrv_core/http/h_handler.h>
#include <ufsrvcorelib/ufsrv_core/http/request.h>
#include <ufsrvcorelib/ufsrv_core/http/response.h>
#include <ufsrvcorelib/ufsrv_core/http/vector.h>

#include "api_endpoint_v1.h"
#include "protocol_rest.h"
#include "protocol_index_enum.h"
#include "protocol_sfu.h"
#include "ufsrv_core/ufsrv_config/generated/ufsrv_config_accessor_decls_generated.h"

static onion_connection_status
sConferenceJson(InstanceHolderForSession *holder, onion_response *response, int status, const char *body)
{
  const size_t length = strlen(body);
  onion_response_set_code(response, status);
  onion_response_set_content_type(response, "application/json");
  onion_response_set_header(response, "Cache-Control", "no-store");
  onion_response_set_length(response, length);
  onion_response_write(holder, response, body, length);
  return OCS_PROCESSED;
}

static onion_connection_status
sSignalingDisabled(InstanceHolderForSession *holder, onion_response *response)
{
  return sConferenceJson(holder, response, HTTP_NOT_IMPLEMENTED, "{\"error\":\"signaling_disabled\"}");
}

static void
sHexId(char out[33], const unsigned char bytes[16])
{
  static const char digits[] = "0123456789abcdef";
  for (size_t i = 0; i < 16; ++i) {
    out[2 * i] = digits[bytes[i] >> 4];
    out[2 * i + 1] = digits[bytes[i] & 15];
  }
  out[32] = '\0';
}

//this a temporary endpoint to aid with signalling scaffolding. Ideally, the signalling  backend for the client will issue grant and r
REST_ENDPOINT_V1(CONFERENCE_GRANT)
{
  (void)priv;
  if (!UfsrvConfigSfuSignallingIsEnabled()) return sSignalingDisabled(holder, response);
  if ((onion_request_get_flags(request) & OR_METHODS) != OR_POST) {
    onion_response_set_header(response, "Allow", "POST");
    return sConferenceJson(holder, response, 405, "{\"error\":\"method_not_allowed\"}");
  }

  static const char unavailable[] = "{\"error\":\"grant_unavailable\"}";

  const char *issuer = UfsrvConfigSfuSignallingGrantIssuer();
  const char *audience = UfsrvConfigSfuSignallingGrantAudience();
  const char *origin = UfsrvConfigSfuSignallingGrantOriginUrl();
  const char *pem = UfsrvConfigSfuSignallingJwtGrantKey();
  if (!issuer || !*issuer || !audience || !*audience || !origin || !*origin || !pem || !*pem) {
    return sConferenceJson(holder, response, 503, unavailable);
  }

  const time_t now = time(NULL);
  unsigned char random[32];
  if (now < 0 || RAND_bytes(random, sizeof random) != 1) {
    return sConferenceJson(holder, response, 503, unavailable);
  }

  char conference_id[33], subject[33];
  sHexId(conference_id, random);
  sHexId(subject, random + 16);

  json_object *claims = json_object_new_object();
  if (!claims) return sConferenceJson(holder, response, 503, unavailable);
  json_object_object_add(claims, "iss", json_object_new_string(issuer));
  json_object_object_add(claims, "aud", json_object_new_string(audience));
  json_object_object_add(claims, "sub", json_object_new_string(subject));
  json_object_object_add(claims, "conference_id", json_object_new_string(conference_id));
  json_object_object_add(claims, "iat", json_object_new_int64(now));
  json_object_object_add(claims, "exp", json_object_new_int64(now + 300));
  json_object_object_add(claims, "scope",
                         json_object_new_string("conference:start conference:join media:publish media:subscribe"));

  char *token = JwtMintEd25519FromPem(pem, 0, claims, NULL, 0);
  json_object_put(claims);
  if (!token) return sConferenceJson(holder, response, 503, unavailable);

  json_object *document = json_object_new_object();
  if (!document) {
    free(token);
    return sConferenceJson(holder, response, 503, unavailable);
  }
  json_object_object_add(document, "conferenceId", json_object_new_string(conference_id));
  json_object_object_add(document, "sfuUrl", json_object_new_string(origin));
  json_object_object_add(document, "grant", json_object_new_string(token));
  free(token);

  const char *body = json_object_to_json_string_ext(document, JSON_C_TO_STRING_PLAIN);
  const onion_connection_status status = body ? sConferenceJson(holder, response, 200, body)
                                             : sConferenceJson(holder, response, 503, unavailable);
  json_object_put(document);
  return status;
}

SfuSignalingSessions *
ConferenceSignalingSessionsCreate(void)
{
  const char *pem = UfsrvConfigSfuSignallingJwtGrantKey();
  if (!pem || !*pem) return NULL;
  char error[160] = {0};
  char *public_key = JwtEd25519PublicFromPem(pem, 0, error, sizeof error);
  if (!public_key) {
    syslog(LOG_ERR, "%s: %s", __func__, error);
    return NULL;
  }
  SfuSignalingSessions *sessions = SfuSignalingSessionsCreate(public_key, UfsrvConfigSfuSignallingGrantIssuer(),
                                                            UfsrvConfigSfuSignallingGrantAudience(), error, sizeof error);
  free(public_key);
  if (!sessions) syslog(LOG_ERR, "%s: %s", __func__, error);
  return sessions;
}

static json_object *
sSignalingRequest(onion_request *request, size_t fields, size_t limit)
{
  const char *type = onion_request_get_header(request, "Content-Type");
  static const char json_type[] = "application/json";
  if (!type || strncasecmp(type, json_type, sizeof json_type - 1) != 0 ||
      (type[sizeof json_type - 1] && type[sizeof json_type - 1] != ';')) return NULL;
  const onion_block *body = onion_request_get_data(request);
  if (!body) return NULL;
  const off_t length = onion_block_size(body);
  if (length <= 0 || (size_t)length > limit) return NULL;

  json_tokener *parser = json_tokener_new();
  if (!parser) return NULL;
  json_tokener_set_flags(parser, JSON_TOKENER_STRICT);
  json_object *value = json_tokener_parse_ex(parser, onion_block_data(body), (int)length);
  const bool valid = json_tokener_get_error(parser) == json_tokener_success &&
                     json_object_is_type(value, json_type_object) && (size_t)json_object_object_length(value) == fields;
  json_tokener_free(parser);
  if (valid) return value;
  json_object_put(value);
  return NULL;
}

static const char *
sSignalingString(json_object *body, const char *field)
{
  json_object *value = json_object_object_get(body, field);
  if (!json_object_is_type(value, json_type_string)) return NULL;
  const char *text = json_object_get_string(value);
  return strlen(text) == (size_t)json_object_get_string_len(value) ? text : NULL;
}

static onion_connection_status
sSignalingError(InstanceHolderForSession *holder, onion_response *response,
                 SfuSignalingSessionStatus status, const char *invalid)
{
  switch (status) {
    case SFU_SIGNALING_SESSION_INVALID:
      return sConferenceJson(holder, response, 400, invalid);
    case SFU_SIGNALING_SESSION_UNAUTHORIZED:
      onion_response_set_header(response, "WWW-Authenticate", "Bearer");
      return sConferenceJson(holder, response, 401, "{\"error\":\"invalid_grant\"}");
    case SFU_SIGNALING_SESSION_FORBIDDEN:
      return sConferenceJson(holder, response, 403, "{\"error\":\"insufficient_scope\"}");
    case SFU_SIGNALING_SESSION_NOT_FOUND:
      return sConferenceJson(holder, response, 404, "{\"error\":\"resource_not_found\"}");
    case SFU_SIGNALING_SESSION_CONFLICT:
      return sConferenceJson(holder, response, 409, "{\"error\":\"revision_conflict\"}");
    default:
      return sConferenceJson(holder, response, 503, "{\"error\":\"signaling_unavailable\"}");
  }
}

static bool
sConferenceId(onion_request *request, char out[SFU_GRANT_ID_MAX + 1])
{
  static const char prefix[] = "/v1/sfu/signaling/conferences/";
  const char *path = onion_request_get_fullpath(request);
  const char *id = path && strncmp(path, prefix, sizeof prefix - 1) == 0 ? path + sizeof prefix - 1 : NULL;
  const size_t length = id ? strcspn(id, "/") : 0;
  if (!length || length > SFU_GRANT_ID_MAX) return false;
  memcpy(out, id, length);
  out[length] = 0;
  return true;
}

REST_ENDPOINT_V1(CONFERENCE_OPEN_SESSION)
{
  (void)priv;
  if (!UfsrvConfigSfuSignallingIsEnabled()) return sSignalingDisabled(holder, response);
  if ((onion_request_get_flags(request) & OR_METHODS) != OR_POST) {
    onion_response_set_header(response, "Allow", "POST");
    return sConferenceJson(holder, response, 405, "{\"error\":\"method_not_allowed\"}");
  }

  char conference_id[SFU_GRANT_ID_MAX + 1];
  if (!sConferenceId(request, conference_id)) {
    return sConferenceJson(holder, response, 404, "{\"error\":\"resource_not_found\"}");
  }

  json_object *body = sSignalingRequest(request, 2, 4096);
  const char *role = sSignalingString(body, "role");
  const char *key = sSignalingString(body, "idempotencyKey");
  if (!role || (strcmp(role, "publisher") != 0 && strcmp(role, "subscriber") != 0) || !key) {
    json_object_put(body);
    return sConferenceJson(holder, response, 400, "{\"error\":\"invalid_session\"}");
  }

  SfuSignalingSession session;
  const char *authorization = onion_request_get_header(request, "Authorization");
  const SfuSignalingRole requested = strcmp(role, "publisher") == 0
                                        ? SFU_SIGNALING_PUBLISHER : SFU_SIGNALING_SUBSCRIBER;
  const SfuSignalingSessionStatus status = SfuSignalingOpenSession(RestProtocolSignalingSessions(holder),
                                                                   authorization, conference_id, requested,
                                                                   key, &session);
  json_object_put(body);

  if (status == SFU_SIGNALING_SESSION_CREATED) {
    char result[96];
    snprintf(result, sizeof result, "{\"sessionId\":\"%s\",\"nextRevision\":1}", session.session_id);
    return sConferenceJson(holder, response, 201, result);
  }
  if (status == SFU_SIGNALING_SESSION_CONFLICT) {
    return sConferenceJson(holder, response, 409, "{\"error\":\"idempotency_conflict\"}");
  }
  return sSignalingError(holder, response, status, "{\"error\":\"invalid_idempotency_key\"}");
}


static bool
sSessionId(onion_request *request, char out[SFU_SIGNALING_SESSION_ID_LENGTH + 1])
{
  static const char prefix[] = "/v1/sfu/signaling/sessions/";
  const char *path = onion_request_get_fullpath(request);
  const char *id = path && strncmp(path, prefix, sizeof prefix - 1) == 0 ? path + sizeof prefix - 1 : NULL;
  if (!id || strcspn(id, "/") != SFU_SIGNALING_SESSION_ID_LENGTH) return false;
  memcpy(out, id, SFU_SIGNALING_SESSION_ID_LENGTH);
  out[SFU_SIGNALING_SESSION_ID_LENGTH] = 0;
  return true;
}

REST_ENDPOINT_V1(CONFERENCE_CLOSE_SESSION)
{
  (void)priv;
  if (!UfsrvConfigSfuSignallingIsEnabled()) return sSignalingDisabled(holder, response);
  if ((onion_request_get_flags(request) & OR_METHODS) != OR_DELETE) {
    onion_response_set_header(response, "Allow", "DELETE");
    return sConferenceJson(holder, response, 405, "{\"error\":\"method_not_allowed\"}");
  }

  char session_id[SFU_SIGNALING_SESSION_ID_LENGTH + 1];
  if (!sSessionId(request, session_id)) {
    return sConferenceJson(holder, response, 404, "{\"error\":\"resource_not_found\"}");
  }

  const SfuSignalingSessionStatus status =
      SfuSignalingCloseSession(RestProtocolSignalingSessions(holder), SfuProtocolServer(ProtocolGet(SFU_PROTOCOL_INDEX)),
                                onion_request_get_header(request, "Authorization"), session_id);
  if (status != SFU_SIGNALING_SESSION_CLOSED) {
    return sSignalingError(holder, response, status, "{\"error\":\"invalid_session\"}");
  }
  onion_response_set_code(response, 204);
  onion_response_set_header(response, "Cache-Control", "no-store");
  return OCS_PROCESSED;
}

REST_ENDPOINT_V1(CONFERENCE_SESSION_OFFER)
{
  (void)priv;
  if (!UfsrvConfigSfuSignallingIsEnabled()) return sSignalingDisabled(holder, response);
  if ((onion_request_get_flags(request) & OR_METHODS) != OR_POST) {
    onion_response_set_header(response, "Allow", "POST");
    return sConferenceJson(holder, response, 405, "{\"error\":\"method_not_allowed\"}");
  }

  char session_id[SFU_SIGNALING_SESSION_ID_LENGTH + 1];
  if (!sSessionId(request, session_id)) {
    return sConferenceJson(holder, response, 404, "{\"error\":\"resource_not_found\"}");
  }

  static const char invalid[] = "{\"error\":\"invalid_offer\"}";
  /* A single SDP byte can take six JSON bytes as a Unicode escape. */
  json_object *body = sSignalingRequest(request, 4, 6u * SFU_SIGNALING_SDP_LIMIT + 4096u);
  const char *type = sSignalingString(body, "type");
  const char *sdp = sSignalingString(body, "sdp");
  json_object *revision_field = json_object_object_get(body, "revision");
  json_object *subscriptions = json_object_object_get(body, "subscriptions");
  const uint64_t revision = json_object_get_uint64(revision_field);
  if (!type || strcmp(type, "offer") != 0 || !sdp ||
      !json_object_is_type(revision_field, json_type_int) || json_object_get_int64(revision_field) < 1 ||
      !json_object_is_type(subscriptions, json_type_object)) {
    json_object_put(body);
    return sConferenceJson(holder, response, 400, invalid);
  }

  SfuSignalingSubscription bindings[32];
  size_t count = 0;
  json_object_object_foreach(subscriptions, mid, publication) {
    const char *id = json_object_is_type(publication, json_type_string) ? json_object_get_string(publication) : NULL;
    if (count == sizeof bindings / sizeof bindings[0] || !id ||
        strlen(id) != (size_t)json_object_get_string_len(publication)) {
      json_object_put(body);
      return sConferenceJson(holder, response, 400, invalid);
    }
    bindings[count++] = (SfuSignalingSubscription){.mid = mid, .publication_id = id};
  }

  char *answer = NULL;
  SfuServer *server = SfuProtocolServer(ProtocolGet(SFU_PROTOCOL_INDEX));
  const SfuSignalingSessionStatus status =
      SfuSignalingApplyOffer(RestProtocolSignalingSessions(holder), server,
                             onion_request_get_header(request, "Authorization"),
                             session_id, revision, sdp, bindings, count, &answer);
  json_object_put(body);
  if (status != SFU_SIGNALING_SESSION_OFFER_APPLIED) return sSignalingError(holder, response, status, invalid);

  json_object *result = json_object_new_object();
  json_object *description = json_object_new_string(answer);
  free(answer);
  if (!result || !description) {
    json_object_put(result);
    json_object_put(description);
    return sSignalingError(holder, response, SFU_SIGNALING_SESSION_UNAVAILABLE, invalid);
  }
  json_object_object_add(result, "type", json_object_new_string("answer"));
  json_object_object_add(result, "revision", json_object_new_uint64(revision));
  json_object_object_add(result, "sdp", description);
  const char *encoded = json_object_to_json_string_ext(result, JSON_C_TO_STRING_PLAIN);
  const onion_connection_status written = encoded ? sConferenceJson(holder, response, 200, encoded)
      : sSignalingError(holder, response, SFU_SIGNALING_SESSION_UNAVAILABLE, invalid);
  json_object_put(result);
  return written;
}

static json_object *
sPublicationsJson(const SfuSignalingPublication *items, size_t count)
{
  json_object *result = json_object_new_object();
  json_object *list = json_object_new_array();
  if (!result || !list) {
    json_object_put(list);
    json_object_put(result);
    return NULL;
  }
  json_object_object_add(result, "publications", list);
  for (size_t i = 0; i < count; ++i) {
    json_object *item = json_object_new_object();
    json_object *id = json_object_new_string(items[i].publication_id);
    json_object *publisher = json_object_new_string(items[i].publisher_id);
    json_object *kind = json_object_new_string(items[i].kind == SFU_TRACK_AUDIO ? "audio" : "video");
    if (!item || !id || !publisher || !kind || json_object_array_add(list, item) != 0) {
      json_object_put(item);
      json_object_put(id);
      json_object_put(publisher);
      json_object_put(kind);
      json_object_put(result);
      return NULL;
    }
    json_object_object_add(item, "publicationId", id);
    json_object_object_add(item, "publisherId", publisher);
    json_object_object_add(item, "kind", kind);
  }
  return result;
}

REST_ENDPOINT_V1(CONFERENCE_PUBLICATIONS)
{
  (void)priv;
  if (!UfsrvConfigSfuSignallingIsEnabled()) return sSignalingDisabled(holder, response);
  if ((onion_request_get_flags(request) & OR_METHODS) != OR_GET) {
    onion_response_set_header(response, "Allow", "GET");
    return sConferenceJson(holder, response, 405, "{\"error\":\"method_not_allowed\"}");
  }
  char conference_id[SFU_GRANT_ID_MAX + 1];
  if (!sConferenceId(request, conference_id)) {
    return sConferenceJson(holder, response, 404, "{\"error\":\"resource_not_found\"}");
  }

  SfuSignalingPublication *items = NULL;
  size_t count = 0;
  static const char invalid[] = "{\"error\":\"invalid_conference\"}";
  const SfuSignalingSessionStatus status =
      SfuSignalingListPublications(RestProtocolSignalingSessions(holder),
                                    SfuProtocolServer(ProtocolGet(SFU_PROTOCOL_INDEX)),
                                    onion_request_get_header(request, "Authorization"),
                                    conference_id, &items, &count);
  if (status != SFU_SIGNALING_PUBLICATIONS_LISTED) return sSignalingError(holder, response, status, invalid);

  json_object *result = sPublicationsJson(items, count);
  free(items);
  const char *encoded = result ? json_object_to_json_string_ext(result, JSON_C_TO_STRING_PLAIN) : NULL;
  const onion_connection_status written = encoded ? sConferenceJson(holder, response, 200, encoded)
      : sSignalingError(holder, response, SFU_SIGNALING_SESSION_UNAVAILABLE, invalid);
  json_object_put(result);
  return written;
}

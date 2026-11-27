/**
 * @file api_endpoint_sfu_v1.c
 * @brief The SFU's signalling-facing REST surface: transport and provisioning.
 *
 * These are the requests a signalling
 * server, or a test runner standing in for one, makes to form a session:
 *
 *   GET  /v1/sfu/transport/<shard>   the SDP-facing document: candidate,
 *                                    credentials, certificate fingerprint
 *   POST /v1/sfu/peer                register a peer
 *   POST /v1/sfu/peer-config         apply one negotiated configuration revision
 *   POST /v1/sfu/room                create a room
 *   POST /v1/sfu/join                attach a peer to a room
 *   POST /v1/sfu/track               publish one SSRC
 *   POST /v1/sfu/subscribe           bind a publisher SSRC to an outbound one
 *   POST /v1/sfu/leave               enqueue peer release
 *   POST /v1/sfu/peer-status         query a stable peer key on its shard
 *   POST /v1/sfu/peer-release        wait for idempotent peer release
 *
 * Every mutation is a POST with an application/x-www-form-urlencoded body,
 * matching the api repository's endpoints, and answers JSON. Nothing is guessed
 * at: a missing, unparsable or out-of-range field is a 400 naming the parameter,
 * never a default.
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

#ifdef HAVE_CONFIG_UFSRV_H
# include "config_ufsrv.h"
#endif

#include <errno.h>
#include <stdbool.h>
#include <inttypes.h>
#include <json-c/json.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>

#include <uflib/buffer_descriptor/buffer_descriptor.h>

#include <ufsrvcorelib/ufsrv_core/http/h_handler.h>
#include <ufsrvcorelib/ufsrv_core/http/http_response_code_messages.h>
#include <ufsrvcorelib/ufsrv_core/http/request.h>
#include <ufsrvcorelib/ufsrv_core/http/response.h>
#include <ufsrvcorelib/ufsrv_core/protocol/protocol.h>
#include <ufsrvcorelib/ufsrv_core/sfu_server/sfu_peer_config.h>
#include <ufsrvcorelib/ufsrv_core/sfu_server/sfu_server.h>

#include "api_endpoint_v1.h"
#include "protocol_index_enum.h"
#include "protocol_sfu.h"

/** The server behind the running SFU protocol, or NULL before it starts. */
static SfuServer *
sServer(void)
{
  return SfuProtocolServer(ProtocolGet(SFU_PROTOCOL_INDEX));
}

/**
 * @brief Write one JSON answer.
 *
 * @param holder   Request session holder, needed by the response writer.
 * @param response Response to fill.
 * @param code     HTTP status code.
 * @param body     NUL-terminated JSON, or NULL for an empty object.
 */
static void
sJson(InstanceHolderForSession *holder, onion_response *response, unsigned code, const char *body)
{
  static const char kEmpty[] = "{}";
  if (!body) body = kEmpty;

  const size_t length = strlen(body);
  onion_response_set_code(response, (int)code);
  onion_response_set_content_type(response, "application/json");
  onion_response_set_header(response, "Cache-Control", "no-store");
  onion_response_set_length(response, length);
  onion_response_write(holder, response, body, length);
}

/** One form field, or NULL when the body is absent or the field is empty. */
static const char *
sField(onion_request *request, const char *name)
{
  if (!onion_request_get_post_dict(request)) return NULL;
  const char *value = onion_request_get_post(request, name);
  return value && *value ? value : NULL;
}

/**
 * @brief Parse one decimal field.
 *
 * @param text       NUL-terminated decimal, no sign, no whitespace.
 * @param limit      Largest accepted value.
 * @param allow_zero Whether zero is a value or a mistake.
 * @param out        Receives the parsed value.
 * @return true when @p text was a complete in-range number.
 */
static bool
sNumber(const char *text, uint64_t limit, bool allow_zero, uint64_t *out)
{
  if (!text || !*text || !out) return false;
  if (strspn(text, "0123456789") != strlen(text)) return false;
  errno = 0;
  char *                   end = NULL;
  const unsigned long long value = strtoull(text, &end, 10);
  if (errno == ERANGE || !end || *end != '\0' || value > limit || (!allow_zero && !value)) return false;
  *out = (uint64_t)value;
  return true;
}

/** SHA-256 fingerprint as 64 hex characters, into its 32 bytes. */
static bool
sFingerprint(const char *hex, uint8_t out[32])
{
  if (!hex || strlen(hex) != 64u) return false;
  for (size_t index = 0; index < 32u; index++) {
    unsigned value = 0;
    for (size_t nibble = 0; nibble < 2u; nibble++) {
      const char digit = hex[index * 2u + nibble];
      unsigned   part;
      if (digit >= '0' && digit <= '9') part = (unsigned)(digit - '0');
      else if (digit >= 'a' && digit <= 'f') part = (unsigned)(digit - 'a' + 10);
      else if (digit >= 'A' && digit <= 'F') part = (unsigned)(digit - 'A' + 10);
      else return false;
      value = (value << 4) | part;
    }
    out[index] = (uint8_t)value;
  }
  return true;
}

/**
 * @brief Shared preamble of every mutation: a running server, POST, form body.
 *
 * @return true when the request may proceed; otherwise the error answer has
 *         already been written.
 */
static bool
sPreparePost(InstanceHolderForSession *holder, onion_request *request, onion_response *response)
{
  if ((onion_request_get_flags(request) & OR_METHODS) != OR_POST) {
    onion_response_set_header(response, "Allow", "POST");
    sJson(holder, response, HTTP_RESPONSE_CODE_UNSUPPORTED, "{\"error\":\"POST required\"}");
    return false;
  }
  if (!onion_request_get_post_dict(request)) {
    sJson(holder, response, HTTP_RESPONSE_CODE_BAD_REQUEST, "{\"error\":\"form body required\"}");
    return false;
  }
  return true;
}

/** @brief 400 for a missing or unparsable parameter. */
static onion_connection_status
sBadField(InstanceHolderForSession *holder, onion_response *response, const char *name)
{
  char body[128];
  snprintf(body, sizeof(body), "{\"error\":\"invalid or missing '%s'\"}", name);
  sJson(holder, response, HTTP_RESPONSE_CODE_BAD_REQUEST, body);
  return OCS_PROCESSED;
}

REST_ENDPOINT_V1(SFU_TRANSPORT)
{
  (void)priv;

  if ((onion_request_get_flags(request) & OR_METHODS) != OR_GET) {
    onion_response_set_header(response, "Allow", "GET");
    sJson(holder, response, HTTP_RESPONSE_CODE_UNSUPPORTED, "{\"error\":\"GET required\"}");
    return OCS_PROCESSED;
  }

  /* The shard is the last path segment; a query string may follow it. */
  const char *full = onion_request_get_fullpath(request);
  const char *segment = full ? strrchr(full, '/') : NULL;
  char        shard_text[12];
  if (!segment || !segment[1]) return sBadField(holder, response, "shard");

  const size_t length = strcspn(segment + 1, "?");
  if (!length || length >= sizeof(shard_text)) return sBadField(holder, response, "shard");
  memcpy(shard_text, segment + 1, length);
  shard_text[length] = '\0';

  uint64_t shard = 0;
  if (!sNumber(shard_text, SIZE_MAX, true, &shard)) return sBadField(holder, response, "shard");

  SfuServer *server = sServer();
  BufferDescriptor document = {0};
  BufferDescriptorInit(&document, 512);
  SfuServerDescribeTransport(server, (size_t)shard, &document);

  const char *body = document.data;
  const bool  known = body && !strstr(body, "\"error\"");
  sJson(holder, response, known ? HTTP_RESPONSE_CODE_OK : HTTP_RESPONSE_CODE_BAD_REQUEST, body);
  BufferDescriptorRelease(&document);
  return OCS_PROCESSED;
}

REST_ENDPOINT_V1(SFU_ICE_RESTART)
{
  (void)priv;
  if (!sPreparePost(holder, request, response)) return OCS_PROCESSED;

  uint64_t shard = 0;
  if (!sNumber(sField(request, "shard"), SIZE_MAX, true, &shard)) return sBadField(holder, response, "shard");
  const char *ufrag = sField(request, "ufrag");
  const char *remote_ufrag = sField(request, "remote_ufrag");
  const char *remote_password = sField(request, "remote_password");
  if (!ufrag) return sBadField(holder, response, "ufrag");
  if (!remote_ufrag) return sBadField(holder, response, "remote_ufrag");
  if (!remote_password) return sBadField(holder, response, "remote_password");

  BufferDescriptor document = {0};
  BufferDescriptorInit(&document, 256);
  SfuServerRestartIce(sServer(), (size_t)shard, ufrag, remote_ufrag, remote_password, &document);
  const char *body = document.data;
  const bool rejected = body && (strstr(body, "invalid ICE restart credentials") ||
                                 strstr(body, "unknown peer") ||
                                 strstr(body, "ICE restart already pending") ||
                                 strstr(body, "both remote ICE credentials must change"));
  const unsigned status = body && !strstr(body, "\"error\"") ? HTTP_RESPONSE_CODE_OK :
                          rejected ? HTTP_RESPONSE_CODE_BAD_REQUEST : 503;
  sJson(holder, response, status, body);
  BufferDescriptorRelease(&document);
  return OCS_PROCESSED;
}

REST_ENDPOINT_V1(SFU_PEER_CREATE)
{
  (void)priv;
  if (!sPreparePost(holder, request, response)) return OCS_PROCESSED;

  const char *ufrag = sField(request, "ufrag");
  const char *password = sField(request, "password");
  const char *fingerprint_hex = sField(request, "fingerprint");
  uint64_t    shard = 0;
  if (!sNumber(sField(request, "shard"), SIZE_MAX, true, &shard)) return sBadField(holder, response, "shard");
  if (!ufrag) return sBadField(holder, response, "ufrag");
  if (!password) return sBadField(holder, response, "password");

  uint8_t fingerprint[32] = {0};
  if (fingerprint_hex && !sFingerprint(fingerprint_hex, fingerprint)) {
    return sBadField(holder, response, "fingerprint");
  }

  if (!SfuServerRegisterPeer(sServer(), (size_t)shard, 0, ufrag, password, fingerprint_hex ? fingerprint : NULL)) {
    sJson(holder, response, HTTP_RESPONSE_CODE_BAD_REQUEST, "{\"error\":\"registration rejected\"}");
    return OCS_PROCESSED;
  }
  char body[160];
  snprintf(body, sizeof(body), "{\"registered\":true,\"shard\":%llu,\"ufrag\":\"%s\"}", (unsigned long long)shard,
           ufrag);
  sJson(holder, response, HTTP_RESPONSE_CODE_OK, body);
  return OCS_PROCESSED;
}

REST_ENDPOINT_V1(SFU_ROOM_CREATE)
{
  (void)priv;
  if (!sPreparePost(holder, request, response)) return OCS_PROCESSED;

  uint64_t shard = 0;
  uint64_t room_id = 0;
  if (!sNumber(sField(request, "shard"), SIZE_MAX, true, &shard)) return sBadField(holder, response, "shard");
  if (!sNumber(sField(request, "room_id"), UINT64_MAX, false, &room_id)) {
    return sBadField(holder, response, "room_id");
  }

  if (!SfuServerCreateRoom(sServer(), (size_t)shard, room_id)) {
    sJson(holder, response, HTTP_RESPONSE_CODE_BAD_REQUEST, "{\"error\":\"room rejected\"}");
    return OCS_PROCESSED;
  }
  char body[160];
  snprintf(body, sizeof(body), "{\"created\":true,\"shard\":%llu,\"room_id\":%llu}", (unsigned long long)shard,
           (unsigned long long)room_id);
  sJson(holder, response, HTTP_RESPONSE_CODE_OK, body);
  return OCS_PROCESSED;
}

REST_ENDPOINT_V1(SFU_JOIN_CREATE)
{
  (void)priv;
  if (!sPreparePost(holder, request, response)) return OCS_PROCESSED;

  const char *ufrag = sField(request, "ufrag");
  uint64_t    shard = 0;
  uint64_t    room_id = 0;
  if (!sNumber(sField(request, "shard"), SIZE_MAX, true, &shard)) return sBadField(holder, response, "shard");
  if (!sNumber(sField(request, "room_id"), UINT64_MAX, false, &room_id)) {
    return sBadField(holder, response, "room_id");
  }
  if (!ufrag) return sBadField(holder, response, "ufrag");

  if (!SfuServerJoinRoom(sServer(), (size_t)shard, room_id, ufrag)) {
    sJson(holder, response, HTTP_RESPONSE_CODE_BAD_REQUEST, "{\"error\":\"join rejected\"}");
    return OCS_PROCESSED;
  }
  char body[192];
  snprintf(body, sizeof(body), "{\"joined\":true,\"shard\":%llu,\"room_id\":%llu,\"ufrag\":\"%s\"}",
           (unsigned long long)shard, (unsigned long long)room_id, ufrag);
  sJson(holder, response, HTTP_RESPONSE_CODE_OK, body);
  return OCS_PROCESSED;
}

REST_ENDPOINT_V1(SFU_TRACK_CREATE)
{
  (void)priv;
  if (!sPreparePost(holder, request, response)) return OCS_PROCESSED;

  const char *ufrag = sField(request, "ufrag");
  const char *kind_text = sField(request, "kind");
  uint64_t    shard = 0;
  uint64_t    room_id = 0;
  uint64_t    ssrc = 0;
  uint64_t    clock_rate = 0;
  if (!sNumber(sField(request, "shard"), SIZE_MAX, true, &shard)) return sBadField(holder, response, "shard");
  if (!sNumber(sField(request, "room_id"), UINT64_MAX, false, &room_id)) {
    return sBadField(holder, response, "room_id");
  }
  if (!ufrag) return sBadField(holder, response, "ufrag");
  if (!sNumber(sField(request, "ssrc"), UINT32_MAX, false, &ssrc)) return sBadField(holder, response, "ssrc");

  SfuTrackKind kind = SFU_TRACK_AUDIO;
  if (kind_text && strcmp(kind_text, "audio") == 0) {
    kind = SFU_TRACK_AUDIO;
  } else if (kind_text && strcmp(kind_text, "video") == 0) {
    kind = SFU_TRACK_VIDEO;
  } else {
    return sBadField(holder, response, "kind");
  }

  const char *clock_text = sField(request, "clock_rate");
  if (clock_text && !sNumber(clock_text, UINT32_MAX, true, &clock_rate)) {
    return sBadField(holder, response, "clock_rate");
  }

  if (!SfuServerAddTrack(sServer(), (size_t)shard, room_id, ufrag, (uint32_t)ssrc, kind, (uint32_t)clock_rate)) {
    sJson(holder, response, HTTP_RESPONSE_CODE_BAD_REQUEST, "{\"error\":\"track rejected\"}");
    return OCS_PROCESSED;
  }
  char body[192];
  snprintf(body, sizeof(body), "{\"track_added\":true,\"ssrc\":%llu,\"kind\":\"%s\"}", (unsigned long long)ssrc,
           kind == SFU_TRACK_VIDEO ? "video" : "audio");
  sJson(holder, response, HTTP_RESPONSE_CODE_OK, body);
  return OCS_PROCESSED;
}

REST_ENDPOINT_V1(SFU_SUBSCRIBE_CREATE)
{
  (void)priv;
  if (!sPreparePost(holder, request, response)) return OCS_PROCESSED;

  const char *ufrag = sField(request, "ufrag");
  uint64_t    shard = 0;
  uint64_t    room_id = 0;
  uint64_t    publisher_ssrc = 0;
  uint64_t    out_ssrc = 0;
  uint64_t    seq_offset = 0;
  if (!sNumber(sField(request, "shard"), SIZE_MAX, true, &shard)) return sBadField(holder, response, "shard");
  if (!sNumber(sField(request, "room_id"), UINT64_MAX, false, &room_id)) {
    return sBadField(holder, response, "room_id");
  }
  if (!ufrag) return sBadField(holder, response, "ufrag");
  if (!sNumber(sField(request, "publisher_ssrc"), UINT32_MAX, false, &publisher_ssrc)) {
    return sBadField(holder, response, "publisher_ssrc");
  }
  if (!sNumber(sField(request, "out_ssrc"), UINT32_MAX, false, &out_ssrc)) {
    return sBadField(holder, response, "out_ssrc");
  }

  const char *offset_text = sField(request, "seq_offset");
  if (offset_text && !sNumber(offset_text, UINT16_MAX, true, &seq_offset)) {
    return sBadField(holder, response, "seq_offset");
  }

  if (!SfuServerSubscribe(sServer(), (size_t)shard, room_id, ufrag, (uint32_t)publisher_ssrc, (uint32_t)out_ssrc,
                          (uint16_t)seq_offset)) {
    sJson(holder, response, HTTP_RESPONSE_CODE_BAD_REQUEST, "{\"error\":\"subscribe rejected\"}");
    return OCS_PROCESSED;
  }
  char body[192];
  snprintf(body, sizeof(body), "{\"subscribed\":true,\"out_ssrc\":%llu,\"seq_offset\":%llu}",
           (unsigned long long)out_ssrc, (unsigned long long)seq_offset);
  sJson(holder, response, HTTP_RESPONSE_CODE_OK, body);
  return OCS_PROCESSED;
}

REST_ENDPOINT_V1(SFU_LEAVE)
{
  (void)priv;
  if (!sPreparePost(holder, request, response)) return OCS_PROCESSED;

  const char *ufrag = sField(request, "ufrag");
  uint64_t    shard = 0;
  if (!sNumber(sField(request, "shard"), SIZE_MAX, true, &shard)) return sBadField(holder, response, "shard");
  if (!ufrag) return sBadField(holder, response, "ufrag");

  if (!SfuServerLeavePeer(sServer(), (size_t)shard, ufrag)) {
    sJson(holder, response, HTTP_RESPONSE_CODE_BAD_REQUEST, "{\"error\":\"leave rejected\"}");
    return OCS_PROCESSED;
  }
  char body[160];
  snprintf(body, sizeof(body), "{\"left\":true,\"shard\":%llu,\"ufrag\":\"%s\"}", (unsigned long long)shard, ufrag);
  sJson(holder, response, HTTP_RESPONSE_CODE_OK, body);
  return OCS_PROCESSED;
}

static onion_connection_status
sPeerLifecycle(InstanceHolderForSession *holder, onion_request *request, onion_response *response, bool release)
{
  if (!sPreparePost(holder, request, response)) return OCS_PROCESSED;

  uint64_t shard = 0;
  const char *ufrag = sField(request, "ufrag");
  if (!sNumber(sField(request, "shard"), SIZE_MAX, true, &shard)) return sBadField(holder, response, "shard");
  if (!ufrag) return sBadField(holder, response, "ufrag");

  bool present = false;
  if (!SfuServerPeerLifecycle(sServer(), (size_t)shard, ufrag, release ? NULL : &present)) {
    sJson(holder, response, 503, "{\"error\":\"shard unavailable\"}");
  } else {
    sJson(holder, response, HTTP_RESPONSE_CODE_OK,
          release ? "{\"released\":true}" : present ? "{\"present\":true}" : "{\"present\":false}");
  }
  return OCS_PROCESSED;
}

REST_ENDPOINT_V1(SFU_PEER_STATUS)
{
  (void)priv;
  return sPeerLifecycle(holder, request, response, false);
}

REST_ENDPOINT_V1(SFU_PEER_RELEASE)
{
  (void)priv;
  return sPeerLifecycle(holder, request, response, true);
}

static const char *
sJsonString(struct json_object *object, const char *key)
{
  struct json_object *field = NULL;
  if (!json_object_object_get_ex(object, key, &field) || !json_object_is_type(field, json_type_string)) return NULL;
  const char *value = json_object_get_string(field);
  return strlen(value) == (size_t)json_object_get_string_len(field) ? value : NULL;
}

static bool
sJsonNumber(struct json_object *object, const char *key, uint64_t limit, bool allow_zero, uint64_t *out)
{
  struct json_object *field = NULL;
  return json_object_object_get_ex(object, key, &field) && json_object_is_type(field, json_type_int) &&
         sNumber(json_object_get_string(field), limit, allow_zero, out);
}

static bool
sToken(const char *value, size_t min, size_t max, const char *extra)
{
  if (!value || strlen(value) < min || strlen(value) > max) return false;
  for (const char *p = value; *p; ++p) {
    if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
        (*p >= '0' && *p <= '9') || strchr(extra, *p)) continue;
    return false;
  }
  return true;
}

static bool
sParseMedia(struct json_object *object, SfuPeerConfigMediaV1 *media)
{
  if (!json_object_is_type(object, json_type_object)) return false;

  media->mid = sJsonString(object, "mid");
  const char *direction = sJsonString(object, "direction");
  const char *kind = sJsonString(object, "kind");
  if (!sToken(media->mid, 1, 16, "!#$%&'*+-.^_`{|}~") || !direction || !kind) return false;

  if (strcmp(kind, "audio") == 0) media->kind = SFU_TRACK_AUDIO;
  else if (strcmp(kind, "video") == 0) media->kind = SFU_TRACK_VIDEO;
  else return false;

  /* Direction is from the browser's perspective. */
  if (strcmp(direction, "inactive") == 0) return json_object_object_length(object) == 3;
  uint64_t clock_rate, payload_type, mid_extension_id;
  if (!sJsonNumber(object, "clock_rate", UINT32_MAX, false, &clock_rate) ||
      !sJsonNumber(object, "payload_type", 127, true, &payload_type) ||
      (payload_type >= 64 && payload_type <= 95) ||
      !sJsonNumber(object, "mid_extension_id", UINT8_MAX, false, &mid_extension_id)) return false;
  media->clock_rate = (uint32_t)clock_rate;
  media->payload_type = (uint8_t)payload_type;
  media->mid_extension_id = (uint8_t)mid_extension_id;

  if (strcmp(direction, "sendonly") == 0) {
    media->direction = SFU_PEER_CONFIG_PUBLISH;
    size_t fields = 6;
    struct json_object *level = NULL;
    if (json_object_object_get_ex(object, "audio_level_extension_id", &level)) {
      uint64_t extension_id;
      if (media->kind != SFU_TRACK_AUDIO ||
          !sJsonNumber(object, "audio_level_extension_id", UINT8_MAX, false, &extension_id) ||
          extension_id == mid_extension_id) return false;
      media->audio_level_extension_id = (uint8_t)extension_id;
      ++fields;
    }
    struct json_object *mixed = NULL;
    if (json_object_object_get_ex(object, "audio_level_allow_mixed", &mixed)) {
      if (!media->audio_level_extension_id || !json_object_is_type(mixed, json_type_boolean)) return false;
      media->audio_level_allow_mixed = json_object_get_boolean(mixed);
      ++fields;
    }
    struct json_object *hint = NULL;
    if (!json_object_object_get_ex(object, "publisher_ssrc", &hint)) return (size_t)json_object_object_length(object) == fields;
    uint64_t ssrc;
    if (!sJsonNumber(object, "publisher_ssrc", UINT32_MAX, false, &ssrc)) return false;
    media->publisher_ssrc = (uint32_t)ssrc;
    return (size_t)json_object_object_length(object) == fields + 1;
  }
  if (strcmp(direction, "recvonly") != 0 || json_object_object_length(object) != 9) return false;
  media->direction = SFU_PEER_CONFIG_SUBSCRIBE;
  media->publisher_ufrag = sJsonString(object, "publisher_ufrag");
  media->publisher_mid = sJsonString(object, "publisher_mid");
  uint64_t outbound_ssrc;
  if (!sToken(media->publisher_ufrag, 1, 63, "+/") ||
      !sToken(media->publisher_mid, 1, 16, "!#$%&'*+-.^_`{|}~") ||
      !sJsonNumber(object, "outbound_ssrc", UINT32_MAX, false, &outbound_ssrc)) return false;
  media->outbound_ssrc = (uint32_t)outbound_ssrc;
  return true;
}

REST_ENDPOINT_V1(SFU_PEER_CONFIG)
{
  (void)priv;
  if (!sPreparePost(holder, request, response)) return OCS_PROCESSED;

  uint64_t shard, version;
  SfuPeerConfigV1 config = {0};
  config.ufrag = sField(request, "ufrag");
  const char *managed_field = sField(request, "negotiated");
  const bool negotiated = managed_field && strcmp(managed_field, "1") == 0;
  if (managed_field && !negotiated) return sBadField(holder, response, "negotiated");
  config.remote_ufrag = sField(request, "remote_ufrag");
  config.remote_password = sField(request, "remote_password");
  if (!sNumber(sField(request, "shard"), SIZE_MAX, true, &shard)) return sBadField(holder, response, "shard");
  if (!sNumber(sField(request, "schema_version"), 1, false, &version)) return sBadField(holder, response, "schema_version");
  if (!sNumber(sField(request, "revision"), UINT64_MAX, false, &config.revision)) return sBadField(holder, response, "revision");
  if (!sNumber(sField(request, "room_id"), UINT64_MAX, false, &config.room_id)) return sBadField(holder, response, "room_id");
  if (!sToken(config.ufrag, 1, 63, "+/")) return sBadField(holder, response, "ufrag");
  if (!sToken(config.remote_ufrag, 4, 63, "+/")) return sBadField(holder, response, "remote_ufrag");
  if (!sToken(config.remote_password, 22, 63, "+/")) return sBadField(holder, response, "remote_password");
  if (!sFingerprint(sField(request, "fingerprint"), config.fingerprint)) return sBadField(holder, response, "fingerprint");

  const char *media_text = sField(request, "media");
  if (!media_text || strlen(media_text) > 16384) return sBadField(holder, response, "media");
  struct json_tokener *tokener = json_tokener_new_ex(8);
  if (!tokener) {
    sJson(holder, response, 503, "{\"error\":\"peer configuration unavailable\"}");
    return OCS_PROCESSED;
  }
  json_tokener_set_flags(tokener, JSON_TOKENER_STRICT);
  struct json_object *array = json_tokener_parse_ex(tokener, media_text, (int)strlen(media_text) + 1);
  const bool parsed = json_tokener_get_error(tokener) == json_tokener_success &&
                      json_object_is_type(array, json_type_array);
  json_tokener_free(tokener);

  SfuPeerConfigMediaV1 media[32] = {0};
  config.media_count = parsed ? json_object_array_length(array) : 0;
  config.media = media;
  bool valid = parsed && config.media_count <= sizeof(media) / sizeof(media[0]);
  for (size_t i = 0; valid && i < config.media_count; ++i) {
    valid = sParseMedia(json_object_array_get_idx(array, i), &media[i]);
    for (size_t j = 0; valid && j < i; ++j) {
      valid = strcmp(media[i].mid, media[j].mid) != 0;
    }
  }
  BufferDescriptor ice = {0};
  SfuPeerConfigResult result = SFU_PEER_CONFIG_UNAVAILABLE;
  if (valid && negotiated) {
    BufferDescriptorInit(&ice, 256);
    result = SfuServerApplyNegotiatedPeerConfigV1(sServer(), (size_t)shard, &config, &ice);
  } else if (valid) {
    result = SfuServerApplyPeerConfigV1(sServer(), (size_t)shard, &config);
  }
  if (array) json_object_put(array);
  if (!valid) return sBadField(holder, response, "media");

  switch (result) {
    case SFU_PEER_CONFIG_APPLIED: {
      char body[512];
      if (negotiated && !ice.data) {
        sJson(holder, response, 503, "{\"error\":\"peer configuration unavailable\"}");
        break;
      }
      snprintf(body, sizeof(body), "{\"applied\":true,\"schema_version\":1,\"revision\":\"%" PRIu64 "\"%s%s}",
               config.revision, negotiated ? ",\"ice\":" : "", negotiated ? (const char *)ice.data : "");
      sJson(holder, response, HTTP_RESPONSE_CODE_OK, body);
      break;
    }
    case SFU_PEER_CONFIG_REJECTED:
      sJson(holder, response, HTTP_RESPONSE_CODE_BAD_REQUEST, "{\"error\":\"peer configuration rejected\"}");
      break;
    case SFU_PEER_CONFIG_CONFLICT:
      sJson(holder, response, 409, "{\"error\":\"revision conflict\"}");
      break;
    default:
      sJson(holder, response, 503, "{\"error\":\"peer configuration unavailable\"}");
      break;
  }
  BufferDescriptorRelease(&ice);
  return OCS_PROCESSED;
}

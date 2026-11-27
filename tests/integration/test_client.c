/**
 * @file test_client.c
 * @brief One peer of a local ufsrvsfu flow, driven from tests/integration.
 *
 * The client walks the four stages a WebRTC peer walks against an SFU and
 * reports each one, so a local run either proves the server's receive path or
 * shows exactly where it stops:
 *
 *   1. STUN binding request with USERNAME, PRIORITY, USE-CANDIDATE and
 *      ICE-CONTROLLING, MESSAGE-INTEGRITY (HMAC-SHA1) and FINGERPRINT
 *      (CRC-32) — RFC 5389 §15.
 *   2. DTLS 1.2 client handshake with the SRTP_AES128_CM_SHA1_80 profile
 *      negotiated through the use_srtp extension — RFC 5764.
 *   3. SRTP session keyed from the exporter's 60 octets — RFC 5764 §4.2:
 *      client key | server key | client salt | server salt.
 *   4. RTP carrying an RFC 8285 one-byte audio-level extension, protected
 *      (--send) or unprotected (--recv) — RFC 3711.
 *
 * Every datagram in both directions is counted and classified; with --verbose
 * each one is dumped, so the flow is trapped from the peer's own socket.
 *
 * Usage:
 *   sfu_test_client --recv --verbose      # subscriber peer
 *   sfu_test_client --send --verbose      # publisher peer
 *   sfu_test_client --selftest            # local staging/crypto check, no network
 *
 * Exit codes: 0 pass, 1 usage, 2 stage failure, 3 no datagram received.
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

#ifndef _GNU_SOURCE
# define _GNU_SOURCE
#endif

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/rand.h>
#include <openssl/ssl.h>
#include <openssl/x509.h>
#include <poll.h>
#include <srtp3/srtp.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define CLIENT_DEFAULT_HOST     "127.0.0.1"
#define CLIENT_DEFAULT_PORT     40000
#define CLIENT_DEFAULT_ICE_PWD  "sfuSecretPassword123456"
#define CLIENT_SFU_UFRAG_SEND   "pubSfuUfrag"
#define CLIENT_SFU_UFRAG_RECV   "subSfuUfrag"
#define CLIENT_LOCAL_UFRAG      "cliUfrag"
#define CLIENT_DEFAULT_SSRC     0x11223344u
#define CLIENT_DEFAULT_COUNT    10u
#define CLIENT_DEFAULT_TIMEOUT  5u
#define CLIENT_COUNT_MAX        10000u
#define CLIENT_PACING_MS        20u
#define CLIENT_AUDIO_EXT_ID     1
#define CLIENT_MAX_PKT_SIZE     2048
#define CLIENT_DUMP_BYTES       32
#define STUN_MAGIC_COOKIE       0x2112A442u
#define STUN_FINGERPRINT_XOR    0x5354554eu

#define STUN_TYPE_BINDING_REQUEST  0x0001u
#define STUN_TYPE_BINDING_SUCCESS  0x0101u
#define STUN_TYPE_BINDING_ERROR    0x0111u
#define STUN_ATTR_USERNAME         0x0006u
#define STUN_ATTR_MESSAGE_INTEGRITY 0x0008u
#define STUN_ATTR_ERROR_CODE       0x0009u
#define STUN_ATTR_XOR_MAPPED_ADDR  0x0020u
#define STUN_ATTR_PRIORITY         0x0024u
#define STUN_ATTR_USE_CANDIDATE    0x0025u
#define STUN_ATTR_FINGERPRINT      0x8028u
#define STUN_ATTR_ICE_CONTROLLING  0x8029u

typedef enum {
  PACKET_STUN,
  PACKET_DTLS,
  PACKET_RTP,
  PACKET_RTCP,
  PACKET_OTHER
} packet_class_t;

typedef struct {
  bool       is_recv;
  const char *host;
  unsigned   port;
  unsigned   count;
  unsigned   timeout_seconds;
  uint32_t   ssrc;
  bool       verbose;
  const char *console;      /* HOST:PORT of the command console, or NULL */
  unsigned   shard;
} client_options_t;

typedef struct {
  int                sock;
  struct sockaddr_in server;

  bool        is_recv;
  const char *tag;
  const char *sfu_ufrag;
  const char *sfu_pwd;
  uint8_t     fingerprint[32];  /* SHA-256 of our DTLS certificate */
  uint32_t    ssrc;
  unsigned    count;
  unsigned    timeout_ms;
  bool        verbose;

  SSL_CTX *ssl_ctx;
  SSL *    ssl;
  BIO *    rbio;
  BIO *    wbio;

  srtp_t srtp_in;   /* server-write keys: what we receive */
  srtp_t srtp_out;  /* client-write keys: what we send */

  uint8_t transaction_id[12];

  unsigned tx_datagrams;
  unsigned rx_datagrams;
  unsigned rx_stun;
  unsigned rx_dtls;
  unsigned rx_rtp;
  unsigned rx_rtcp;
  unsigned rx_other;
} test_client_t;

/* ── Small helpers ────────────────────────────────────────────────────────── */

static uint64_t
sNowMs(void)
{
  struct timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  return (uint64_t)now.tv_sec * 1000u + (uint64_t)(now.tv_nsec / 1000000);
}

static void
sPutU16(uint8_t *buffer, uint16_t value)
{
  uint16_t big_endian = htons(value);
  memcpy(buffer, &big_endian, sizeof(big_endian));
}

static void
sPutU32(uint8_t *buffer, uint32_t value)
{
  uint32_t big_endian = htonl(value);
  memcpy(buffer, &big_endian, sizeof(big_endian));
}

static uint16_t
sGetU16(const uint8_t *buffer)
{
  uint16_t big_endian;
  memcpy(&big_endian, buffer, sizeof(big_endian));
  return ntohs(big_endian);
}

static uint32_t
sGetU32(const uint8_t *buffer)
{
  uint32_t big_endian;
  memcpy(&big_endian, buffer, sizeof(big_endian));
  return ntohl(big_endian);
}

static const char *
sClassName(packet_class_t class)
{
  switch (class) {
    case PACKET_STUN: return "STUN";
    case PACKET_DTLS: return "DTLS";
    case PACKET_RTP:  return "RTP";
    case PACKET_RTCP: return "RTCP";
    case PACKET_OTHER: break;
  }
  return "OTHER";
}

static packet_class_t
sClassify(const uint8_t *datagram, size_t length)
{
  if (length >= 20 && (datagram[0] & 0xC0u) == 0 && sGetU32(datagram + 4) == STUN_MAGIC_COOKIE) {
    return PACKET_STUN;
  }
  if (length >= 13 && datagram[0] >= 20 && datagram[0] <= 23 && datagram[1] == 0xFE) {
    return PACKET_DTLS;
  }
  if (length >= 12 && (datagram[0] & 0xC0u) == 0x80u) {
    const unsigned payload_type = datagram[1] & 0x7Fu;
    return (payload_type >= 64 && payload_type <= 95) ? PACKET_RTCP : PACKET_RTP;
  }
  return PACKET_OTHER;
}

static void
sDumpDatagram(const test_client_t *client, const char *direction, const struct sockaddr_in *peer,
              const uint8_t *datagram, size_t length)
{
  if (!client->verbose) return;

  char host[INET_ADDRSTRLEN] = {0};
  if (!inet_ntop(AF_INET, &peer->sin_addr, host, sizeof(host))) snprintf(host, sizeof(host), "?");

  printf("[%s] %s %s:%u len=%zu %s", client->tag, direction, host, ntohs(peer->sin_port), length,
         sClassName(sClassify(datagram, length)));
  const size_t shown = length < CLIENT_DUMP_BYTES ? length : CLIENT_DUMP_BYTES;
  for (size_t i = 0; i < shown; i++) printf(" %02x", datagram[i]);
  if (shown < length) printf(" ..");
  putchar('\n');
  fflush(stdout);
}

static bool
sSendDatagram(test_client_t *client, const uint8_t *datagram, size_t length)
{
  const ssize_t sent = sendto(client->sock, datagram, length, 0, (const struct sockaddr *)&client->server,
                              sizeof(client->server));
  if (sent != (ssize_t)length) {
    fprintf(stderr, "[%s][FAIL] sendto: %s\n", client->tag, strerror(errno));
    return false;
  }
  client->tx_datagrams++;
  sDumpDatagram(client, "tx ->", &client->server, datagram, length);
  return true;
}

/**
 * Wait for one datagram until the deadline. Returns its length, zero when the
 * deadline expires, and -1 on a socket error.
 */
static ssize_t
sReceiveDatagram(test_client_t *client, uint8_t *datagram, size_t capacity, uint64_t deadline,
                 packet_class_t *class_out)
{
  for (;;) {
    const uint64_t now = sNowMs();
    if (now >= deadline) return 0;

    struct pollfd poll_fd = {.fd = client->sock, .events = POLLIN};
    const int ready = poll(&poll_fd, 1, (int)(deadline - now));
    if (ready < 0) {
      if (errno == EINTR) continue;
      perror("poll");
      return -1;
    }
    if (ready == 0) return 0;

    struct sockaddr_in peer;
    socklen_t          peer_length = sizeof(peer);
    const ssize_t      received =
        recvfrom(client->sock, datagram, capacity, 0, (struct sockaddr *)&peer, &peer_length);
    if (received < 0) {
      if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) continue;
      perror("recvfrom");
      return -1;
    }

    (*class_out) = sClassify(datagram, (size_t)received);
    client->rx_datagrams++;
    switch (*class_out) {
      case PACKET_STUN: client->rx_stun++; break;
      case PACKET_DTLS: client->rx_dtls++; break;
      case PACKET_RTP:  client->rx_rtp++; break;
      case PACKET_RTCP: client->rx_rtcp++; break;
      case PACKET_OTHER: client->rx_other++; break;
    }
    sDumpDatagram(client, "rx <-", &peer, datagram, (size_t)received);
    return received;
  }
}

/* ── STUN ─────────────────────────────────────────────────────────────────── */

typedef struct {
  uint8_t *buffer;
  size_t   capacity;
  size_t   position;
} stun_writer_t;

static bool
sStunAddAttribute(stun_writer_t *writer, uint16_t type, const void *value, size_t length)
{
  const size_t padded = (length + 3u) & ~(size_t)3u;
  if (writer->position + 4u + padded > writer->capacity) return false;

  sPutU16(writer->buffer + writer->position, type);
  sPutU16(writer->buffer + writer->position + 2, (uint16_t)length);
  if (length) memcpy(writer->buffer + writer->position + 4, value, length);
  memset(writer->buffer + writer->position + 4 + length, 0, padded - length);
  writer->position += 4u + padded;
  return true;
}

static uint32_t
sCrc32(const uint8_t *data, size_t length)
{
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < length; i++) {
    crc ^= data[i];
    for (unsigned bit = 0; bit < 8; bit++) crc = (crc >> 1) ^ (0xEDB88320u & (-(crc & 1u)));
  }
  return ~crc;
}

/**
 * Build a binding request and keep its transaction id for the response check.
 * The length field is set to include MESSAGE-INTEGRITY before the HMAC is
 * computed, and to include FINGERPRINT before the CRC is computed (RFC 5389
 * §15.4/§15.5).
 */
static bool
sBuildStunBindingRequest(stun_writer_t *writer, test_client_t *client, const char *remote_ufrag,
                         const char *local_ufrag, const char *password, uint64_t tie_breaker)
{
  memset(writer->buffer, 0, 20);
  sPutU16(writer->buffer, STUN_TYPE_BINDING_REQUEST);
  sPutU32(writer->buffer + 4, STUN_MAGIC_COOKIE);
  if (RAND_bytes(client->transaction_id, (int)sizeof(client->transaction_id)) != 1) {
    fprintf(stderr, "[%s][FAIL] stage 1 STUN: RAND_bytes failed\n", client->tag);
    return false;
  }
  memcpy(writer->buffer + 8, client->transaction_id, sizeof(client->transaction_id));
  writer->position = 20;

  char   username[128];
  const int username_length = snprintf(username, sizeof(username), "%s:%s", remote_ufrag, local_ufrag);
  if (username_length <= 0 || (size_t)username_length >= sizeof(username)) return false;

  const uint32_t priority = (186u << 24) | (65535u << 8) | 255u;
  uint8_t        priority_bytes[4];
  uint8_t        controlling[8];
  sPutU32(priority_bytes, priority);
  sPutU32(controlling, (uint32_t)(tie_breaker >> 32));
  sPutU32(controlling + 4, (uint32_t)tie_breaker);

  if (!sStunAddAttribute(writer, STUN_ATTR_USERNAME, username, (size_t)username_length) ||
      !sStunAddAttribute(writer, STUN_ATTR_PRIORITY, priority_bytes, sizeof(priority_bytes)) ||
      !sStunAddAttribute(writer, STUN_ATTR_USE_CANDIDATE, NULL, 0) ||
      !sStunAddAttribute(writer, STUN_ATTR_ICE_CONTROLLING, controlling, sizeof(controlling))) {
    return false;
  }

  sPutU16(writer->buffer + 2, (uint16_t)(writer->position - 20 + 24));
  uint8_t      integrity[EVP_MAX_MD_SIZE];
  unsigned int integrity_length = 0;
  if (!HMAC(EVP_sha1(), password, (int)strlen(password), writer->buffer, writer->position, integrity,
            &integrity_length) ||
      integrity_length != 20) {
    fprintf(stderr, "[%s][FAIL] stage 1 STUN: HMAC-SHA1 failed\n", client->tag);
    return false;
  }
  if (!sStunAddAttribute(writer, STUN_ATTR_MESSAGE_INTEGRITY, integrity, integrity_length)) return false;

  sPutU16(writer->buffer + 2, (uint16_t)(writer->position - 20 + 8));
  const uint32_t fingerprint = sCrc32(writer->buffer, writer->position) ^ STUN_FINGERPRINT_XOR;
  uint8_t        fingerprint_bytes[4];
  sPutU32(fingerprint_bytes, fingerprint);
  if (!sStunAddAttribute(writer, STUN_ATTR_FINGERPRINT, fingerprint_bytes, sizeof(fingerprint_bytes))) {
    return false;
  }

  sPutU16(writer->buffer + 2, (uint16_t)(writer->position - 20));
  return true;
}

/**
 * Report who the server bound us as. Only used for diagnostics: the flow check
 * is the message type and the transaction id, not the mapped address.
 */
static void
sDescribeStunResponse(const test_client_t *client, const uint8_t *datagram, size_t length)
{
  const uint16_t type = sGetU16(datagram);

  if (type == STUN_TYPE_BINDING_ERROR) {
    for (size_t position = 20; position + 4 <= length;) {
      const uint16_t attribute_type = sGetU16(datagram + position);
      const uint16_t attribute_length = sGetU16(datagram + position + 2);
      if (position + 4u + attribute_length > length) break;
      if (attribute_type == STUN_ATTR_ERROR_CODE && attribute_length >= 4) {
        const unsigned code = (unsigned)(datagram[position + 6] & 0x07u) * 100u +
                              (unsigned)(datagram[position + 7] & 0x3Fu);
        printf("[%s][FAIL] stage 1 STUN: server rejected the binding request: %u '%.*s'\n", client->tag, code,
               (int)(attribute_length - 4), (const char *)(datagram + position + 8));
        return;
      }
      position += 4u + ((attribute_length + 3u) & ~(size_t)3u);
    }
    printf("[%s][FAIL] stage 1 STUN: server returned binding error 0x%04x\n", client->tag, type);
    return;
  }

  for (size_t position = 20; position + 4 <= length;) {
    const uint16_t attribute_type = sGetU16(datagram + position);
    const uint16_t attribute_length = sGetU16(datagram + position + 2);
    if (position + 4u + attribute_length > length) break;
    if (attribute_type == STUN_ATTR_XOR_MAPPED_ADDR && attribute_length >= 8 && datagram[position + 5] == 0x01) {
      const uint16_t port = sGetU16(datagram + position + 6) ^ (uint16_t)(STUN_MAGIC_COOKIE >> 16);
      char           address[INET_ADDRSTRLEN] = {0};
      struct in_addr mapped;
      mapped.s_addr = htonl(sGetU32(datagram + position + 8) ^ STUN_MAGIC_COOKIE);
      inet_ntop(AF_INET, &mapped, address, sizeof(address));
      printf("[%s][PASS] stage 1 STUN: binding response, server sees us as %s:%u\n", client->tag, address, port);
      return;
    }
    position += 4u + ((attribute_length + 3u) & ~(size_t)3u);
  }
  printf("[%s][PASS] stage 1 STUN: binding response (no XOR-MAPPED-ADDRESS)\n", client->tag);
}

/* ── RTP ──────────────────────────────────────────────────────────────────── */

static size_t
sBuildTestRtp(const test_client_t *client, uint8_t *datagram, uint16_t sequence, uint32_t timestamp)
{
  datagram[0] = 0x90;  /* V=2, P=0, X=1, CC=0 */
  datagram[1] = 111;   /* Opus */
  sPutU16(datagram + 2, sequence);
  sPutU32(datagram + 4, timestamp);
  sPutU32(datagram + 8, client->ssrc);

  /* RFC 8285 one-byte header: one extension, one word, audio level in dBov. */
  sPutU16(datagram + 12, 0xBEDEu);
  sPutU16(datagram + 14, 1);
  datagram[16] = (uint8_t)(CLIENT_AUDIO_EXT_ID << 4); /* id=1, len=0 (one byte of data) */
  datagram[17] = (uint8_t)(0x80u | 25u);             /* V=1, level=25 dBov */
  datagram[18] = 0;
  datagram[19] = 0;

  memset(datagram + 20, 0xAA, 40);
  return 60;
}

/* ── DTLS / SRTP ──────────────────────────────────────────────────────────── */

/**
 * A DTLS-SRTP peer authenticates with a self-signed certificate; the identity
 * is the fingerprint carried by signalling, which a local probe does not have.
 */
static bool
sUseEphemeralCertificate(SSL_CTX *context, test_client_t *client)
{
  EVP_PKEY *key = EVP_PKEY_Q_keygen(NULL, NULL, "EC", "P-256");
  X509 *    certificate = X509_new();
  bool      ok = false;

  if (!key || !certificate) goto done;
  if (!X509_set_version(certificate, 2) || !ASN1_INTEGER_set(X509_get_serialNumber(certificate), (long)time(NULL)) ||
      !X509_gmtime_adj(X509_getm_notBefore(certificate), 0) ||
      !X509_gmtime_adj(X509_getm_notAfter(certificate), 24 * 60 * 60) ||
      !X509_set_pubkey(certificate, key)) {
    goto done;
  }

  X509_NAME *name = X509_get_subject_name(certificate);
  if (!name || !X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC, (const unsigned char *)"ufsrvsfu-test-client",
                                           -1, -1, 0) ||
      !X509_set_issuer_name(certificate, name)) {
    goto done;
  }

  if (!X509_sign(certificate, key, EVP_sha256())) goto done;
  if (SSL_CTX_use_certificate(context, certificate) != 1 || SSL_CTX_use_PrivateKey(context, key) != 1) goto done;

  {
    unsigned char *der = NULL;
    const int      length = i2d_X509(certificate, &der);
    unsigned int   digest_length = 0;
    if (length <= 0 || EVP_Digest(der, (size_t)length, client->fingerprint, &digest_length, EVP_sha256(), NULL) != 1 ||
        digest_length != sizeof(client->fingerprint)) {
      OPENSSL_free(der);
      goto done;
    }
    OPENSSL_free(der);
  }
  ok = true;

done:
  if (!ok)
    fprintf(stderr, "[%s][FAIL] stage 2 DTLS: could not create the self-signed certificate\n", client->tag);
  X509_free(certificate);
  EVP_PKEY_free(key);
  return ok;
}

static bool
sConfigureDtlsContext(SSL_CTX *context, test_client_t *client)
{
  if (!context) return false;
  SSL_CTX_set_min_proto_version(context, DTLS1_2_VERSION);
  SSL_CTX_set_verify(context, SSL_VERIFY_NONE, NULL);
  if (SSL_CTX_set_tlsext_use_srtp(context, "SRTP_AES128_CM_SHA1_80") != 0) {
    fprintf(stderr, "[%s][FAIL] stage 2 DTLS: could not enable the use_srtp extension\n", client->tag);
    return false;
  }
  return sUseEphemeralCertificate(context, client);
}

/**
 * Drive one handshake step and flush whatever it produced. The SSL_do_handshake
 * result goes back through result_out so the caller can read more datagrams or
 * stop; false means the generated datagrams could not be sent.
 */
static bool
sHandshakeStep(SSL *ssl, BIO *write_bio, test_client_t *client, int *result_out)
{
  *result_out = SSL_do_handshake(ssl);
  if (BIO_ctrl_pending(write_bio) > 0) {
    uint8_t datagram[CLIENT_MAX_PKT_SIZE];
    int     pending;
    while ((pending = BIO_read(write_bio, datagram, (int)sizeof(datagram))) > 0) {
      if (!sSendDatagram(client, datagram, (size_t)pending)) return false;
    }
  }
  return true;
}

/* ── Stages ───────────────────────────────────────────────────────────────── */

static bool
sStageStun(test_client_t *client)
{
  uint8_t       request[CLIENT_MAX_PKT_SIZE];
  stun_writer_t writer = {.buffer = request, .capacity = sizeof(request), .position = 0};

  if (!sBuildStunBindingRequest(&writer, client, client->sfu_ufrag, CLIENT_LOCAL_UFRAG, CLIENT_DEFAULT_ICE_PWD,
                                ((uint64_t)(uint32_t)time(NULL) << 32) | (uint64_t)(uint32_t)getpid())) {
    return false;
  }
  if (!sSendDatagram(client, request, writer.position)) return false;

  const uint64_t deadline = sNowMs() + client->timeout_ms;
  for (;;) {
    uint8_t        response[CLIENT_MAX_PKT_SIZE];
    packet_class_t class = PACKET_OTHER;
    const ssize_t  received = sReceiveDatagram(client, response, sizeof(response), deadline, &class);
    if (received < 0) return false;
    if (received == 0) {
      printf("[%s][FAIL] stage 1 STUN: no binding response within %us (sent 1 datagram)\n", client->tag,
             client->timeout_ms / 1000u);
      return false;
    }
    if (class != PACKET_STUN || (size_t)received < 20) continue;
    if (memcmp(response + 8, client->transaction_id, sizeof(client->transaction_id)) != 0) {
      printf("[%s] stage 1 STUN: ignoring a response for another transaction\n", client->tag);
      continue;
    }
    if (sGetU16(response) != STUN_TYPE_BINDING_SUCCESS && sGetU16(response) != STUN_TYPE_BINDING_ERROR) {
      printf("[%s] stage 1 STUN: ignoring message type 0x%04x\n", client->tag, sGetU16(response));
      continue;
    }
    sDescribeStunResponse(client, response, (size_t)received);
    return sGetU16(response) == STUN_TYPE_BINDING_SUCCESS;
  }
}

static bool
sPrepareIdentity(test_client_t *client)
{
  if (client->ssl_ctx) return true;
  client->ssl_ctx = SSL_CTX_new(DTLS_client_method());
  if (!client->ssl_ctx) {
    fprintf(stderr, "[%s][FAIL] identity: SSL_CTX_new failed\n", client->tag);
    return false;
  }
  return sConfigureDtlsContext(client->ssl_ctx, client);
}

static bool
sStageDtls(test_client_t *client)
{
  if (!sPrepareIdentity(client)) return false;

  client->ssl = SSL_new(client->ssl_ctx);
  if (!client->ssl) {
    fprintf(stderr, "[%s][FAIL] stage 2 DTLS: SSL_new failed\n", client->tag);
    return false;
  }
  client->rbio = BIO_new(BIO_s_mem());
  client->wbio = BIO_new(BIO_s_mem());
  if (!client->rbio || !client->wbio) {
    fprintf(stderr, "[%s][FAIL] stage 2 DTLS: BIO_new failed\n", client->tag);
    return false;
  }
  SSL_set_bio(client->ssl, client->rbio, client->wbio);
  SSL_set_connect_state(client->ssl);

  const uint64_t deadline = sNowMs() + client->timeout_ms;
  while (!SSL_is_init_finished(client->ssl)) {
    int       result = 0;
    if (!sHandshakeStep(client->ssl, client->wbio, client, &result)) return false;
    if (result == 1) break;

    const int error = SSL_get_error(client->ssl, result);
    if (error == SSL_ERROR_WANT_WRITE) continue;
    if (error != SSL_ERROR_WANT_READ) {
      unsigned long reason = ERR_get_error();
      fprintf(stderr, "[%s][FAIL] stage 2 DTLS: handshake error %d (%s)\n", client->tag, error,
              reason ? ERR_error_string(reason, NULL) : "no OpenSSL error queued");
      return false;
    }

    uint8_t        datagram[CLIENT_MAX_PKT_SIZE];
    packet_class_t class = PACKET_OTHER;
    const ssize_t  received = sReceiveDatagram(client, datagram, sizeof(datagram), deadline, &class);
    if (received < 0) return false;
    if (received == 0) {
      printf("[%s][FAIL] stage 2 DTLS: handshake timed out within %us\n", client->tag,
             client->timeout_ms / 1000u);
      return false;
    }
    if (class != PACKET_DTLS) continue;
    BIO_write(client->rbio, datagram, (int)received);
  }

  const SRTP_PROTECTION_PROFILE *profile = SSL_get_selected_srtp_profile(client->ssl);
  if (!profile) {
    printf("[%s][FAIL] stage 2 DTLS: handshake completed without a DTLS-SRTP profile\n", client->tag);
    return false;
  }
  printf("[%s][PASS] stage 2 DTLS: handshake complete, SRTP profile '%s'\n", client->tag, profile->name);
  return true;
}

static bool
sCreateSrtpSession(test_client_t *client, const uint8_t *key, const uint8_t *salt, bool inbound)
{
  srtp_policy_t policy = NULL;
  if (srtp_policy_create(&policy) != srtp_err_status_ok) {
    fprintf(stderr, "[%s][FAIL] stage 3 SRTP: srtp_policy_create failed\n", client->tag);
    return false;
  }

  const srtp_err_status_t ssrc_status = srtp_policy_set_ssrc(
      policy, (srtp_ssrc_t){.type = inbound ? ssrc_any_inbound : ssrc_any_outbound, .value = 0});
  const srtp_err_status_t profile_status = srtp_policy_set_profile(policy, srtp_profile_aes128_cm_sha1_80);
  const srtp_err_status_t key_status = srtp_policy_add_key(policy, key, 16, salt, 14, NULL, 0);
  srtp_err_status_t       create_status = srtp_err_status_bad_param;
  if (ssrc_status == srtp_err_status_ok && profile_status == srtp_err_status_ok && key_status == srtp_err_status_ok) {
    create_status = srtp_create(inbound ? &client->srtp_in : &client->srtp_out, policy);
  }
  srtp_policy_destroy(policy);

  if (create_status != srtp_err_status_ok) {
    fprintf(stderr, "[%s][FAIL] stage 3 SRTP: session setup failed (ssrc=%d profile=%d key=%d create=%d)\n",
            client->tag, ssrc_status, profile_status, key_status, create_status);
    return false;
  }
  return true;
}

static bool
sStageSrtp(test_client_t *client)
{
  uint8_t material[60];
  if (SSL_export_keying_material(client->ssl, material, sizeof(material), "EXTRACTOR-dtls_srtp", 19, NULL, 0, 0) != 1) {
    fprintf(stderr, "[%s][FAIL] stage 3 SRTP: key export failed\n", client->tag);
    return false;
  }

  /* RFC 5764 §4.2: client key | server key | client salt | server salt. The
   * probe now keeps both directions: inbound with the server-write half (echo
   * or forwarded media) and outbound with the client-write half. */
  if (!sCreateSrtpSession(client, material + 16, material + 46, true)) return false;
  if (!sCreateSrtpSession(client, material, material + 32, false)) return false;

  printf("[%s][PASS] stage 3 SRTP: both directions ready\n", client->tag);
  return true;
}

static bool
sRunPublisher(test_client_t *client)
{
  uint8_t rtp[CLIENT_MAX_PKT_SIZE];
  uint8_t protected[CLIENT_MAX_PKT_SIZE];

  for (unsigned index = 0; index < client->count; index++) {
    const size_t rtp_length = sBuildTestRtp(client, rtp, (uint16_t)(index + 1), (uint32_t)(index + 1) * 960u);
    size_t       protected_length = sizeof(protected);
    const srtp_err_status_t status =
        srtp_protect(client->srtp_out, rtp, rtp_length, protected, &protected_length, 0);
    if (status != srtp_err_status_ok) {
      fprintf(stderr, "[%s][FAIL] stage 4 RTP: srtp_protect failed (%d) on packet %u\n", client->tag, status,
              index + 1);
      return false;
    }
    if (!sSendDatagram(client, protected, protected_length)) return false;

    const struct timespec pacing = {.tv_sec = 0, .tv_nsec = CLIENT_PACING_MS * 1000000u};
    nanosleep(&pacing, NULL);
  }
  printf("[%s][PASS] stage 4 RTP: sent %u encrypted SRTP packets (ssrc=0x%08x)\n", client->tag, client->count,
         client->ssrc);

  /* The engine echoes each protected packet back to its sender with the
   * server-write keys; decrypting those with our inbound session is the
   * host-level proof that DTLS-SRTP is live on both sides. */
  const uint64_t deadline = sNowMs() + client->timeout_ms;
  unsigned       echoed = 0;
  while (echoed < client->count) {
    uint8_t        datagram[CLIENT_MAX_PKT_SIZE];
    uint8_t        rtp[CLIENT_MAX_PKT_SIZE];
    packet_class_t class = PACKET_OTHER;
    const ssize_t  received = sReceiveDatagram(client, datagram, sizeof(datagram), deadline, &class);
    if (received <= 0) break;
    if (class != PACKET_RTP) continue;

    size_t                  rtp_length = sizeof(rtp);
    const srtp_err_status_t status = srtp_unprotect(client->srtp_in, datagram, (size_t)received, rtp, &rtp_length);
    if (status != srtp_err_status_ok) {
      fprintf(stderr, "[%s][FAIL] stage 4 RTP: echoed packet failed to unprotect (%d)\n", client->tag, status);
      return false;
    }
    if (rtp_length < 12) continue;
    echoed++;
    if (client->verbose) {
      printf("[%s][ECHO #%u] ssrc=0x%08x seq=%u ts=%u len=%zu\n", client->tag, echoed, sGetU32(rtp + 8),
             sGetU16(rtp + 2), sGetU32(rtp + 4), rtp_length);
    }
  }

  if (!echoed) {
    printf("[%s][FAIL] stage 4 RTP: no echoed SRTP within %us\n", client->tag, client->timeout_ms / 1000u);
    return false;
  }
  printf("[%s][PASS] stage 4 RTP: echoed media decrypted end to end (%u/%u)\n", client->tag, echoed, client->count);
  return true;
}

static bool
sRunSubscriber(test_client_t *client)
{
  printf("[%s] waiting up to %us for %u forwarded SRTP packets\n", client->tag, client->timeout_ms / 1000u,
         client->count);

  const uint64_t deadline = sNowMs() + client->timeout_ms;
  unsigned       received_count = 0;
  while (received_count < client->count) {
    uint8_t        datagram[CLIENT_MAX_PKT_SIZE];
    uint8_t        rtp[CLIENT_MAX_PKT_SIZE];
    packet_class_t class = PACKET_OTHER;
    const ssize_t  received = sReceiveDatagram(client, datagram, sizeof(datagram), deadline, &class);
    if (received < 0) return false;
    if (received == 0) break;
    if (class != PACKET_RTP) continue;

    size_t                  rtp_length = sizeof(rtp);
    const srtp_err_status_t status = srtp_unprotect(client->srtp_in, datagram, (size_t)received, rtp, &rtp_length);
    if (status != srtp_err_status_ok) {
      fprintf(stderr, "[%s][FAIL] stage 4 RTP: srtp_unprotect failed (%d) on datagram %u\n", client->tag, status,
              client->rx_rtp);
      return false;
    }
    if (rtp_length < 12) {
      printf("[%s] stage 4 RTP: ignoring a short RTP packet (%zu bytes)\n", client->tag, rtp_length);
      continue;
    }

    received_count++;
    printf("[%s][RECV #%u] decrypted RTP: ssrc=0x%08x seq=%u ts=%u len=%zu\n", client->tag, received_count,
           sGetU32(rtp + 8), sGetU16(rtp + 2), sGetU32(rtp + 4), rtp_length);
  }

  if (received_count == 0) {
    printf("[%s][FAIL] stage 4 RTP: no forwarded RTP within %us\n", client->tag, client->timeout_ms / 1000u);
    return false;
  }
  printf("[%s][PASS] stage 4 RTP: end-to-end fanout verified (%u packets)\n", client->tag, received_count);
  return true;
}

/* ── Self-test ────────────────────────────────────────────────────────────── */

/**
 * The server side of the flow is not the client's to prove, but the client's
 * own packet building, DTLS handshake and SRTP keying have to be correct before
 * a silent server can be blamed on the server. This runs all of it locally.
 */
static bool
sSelfTestStun(void)
{
  static test_client_t client = {.tag = "SELFTEST", .sfu_ufrag = CLIENT_SFU_UFRAG_SEND};
  uint8_t              request[CLIENT_MAX_PKT_SIZE];
  stun_writer_t        writer = {.buffer = request, .capacity = sizeof(request), .position = 0};

  if (!sBuildStunBindingRequest(&writer, &client, CLIENT_SFU_UFRAG_SEND, CLIENT_LOCAL_UFRAG, CLIENT_DEFAULT_ICE_PWD,
                                0x0102030405060708ull)) {
    printf("[SELFTEST][FAIL] STUN: request could not be built\n");
    return false;
  }

  const size_t   length = writer.position;
  const uint16_t declared = sGetU16(request + 2);
  if (sGetU16(request) != STUN_TYPE_BINDING_REQUEST || sGetU32(request + 4) != STUN_MAGIC_COOKIE ||
      declared != length - 20) {
    printf("[SELFTEST][FAIL] STUN: header/length mismatch (declared %u, actual %zu)\n", declared, length - 20);
    return false;
  }

  bool     has_username = false;
  bool     has_integrity = false;
  bool     has_fingerprint = false;
  size_t   integrity_offset = 0;
  uint32_t fingerprint = 0;
  for (size_t position = 20; position + 4 <= length;) {
    const uint16_t type = sGetU16(request + position);
    const uint16_t attribute_length = sGetU16(request + position + 2);
    if (position + 4u + attribute_length > length) {
      printf("[SELFTEST][FAIL] STUN: attribute overruns the message at %zu\n", position);
      return false;
    }
    switch (type) {
      case STUN_ATTR_USERNAME: {
        static const char expected_username[] = CLIENT_SFU_UFRAG_SEND ":" CLIENT_LOCAL_UFRAG;
        has_username = attribute_length == sizeof(expected_username) - 1 &&
                       memcmp(request + position + 4, expected_username, attribute_length) == 0;
        break;
      }
      case STUN_ATTR_MESSAGE_INTEGRITY:
        has_integrity = attribute_length == 20;
        integrity_offset = position;
        break;
      case STUN_ATTR_FINGERPRINT:
        has_fingerprint = attribute_length == 4;
        fingerprint = sGetU32(request + position + 4);
        break;
      default: break;
    }
    position += 4u + ((attribute_length + 3u) & ~(size_t)3u);
  }

  if (!has_username || !has_integrity || !has_fingerprint) {
    printf("[SELFTEST][FAIL] STUN: missing USERNAME/MESSAGE-INTEGRITY/FINGERPRINT (%d/%d/%d)\n", has_username,
           has_integrity, has_fingerprint);
    return false;
  }

  /* FINGERPRINT covers the message with the final length in place. */
  if ((sCrc32(request, length - 8) ^ STUN_FINGERPRINT_XOR) != fingerprint) {
    printf("[SELFTEST][FAIL] STUN: FINGERPRINT does not cover the message\n");
    return false;
  }

  /* MESSAGE-INTEGRITY covers the message with the length that includes it. */
  sPutU16(request + 2, (uint16_t)(integrity_offset - 20 + 24));
  uint8_t      integrity[EVP_MAX_MD_SIZE];
  unsigned int integrity_length = 0;
  HMAC(EVP_sha1(), CLIENT_DEFAULT_ICE_PWD, (int)strlen(CLIENT_DEFAULT_ICE_PWD), request, integrity_offset, integrity,
       &integrity_length);
  sPutU16(request + 2, declared);
  if (integrity_length != 20 || memcmp(integrity, request + integrity_offset + 4, 20) != 0) {
    printf("[SELFTEST][FAIL] STUN: MESSAGE-INTEGRITY does not verify\n");
    return false;
  }

  printf("[SELFTEST][PASS] STUN: %zu-byte binding request, USERNAME/PRIORITY/USE-CANDIDATE/ICE-CONTROLLING, "
         "integrity and fingerprint verify\n",
         length);
  return true;
}

static bool
sSelfTestDtls(void)
{
  static const char *tag = "SELFTEST";
  bool               ok = false;
  SSL_CTX *          client_context = NULL;
  SSL_CTX *          server_context = NULL;
  SSL *              client = NULL;
  SSL *              server = NULL;
  BIO *              client_write = NULL;
  BIO *              client_read = NULL;
  BIO *              server_write = NULL;
  BIO *              server_read = NULL;

  client_context = SSL_CTX_new(DTLS_client_method());
  server_context = SSL_CTX_new(DTLS_server_method());
  test_client_t probe = {.tag = tag};
  if (!sConfigureDtlsContext(client_context, &probe) || !sConfigureDtlsContext(server_context, &probe)) goto done;
  if (BIO_new_bio_pair(&client_write, 0, &server_read, 0) != 1) goto done;
  if (BIO_new_bio_pair(&server_write, 0, &client_read, 0) != 1) goto done;

  client = SSL_new(client_context);
  server = SSL_new(server_context);
  if (!client || !server) goto done;
  SSL_set_bio(client, client_read, client_write);
  SSL_set_bio(server, server_read, server_write);
  client_read = client_write = server_read = server_write = NULL;
  SSL_set_connect_state(client);
  SSL_set_accept_state(server);

  for (unsigned round = 0; round < 64 && !(SSL_is_init_finished(client) && SSL_is_init_finished(server)); round++) {
    const int client_result = SSL_do_handshake(client);
    const int server_result = SSL_do_handshake(server);
    if (client_result == 1 && server_result == 1) break;
    if (client_result != 1 && SSL_get_error(client, client_result) != SSL_ERROR_WANT_READ &&
        SSL_get_error(client, client_result) != SSL_ERROR_WANT_WRITE) {
      printf("[SELFTEST][FAIL] DTLS: client handshake error %d\n", SSL_get_error(client, client_result));
      goto done;
    }
    if (server_result != 1 && SSL_get_error(server, server_result) != SSL_ERROR_WANT_READ &&
        SSL_get_error(server, server_result) != SSL_ERROR_WANT_WRITE) {
      printf("[SELFTEST][FAIL] DTLS: server handshake error %d\n", SSL_get_error(server, server_result));
      goto done;
    }
  }

  if (!SSL_is_init_finished(client) || !SSL_is_init_finished(server)) {
    printf("[SELFTEST][FAIL] DTLS: handshake did not complete\n");
    goto done;
  }
  if (!SSL_get_selected_srtp_profile(client) || !SSL_get_selected_srtp_profile(server)) {
    printf("[SELFTEST][FAIL] DTLS: no DTLS-SRTP profile negotiated\n");
    goto done;
  }

  uint8_t client_material[60];
  uint8_t server_material[60];
  if (SSL_export_keying_material(client, client_material, sizeof(client_material), "EXTRACTOR-dtls_srtp", 19, NULL, 0,
                                 0) != 1 ||
      SSL_export_keying_material(server, server_material, sizeof(server_material), "EXTRACTOR-dtls_srtp", 19, NULL, 0,
                                 0) != 1) {
    printf("[SELFTEST][FAIL] DTLS: keying material export failed\n");
    goto done;
  }
  if (memcmp(client_material, server_material, sizeof(client_material)) != 0) {
    printf("[SELFTEST][FAIL] DTLS: both peers exported different keying material\n");
    goto done;
  }

  printf("[SELFTEST][PASS] DTLS: handshake complete, SRTP profile '%s', 60-byte exporter matches\n",
         SSL_get_selected_srtp_profile(client)->name);
  ok = true;

done:
  SSL_free(client);
  SSL_free(server);
  BIO_free(client_write);
  BIO_free(client_read);
  BIO_free(server_write);
  BIO_free(server_read);
  SSL_CTX_free(client_context);
  SSL_CTX_free(server_context);
  return ok;
}

static bool
sSelfTestSrtp(void)
{
  static test_client_t publisher = {.tag = "SELFTEST"};
  static test_client_t subscriber = {.tag = "SELFTEST"};
  uint8_t              material[60] = {0};
  bool                 ok = false;

  if (RAND_bytes(material, (int)sizeof(material)) != 1) {
    printf("[SELFTEST][FAIL] SRTP: RAND_bytes failed\n");
    return false;
  }
  if (!sCreateSrtpSession(&publisher, material, material + 32, false) ||
      !sCreateSrtpSession(&subscriber, material, material + 32, true)) {
    goto done;
  }

  uint8_t  rtp[CLIENT_MAX_PKT_SIZE];
  uint8_t  protected[CLIENT_MAX_PKT_SIZE];
  uint8_t  unprotected[CLIENT_MAX_PKT_SIZE];
  const size_t rtp_length = sBuildTestRtp(&publisher, rtp, 7, 7 * 960u);
  size_t       protected_length = sizeof(protected);
  if (srtp_protect(publisher.srtp_out, rtp, rtp_length, protected, &protected_length, 0) != srtp_err_status_ok) {
    printf("[SELFTEST][FAIL] SRTP: srtp_protect failed\n");
    goto done;
  }

  size_t unprotected_length = sizeof(unprotected);
  if (srtp_unprotect(subscriber.srtp_in, protected, protected_length, unprotected, &unprotected_length) !=
      srtp_err_status_ok) {
    printf("[SELFTEST][FAIL] SRTP: srtp_unprotect failed\n");
    goto done;
  }
  if (unprotected_length != rtp_length || memcmp(unprotected, rtp, rtp_length) != 0) {
    printf("[SELFTEST][FAIL] SRTP: unprotected RTP differs from the original\n");
    goto done;
  }

  /* A tampered packet must not authenticate. */
  protected[protected_length - 1] ^= 0x01u;
  size_t tampered_length = sizeof(unprotected);
  if (srtp_unprotect(subscriber.srtp_in, protected, protected_length, unprotected, &tampered_length) ==
      srtp_err_status_ok) {
    printf("[SELFTEST][FAIL] SRTP: a tampered packet was accepted\n");
    goto done;
  }

  printf("[SELFTEST][PASS] SRTP: 60-byte keying material round-trips RTP and rejects a tampered tag\n");
  ok = true;

done:
  if (publisher.srtp_out) srtp_dealloc(publisher.srtp_out);
  if (subscriber.srtp_in) srtp_dealloc(subscriber.srtp_in);
  return ok;
}

static bool
sSelfTest(void)
{
  const bool stun_ok = sSelfTestStun();
  const bool dtls_ok = sSelfTestDtls();
  const bool srtp_ok = sSelfTestSrtp();
  if (stun_ok && dtls_ok && srtp_ok) {
    printf("[SELFTEST][PASS] client staging is correct; the server flow is what remains to be proven\n");
    return true;
  }
  return false;
}

/* ── Option handling ──────────────────────────────────────────────────────── */

static void
sPrintUsage(const char *program)
{
  printf("Usage: %s --send|--recv [options] | --selftest\n"
         "\n"
         "  --send              publish RTP to the server (publisher peer)\n"
         "  --recv              receive RTP forwarded by the server (subscriber peer)\n"
         "  -H, --host ADDR     server address (default %s)\n"
         "  -p, --port PORT     server UDP port (default %u)\n"
         "  -n, --count N       RTP packets to send or expect (default %u)\n"
         "  -t, --timeout SEC   per-stage and collection timeout (default %u)\n"
         "      --ssrc SSRC     RTP SSRC, decimal or 0x-prefixed (default 0x%08x)\n"
         "      --console H:P   register this peer through the TLS command console\n"
         "      --shard N       shard the registration targets (default 0)\n"
         "  -v, --verbose       dump every datagram sent and received\n"
         "      --selftest      run the local staging/crypto check, no network\n"
         "  -h, --help          this text\n"
         "\n"
         "Exit: 0 pass, 1 usage, 2 stage failure, 3 no datagram received.\n",
         program, CLIENT_DEFAULT_HOST, CLIENT_DEFAULT_PORT, CLIENT_DEFAULT_COUNT, CLIENT_DEFAULT_TIMEOUT,
         CLIENT_DEFAULT_SSRC);
}

static bool
sParseUnsigned(const char *text, unsigned *out)
{
  if (!text || !*text) return false;
  char *         end = NULL;
  const unsigned long value = strtoul(text, &end, 10);
  if (!end || *end != '\0' || value > 65535ul) return false;
  *out = (unsigned)value;
  return true;
}

/**
 * Returns true when the command line is usable. --help and --selftest are
 * reported through the options so main() can run them without a peer role.
 */
static bool
sParseOptions(int argc, char **argv, client_options_t *options, bool *selftest)
{
  options->host = CLIENT_DEFAULT_HOST;
  options->port = CLIENT_DEFAULT_PORT;
  options->count = CLIENT_DEFAULT_COUNT;
  options->timeout_seconds = CLIENT_DEFAULT_TIMEOUT;
  options->ssrc = CLIENT_DEFAULT_SSRC;
  options->shard = 0;

  bool role = false;
  for (int index = 1; index < argc; index++) {
    const char *argument = argv[index];
    if (strcmp(argument, "--send") == 0) {
      if (role) {
        fprintf(stderr, "--send and --recv are mutually exclusive\n");
        return false;
      }
      role = true;
      options->is_recv = false;
    } else if (strcmp(argument, "--recv") == 0) {
      if (role) {
        fprintf(stderr, "--send and --recv are mutually exclusive\n");
        return false;
      }
      role = true;
      options->is_recv = true;
    } else if (strcmp(argument, "--selftest") == 0) {
      *selftest = true;
    } else if (strcmp(argument, "-v") == 0 || strcmp(argument, "--verbose") == 0) {
      options->verbose = true;
    } else if (strcmp(argument, "-h") == 0 || strcmp(argument, "--help") == 0) {
      sPrintUsage(argv[0]);
      exit(EXIT_SUCCESS);
    } else if (strcmp(argument, "-H") == 0 || strcmp(argument, "--host") == 0) {
      if (++index >= argc) {
        fprintf(stderr, "%s needs a value\n", argument);
        return false;
      }
      options->host = argv[index];
    } else if (strcmp(argument, "-p") == 0 || strcmp(argument, "--port") == 0) {
      if (++index >= argc || !sParseUnsigned(argv[index], &options->port) || !options->port) {
        fprintf(stderr, "%s needs a port between 1 and 65535\n", argument);
        return false;
      }
    } else if (strcmp(argument, "-n") == 0 || strcmp(argument, "--count") == 0) {
      if (++index >= argc || !sParseUnsigned(argv[index], &options->count) || !options->count ||
          options->count > CLIENT_COUNT_MAX) {
        fprintf(stderr, "%s needs a count between 1 and %u\n", argument, CLIENT_COUNT_MAX);
        return false;
      }
    } else if (strcmp(argument, "-t") == 0 || strcmp(argument, "--timeout") == 0) {
      if (++index >= argc || !sParseUnsigned(argv[index], &options->timeout_seconds) || !options->timeout_seconds) {
        fprintf(stderr, "%s needs a timeout in whole seconds\n", argument);
        return false;
      }
    } else if (strcmp(argument, "--console") == 0) {
      if (++index >= argc) {
        fprintf(stderr, "--console needs HOST:PORT\n");
        return false;
      }
      options->console = argv[index];
    } else if (strcmp(argument, "--shard") == 0) {
      if (++index >= argc || !sParseUnsigned(argv[index], &options->shard)) {
        fprintf(stderr, "--shard needs a shard index\n");
        return false;
      }
    } else if (strcmp(argument, "--ssrc") == 0) {
      if (++index >= argc) {
        fprintf(stderr, "--ssrc needs a value\n");
        return false;
      }
      char *        end = NULL;
      const unsigned long value = strtoul(argv[index], &end, 0);
      if (!end || *end != '\0' || value > 0xFFFFFFFFul) {
        fprintf(stderr, "--ssrc needs a 32-bit value, decimal or 0x-prefixed\n");
        return false;
      }
      options->ssrc = (uint32_t)value;
    } else {
      fprintf(stderr, "unknown option: %s\n", argument);
      return false;
    }
  }

  if (!*selftest && !role) {
    fprintf(stderr, "one of --send, --recv or --selftest is required\n");
    return false;
  }
  if (*selftest && role) {
    fprintf(stderr, "--selftest does not take a peer role\n");
    return false;
  }
  return true;
}


/* ── Console provisioning ─────────────────────────────────────────────────── */

/**
 * PUT /server/peer/<shard>/<ufrag>/<pwd>/<sha256-hex> over the TLS command
 * console. Signalling is not wired yet, so this is how a local probe tells a
 * running server which credentials and fingerprint to expect. The console is
 * admin-only and TLS-protected; the route is documented as a test seam.
 */
static bool
sRegisterWithConsole(const client_options_t *options, test_client_t *client)
{
  if (!options->console) return true;

  char host[128];
  const char *colon = strrchr(options->console, ':');
  if (!colon || (size_t)(colon - options->console) >= sizeof(host)) {
    fprintf(stderr, "[%s][FAIL] registration: --console wants HOST:PORT\n", client->tag);
    return false;
  }
  memcpy(host, options->console, (size_t)(colon - options->console));
  host[colon - options->console] = '\0';
  const unsigned port = (unsigned)strtoul(colon + 1, NULL, 10);
  if (!port) {
    fprintf(stderr, "[%s][FAIL] registration: bad console port\n", client->tag);
    return false;
  }

  SSL_CTX *context = SSL_CTX_new(TLS_client_method());
  if (!context) return false;
  SSL_CTX_set_verify(context, SSL_VERIFY_NONE, NULL);
  SSL *ssl = SSL_new(context);
  if (!ssl) {
    SSL_CTX_free(context);
    return false;
  }

  struct sockaddr_in address = {.sin_family = AF_INET, .sin_port = htons((uint16_t)port)};
  if (inet_pton(AF_INET, host, &address.sin_addr) != 1) {
    fprintf(stderr, "[%s][FAIL] registration: '%s' is not an IPv4 address\n", client->tag, host);
    SSL_free(ssl);
    SSL_CTX_free(context);
    return false;
  }
  const int fd = socket(AF_INET, SOCK_STREAM, 0);
  struct timeval timeout = {.tv_sec = 3, .tv_usec = 0};
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
  setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
  if (fd < 0 || connect(fd, (const struct sockaddr *)&address, sizeof(address)) != 0) {
    fprintf(stderr, "[%s][FAIL] registration: cannot reach the console %s:%u\n", client->tag, host, port);
    if (fd >= 0) close(fd);
    SSL_free(ssl);
    SSL_CTX_free(context);
    return false;
  }
  SSL_set_fd(ssl, fd);
  if (SSL_connect(ssl) != 1) {
    fprintf(stderr, "[%s][FAIL] registration: console TLS handshake failed\n", client->tag);
    SSL_free(ssl);
    SSL_CTX_free(context);
    close(fd);
    return false;
  }

  char fingerprint_hex[65];
  for (size_t index = 0; index < sizeof(client->fingerprint); index++) {
    snprintf(fingerprint_hex + index * 2u, 3, "%02x", client->fingerprint[index]);
  }
  fingerprint_hex[64] = '\0';

  char request[512];
  const int request_length =
      snprintf(request, sizeof(request), "PUT /server/peer/%u/%s/%s/%s\n", options->shard, client->sfu_ufrag,
               client->sfu_pwd, fingerprint_hex);
  bool ok = false;
  if (request_length > 0 && SSL_write(ssl, request, request_length) == request_length) {
    char   response[512];
    const int received = SSL_read(ssl, response, (int)sizeof(response) - 1);
    if (received > 0) {
      response[received] = '\0';
      ok = strstr(response, "registered") != NULL;
      if (!ok) fprintf(stderr, "[%s][FAIL] registration: %s\n", client->tag, response);
    } else {
      fprintf(stderr, "[%s][FAIL] registration: no console reply\n", client->tag);
    }
  }
  if (ok) printf("[%s][PASS] provisioning: peer registered on shard %u\n", client->tag, options->shard);

  SSL_shutdown(ssl);
  SSL_free(ssl);
  SSL_CTX_free(context);
  close(fd);
  return ok;
}

/* ── Entry point ──────────────────────────────────────────────────────────── */

static bool
sOpenSocket(test_client_t *client, const client_options_t *options)
{
  client->sock = socket(AF_INET, SOCK_DGRAM, 0);
  if (client->sock < 0) {
    perror("socket");
    return false;
  }

  client->server.sin_family = AF_INET;
  client->server.sin_port = htons((uint16_t)options->port);
  if (inet_pton(AF_INET, options->host, &client->server.sin_addr) != 1) {
    fprintf(stderr, "not an IPv4 address: %s\n", options->host);
    return false;
  }
  return true;
}

static void
sDestroyClient(test_client_t *client)
{
  if (client->srtp_in) {
    srtp_dealloc(client->srtp_in);
    client->srtp_in = NULL;
  }
  if (client->srtp_out) {
    srtp_dealloc(client->srtp_out);
    client->srtp_out = NULL;
  }
  if (client->ssl) SSL_free(client->ssl);
  if (client->ssl_ctx) SSL_CTX_free(client->ssl_ctx);
  if (client->sock >= 0) close(client->sock);
  client->ssl = NULL;
  client->ssl_ctx = NULL;
  client->sock = -1;
}

int
main(int argc, char **argv)
{
  client_options_t options = {0};
  bool             selftest = false;
  if (!sParseOptions(argc, argv, &options, &selftest)) {
    sPrintUsage(argv[0]);
    return 1;
  }
  if (srtp_init() != srtp_err_status_ok) {
    fprintf(stderr, "srtp_init failed\n");
    return 2;
  }

  int exit_code = 2;
  if (selftest) {
    exit_code = sSelfTest() ? 0 : 2;
    srtp_shutdown();
    return exit_code;
  }

  test_client_t client = {
      .sock = -1,
      .is_recv = options.is_recv,
      .tag = options.is_recv ? "SUBSCRIBER" : "PUBLISHER",
      .sfu_ufrag = options.is_recv ? CLIENT_SFU_UFRAG_RECV : CLIENT_SFU_UFRAG_SEND,
      .sfu_pwd = CLIENT_DEFAULT_ICE_PWD,
      .ssrc = options.ssrc,
      .count = options.count,
      .timeout_ms = options.timeout_seconds * 1000u,
      .verbose = options.verbose,
  };

  printf("[%s] flow probe %s:%u, count=%u, timeout=%us, ssrc=0x%08x\n", client.tag, options.host, options.port,
         client.count, options.timeout_seconds, client.ssrc);

  if (!sOpenSocket(&client, &options)) goto done;
  /* The console registration needs our certificate fingerprint, so the
   * identity is created before the first datagram, not in stage 2. */
  if (!sPrepareIdentity(&client)) goto done;
  if (!sRegisterWithConsole(&options, &client)) goto done;
  /* The shard drains its command queue before it reads a batch; give the
   * registration one turn to land so stage 1 does not race it. */
  if (options.console) usleep(100000);
  if (!sStageStun(&client)) goto done;
  if (!sStageDtls(&client)) goto done;
  if (!sStageSrtp(&client)) goto done;

  if (client.is_recv) {
    if (!sRunSubscriber(&client)) goto done;
  } else {
    if (!sRunPublisher(&client)) goto done;
  }
  exit_code = 0;

done:
  /* A stage that never saw a datagram is the server-silent case, not a
   * malformed exchange; keep it distinct for the runner. */
  if (exit_code != 0 && client.rx_datagrams == 0) exit_code = 3;
  printf("[%s] summary: tx=%u rx=%u (stun=%u dtls=%u rtp=%u rtcp=%u other=%u)\n", client.tag, client.tx_datagrams,
         client.rx_datagrams, client.rx_stun, client.rx_dtls, client.rx_rtp, client.rx_rtcp, client.rx_other);
  sDestroyClient(&client);
  srtp_shutdown();
  return exit_code;
}

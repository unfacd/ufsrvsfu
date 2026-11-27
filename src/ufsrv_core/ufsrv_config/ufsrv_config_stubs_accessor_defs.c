/**
* @file ufsrv_config_stubs_accessor_defs.c
 * @brief ufsrvapi-owned custom config setters for leaf fields.
 *
 * The generator emits declarations and lifecycle bridges for
 * `is_keep_custom_setter` fields; the definitions live here because they are
 * application domain code.  Array fields marshal the NUL-delimited blob
 * produced by the configfile processor into the pre-allocated DistinctArray
 * slot carried by the generated field table.
 *
 * Copyright (C) 2015-2026 unfacd works
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include <ufsrvcorelib/ufsrv_core/ufsrv_config/generated/ufsrv_config_accessor_decls_generated.h>
#include <ufsrvcorelib/ufsrv_core/ufsrv_config/ufsrv_config.h>
#include <ufsrvcorelib/ufsrv_core/ufsrv_config/ufsrv_config_secret.h>

#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>


/* The grant-signing PEM is held in the config file as an enc:v1 envelope and is
 * decrypted exactly once, on first use. The instance secret key is only loaded
 * by ConfigFinalizeSensitiveConfig(), after the config file has been marshalled
 * into the store, so a setter cannot decrypt it. Returns the PEM text, or NULL
 * when the key is absent or could not be decrypted. */
static pthread_once_t s_jwt_grant_key_once = PTHREAD_ONCE_INIT;
static char *s_jwt_grant_key;

static void
sDecryptJwtGrantKeyOnce(void)
{
  const UfsrvConfigValue *slot = UfsrvConfigConfFileValuesInstance(UFSRV_CONFIG_FIELD_SFU_SIGNALLING_JWT_GRANT_KEY);
  const char *envelope = slot->stored_value.str_val;
  if (!envelope || !*envelope) return;

  const unsigned char *key = UfsrvConfigUfsrvSecretKeyAsPtr();
  if (!key) {
    syslog(LOG_ERR, "%s: the instance secret key is not loaded; 'sfu_signalling.jwt_grant_key' cannot be decrypted", __func__);
    return;
  }

  char *plaintext = NULL;
  if (SecretConfigDecrypt(envelope, key, &plaintext) != 0) {
    syslog(LOG_ERR, "%s: 'sfu_signalling.jwt_grant_key' could not be decrypted", __func__);
    return;
  }

  s_jwt_grant_key = plaintext;
}

char *
UfsrvConfigSfuSignallingJwtGrantKey(void)
{
  pthread_once(&s_jwt_grant_key_once, sDecryptJwtGrantKeyOnce);
  return s_jwt_grant_key;
}

/* Same contract as the grant key: the REST TLS private key is stored as an
 * enc:v1 envelope and decrypted once, on first use. Returns the PEM text, or
 * NULL when the key is absent or could not be decrypted. */
static pthread_once_t s_tls_private_key_once = PTHREAD_ONCE_INIT;
static char *s_tls_private_key;

static void
sDecryptTlsPrivateKeyOnce(void)
{
  const UfsrvConfigValue *slot = UfsrvConfigConfFileValuesInstance(UFSRV_CONFIG_FIELD_SFU_REST_SERVER_TLS_PRIVATE_KEY);
  const char *envelope = slot->stored_value.str_val;
  if (!envelope || !*envelope) return;
  if (strncmp(envelope, "enc:v1:", sizeof("enc:v1:") - 1) != 0) {
    syslog(LOG_ERR, "%s: 'rest_server.tls.private_key' must contain an enc:v1 envelope", __func__);
    return;
  }

  const unsigned char *key = UfsrvConfigUfsrvSecretKeyAsPtr();
  if (!key) {
    syslog(LOG_ERR, "%s: the instance secret key is not loaded; 'rest_server.tls.private_key' cannot be decrypted", __func__);
    return;
  }

  char *plaintext = NULL;
  if (SecretConfigDecrypt(envelope, key, &plaintext) != 0) {
    syslog(LOG_ERR, "%s: 'rest_server.tls.private_key' could not be decrypted", __func__);
    return;
  }

  s_tls_private_key = plaintext;
}

char *
UfsrvConfigSfuRestServerTlsPrivateKey(void)
{
  pthread_once(&s_tls_private_key_once, sDecryptTlsPrivateKeyOnce);
  return s_tls_private_key;
}

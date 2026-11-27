"""Issue test JWTs with a temporary Ed25519 key. Production grants come from chat."""
import base64
import json
import os
import pathlib
import subprocess
import sys
import tempfile
import time

from cryptography.hazmat.primitives.ciphers.aead import AESGCM

work = pathlib.Path(sys.argv[1])
key = work / "grant.pem"
subprocess.run(["openssl", "genpkey", "-algorithm", "ED25519", "-out", key], check=True)

def base64url(data):
    return base64.urlsafe_b64encode(data).rstrip(b"=")

issuer = "configured-test-issuer"
audience = "configured-test-audience"
origin = "https://configured-sfu.example.test"
secret = AESGCM.generate_key(bit_length=256)
nonce = os.urandom(12)
sealed = AESGCM(secret).encrypt(nonce, key.read_bytes(), None)
(work / "ufsrv_secret_key").write_text(secret.hex() + "\n")
(work / "signalling.json").write_text(json.dumps({
    "jwt_grant_key": f"enc:v1:{nonce.hex()}:{sealed[:-16].hex()}:{sealed[-16:].hex()}",
    "grant_issuer": issuer, "grant_audience": audience, "grant_origin_url": origin,
}))

def token(**claims):
    payload = dict(iss=issuer, aud=audience, sub="test-user", conference_id="public-probe",
                   exp=int(time.time()) + 300,
                   scope="conference:start conference:join media:publish media:subscribe")
    payload.update(claims)
    message = b".".join(base64url(json.dumps(part).encode()) for part in (
        {"alg": "EdDSA", "typ": "JWT"}, payload))
    with tempfile.NamedTemporaryFile(dir=work) as data:
        data.write(message)
        data.flush()
        signature = subprocess.check_output(["openssl", "pkeyutl", "-sign", "-rawin", "-inkey", key,
                                             "-in", data.name])
    return (message + b"." + base64url(signature)).decode()

tokens = dict(issuer=issuer, audience=audience, origin=origin, valid=token(), otherRoom=token(conference_id="other-room"),
              limited=token(scope="conference:join"),
              join=token(sub="browser-subscriber", scope="conference:join media:subscribe"),
              joinPublisher=token(sub="browser-subscriber", scope="conference:join media:publish media:subscribe"))
(work / "grants.json").write_text(json.dumps(tokens))

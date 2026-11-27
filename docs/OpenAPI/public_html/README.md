# OpenAPI publishing

Static Swagger UI for the spec in `docs/OpenAPI/`. It is served directly by
nginx from a public directory; there is no Node process at runtime.

```text
public_html/
├── index.html          Swagger UI shell (loads the spec in the browser)
├── specs/
│   └── sfu.json        symlink -> ../../ufsrv sfu.json
└── swagger-ui/         pinned swagger-ui-dist assets (v5.33.3)
```

The spec stays single-source: `specs/` holds a relative symlink, so editing
`ufsrv sfu.json` is immediately what the UI fetches.

## One-off setup

1. Pin and fetch the Swagger UI assets (already vendored here at v5.33.3):

   ```sh
   tmp=$(mktemp -d)
   cd "$tmp" && npm pack swagger-ui-dist@5.33.3 && tar -xzf swagger-ui-dist-5.33.3.tgz
   cp package/swagger-ui-bundle.js package/swagger-ui-standalone-preset.js \
      package/swagger-ui.css package/index.css package/favicon-16x16.png \
      package/favicon-32x32.png package/oauth2-redirect.html \
      package/LICENSE <public_html>/swagger-ui/
   ```

2. Publish the directory and point nginx at it:

   ```nginx
   location /sfu-api-docs/ {
       alias /srv/www/sfu-api-docs/;
       index index.html;
       disable_symlinks off;   # required for specs/*.json symlinks
   }
   location /sfu-api-docs/specs/ {
       alias /srv/www/sfu-api-docs/specs/;
       default_type application/json;
       add_header Cache-Control "no-cache";
   }
   ```

   `nginx -t && systemctl reload nginx`.

3. Optional: gate the location with `auth_basic` or an IP allow-list. The
   listener this API describes is an administrative control plane over a media
   server, so publishing it publicly without one is a mistake.

## Recurring

1. Edit the spec (`docs/OpenAPI/ufsrv sfu.json`) and commit it.
2. Validate it (the Swagger UI does not validate):

   ```sh
   npx --yes @redocly/cli lint "docs/OpenAPI/ufsrv sfu.json"
   ```

3. Publish the directory to the nginx root. Use `-L`: the deployed copy must
   contain the spec **contents**, not the relative symlink (it only resolves
   inside `docs/OpenAPI/` and would dangle, producing "Failed to load API
   definition"):

   ```sh
   rsync -aL --delete docs/OpenAPI/public_html/ /srv/www/sfu-api-docs/
   ```

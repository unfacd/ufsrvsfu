return {
    ufsrvsfu = {
        is_enabled = { type = "boolean", required = false, default = false },
        router_count = { type = "integer", required = false, default = 1, min = 1 },
        base_port = { type = "integer", required = false, default = 40000, min = 1, max = 65535 },
        -- Conference-grant signalling. jwt_grant_key is an enc:v1 envelope of
        -- the Ed25519 PEM that signs grants; decrypted once, on first use.
        sfu_signalling = {
            is_enabled       = { type = "boolean", required = false, default = true },
            jwt_grant_key    = { type = "string",  required = false, default = "" },
            grant_issuer     = { type = "string",  required = false, default = "ufsrvsfu-signalling" },
            grant_audience   = { type = "string",  required = false, default = "ufsrvsfu" },
            grant_origin_url = { type = "string",  required = false, default = "https://localhost" }
        },
        -- Socket behaviour and batch depth. Capacity fields are per shard.
        io = {
            recv_batch = { type = "integer", required = false, default = 64, min = 1, max = 256 },
            send_batch = { type = "integer", required = false, default = 64, min = 1, max = 256 },
            rcvbuf_bytes = { type = "integer", required = false, default = 8388608, min = 65536, max = 67108864 },
            sndbuf_bytes = { type = "integer", required = false, default = 8388608, min = 65536, max = 67108864 },
            reuseport = { type = "boolean", required = false, default = true },
            path_mtu_discover = { type = "boolean", required = false, default = true },
            busy_poll_us = { type = "integer", required = false, default = 0, min = 0, max = 1000 },
        },

        shard = {
            max = { type = "integer", required = false, default = 64, min = 1, max = 64 },
            poll_ms = { type = "integer", required = false, default = 100, min = 1, max = 1000 },
            command_pool = { type = "integer", required = false, default = 256, min = 16, max = 65536 },
        },

        slab = {
            packets = { type = "integer", required = false, default = 8192, min = 256, max = 1048576 },
        },

        ice = {
            consent_timeout_seconds = { type = "integer", required = false, default = 30, min = 1, max = 3600 },
        },

        rooms = {
            max = { type = "integer", required = false, default = 256, min = 1, max = 65535 },
        },

        rtcp = {
            interval_seconds = { type = "integer", required = false, default = 5, min = 1, max = 60 },
            pli_min_interval_ms = { type = "integer", required = false, default = 1000, min = 100, max = 10000 },
        },

        peers = {
            capacity = { type = "integer", required = false, default = 256, min = 1, max = 65535 },
            idle_timeout_seconds = { type = "integer", required = false, default = 60, min = 1, max = 86400 },
        },

        queues = {
            depth = { type = "integer", required = false, default = 1024, min = 2, max = 65536 },
        },

        nack = {
            retransmit_per_second = { type = "integer", required = false, default = 250, min = 0, max = 100000 },
        },

        -- Reverse publishing of events.
        events = {
            is_enabled = { type = "boolean", required = false, default = true },
            http_webhook = {
                is_enabled = { type = "boolean", required = false, default = false },
                -- Destination URL for JSON event batches.
                endpoint = { type = "string", required = true },
                -- Shared secret for authenticating webhook requests.
                auth_token = { type = "string", required = false, default = "" },
                -- Maximum events per JSON POST.
                batch_max_events = { type = "integer", required = false, default = 32, min = 1, max = 2147483647 },
                -- Maximum wait before flushing a partial batch.
                batch_linger_ms = { type = "integer", required = false, default = 15, min = 0, max = 2147483647 },
                -- Per-request timeout.
                http_timeout_ms = { type = "integer", required = false, default = 1000, min = 1, max = 2147483647 },
                -- Retries for transient HTTP or network failures.
                max_retries = { type = "integer", required = false, default = 2, min = 0, max = 2147483647 },
            },
            unix_socket = {
                type = "table",
                fields = {
                    is_enabled = { type = "boolean", required = false, default = false },
                    socket_path = { type = "string", required = false, default = "" },
                },
                validate = function(config, path)
                    local socket_path = config.socket_path
                    if socket_path == "" and not config.is_enabled then
                        return
                    end
                    -- Linux sockaddr_un.sun_path includes the terminating NUL.
                    if socket_path:sub(1, 1) ~= "/" or #socket_path > 107
                            or socket_path:find("\0", 1, true) then
                        error(path .. ".socket_path must be an absolute Unix socket path of at most 107 bytes")
                    end
                end,
            },
            tcp_stream = {
                is_enabled = { type = "boolean", required = false, default = false },
            },
            -- Event triggers and throttling shared by all transports.
            event_triggers = {
                emit_peer_connected = { type = "boolean", required = false, default = true },
                emit_peer_disconnected = { type = "boolean", required = false, default = true },
                emit_dominant_speaker = { type = "boolean", required = false, default = true },
                emit_publication_added = { type = "boolean", required = false, default = false },
                emit_publication_removed = { type = "boolean", required = false, default = false },
                emit_ice_restart_succeeded = { type = "boolean", required = false, default = false },
                emit_ice_restart_failed = { type = "boolean", required = false, default = false },
                emit_room_idle = { type = "boolean", required = false, default = false },
                emit_event_delivery_gap = { type = "boolean", required = false, default = false },
                ice_consent_timeout_ms = { type = "integer", required = false, default = 5000, min = 1, max = 2147483647 },
                dominant_speaker_hold_ms = { type = "integer", required = false, default = 300, min = 0, max = 2147483647 },
                dominant_speaker_min_interval_ms = { type = "integer", required = false, default = 250, min = 0, max = 2147483647 },
                dominant_speaker_silence_dbov = { type = "integer", required = false, default = -50, min = -127, max = 0 },
            },
            -- Ring buffer and resilience shared by all transports.
            queue_specs = {
                queue_capacity = { type = "integer", required = false, default = 4096, min = 1, max = 2147483647 },
                connect_timeout_ms = { type = "integer", required = false, default = 1000, min = 1, max = 2147483647 },
                write_timeout_ms = { type = "integer", required = false, default = 500, min = 1, max = 2147483647 },
                reconnect_backoff_ms = { type = "integer", required = false, default = 250, min = 0, max = 2147483647 },
            },
        },

        -- REST listener: startup gate, worker pool, and optional HTTPS.
        rest_server = {
            is_enabled   = { type = "boolean", required = false, default = false },
            workers_pool = { type = "integer", required = false, default = 2, min = 1 },
            tls = {
                is_enabled       = { type = "boolean", required = false, default = false },
                certificate_file = { type = "string",  required = false, default = "ufsrvsfu_rest_certificate.pem" },
                -- enc:v1 envelope containing the private-key PEM.
                private_key      = { type = "string",  required = false, default = "" },
            },
        },
    },
}

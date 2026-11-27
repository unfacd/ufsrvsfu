return {
    ufsrv = {
        ufsrv_geogroup = 0,
        sys_runtime = {},
        -- Shard i binds port + i on address; router_count sizes the range.
        listeners = {
            { name = "sfu", protocol = "sfu", address = "127.0.0.1", port = 40000 },
        },
        command_console_address = "127.0.0.1",
        command_console_port = 19700,
        ssl_command_console = {
            is_enabled = false,
            certificate_file = "ufsrv_console_certificate.pem",
            key_file = "ufsrv_console.key",
            is_client_certificate_required = false,
            allow_list_god = {},
            deny_list = {},
        },
    },
    ufsrvsfu = {
        -- Start the shard threads. When false, the server validates config and exits.
        is_enabled = true,
        -- One thread and one UDP port per shard. Shard i binds base_port + i.
        router_count = 1,
        base_port = 40000,
        -- Conference-grant signalling. jwt_grant_key is the enc:v1 envelope of
        -- the Ed25519 PEM that signs grants; decrypted once, on first use.
        sfu_signalling = {
            is_enabled = true,
            jwt_grant_key = "enc:v1:6be2da92b6f2f1d7cca33fb7:e33d44d425302f1046c42fa5f146e22dd2552c278a96a7f8d0471f86cb4ba30c18dad85252611732e6eafaed225e1e7c33396edac9fbd5a3308c27ac1b7658fc7c5da1de42eec17214bc93181c33e5cb4fee0e410705f86c1ca8562f518033ebdfbc6fa334f123cabda38afe028fd58d878ed2ccebed58:f4ae0f182705683bfc3aabd72a34ce65",
            grant_issuer = "ufsrvapi",
            grant_audience = "ufsrvsfu",
            grant_origin_url = "https://localhost"
        },
        -- Socket behaviour. Batch depths trade latency against per-turn work.
        io = {
            recv_batch = 64,
            send_batch = 64,
            rcvbuf_bytes = 8388608,
            sndbuf_bytes = 8388608,
            reuseport = true,
            path_mtu_discover = true,
            busy_poll_us = 0,
        },

        -- Per-shard scheduling and control-plane capacity.
        shard = {
            max = 64,
            poll_ms = 100,
            command_pool = 256,
        },

        -- Packet pool: packets x 1648 bytes per shard.
        slab = {
            packets = 8192,
        },

        -- A nominated peer that stops refreshing consent is reclaimed after this.
        ice = {
            consent_timeout_seconds = 30,
        },

        -- Concurrent rooms per shard; the room-id map is bounded by it.
        rooms = {
            max = 256,
        },

        -- Receiver reports toward publishers, and the per-publisher PLI throttle.
        rtcp = {
            interval_seconds = 5,
            pli_min_interval_ms = 1000,
        },

        -- Peer table entries, 4424 bytes each; idle peers are reclaimed.
        peers = {
            capacity = 256,
            idle_timeout_seconds = 60,
        },

        -- Cross-shard queue depth (one slot is reserved).
        queues = {
            depth = 1024,
        },

        -- NACK retransmits one subscription may request per second; 0 disables.
        nack = {
            retransmit_per_second = 250,
        },

        -- REST listener: skipped when disabled; one accept socket per worker.
        rest_server = {
            is_enabled = true,
            workers_pool = 2,
            tls = {
                is_enabled = true,
                certificate_file = "ufsrvsfu_rest_certificate.pem",
                -- Set to the enc:v1 envelope of the matching private-key PEM before enabling TLS.
                private_key = "",
            },
        },
    },
}

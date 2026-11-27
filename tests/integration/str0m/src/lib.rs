//! End-to-end harness for the ufsrvsfu SFU, driven by an independent WebRTC
//! implementation.
//!
//! str0m is the peer half: it performs the ICE checks with the shard's own
//! credentials, the DTLS 1.2 handshake against the shard's certificate, the
//! SRTP exporter, RTP and RTCP. The shard is provisioned over its REST control
//! plane, exactly as signalling would, and the resulting transport document is
//! what the peers are configured from — nothing here is arranged out of band.
//!
//! The crate deliberately carries no test framework beyond `cargo test`: each
//! test owns its rooms and peers, so the suite runs single-threaded.

use std::io::{Read, Write};
use std::net::{SocketAddr, TcpStream, UdpSocket};
use std::process::{Command, Stdio};
use std::sync::Arc;
use std::time::{Duration, Instant};

use serde_json::Value;

use str0m::crypto::Fingerprint;
use str0m::media::{KeyframeRequestKind, MediaKind, Mid, Pt};
use str0m::net::{Protocol, Receive};
use str0m::rtp::{RtpWrite, SeqNo, Ssrc};
use str0m::{Candidate, Event, IceCreds, Input, Output, Rtc, RtcConfig};

/// Where the SFU's REST listener is published.
pub fn rest_base() -> String {
    std::env::var("SFU_REST").unwrap_or_else(|_| "127.0.0.1:8080".to_string())
}

/// The address the harness reaches the shard's UDP port on. The transport
/// document reports the address the socket is bound to, which inside a
/// container is not the published one; the port mapping is on loopback.
pub fn shard_address() -> String {
    std::env::var("SFU_SHARD_ADDR").unwrap_or_else(|_| "127.0.0.1".to_string())
}

/// One HTTP/1.1 exchange with the REST listener. The listener is local, so a
/// fresh connection per request keeps this honest and simple.
pub fn rest(method: &str, path: &str, form: Option<&str>) -> (u16, String) {
    if let Ok(base) = std::env::var("SFU_REST_HTTPS") {
        return rest_https(&base, method, path, form);
    }
    let body = form.unwrap_or("");
    let request = format!(
        "{method} {path} HTTP/1.1\r\nHost: {}\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: {}\r\nConnection: close\r\n\r\n{body}",
        rest_base(),
        body.len()
    );

    let mut stream = TcpStream::connect(rest_base()).expect("REST listener reachable");
    stream.set_read_timeout(Some(Duration::from_secs(5))).ok();
    stream.write_all(request.as_bytes()).expect("request written");

    let mut raw = Vec::new();
    stream.read_to_end(&mut raw).expect("response read");
    let text = String::from_utf8_lossy(&raw).to_string();

    let status = text
        .split_whitespace()
        .nth(1)
        .and_then(|code| code.parse::<u16>().ok())
        .unwrap_or(0);
    let body = match text.find("\r\n\r\n") {
        Some(at) => text[at + 4..].to_string(),
        None => String::new(),
    };
    (status, body)
}

fn rest_https(base: &str, method: &str, path: &str, form: Option<&str>) -> (u16, String) {
    assert!(
        base.starts_with("https://"),
        "SFU_REST_HTTPS must use HTTPS"
    );
    let ca =
        std::env::var_os("SFU_REST_CA").expect("set SFU_REST_CA to the test certificate or CA");
    let url = format!("{}{path}", base.trim_end_matches('/'));
    let mut curl = Command::new("curl");
    curl.args([
        "--silent",
        "--show-error",
        "--noproxy",
        "*",
        "--max-time",
        "10",
    ])
    .arg("--cacert")
    .arg(ca)
    .args([
        "--http1.1",
        "--header",
        "Connection: close",
        "--request",
        method,
        "--write-out",
        "\n%{http_code}",
        "--url",
        &url,
    ]);
    if let Some(body) = form {
        curl.args([
            "--header",
            "Content-Type: application/x-www-form-urlencoded",
            "--data-raw",
            body,
        ]);
    }
    let output = curl.output().expect("launch curl for HTTPS REST");
    assert!(
        output.status.success(),
        "{method} {path}: {}",
        String::from_utf8_lossy(&output.stderr)
    );
    let text = String::from_utf8_lossy(&output.stdout);
    let (body, status) = text
        .rsplit_once('\n')
        .expect("curl response and HTTP status");
    (
        status.parse().expect("numeric HTTP status"),
        body.to_owned(),
    )
}

/// The shard's SDP-facing document, as signalling reads it.
#[derive(Debug, Clone)]
pub struct Transport {
    pub port: u16,
    pub ice_ufrag: String,
    pub ice_pwd: String,
    pub fingerprint: Vec<u8>,
}

pub fn transport(shard: u32) -> Transport {
    let (status, body) = rest("GET", &format!("/v1/sfu/transport/{shard}"), None);
    assert_eq!(status, 200, "transport document: {body}");
    let json: Value = serde_json::from_str(&body).expect("transport json");

    let text = |key: &str| json[key].as_str().unwrap_or_default().to_string();
    let fingerprint = text("dtls_fingerprint")
        .split(':')
        .map(|byte| u8::from_str_radix(byte, 16).expect("hex byte"))
        .collect();

    Transport {
        port: json["port"].as_u64().expect("port") as u16,
        ice_ufrag: text("ice_ufrag"),
        ice_pwd: text("ice_pwd"),
        fingerprint,
    }
}

/// Post one form and assert the listener accepted it.
pub fn provision(path: &str, form: &str) -> String {
    let (status, body) = rest("POST", path, Some(form));
    assert_eq!(status, 200, "POST {path} ({form}) -> {status}: {body}");
    body
}

/// Read a shard snapshot through the same TLS console used by the runner.
pub fn shard_description(shard: u32) -> Value {
    console_get(&format!("/server/shard/{shard}"))
}

pub fn console_get(path: &str) -> Value {
    let console = std::env::var("SFU_CONSOLE").expect("set SFU_CONSOLE to the TLS console address");
    let mut client = Command::new("timeout")
        .args(["5s", "openssl", "s_client", "-connect", &console, "-quiet", "-verify_quiet"])
        .stdin(Stdio::piped())
        .stdout(Stdio::piped())
        .stderr(Stdio::null())
        .spawn()
        .expect("start TLS console client");
    writeln!(client.stdin.take().unwrap(), "GET {path}").expect("write console request");
    let output = client.wait_with_output().expect("read shard response");
    let text = String::from_utf8_lossy(&output.stdout);
    let start = text.find('{').unwrap_or_else(|| panic!("no shard JSON ({})", output.status));
    serde_json::Deserializer::from_str(&text[start..])
        .into_iter()
        .next()
        .expect("shard response")
        .expect("valid shard JSON")
}

/// A str0m peer wired to one shard, with the events the tests assert on kept.
pub struct Peer {
    pub name: String,
    pub ufrag: String,
    pub rtc: Rtc,
    pub socket: UdpSocket,
    pub now: Instant,
    pub mid: Mid,
    pub connected: bool,
    /// Inbound RTP: sequence, timestamp and payload, in arrival order.
    pub rtp: Vec<Received>,
    /// Optional wire capture, including packets str0m cannot associate with a stream.
    pub wire_rtp: Option<Vec<(u32, u16, u32)>>,
    pub wire_srtp: Option<Vec<Vec<u8>>>,
    /// Optional capture of the clear sender SSRC on incoming SRTCP sender reports.
    pub wire_sr: Option<Vec<u32>>,
    pub keyframe_requests: usize,
    /// Drop one inbound datagram at least this large: the nth such datagram
    /// (1-based). Media is written large enough that ICE, DTLS and RTCP never
    /// match it, so this only ever removes a media packet.
    pub drop_large_nth: Option<usize>,
    pub large_seen: usize,
    pub dropped: Option<u16>,
    /// Corrupt the authentication tag on one outgoing RTP packet.
    pub tamper_next_rtp: bool,
    /// The deadline str0m last asked to be woken at.
    pub next_timeout: Option<Instant>,
    /// The shard this peer was registered on, for its release.
    pub shard: u32,
}

#[derive(Debug, Clone)]
pub struct Received {
    pub ssrc: u32,
    pub seq: u16,
    pub time: u32,
    pub payload: Vec<u8>,
    pub sender_info: bool,
    pub pt: u8,
    pub mid: Option<Mid>,
}

/// A unique name per process and call, so reruns never collide in a shard.
fn unique(prefix: &str) -> String {
    static COUNTER: std::sync::atomic::AtomicU32 = std::sync::atomic::AtomicU32::new(0);
    let n = COUNTER.fetch_add(1, std::sync::atomic::Ordering::Relaxed);
    let nanos = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .unwrap()
        .subsec_nanos();
    format!("{prefix}{:x}{:x}", n, nanos & 0xffff)
}

impl Peer {
    /// Build the peer, configure ICE/DTLS from the transport document, and
    /// register it with the shard under its own ufrag.
    pub fn new(prefix: &str, transport: &Transport, kind: MediaKind) -> Peer {
        Self::with_config(prefix, transport, kind, Mid::from("0"), Rtc::builder())
    }

    pub fn with_config(prefix: &str, transport: &Transport, kind: MediaKind, mid: Mid, config: RtcConfig) -> Peer {
        let name = unique(prefix);
        let rtc = config.set_rtp_mode(true).build(Instant::now());

        let remote: SocketAddr = format!("{}:{}", shard_address(), transport.port)
            .parse().expect("shard address");
        // Match the ICE candidate to the interface the kernel routes to this shard.
        let route = UdpSocket::bind("0.0.0.0:0").expect("UDP route probe");
        route.connect(remote).expect("route to shard");
        let local_ip = route.local_addr().expect("routed local address").ip();
        let socket = UdpSocket::bind((local_ip, 0)).expect("local udp socket");
        socket.set_nonblocking(true).expect("nonblocking");
        let local: SocketAddr = socket.local_addr().expect("local addr");

        let mut peer = Peer {
            name: name.clone(),
            ufrag: name.clone(),
            rtc,
            socket,
            now: Instant::now(),
            mid,
            connected: false,
            rtp: Vec::new(),
            wire_rtp: None,
            wire_srtp: None,
            wire_sr: None,
            keyframe_requests: 0,
            drop_large_nth: None,
            large_seen: 0,
            dropped: None,
            tamper_next_rtp: false,
            next_timeout: None,
            shard: 0,
        };

        // The fingerprint the shard will gate the handshake on is this peer's.
        peer.rtc.add_local_candidate(Candidate::host(local, "udp").expect("local candidate"));
        peer.drain();

        peer.rtc.add_remote_candidate(Candidate::host(remote, "udp").expect("remote candidate"));
        peer.drain();

        // The shard never sends checks, so it is the controlled side and we are
        // the DTLS client: SSL_accept() is all it ever does.
        peer.mutate(|api| api.set_ice_controlling(true));
        peer.mutate(|api| {
            api.set_local_ice_credentials(IceCreds {
                ufrag: name.clone(),
                pass: "harness-local-password-01".to_string(),
            })
        });
        peer.mutate(|api| {
            api.set_remote_ice_credentials(IceCreds {
                ufrag: transport.ice_ufrag.clone(),
                pass: transport.ice_pwd.clone(),
            })
        });
        peer.mutate(|api| {
            api.set_remote_fingerprint(Fingerprint {
                hash_func: "sha-256".to_string(),
                bytes: transport.fingerprint.clone(),
            })
        });
        peer.mutate(|api| {
            api.start_dtls(true).expect("dtls client");
        });
        let mid = peer.mid;
        peer.mutate(|api| {
            api.declare_media(mid, kind);
        });

        peer
    }

    /// This peer's own certificate fingerprint, as 64 hex characters.
    pub fn fingerprint_hex(&mut self) -> String {
        let fingerprint = self.rtc.direct_api().local_dtls_fingerprint().clone();
        self.drain();
        fingerprint.bytes.iter().map(|byte| format!("{byte:02x}")).collect()
    }

    /// Declare the SSRC this peer publishes.
    pub fn declare_tx(&mut self, ssrc: Ssrc) {
        let mid = self.mid;
        self.mutate(|api| {
            api.declare_stream_tx(ssrc, None, mid, None);
        });
    }

    /// Expect the SSRC the shard will send to this peer.
    pub fn expect_rx(&mut self, ssrc: Ssrc) {
        let mid = self.mid;
        self.mutate(|api| {
            api.expect_stream_rx(ssrc, None, mid, None);
        });
    }

    /// Register with the shard using an explicit fingerprint, so the negative
    /// case can present one the shard must reject.
    pub fn register_with_fingerprint(&mut self, shard: u32, fingerprint: &str) {
        self.shard = shard;
        let form = format!(
            "shard={shard}&ufrag={}&password=pw{}&fingerprint={fingerprint}",
            self.ufrag, self.ufrag
        );
        provision("/v1/sfu/peer", &form);
    }

    /// Register with the shard, using this peer's fingerprint.
    pub fn register(&mut self, shard: u32, room: u64) {
        let fingerprint = self.fingerprint_hex();
        self.register_with_fingerprint(shard, &fingerprint);
        let _ = room;
    }

    /// One DirectApi mutation, followed by a full drain: the single-mutation
    /// invariant str0m's run loop is built around.
    pub fn mutate(&mut self, change: impl FnOnce(&mut str0m::change::DirectApi)) {
        change(&mut self.rtc.direct_api());
        self.drain();
    }

    pub fn drain(&mut self) {
        loop {
            match self.rtc.poll_output() {
                Ok(Output::Timeout(deadline)) => {
                    self.next_timeout = Some(deadline);
                    return;
                }
                Ok(Output::Transmit(transmit)) => {
                    let bytes = transmit.contents;
                    if self.tamper_next_rtp && bytes.len() >= 12 && bytes[0] & 0xc0 == 0x80 &&
                        !(192..=223).contains(&bytes[1]) {
                        self.tamper_next_rtp = false;
                        let mut corrupted = bytes.to_vec();
                        *corrupted.last_mut().unwrap() ^= 1;
                        let _ = self.socket.send_to(&corrupted, transmit.destination);
                    } else {
                        let _ = self.socket.send_to(&bytes, transmit.destination);
                    }
                }
                Ok(Output::Event(event)) => self.on_event(event),
                Err(_) => return,
            }
        }
    }

    fn on_event(&mut self, event: Event) {
        match event {
            Event::Connected => self.connected = true,
            Event::KeyframeRequest(request)
                if matches!(request.kind, KeyframeRequestKind::Pli | KeyframeRequestKind::Fir) =>
            {
                self.keyframe_requests += 1
            }
            Event::RtpPacket(packet) => self.rtp.push(Received {
                ssrc: *packet.header.ssrc,
                seq: *packet.seq_no as u16,
                time: packet.time.numer() as u32,
                payload: packet.payload.to_vec(),
                sender_info: packet.last_sender_info.is_some(),
                pt: *packet.header.payload_type,
                mid: packet.header.ext_vals.mid,
            }),
            _ => {}
        }
    }

    /// Drain, then feed every datagram that has arrived.
    ///
    /// str0m has no clock of its own: ICE retransmission, DTLS retransmission
    /// and keepalives all wait on the deadline `poll_output` returns, so the
    /// pump must feed it back as `Input::Timeout`.
    pub fn pump(&mut self) {
        if let Some(deadline) = self.next_timeout {
            let now = Instant::now();
            if now >= deadline {
                self.next_timeout = None;
                self.now = now;
                let _ = self.rtc.handle_input(Input::Timeout(now));
            }
        }
        self.drain();

        let destination = self.socket.local_addr().expect("local addr");
        let mut buffer = [0u8; 2000];
        while let Ok((length, source)) = self.socket.recv_from(&mut buffer) {
            if let Some(reports) = self.wire_sr.as_mut() {
                if length >= 8 && buffer[0] >> 6 == 2 && buffer[1] == 200 {
                    reports.push(u32::from_be_bytes(buffer[4..8].try_into().unwrap()));
                }
            }
            // RTP's fixed header stays readable under SRTP. Exclude RTCP
            // using the payload type range reserved for RTP/RTCP multiplexing.
            if length >= 12 && buffer[0] >> 6 == 2 && !(64..=95).contains(&(buffer[1] & 0x7f)) {
                if let Some(packets) = self.wire_rtp.as_mut() {
                    packets.push((
                        u32::from_be_bytes(buffer[8..12].try_into().unwrap()),
                        u16::from_be_bytes(buffer[2..4].try_into().unwrap()),
                        u32::from_be_bytes(buffer[4..8].try_into().unwrap()),
                    ));
                }
                if let Some(packets) = self.wire_srtp.as_mut() {
                    packets.push(buffer[..length].to_vec());
                }
            }
            if let Some(nth) = self.drop_large_nth {
                if length >= 150 {
                    self.large_seen += 1;
                    if self.large_seen == nth {
                        self.dropped = Some(self.large_seen as u16);
                        continue;
                    }
                }
            }
            let contents = match buffer[..length].try_into() {
                Ok(contents) => contents,
                Err(_) => continue,
            };
            let input = Input::Receive(
                self.now,
                Receive {
                    proto: Protocol::Udp,
                    source,
                    destination,
                    contents,
                },
            );
            if self.rtc.handle_input(input).is_ok() {
                self.drain();
            }
        }
        self.now = Instant::now();
    }

    /// Write one RTP packet on the peer's declared transmit stream.
    pub fn write_rtp(&mut self, ssrc: Ssrc, pt: u8, seq: u16, time: u32, payload: &[u8]) {
        self.write_rtp_with_extensions(ssrc, pt, seq, time, payload, Default::default());
    }

    pub fn write_rtp_with_extensions(&mut self, ssrc: Ssrc, pt: u8, seq: u16, time: u32, payload: &[u8],
                                     extensions: str0m::rtp::ExtensionValues) {
        let wallclock = self.now;
        {
            let mut api = self.rtc.direct_api();
            let stream = api.stream_tx(&ssrc).expect("declared stream_tx");
            stream.write_rtp(RtpWrite::new(
                Pt::from(pt),
                SeqNo::from(seq as u64),
                time,
                wallclock,
                Arc::<[u8]>::from(payload),
            ).ext_vals(extensions));
        }
        self.drain();
    }
}

/// An SSRC that will not collide with a previous run: the shard's SSRC index is
/// per shard, not per room, so a fixed constant makes the second run of a test
/// fail at ADD_TRACK.
pub fn next_ssrc() -> Ssrc {
    use std::sync::atomic::{AtomicU32, Ordering};
    static COUNTER: AtomicU32 = AtomicU32::new(1);
    let counter = COUNTER.fetch_add(1, Ordering::Relaxed);
    let nanos = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .unwrap()
        .as_nanos() as u32;
    Ssrc::from((nanos ^ counter.wrapping_mul(0x9E37_79B9)) | 1)
}

/// A room id that will not collide with a previous run.
pub fn room_id() -> u64 {
    let nanos = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .unwrap()
        .as_nanos() as u64;
    1_000_000 + (nanos % 1_000_000_000)
}

/// What one peer observed, for a failing assertion.
pub fn describe(peer: &Peer) -> String {
    format!(
        "connected={} rtp={} keyframes={} dropped={:?}",
        peer.connected,
        peer.rtp.len(),
        peer.keyframe_requests,
        peer.dropped
    )
}

impl Drop for Peer {
    /// Release the peer, so a run leaves the shard as it found it. Best effort:
    /// a test that panics still cleans up on unwind.
    fn drop(&mut self) {
        let form = format!("shard={}&ufrag={}", self.shard, self.ufrag);
        let _ = rest("POST", "/v1/sfu/leave", Some(&form));
    }
}

/// Drive every peer for @p budget, or until @p done holds.
pub fn pump_until(peers: &mut [&mut Peer], budget: Duration, done: impl Fn(&[&mut Peer]) -> bool) -> bool {
    let deadline = Instant::now() + budget;
    while Instant::now() < deadline {
        for peer in peers.iter_mut() {
            peer.pump();
        }
        // The closure cannot borrow the slice while the loop borrows it.
        if done(peers) {
            return true;
        }
        std::thread::sleep(Duration::from_millis(2));
    }
    done(peers)
}

/// Send media until the subscriber has received something, then clear its log.
///
/// A subscription is applied on the shard's own turn, so the first packets a
/// test writes can arrive before the shard has bound it. This waits for the
/// path to be live instead of assuming a timing.
pub fn warm_up(publisher: &mut Peer, subscriber: &mut Peer, ssrc: Ssrc) {
    for step in 0..100u16 {
        let payload: Vec<u8> = (0..200u32).map(|byte| byte as u8).collect();
        publisher.write_rtp(ssrc, 96, 500 + step, 90_000 + step as u32 * 3000, &payload);
        if pump_until(&mut [publisher, subscriber], Duration::from_millis(200), |peers| {
            !peers[1].rtp.is_empty()
        }) {
            subscriber.rtp.clear();
            return;
        }
    }
    panic!("fan-out never delivered a packet: {}", describe(subscriber));
}

/// Drive every peer for a fixed duration, ignoring events.
pub fn pump_for(peers: &mut [&mut Peer], budget: Duration) {
    pump_until(peers, budget, |_| false);
}

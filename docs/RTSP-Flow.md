# RTSP Protocol Flow

## File

- Source file: [rtsp.c](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c)

## Purpose

This file is the RTSP control-plane implementation for Shairport Sync.
It manages RTSP listener sockets, per-connection conversation threads, request parsing/dispatch, and session lifecycle actions that coordinate with RTP and player layers.

It is responsible for:

- Accepting TCP RTSP connections and spawning per-connection workers.
- Reading/parsing RTSP messages (including encrypted AP2 control channels).
- Dispatching RTSP methods to AirPlay 1 / AirPlay 2 handlers.
- Driving session lifecycle events (`ANNOUNCE`, `SETUP`, `RECORD`, `FLUSH`, `TEARDOWN`).
- Handling AirPlay 2 pairing/control endpoints (`/pair-*`, `/command`, `/feedback`, `/configure`).
- Coordinating player ownership (`principal_conn`) and activity state transitions.

For transport/timing packet workers started by RTSP setup, see [RTP-Flow.md](RTP-Flow.md).
For audio playout and buffering internals, see [Player-Flow.md](Player-Flow.md).

## Main Control Surface

Listener and thread lifecycle:

- Listener loop: [rtsp_listen_loop](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L4588)
- Listener cleanup: [rtsp_listen_loop_cleanup_handler](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L4568)
- Per-connection worker: [rtsp_conversation_thread_func](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L4366)
- Per-connection cleanup: [rtsp_conversation_thread_cleanup_function](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L4213)
- Thread tracking/collection: [track_thread](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L163), [cleanup_threads](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L226), [cancel_all_RTSP_threads](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L190)

Request read/write:

- RTSP read loop/parser: [rtsp_read_request](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L659)
- RTSP socket read wrapper: [read_from_rtsp_connection](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L604)
- RTSP response writer: [msg_write_response](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L896)

Core method handlers:

- Classic/AP2 session methods: [handle_announce](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L3605), [handle_setup](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L3240), [handle_setup_2](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L2551), [handle_record](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L1040), [handle_flush](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L2442), [handle_teardown](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L2358), [handle_teardown_2](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L2390)
- Parameter methods: [handle_set_parameter](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L3512), [handle_get_parameter](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L3490)
- AP2 GET/POST routing: [handle_get](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L1650), [handle_post](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L2237)

## Dispatch Model

`rtsp.c` keeps a method dispatch table that maps each RTSP method to:

- an AirPlay 1 handler, and
- an AirPlay 2 handler

in [method_handlers](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L3884). During connection processing, [rtsp_conversation_thread_func](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L4366) chooses which side to invoke based on `conn->airplay_type`.

## High-Level Runtime Flow

1. Listener startup
- [rtsp_listen_loop](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L4588) binds one or more RTSP listen sockets (IPv4/IPv6 as available), registers mDNS, and waits in `select()`.

2. Accept and initialize connection
- Accepts TCP connection, fills `rtsp_conn_info`, initializes defaults (AP2-first in AP2 builds), and starts [rtsp_conversation_thread_func](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L4366).
- Thread is tracked via [track_thread](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L163); dead threads are reaped by [cleanup_threads](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L226).

3. Read, parse, authenticate, dispatch
- Conversation thread repeatedly calls [rtsp_read_request](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L659).
- On valid request:
  - applies challenge/headers and auth path,
  - selects handler from [method_handlers](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L3884),
  - writes response via [msg_write_response](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L896).

4. Session setup and playback control
- AirPlay 1:
  - [handle_announce](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L3605) parses SDP/audio-format details and acquires play lock.
  - [handle_setup](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L3240) sets RTP ports and calls `rtp_setup(...)`.
  - [handle_record](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L1040) starts playout (`player_play`) and marks active.
- AirPlay 2:
  - [handle_setup_2](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L2551) performs two-phase setup:
    - phase 1 (no `streams`) classifies stream category and opens event/timing resources;
    - phase 2 (`streams`) configures data path/session key and stream ports.
  - [handle_setrateanchori](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L1554) carries play/pause anchor/rate control.
  - [handle_flushbuffered](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L1435) handles immediate/deferred AP2 flush behavior.

5. Parameter/control side channels
- [handle_set_parameter](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L3512) handles volume/progress and metadata payloads.
- [handle_post](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L2237) routes AP2 control endpoints (`/pair-*`, `/fp-setup`, `/configure`, `/feedback`, `/command`).

6. Teardown and cleanup
- `TEARDOWN` handlers stop playback as needed and mark connection stop.
- Cleanup function closes sockets, cancels receiver/event threads, frees pairing/crypto state, and calls `rtp_terminate(...)`.

## Listener and Conversation Sequence

```mermaid
sequenceDiagram
    participant Client as AirPlay Client
    participant Listener as rtsp_listen_loop
    participant ConnThread as rtsp_conversation_thread_func
    participant RTP as rtp.c
    participant Player as player.c

    Client->>Listener: TCP connect (RTSP)
    Listener->>ConnThread: create per-connection thread

    loop RTSP request cycle
        ConnThread->>ConnThread: rtsp_read_request()
        ConnThread->>ConnThread: method dispatch (AP1/AP2)
        ConnThread-->>Client: RTSP response
    end

    ConnThread->>RTP: rtp_setup / rtp_terminate
    ConnThread->>Player: player_play / player_flush / player_stop
    ConnThread->>ConnThread: cleanup + close sockets
```

## Session State Model

This state model captures the file-level lifecycle of one RTSP connection.

```mermaid
stateDiagram-v2
    [*] --> accepted
    accepted --> negotiating: first RTSP requests parsed

    negotiating --> ready: setup complete
    negotiating --> closing: auth/setup failure

    ready --> streaming: play enabled (RECORD or AP2 rate start)
    streaming --> ready: FLUSH / pause / rate stop

    ready --> closing: TEARDOWN / socket error
    streaming --> closing: TEARDOWN / socket error
    closing --> closed: cleanup finished
```

| From | Event / Guard | To | Side Effect |
|---|---|---|---|
| `accepted` | first valid request | `negotiating` | method dispatch loop starts |
| `negotiating` | setup succeeds | `ready` | RTP/event channels are established |
| `negotiating` | auth/setup failure | `closing` | connection marked for stop |
| `ready` | playback start (`RECORD` or AP2 rate start) | `streaming` | player active + activity monitor active |
| `streaming` | pause/flush/rate stop | `ready` | playback halted/reset, connection remains |
| `ready`/`streaming` | teardown/read-write failure | `closing` | close path entered |
| `closing` | cleanup complete | `closed` | sockets/threads/resources released |

## AP1 vs AP2 Setup Flow

```mermaid
flowchart TD
  A[Incoming RTSP request] --> B{Method == SETUP?}
  B -- No --> Z[Handle by method table]
  B -- Yes --> C{AirPlay type}

  C -- AP1 --> D[handle_setup]
  D --> D1[Read Transport ports]
  D1 --> D2[rtp_setup]
  D2 --> D3[Return Transport/session headers]

  C -- AP2 --> E[handle_setup_2]
  E --> F{Has streams array?}
  F -- No --> G[Phase 1: classify stream type<br/>open event/timing resources]
  G --> H[connection_state = awaiting_stream_setup]
  F -- Yes --> I[Phase 2: stream config<br/>session key, data/event ports]
  I --> J[Ready for anchor/rate and media flow]
```

## Practical Reading Order

1. [rtsp_listen_loop](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L4588)
2. [rtsp_conversation_thread_func](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L4366)
3. [rtsp_read_request](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L659)
4. [method_handlers](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L3884)
5. [handle_announce](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L3605), [handle_setup](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L3240), [handle_record](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L1040)
6. [handle_setup_2](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L2551), [handle_setrateanchori](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L1554), [handle_flushbuffered](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L1435)
7. [handle_post](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L2237) and AP2 endpoint helpers
8. [rtsp_conversation_thread_cleanup_function](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L4213), [rtsp_listen_loop_cleanup_handler](https://github.com/ibiscum/shairport-sync/blob/master/rtsp.c#L4568)

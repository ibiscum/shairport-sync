# MRP Relay Flow

This note explains the purpose and control flow of `mrp/mrp_relay.c`.

## Diagram

```mermaid
flowchart LR
    C[Controller connection] -- POST /command --> R[Shairport MRP relay]
    R -- forward on sender_stream --> S[Source connection event channel]
    S -- replies/updates with X-Apple-StreamID --> R
    R -- event-channel post --> C
    R --- M[(pt_map: controller_stream <-> sender_stream)]
```

## Purpose

`mrp/mrp_relay.c` relays AirPlay 2 MediaRemote (MRP) traffic between:

- a **controller** connection (remote-control-only stream from iPhone/iPad/Mac), and
- the active **source** connection (the sender currently streaming audio to Shairport Sync).

It mirrors AirPort Express behavior:

- forward controller `/command` MRP payloads to the source event channel,
- forward source replies/updates back to the matching controller stream,
- originate only the minimal handshake/session messages needed to establish relay state.

## Main runtime entry points

### `mrp_relay_handle_command(...)`

Called for controller-side `POST /command`.

Flow:

1. Extract framed MRP bytes from plist body (`pt_extract_data`).
2. Resolve/create mapping from `(connection, controller_stream)` to `sender_stream` in `pt_map`.
3. If first use of that mapping, request `remoteConrolSessionCreate` (protocol spelling) on source.
4. Log parsed relay details (`log_relayed`).
5. Forward payload to source with matching stream id (`pt_post_to_source`).

```mermaid
sequenceDiagram
    participant C as Controller
    participant R as mrp_relay_handle_command
    participant M as pt_map
    participant S as Source event channel
    C->>R: POST /command + plist(params.data)
    R->>R: pt_extract_data
    R->>M: find/create controller_stream mapping
    alt new mapping
      R->>S: remoteConrolSessionCreate
    end
    R->>R: log_relayed
    R->>S: forward payload on sender_stream
```

### `mrp_relay_handle_sender_command(...)`

Called for source-side `POST /command` carrying `X-Apple-StreamID`.

Flow:

1. Extract framed MRP bytes.
2. Find mapped controller by `sender_stream`.
3. If found: log + send payload to controller event channel (`send_data_event`).
4. If not found: log as unknown stream.
5. Always reply to source with an empty plist acknowledgement.

```mermaid
sequenceDiagram
    participant S as Source
    participant R as mrp_relay_handle_sender_command
    participant M as pt_map
    participant C as Controller
    S->>R: POST /command + X-Apple-StreamID
    R->>R: pt_extract_data
    R->>M: lookup sender_stream
    alt mapping found
      R->>C: send_data_event(payload)
    else no mapping
      R->>R: log unknown stream
    end
    R->>S: empty plist response
```

### `mrp_relay_send_session_create(...)`

Creates a source-only relay session (no controller attached yet), then sends initial messages:

1. `remoteConrolSessionCreate`
2. `DEVICE_INFO`
3. `SET_CONNECTION_STATE`
4. `CLIENT_UPDATES_CONFIG`

These are built with the local minimal protobuf writer helpers in this file and sent framed.

### Cleanup helpers

- `mrp_relay_cleanup(...)`: forget one connection from `pt_map`.
- `mrp_relay_close_all(...)`: close all known relay controller connections.

## Core internal structures and helpers

- `pt_map[MRP_PT_MAX]`: stream mapping table between controllers and source streams.
- `pt_mutex`: protects `pt_map` and stream-number allocation (`pt_next_stream`).
- `log_relayed(...)`: decodes/logs message framing/type/identifier and selected command/result data
  using `mrp_protobuf` helpers.
- `pb_buf` + `pb_*` writer helpers: bounded protobuf construction for the few outbound messages
  this relay originates.

## Safety and error handling

- Framing parse checks reject malformed length-varints and truncated messages.
- Protobuf decode errors are surfaced in logs (malformed body line) and detailed dumps.
- Protobuf writer enforces bounded appends with overflow-safe arithmetic and sticky `bad` state.
- Relay forwarding failures are explicit in debug logs; controller-side rejection may close the
  controller connection to avoid stale relay state.

## Relationship to protobuf helper

`mrp/mrp_relay.c` uses `mrp/mrp_protobuf.c` for read-side parsing/logging only.  
For details on read helper semantics, see `docs/MRP-Protobuf-Flow.md`.

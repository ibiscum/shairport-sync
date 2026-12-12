# MRP Protobuf Flow

This note explains the purpose and control flow of `mrp/mrp_protobuf.c`.

## Diagram

```mermaid
flowchart TD
    A[Byte buffer + position] --> B[pb_read_varint]
    B -->|0 success| C[pb_next]
    B -->|-1 malformed/truncated| X[Stop and report malformed]
    C -->|wire 0/1/2/5| D[pb_field]
    C -->|-1 malformed| X
    C -->|0 end of message| E[Done]
    D --> F[pb_find scans all fields]
    D --> G[pb_dump human-readable log]
    F --> H[1 found / 0 not found / -1 malformed]
```

## Purpose

`mrp/mrp_protobuf.c` implements a **small, bounded protobuf reader** used by the AirPlay 2
MediaRemote relay path.

It is intentionally limited:

- It decodes only protobuf wire types used by the relay/logging path (`0`, `1`, `2`, `5`).
- It does not allocate or build an object tree.
- It works directly on input buffers and returns pointers/lengths for length-delimited fields.
- It fails fast on malformed/truncated input.

The goal is safe inspection/logging of relayed MRP messages, not a full protobuf implementation.

## Public API and behavior

### `pb_read_varint(...)`

- Reads one protobuf varint at `*pos`.
- On success: updates `*pos`, stores the value in `*out`, returns `0`.
- On malformed/truncated input: returns `-1`.
- Includes 64-bit overflow hardening:
  - rejects terminal payloads that would exceed bit 63,
  - rejects continuation beyond the 64-bit boundary.

### `pb_next(...)`

- Reads one protobuf field from the message.
- Returns:
  - `1` when a field is decoded into `pb_field`,
  - `0` at end of message,
  - `-1` for malformed/truncated fields.
- For wire type `2`, `pb_field.data` points into the caller buffer and `pb_field.length` gives size.

### `pb_find(...)`

- Scans the full message and keeps the **last** matching `(field, wire)` occurrence.
- Returns:
  - `1` if found (`*f` filled),
  - `0` if not found,
  - `-1` if parsing encountered malformed input.

### `pb_dump(...)`

- Produces debug rendering of decoded fields.
- Delegates to `pb_dump_inner(...)`, which:
  - limits nesting depth (`PB_DUMP_MAX_DEPTH`),
  - limits printed field count (`PB_DUMP_MAX_FIELDS`),
  - heuristically prints wire-2 payloads as text, nested message, or byte-count blob.

## How it is used in MRP relay

Primary caller: `log_relayed(...)` in `mrp/mrp_relay.c`.

```mermaid
sequenceDiagram
    participant Relay as mrp_relay.c
    participant PB as mrp_protobuf.c
    participant Log as debug log
    Relay->>PB: pb_read_varint(frame length)
    Relay->>PB: pb_next(top-level fields)
    Relay->>PB: pb_find(extension fields)
    Relay->>Log: type/id/command/result summary
    Relay->>PB: pb_dump(optional detailed decode)
    PB-->>Log: field-by-field rendering or malformed marker
```

1. The relay stream contains length-prefixed MRP messages.
2. `pb_read_varint(...)` reads each message length.
3. `pb_next(...)` iterates top-level fields to extract:
   - message type (field `1`, wire `0`),
   - identifier (field `2`, wire `2`).
4. `pb_find(...)` is used for targeted extraction from extension payloads:
   - command details for `SEND_COMMAND`,
   - status/error fields for `SEND_COMMAND_RESULT`.
5. Optional deep debug logging calls `pb_dump(...)`.

If framing or protobuf structure is malformed, logging reports that and stops decoding that segment.

## Design constraints

- **Safety first**: strict bounds checks, no unbounded recursion, no uncontrolled allocation.
- **Low overhead**: single-pass scans, direct buffer views.
- **Sufficient fidelity**: enough decoding for operational relay diagnostics without depending on a
  heavyweight protobuf runtime.

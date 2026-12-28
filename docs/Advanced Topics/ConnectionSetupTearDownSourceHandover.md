# Connection Setup, Teardown and Source Handover

This note describes the expected connection lifecycle in Shairport Sync, especially around source changes and session pre-emption.
It is intended as a reference for debugging and for validating future changes.

## Scope

The behavior described here applies to:

- Classic AirPlay (AirPlay 1) control sessions.
- AirPlay 2 (AP2) sessions, where one principal PTP session owns playback.

The key implementation concepts are:

- A **principal connection** (`principal_conn`) owns playback control.
- New playable sessions call `get_play_lock(...)`.
- If interruption is allowed, a new source can pre-empt the old principal.

## Expected High-Level Behavior

1. A source connects and acquires play lock.
2. Playback starts.
3. If another source arrives:
   - Existing principal is asked to relinquish.
   - New source acquires principal role.
   - Old source is stopped and torn down.
4. Teardown closes RTSP/session resources and releases principal ownership.

## State Model

```mermaid
stateDiagram-v2
    [*] --> Idle

    Idle --> Establishing: Incoming session / get_play_lock
    Establishing --> Active: Play lock acquired + setup complete
    Establishing --> Idle: Setup rejected/aborted

    Active --> Paused: Pause/flush
    Paused --> Active: Resume
    Paused --> TeardownPending: Client disconnect/timeout/stop

    Active --> HandoverPending: New source requests pre-emption
    HandoverPending --> TeardownPending: Old principal stop/terminate requested
    HandoverPending --> Active: New principal setup completes

    Active --> TeardownPending: Stop/disconnect/timeout
    TeardownPending --> Idle: player_stop + RTSP/socket cleanup + lock release
```

## Sequence: Normal Handover (Expected)

```mermaid
sequenceDiagram
    participant A as Old Source (principal)
    participant S as Shairport Sync
    participant B as New Source

    A->>S: Streaming active
    B->>S: New setup arrives
    S->>S: get_play_lock(B, allow_session_interruption=1)
    S->>A: Request relinquish principal_conn
    S->>S: Assign principal_conn = B
    S->>A: Stop/terminate old connection
    A-->>S: RTSP close / EOF / stop completes
    B->>S: SETUP/ANNOUNCE continues
    S-->>B: Playback starts (player_play)
```

## Sequence: Teardown (Expected)

```mermaid
sequenceDiagram
    participant C as Client
    participant S as Shairport Sync

    C->>S: Pause/Stop or disconnect
    S->>S: player_stop
    S->>S: Release principal_conn
    S->>S: Close RTSP/event/audio/control/timing resources
    S-->>C: Session ended
```

## Log Markers to Expect

Typical healthy transitions include:

- `get_play_lock ...`
- `request to acquire principal_conn`
- (if pre-emption) `is requested to relinquish principal_conn`
- setup progression (`ANNOUNCE` / `SETUP`)
- `player_play`
- on stop: `player_stop` and `player_stop successful`
- final cleanup: `terminating -- closing RTSP connection socket ...`

## Handover Safety Requirement

A pre-emption attempt must not block indefinitely waiting for an old/stale connection thread to finish.
If the old principal is unhealthy, handover should still progress and cleanup should complete asynchronously.

## Common Failure Signature (Historical)

A problematic pattern is:

1. `... requested to relinquish principal_conn`
2. `... request to acquire principal_conn`
3. No further setup/play progression for the new connection.

This indicates handover stalled during old principal termination.

## Operational Notes

- Multiple connection numbers are normal; AirPlay uses separate session/control/timing lifecycles.
- Timeouts and client-side closes are expected occasionally; they should still converge to teardown.
- `session_timeout` affects recovery from silent/disappeared senders but is not a substitute for correct handover logic.


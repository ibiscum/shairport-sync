# D-Bus Test Client Flow (`shairport-sync-dbus-test-client.c`)

## Purpose

`shairport-sync-dbus-test-client.c` is a small standalone observer/client for the
`org.gnome.ShairportSync` D-Bus service. It is mainly used to:

1. Connect to the Shairport Sync D-Bus object on either the system or session bus.
2. Subscribe to property-change notifications on multiple Shairport Sync interfaces.
3. Print changed/invalidated property values in a human-readable form.

It is a diagnostics and verification tool rather than a production control client.

## Startup Flow

Entry point: `main(...)`.

1. Sets locale (`setlocale(LC_ALL, "")`) for proper string formatting.
2. Parses command-line options with `popt`:
   - `--system` (default)
   - `--session`
3. Starts a GLib main loop in a helper thread (`dbus_thread_func`), which processes D-Bus events.
4. Creates synchronous proxy objects for all relevant interfaces at:
   - bus name: `org.gnome.ShairportSync`
   - object path: `/org/gnome/ShairportSync`

## Interfaces Subscribed

The client creates and subscribes to property changes for:

1. `ShairportSync` (core interface)
2. `ShairportSyncClient`
3. `ShairportSyncDiagnostics`
4. `ShairportSyncRemoteControl`
5. `ShairportSyncAdvancedRemoteControl`

The `ShairportSync` and `ShairportSyncAdvancedRemoteControl` proxies also have
specific `notify::*` handlers for selected properties.

## Runtime Event Flow

### A. Generic property-change path

Signal: `g-properties-changed` -> `on_properties_changed(...)`

1. Receives `changed_properties` (`a{sv}` dictionary) and `invalidated_properties`.
2. Iterates each changed key/value pair.
3. Pretty-prints each value using `g_variant_pretty_print(...)`.
4. Prints invalidated property names, if present.

This single handler is intentionally generic, so it can print any property shape,
including nested/array variants.

### B. Targeted notify handlers

- `notify_loudness_threshold_callback(...)` reads and prints `LoudnessThreshold`.
- `notify_volume_callback(...)` reads and prints `Volume` from
  `AdvancedRemoteControl`.

These are convenience callbacks in addition to the generic change stream.

## Threading Model

- Main thread: argument parsing, proxy creation, signal wiring, and thread join.
- D-Bus/GLib thread: runs `g_main_loop_run(...)` and dispatches proxy signals.

The process then blocks on `pthread_join(...)`, so it keeps running and printing
property updates until terminated.

## Optional Command Test Block

The file contains a large commented-out block demonstrating method calls such as:

- transport control (`Play`, `Pause`)
- remote volume commands
- advanced volume setting
- loudness toggling and threshold updates

This acts as an embedded reference script for manual experimentation.

## How to Run and Interpret Output

### Example commands

- Listen on the system bus (default):
  ```bash
  ./shairport-sync-dbus-test-client --system
  ```
- Listen on the session bus:
  ```bash
  ./shairport-sync-dbus-test-client --session
  ```

### What the output means

- Startup line:
  - `Listening on the D-Bus system bus.` or
  - `Listening on the D-Bus session bus.`
- Property updates appear as:
  - `*** Properties Changed:` followed by lines like
    `ShairportSync.Diagnostics.Verbosity -> 2`
- Invalidations appear as:
  - `*** Properties Invalidated:` followed by property names
- Extra notify callbacks print targeted summaries, e.g.:
  - `Client reports volume set to 50.00.`
  - `Client reports loudness threshold set to -15.00 dB.`

If no updates appear, verify that Shairport Sync is running on the same bus
(`system` vs `session`) as the client.

## High-Level Sequence

```mermaid
sequenceDiagram
    participant User as User
    participant Client as dbus-test-client
    participant Loop as GLib Main Loop Thread
    participant Bus as D-Bus Bus
    participant Svc as Shairport Sync Service

    User->>Client: run with --system or --session
    Client->>Loop: start g_main_loop_run()
    Client->>Bus: create proxies for /org/gnome/ShairportSync
    Client->>Bus: connect g-properties-changed handlers
    Svc-->>Bus: property updates
    Bus-->>Loop: signal dispatch
    Loop-->>Client: on_properties_changed(...)
    Client->>User: print changed/invalidated properties
```

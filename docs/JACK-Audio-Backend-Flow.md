# JACK Audio Backend Flow

## File

- Source file: `audio_jack.c`
- Backend object: `audio_jack`

## Purpose

This backend connects Shairport Sync audio output to a JACK graph.
It is designed around JACK realtime constraints and uses a lock-free ringbuffer between:

- Producer side: Shairport Sync play callback.
- Consumer side: JACK process callback.

Core responsibilities:

- Initialize/activate JACK client and output ports.
- Optionally autoconnect output ports to matching JACK inputs.
- Transfer audio into a JACK ringbuffer from non-realtime code.
- Read/deinterleave ringbuffer data in JACK realtime callback.
- Estimate output delay from latency + ringbuffer occupancy.
- Optionally resample with soxr when enabled.

## Main Control Surface

Callbacks exported by `audio_jack`:

- init: `jack_init`
- deinit: `jack_deinit`
- start: `jack_start`
- flush: `jack_flush`
- delay: `jack_delay`
- play: `play`

Not implemented in this backend:

- help, configure, stop, stats, volume, parameters, mute.

## Data Path Architecture

1. Producer path (non-realtime): `play`
- Converts incoming interleaved 16-bit samples to JACK float format.
- Optional soxr resampling to JACK sample rate.
- Writes converted frames into lock-free ringbuffer.

2. Consumer path (realtime): `process`
- Called by JACK for each processing cycle.
- Reads available frames from ringbuffer using read vectors.
- Deinterleaves into per-port JACK buffers via `deinterleave`.
- Fills missing frames with silence on underflow.

This decouples Shairport timing from JACK callback timing while preserving realtime safety in the process callback.

## Initialization Flow

`jack_init`:

1. Sets backend timing defaults and interpolation threshold.
2. Restricts backend audio options to 44.1kHz, 16-bit LE, 2 channels via parse_audio_options.
3. Reads JACK-specific settings:
- jack.client_name
- jack.autoconnect_pattern
- jack.soxr_resample_quality (if built with soxr)
- jack.bufsz
4. Creates and mlocks ringbuffer.
5. Opens JACK client and checks JACK sample rate policy.
6. Registers callbacks:
- `process`
- `graph`
- `error`
- `info`
7. Registers output ports and activates client.
8. Optionally autoconnects each output port to matching input ports.

## Runtime Flow

### Start

`jack_start`:

- Records current Shairport sample rate.
- Creates or recreates soxr resampler when resampling is enabled.

### Play

`play`:

- Acquires producer-side mutex.
- Gets ringbuffer write vectors.
- Writes converted/resampled frames.
- Advances ringbuffer write pointer.
- Updates transfer timestamp for delay estimation.
- Warns on overrun (dropped samples).

### Process Callback

`process`:

- Gets JACK per-port output buffers.
- Handles pending flush request by advancing ringbuffer read pointer.
- Reads up to requested frames from ringbuffer vectors.
- Deinterleaves into L/R output buffers.
- Advances read pointer.
- Zero-fills remaining JACK frames if insufficient data.

### Graph Callback and Latency Baseline

`graph`:

- Recomputes output latency range for each port.
- Stores average maximum latency in jack frames.

### Delay Reporting

`jack_delay`:

- Reads ringbuffer occupancy and elapsed time since last producer transfer.
- Computes delay in JACK frames:
  - jack_latency + occupancy - frames_already_consumed
- Converts delay to Shairport sample-rate frames.

### Flush

`jack_flush`:

- Sets a flag requesting process callback to discard buffered audio.
- Flush happens in realtime-safe context inside process callback.

## Shutdown

`jack_deinit`:

- Deactivates and closes JACK client.
- Frees ringbuffer.
- Destroys soxr state if present.

## Concurrency and Realtime Notes

- `client_mutex` guards client lifecycle operations.
- `buffer_mutex` guards producer-side ringbuffer writes and delay bookkeeping.
- Process callback does not take mutexes and avoids blocking operations.
- Ringbuffer is mlocked to avoid paging and reduce realtime jitter risk.

## Short Sequence Diagram

```mermaid
sequenceDiagram
    participant Player as Player Core
    participant JackBackend as audio_jack backend
    participant Ring as JACK Ringbuffer
    participant JackRT as JACK process callback

    Player->>JackBackend: jack_init()
    JackBackend->>JackBackend: register callbacks + activate client
    Player->>JackBackend: jack_start(sample_rate)

    loop streaming
        Player->>JackBackend: play(buf, samples)
        JackBackend->>Ring: write converted/resampled frames
        JackRT->>Ring: read available frames
        JackRT->>JackRT: deinterleave to out_L/out_R
    end

    Player->>JackBackend: jack_delay()
    Player->>JackBackend: jack_flush()
    JackRT->>Ring: discard buffered data (flush flag)
    Player->>JackBackend: jack_deinit()
```

## Practical Reading Order

1. `audio_jack`
2. `jack_init`
3. `process` and `deinterleave`
4. `play`
5. `graph`
6. `jack_delay`
7. `jack_flush`
8. `jack_deinit`

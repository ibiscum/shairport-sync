# Metadata

Shairport Sync can deliver metadata supplied by the source, such as Album Name, Artist Name, Cover Art, etc.
through a pipe or UDP socket to a recipient application program — see https://github.com/mikebrady/shairport-sync-metadata-reader for a sample recipient.
Sources that supply metadata include iTunes and the Music app in macOS and iOS.

## Metadata Build Options

At build time, three configure options control metadata support:

- `--with-metadata`
	- Purpose: enable metadata support in general.
	- Effect: enables core metadata handling and also includes metadata pipe support.
	- Typical use: convenient default choice when you want metadata and Unix pipe output.

- `--with-metadata-pipe`
	- Purpose: add support for exporting metadata through a Unix pipe.
	- Effect: enables pipe-based metadata output only (unless other metadata outputs are also enabled).
	- Typical use: local integrations where another process reads metadata from `metadata.pipe_name`.

- `--with-metadata-multicast`
	- Purpose: add support for exporting metadata via UDP (including multicast addresses).
	- Effect: enables socket-based metadata output; use `metadata.socket_address` and `metadata.socket_port` in the configuration.
	- Typical use: send metadata to remote hosts or multiple listeners.

Notes:

- `--with-metadata` is effectively a convenience option that includes pipe metadata support.
- `--with-metadata-pipe` and `--with-metadata-multicast` can be combined; if both are compiled in, metadata can be sent to both outputs.
- UDP output has packet size limits; large items such as cover art may need `metadata.socket_msglength` tuning and can still exceed practical network limits.

### Example Configure Commands

Common metadata build setups:

```sh
# Pipe-only metadata output
./configure --with-metadata-pipe

# Multicast/UDP-only metadata output
./configure --with-metadata-multicast

# Pipe + multicast/UDP metadata output
./configure --with-metadata-pipe --with-metadata-multicast
```


## Metadata over UDP

As an alternative to sending metadata to a pipe, the `socket_address` and `socket_port` tags may be set in the metadata group to cause Shairport Sync
to broadcast UDP packets containing the track metadata.

The advantage of UDP is that packets can be sent to a single listener or, if a multicast address is used, to multiple listeners.
It also allows metadata to be routed to a different host. However UDP has a maximum packet size of about 65000 bytes; while large enough for most data, Cover Art will often exceed this value. Any metadata exceeding this limit will not be sent over the socket interface. The maximum packet size may be set with the `socket_msglength` tag to any value between 500 and 65000 to control this - lower values may be used to ensure that each UDP packet is sent in a single network frame. The default is 500. Other than this restriction, metadata sent over the socket interface is identical to metadata sent over the pipe interface.

The UDP metadata format is very simple - the first four bytes are the metadata *type*, and the next four bytes are the metadata *code*
(both are sent in network byte order - see https://github.com/mikebrady/shairport-sync-metadata-reader for a definition of those terms).
The remaining bytes of the packet, if any, make up the raw value of the metadata.

## Metadata queues: details and flow

When metadata is enabled, each emitted metadata item is offered to each compiled metadata backend independently. The dispatcher is `send_metadata(...)`, which fans out to one or more queue-specific `send_metadata_to_*_queue(...)` functions.

Each backend uses its own bounded producer-consumer queue:

| Queue name | Compile-time gate | Consumer thread | Sink |
|---|---|---|---|
| `pipe` | `CONFIG_METADATA_PIPE` | `metadata_thread_function` | FIFO (`metadata.pipe_name`) as XML with base64 payloads |
| `multicast` | `CONFIG_METADATA_MULTICAST` | `metadata_multicast_thread_function` | UDP packets (`metadata.socket_address` / `metadata.socket_port`) |
| `hub` | `CONFIG_METADATA_HUB` | `metadata_hub_thread_function` | In-memory metadata hub used by higher-level integrations (including D-Bus-facing paths) |
| `mqtt` | `CONFIG_MQTT` | `metadata_mqtt_thread_function` | MQTT publish path |

### Configure-option dependency summary

| Configure option | Direct compile-time effect | Dependency / implication |
|---|---|---|
| `--with-metadata` | Enables `CONFIG_METADATA` and includes metadata-pipe support (`CONFIG_METADATA_PIPE`) | Convenience option for metadata feed + pipe output |
| `--with-metadata-pipe` | Enables `CONFIG_METADATA_PIPE` | Also enables `CONFIG_METADATA` |
| `--with-metadata-multicast` | Enables `CONFIG_METADATA_MULTICAST` | Also enables `CONFIG_METADATA` |
| `--with-mqtt-client` | Enables `CONFIG_MQTT` | Also enables `CONFIG_METADATA`, `CONFIG_DACP_CLIENT`, and `CONFIG_METADATA_HUB` |
| `--with-dbus-interface` | Enables `CONFIG_DBUS_INTERFACE` | Also enables `CONFIG_DACP_CLIENT` and `CONFIG_METADATA_HUB` |
| `--with-mpris-interface` | Enables `CONFIG_MPRIS_INTERFACE` | Also enables `CONFIG_DACP_CLIENT` and `CONFIG_METADATA_HUB` |
| `--with-airplay-2` + metadata pipe enabled | Enables `CONFIG_AIRPLAY_2` | Requires `CONFIG_METADATA_HUB` when metadata pipe support is included |


Common queue behavior:

- Capacity is 500 items per backend queue.
- Queues are synchronized with a mutex and condition variables.
- If an enqueue is non-blocking and the queue is full, the item is dropped with `EWOULDBLOCK`.
- The familiar `metadata queue "pipe" full` message is emitted on this drop path for the `pipe` queue.
- Queue pressure is isolated per backend: one slow backend does not stop other backends from dequeuing their own queue.

### Architecture diagram

```mermaid
flowchart LR
    P["Metadata producer paths"] --> D["send_metadata(...)"]

    D --> QP["pipe queue (capacity 500)"]
    D --> QM["multicast queue (capacity 500)"]
    D --> QH["hub queue (capacity 500)"]
    D --> QQ["mqtt queue (capacity 500)"]

    QP --> TP[pipe worker thread]
    QM --> TM[multicast worker thread]
    QH --> TH[hub worker thread]
    QQ --> TQ[mqtt worker thread]

    TP --> SP[FIFO metadata pipe]
    TM --> SM[UDP / multicast socket]
    TH --> SH[metadata hub state]
    TQ --> SQ[MQTT broker]
```

### Queue/backend state diagram

```mermaid
stateDiagram-v2
    [*] --> NotInitialised
    NotInitialised --> Initialised: metadata_*_queue_init()
    Initialised --> Running: worker thread started
    Running --> BacklogGrowing: producer rate > consumer rate
    BacklogGrowing --> Running: consumer catches up
    BacklogGrowing --> Full: queue reaches capacity (500)
    Full --> Dropping: enqueue returns EWOULDBLOCK
    Dropping --> BacklogGrowing: space appears again
    Running --> SinkUnavailable: backend sink temporarily unavailable
    SinkUnavailable --> Running: sink available again
    Running --> Stopped: metadata_*_queue_stop()
    Full --> Stopped: metadata_*_queue_stop()
    Stopped --> [*]
```

### Sequence diagram (pipe backend example)

```mermaid
sequenceDiagram
    participant Producer as Metadata producer
    participant Dispatch as send_metadata(...)
    participant PipeQ as pipe queue
    participant PipeWorker as metadata_thread_function
    participant FIFO as metadata.pipe_name FIFO reader

    Producer->>Dispatch: emit metadata item
    Dispatch->>PipeQ: send_metadata_to_pipe_queue(...)
    alt queue has free slot
        PipeQ-->>Dispatch: enqueue OK
        PipeWorker->>PipeQ: pc_queue_get_item()
        PipeQ-->>PipeWorker: item
        PipeWorker->>FIFO: write item as XML/base64
    else queue full
        PipeQ-->>Dispatch: EWOULDBLOCK
        Dispatch-->>Producer: drop item (logs "metadata queue \"pipe\" full")
    end
```

## Receiver measurements

With metadata enabled, Shairport Sync sends these `ssnc` events. Each value is
three decimal integers separated by `/`.

### `abrt`: audio bitrate

The value is `payload_bytes/input_sample_frames/sample_rate`. It measures AAC or
ALAC compressed input in Classic AirPlay, AirPlay 2 realtime, and AirPlay 2 buffered
streams, wherever the codec is supported. Bytes exclude transport and encryption
overhead and the synthetic ADTS header used for AAC decoding.
Sample frames are counted before output resampling; each frame contains all channels.
The supported input sample rates are 44100 and 48000 Hz.

Calculate the average bitrate in bits per second as
`payload_bytes * 8 * sample_rate / input_sample_frames`.
For example, `64000/96000/48000` gives 256000 bits per second.

The counts accumulate since the last reset. Reporting cadence is controlled by
`metadata.bitrate_stats_interval` when it is greater than zero. If the interval
is not positive, reports are not published. Buffered audio can arrive ahead of
playback, so a report may include audio that has not yet played. This is not a
sliding average or a guaranteed average for one track.

The meter resets on pause or stop, input format changes, Classic/realtime flush,
immediate buffered flush, activation of a deferred flush, buffered timestamp
discontinuities, deliberate resynchronisation, sample-rate changes,
and counter overflow. A reset sends `0/0/0` if the meter held data; consumers
should clear the previous measurement without dividing by zero. Repeated
duplicate sequence/timestamp pairs do not contribute to the counts. The bounded
packet history covers the player's 1024-block window, including nonconsecutive
duplicates. Recovered ALAC packets count once; ordinary UDP loss and reordering do
not reset the meter. Missing blocks and substituted silence do not contribute to
the measured duration. Uncompressed PCM is not measured.

### `arst`: audio receiver statistics

The value is `missing_audio_blocks/too_late_audio_blocks/retry_requests`.
These are the existing player counters, reported on the first available audio
frame and about once per elapsed second during playback, across codecs.
They are totals for the receiver session and are not reset for each report.
Unchanged totals are still emitted. Neither event introduces a reporting timer;
reports are produced while processing audio, with no periodic reports while idle.

The missing count records unavailable audio blocks that need silence substitution.
The late count records blocks arriving too late for playback. The retry count
records Shairport resend requests, not TCP retransmissions. These counters do
not measure all network loss, decoder failures, or audible interruptions.

Both events use the existing metadata queue without waiting for space. A full
queue can drop a report, so consumers should allow missing or delayed updates.
These queues are shared with other metadata and are bounded to 500 messages per
output. With no pipe reader, the metadata worker discards undeliverable messages.
An attached reader that stops reading can block the pipe worker and fill its queue;
new messages are then dropped, rather than growing the queue or waiting for space.
Queue submission still takes a mutex; it is not lock-free.

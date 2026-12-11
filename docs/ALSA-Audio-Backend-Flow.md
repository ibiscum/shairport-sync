# ALSA Audio Backend Flow

## Implementation

- Source file: [audio_alsa.c](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c)
- Backend object: [audio_alsa](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L120)

## Purpose

The ALSA backend connects Shairport Sync's player pipeline to Linux ALSA playback.
It is responsible for:

- ALSA device and mixer lifecycle management.
- Probing valid output configurations (format/rate/channels).
- Opening/configuring PCM hardware/software parameters.
- Writing audio frames and recovering from runtime errors.
- Reporting delay and playback statistics for synchronization.
- Optional keep-DAC-busy behavior by writing silence to avoid standby.

## Main Control Surface

The backend exports an audio_output function table:

- init: [init](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1179)
- deinit: [deinit](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1633)
- prepare: [prepare](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1655)
- get_configuration: [get_configuration](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2433)
- configure: [configure](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1603)
- play: [play](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2145)
- flush: [flush](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2183)
- stop: [stop](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2197)
- delay/stats: [delay](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1903), [stats](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1935)
- volume/mute (when available): [volume](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2250), [mute](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2255)

## State Model

Backend state is tracked with:

- abm_disconnected
- abm_connected
- abm_playing

Defined near [alsa_backend_state](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L57).

## Possible Transitions

This state machine uses only the transitions below; any other direct transition is invalid.

States used here:

- `abm_disconnected`: ALSA device is not open for playout.
- `abm_connected`: ALSA device is open/prepared. It may be idle or may receive silence writes from the keep-DAC-busy monitor.
- `abm_playing`: active frame writes are in progress.

```mermaid
stateDiagram-v2
	[*] --> abm_disconnected

	abm_disconnected --> abm_connected: play request / keep-DAC-busy open path
	abm_connected --> abm_playing: first active frame writes

	abm_playing --> abm_connected: flush with keep-DAC-busy off
	abm_playing --> abm_playing: flush with keep-DAC-busy on

	abm_connected --> abm_disconnected: stop with keep-DAC-busy off
	abm_playing --> abm_disconnected: stop with keep-DAC-busy off
	abm_connected --> abm_disconnected: keep-DAC-busy turns off
	abm_playing --> abm_disconnected: keep-DAC-busy turns off
```

| From | Event / Guard | To | Side Effect |
|---|---|---|---|
| `abm_disconnected` | play request or keep-DAC-busy path opens device | `abm_connected` | ALSA device open/configure/prepare |
| `abm_connected` | first active frame writes begin | `abm_playing` | playout starts |
| `abm_playing` | flush while `keep_dac_busy == 0` | `abm_connected` | buffers/timing drained or reset |
| `abm_playing` | flush while `keep_dac_busy != 0` | `abm_playing` | no flush state change |
| `abm_connected` | stop with `keep_dac_busy == 0` | `abm_disconnected` | ALSA handle close |
| `abm_playing` | stop with `keep_dac_busy == 0` | `abm_disconnected` | playout stop and ALSA handle close |
| `abm_connected` or `abm_playing` | stop or flush while `keep_dac_busy != 0` | unchanged | keep device open |
| `abm_connected` or `abm_playing` | keep-DAC-busy turns off | `abm_disconnected` | monitor closes ALSA handle |

Invalid direct transitions (must not happen):

- `abm_disconnected -> abm_playing` without open/configure.
- `abm_playing -> abm_disconnected` without stop/close path.
- `abm_connected -> abm_connected` as a logical transition (steady connected state while idle).

## Startup and Configuration Flow

1. [init](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1179)
- Sets backend defaults (mmap policy, stall limits, standby behavior).
- Reads configuration options and command-line overrides.
- Starts [alsa_buffer_monitor_thread_code](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2269).

2. [prepare](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1655)
- Calls [get_permissible_configuration_settings](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L249).
- Builds a compatibility table for channel/rate/format combinations.

3. [get_configuration](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2433)
- Verifies output device availability.
- Selects best compatible encoded format through the shared chooser.

4. [configure](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1603)
- Re-opens ALSA if output format changed.
- Exposes channel map string when available.

## Device Open Path

Open sequence is split across:

- [do_open](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2064)
- [actual_open_alsa_device](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L702)

Key actions:

- Open PCM handle (fallback from default to hw:0 in a specific access case).
- Choose access method: mmap write or RW write.
- Apply channels, sample format, sample rate.
- Apply optional period and buffer sizing.
- Enable timestamps and prepare the device.
- Select delay engine (standard or precision timing).
- Restore mixer volume/mute state if available.

## Mixer and Volume/Mute Path

Mixer setup is prepared via:

- [prepare_mixer](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1058)
- [open_mixer](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L644)

Volume/mute handling:

- External volume requests call [volume](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2250) -> [do_volume](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2209).
- External mute requests call [mute](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2255) -> [set_mute_state](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1664).
- Hardware mute is used only when available and allowed by configuration.

## Playback and Error Recovery

Playback path:

- [play](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2145) ensures open state and calls [do_play](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1979).
- [do_play](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1979) writes frames and updates counters.

Recovery behavior:

- Handles underrun (EPIPE) via snd_pcm_recover.
- Handles suspended stream (ESTRPIPE) via resume/prepare.
- Tracks discontinuities using frames_sent_break_occurred.
- Flags unfixable conditions through [handle_unfixable_error](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L212).

## Delay and Synchronization Data

Delay engines:

- Standard: [standard_delay_and_status](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1703).
- Precision timestamp aware: [precision_delay_and_status](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1732).

Public reporting entry points:

- [delay](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1903)
- [stats](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1935)

Precision mode can account for elapsed frames since last driver timestamp update and includes DAC stall observation logic.

## Keep-DAC-Busy Background Thread

Thread entry:

- [alsa_buffer_monitor_thread_code](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2269)

Behavior:

- Waits for keep_dac_busy mode.
- Ensures a valid default output format for silence generation.
- Opens/closes device based on backend state and mode transitions.
- Periodically checks queue depth and writes silence when below threshold.
- Disables standby mode behavior if error rates become excessive.

## Shutdown

- [flush](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2183) drops/prepares stream unless keep_dac_busy is active.
- [stop](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2197) closes device unless keep_dac_busy is active.
- [deinit](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1633) closes device, cancels monitor thread, joins it, and frees backend resources.

## Short Sequence Diagram

```mermaid
sequenceDiagram
	participant Player as Player Core
	participant ALSA as audio_alsa backend
	participant PCM as ALSA PCM Device

	Player->>ALSA: init()
	Player->>ALSA: prepare()
	Player->>ALSA: get_configuration()
	Player->>ALSA: configure(format)
	Player->>ALSA: play(frames)
	ALSA->>PCM: do_open() / hw+sw params
	ALSA->>PCM: do_play(frames)
	Player->>ALSA: delay()/stats()
	Player->>ALSA: flush()/stop()
	ALSA->>PCM: drop/prepare or close
	Player->>ALSA: deinit()
```

## Concurrency Notes

- PCM critical sections are guarded by alsa_mutex.
- Mixer operations are guarded by alsa_mixer_mutex.
- Some routines disable thread cancellation while performing sensitive ALSA operations.

## Practical Reading Order

1. [audio_alsa](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L120)
2. [init](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1179)
3. [prepare](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1655)
4. [get_configuration](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2433)
5. [configure](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1603)
6. [do_open](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2064) and [actual_open_alsa_device](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L702)
7. [play](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2145) and [do_play](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1979)
8. [delay](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1903) and [stats](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1935)
9. [flush](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2183), [stop](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L2197), [deinit](https://github.com/ibiscum/shairport-sync/blob/master/audio_alsa.c#L1633)

# Shairport Connection Issues

## Scope

This note captures current findings from investigating intermittent AirPlay reconnect failures, plus prevention and recovery steps.

## Current Findings

1. **Track switching itself is mostly normal.**
   - During sender track changes, logs show expected AP2 behavior (`FLUSH request`, old connection teardown, new connection setup).

2. **The main failure pattern is a stuck service stop path.**
   - Repeated events show:
     - `shairport-sync.service: State 'stop-sigterm' timed out. Killing.`
     - `...Failed with result 'timeout'`
     - Followed by SIGKILL of shairport-sync worker threads.
   - This indicates teardown hangs under some session states.

3. **Manual restarts and scheduled shutdowns are present.**
   - Explicit restarts were observed (`systemctl restart shairport-sync.service`).
   - A nightly shutdown timer stops services around 02:30.

4. **Observed reconnect symptom matched a stale session state.**
   - While failing, the sender could connect then quickly drop.
   - After a full restart of `snapserver` and `shairport-sync`, reconnect stabilized and remained established.

5. **FIFO congestion can contribute when using `pipe` transport.**
   - If the downstream FIFO reader stalls (for example during `snapserver` restart/load), legacy blocking writes can delay teardown/playback state changes.
   - Keep `snapserver` healthy before restarting `shairport-sync`, and prefer builds that include non-blocking FIFO congestion handling.

## Confirmed Working Recovery Sequence

Use this order:

1. `sudo systemctl restart snapserver.service`
2. `sudo systemctl restart shairport-sync.service`
3. Verify:
   - `systemctl is-active snapserver.service shairport-sync.service` returns `active`.
   - `ss -tan | grep ':7000'` shows `LISTEN`, and after connect an `ESTAB` session appears.

## Recommendations

1. **Keep the recovery order above** for operational incidents.
2. **Reduce hang impact in systemd** by setting a shorter stop timeout for shairport-sync (for example `TimeoutStopSec=20s`) in a drop-in.
3. **Avoid restarting shairport-sync during active playback** unless necessary.
4. **Track restart sources** (manual or automation) to reduce disruptive restarts during sessions.
5. **Use temporarily increased logging** during the next failure window to capture teardown details.
6. **Consider updating from the current dev build** to a newer stable/upstream revision if this stop-timeout pattern persists.

## Preventive Operational Checklist

- Before maintenance, stop playback from sender devices.
- Restart `snapserver` first, then `shairport-sync`.
- Validate both services are `active` after restart.
- Validate AirPlay port `7000` is listening.
- Perform one reconnect test from a known sender.
- If reconnect still drops, collect a focused journal window and repeat recovery once.

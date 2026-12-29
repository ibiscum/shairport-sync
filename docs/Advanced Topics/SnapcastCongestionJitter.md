# Snapcast Congestion / Jitter Monitoring (Shairport Sync → Snapserver)

This page gives tight `journalctl | grep` filters for detecting *real* congestion signals when Shairport Sync is feeding Snapserver via the `pipe` backend.

## 1) Hard congestion / write-failure signals (high confidence)

Use this as the primary live monitor:

```bash
journalctl -u shairport-sync.service -f -o cat \
  | stdbuf -oL grep -E --line-buffered \
  'audio_pipe: pipe ".*" is congested; dropping current audio block|can not open audio pipe -- error|error [0-9]+ writing to the pipe named|output_device_stalled|No frames received in the last sampling interval'
```

What it catches:
- pipe backpressure with dropped audio blocks,
- FIFO open/write failures (including broken-pipe conditions),
- output stall escalation,
- complete frame starvation during a stats interval.

## 2) Early warning / transport quality indicators

Use this alongside the hard-signal filter:

```bash
journalctl -u shairport-sync.service -f -o cat \
  | stdbuf -oL grep -E --line-buffered \
  'Packet reception interval stats|clock synchronisation request: return time is|Missing|Too Late|Resend Reqs|drop late packet|dropping-out-of-date packet'
```

Interpretation:
- occasional jitter spikes can be normal;
- repeated growth in `Missing` / `Too Late` / `Resend Reqs` indicates network stress;
- repeated packet-drop messages indicate sustained timing pressure.

## 3) Clock-sync RTT threshold watch (optional)

If you want an alert only when timing RTT gets suspicious:

```bash
journalctl -u shairport-sync.service -f -o cat \
  | stdbuf -oL grep --line-buffered 'clock synchronisation request: return time is' \
  | awk 'match($0, /return time is[[:space:]]+([0-9.]+)[[:space:]]+milliseconds\./, m) { if (m[1] + 0 > 2.0) print strftime("%F %T"), "HIGH_RTT", m[1] " ms" }'
```

For typical LAN streaming, sub-millisecond to low-millisecond values are usually healthy. Persistent >2–5 ms plus packet-loss counters rising is a stronger congestion warning.

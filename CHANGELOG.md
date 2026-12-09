# Changelog

## Unreleased

### Fixed
- `tests/test_tinysvcmdns_harness.h`
  - Reused the shared debug definitions to avoid macro redefinition warnings in test builds.
- `mdns/tinysvcmdns/tinysvcmdns.c`
  - Fixed `rr_set_nsec` assertion to compare (`==`) instead of assigning (`=`).
  - Fixed `dup_label` length guard to allow valid maximum DNS-label payload size (63 bytes plus length octet).
- `alac.c`
  - Fixed host endianness detection so existing big-endian byte-swap paths are selected correctly when needed.
  - Fixed an allocation failure diagnostic typo (`alac_cxreate` → `alac_create`).
- `ap2_buffered_audio_processor.c`
  - Corrected AP2 AAC comment/log wording inconsistencies (`Specifc` typo and ambiguous packet-length error text).
- `ap2_event_receiver.c`
  - Fixed RTSP response validation minimum length check before reading status delimiter.
  - Corrected event-receiver exit log wording to refer to the event-receiver thread (not RTP).
  - Fixed disconnect-metadata guard to test for a non-empty client IP string instead of impossible pointer nullability on a fixed-size array.
- `audio_alsa.c`
  - Fixed `alsa.use_mmap_if_available` invalid-value warning/fallback wording so it reports the actual retained setting.
  - Aligned three ALSA float-setting validation warnings with implemented acceptance of `0.0`
    (`>= 0`).
- `rtp.c`
  - Wired local-to-remote timing jitter tracking into periodic debug stats and added accumulator overflow protection in the AP1 timing receiver.
- `activity_monitor.c`
  - Replaced multi-character metadata codes with `METADATA_FOURCC(...)` for portable FourCC construction and cleaner warning-free builds.
- `mqtt.c`
  - Replaced multi-character metadata codes with `METADATA_FOURCC(...)` in metadata dispatch to avoid `-Wmultichar` warnings and keep FourCC matching portable.
- `tests/test_audiofft_regression.cpp`
  - Added the missing AudioFFT regression harness source used by `make check`, covering `ComplexSize`, init reuse, and FFT/IFFT round-trip checks.
- `FFTConvolver/AudioFFT.cpp`
  - Fixed power-of-two validation so zero is rejected (`IsPowerOf2(0)` no longer passes).
- `FFTConvolver/AudioFFT.h`
  - Replaced a reserved header-guard identifier with a non-reserved one (`AUDIOFFT_H`).
- `FFTConvolver/convolver.cpp`
  - Fixed convolution IR initialization to use the actual number of frames read from file.
  - Fixed `convolver_init` to fail on unsupported IR channel layouts instead of returning success.
  - Added a real `convolver_reset()` implementation mapped to pool state clearing.
- `FFTConvolver/ConvolverThreadPool.cpp`
  - Fixed `clearState(convolverId)` to actually clear the selected convolver state.
  - Fixed worker thread naming so each created worker thread sets its own name.
- `FFTConvolver/ConvolverThreadPool.h`
  - Removed public-header namespace leakage by replacing header-level `using` declarations with fully-qualified `fftconvolver::` types.
- `FFTConvolver/FFTConvolver.cpp`
  - Added null-input validation in `FFTConvolver::init` for non-zero IR lengths.
  - Replaced float-based segment-count math with integer-ceiling division to avoid precision loss on large IR lengths.
- `FFTConvolver/FFTConvolver.h`
  - Replaced a reserved header-guard identifier with a non-reserved one (`FFTCONVOLVER_FFTCONVOLVER_H`).
- `FFTConvolver/Utilities.h`
  - Replaced a reserved header-guard identifier with a non-reserved one (`FFTCONVOLVER_UTILITIES_H`).

### Documentation
- Corrected multiple inconsistencies and stale references across flow and setup documentation:
  - `docs/Activity-Monitor-Flow.md`
  - `docs/ALSA-Audio-Backend-Flow.md`
  - `docs/Common-Utilities-Flow.md`
  - `docs/D-Bus.md`
  - `docs/D-Bus-Service-Flow.md`
  - `docs/Pipe-Audio-Backend-Flow.md`
  - `docs/PipeWire-Audio-Backend-Flow.md`
  - `docs/Player-Flow.md`
  - `docs/RTP-Flow.md`
  - `docs/Shairport-Configuration-Precedence.md`
  - `docs/Shairport-Main-Flow.md`
  - `docs/README.md`
  - `ADDINGTOHOME.md`
  - `AIRPLAY2.md`
  - `BUILD.md`
  - `CARINSTALL.md`
  - `METADATACODES.md`
  - `MQTT.md`
  - `OPENBSD.md`
  - `README.md`
  - `TROUBLESHOOTING.md`
  - `docs/Advanced-Topics/Events.md`
  - `docs/Advanced-Topics/GetTheBest.md`
  - `docs/Advanced-Topics/InitialConfiguration.md`
  - `docs/Advanced-Topics/README.md`
  - `docs/Advanced-Topics/RunningMultipleInstances.md`
  - `docs/Advanced-Topics/Statistics.md`
  - `docs/Advanced-Topics/SystemdSystemService.md`
- Updates include:
  - corrected outdated function/line anchors and broken links,
  - aligned backend/API descriptions with current implementation details,
  - corrected contradictory wording and step labels in setup guides.

### Validation
- Rebuilt and ran TinySVCmDNS labels regression tests after code fixes:
  - `tests/test_tinysvcmdns_labels_regression.c` (3/3 tests passed).
- Re-ran focused FFT regression test after FFT/Convolver fixes:
  - `tests/test_audiofft_regression` (passed).
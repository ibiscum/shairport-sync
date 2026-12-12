# Shairport Configuration Precedence and Decision Logic

## Scope
<<<<<<< HEAD
This companion note focuses only on how [shairport.c](../shairport.c) decides effective runtime settings.
=======
This companion note focuses only on how [shairport.c](shairport.c) decides effective runtime settings.
>>>>>>> mikebrady-development

It does not cover full startup/shutdown orchestration, audio pipeline internals, or RTSP packet handling.

## Where This Happens
<<<<<<< HEAD
Most precedence and normalization rules are implemented in `parse_options(int argc, char **argv)` in [shairport.c](../shairport.c).
=======
Most precedence and normalization rules are implemented in `parse_options(int argc, char **argv)` in [shairport.c](shairport.c).
>>>>>>> mikebrady-development

## Precedence Model
Shairport Sync applies settings in this order:

1. Built-in defaults in code
2. Configuration file values (if file exists and parses)
3. Command-line options (highest precedence)

This is explicitly implemented by parsing arguments twice:

- Pass 1: parse enough options for early behavior and initial state
- Configuration load: apply values from config file
<<<<<<< HEAD
- Pass 2: parse command-line again and override config values
=======
- Pass 2: parse command line again and override config values
>>>>>>> mikebrady-development

## Effective Decision Flow

```mermaid
flowchart TD
<<<<<<< HEAD
  A[Initialize defaults in code] --> B[Parse command-line pass 1]
  B --> C[Load and apply config file values]
  C --> D[Parse command-line pass 2]
=======
  A[Initialize defaults in code] --> B[Parse CLI pass 1]
  B --> C[Load and apply config file values]
  C --> D[Parse CLI pass 2]
>>>>>>> mikebrady-development
  D --> E[Validate and normalize values]
  E --> F[Resolve service mode and dependencies]
  F --> G[Final effective configuration]
```

## Concrete Precedence Examples

### Example 1: Audio Backend Selection
- Default: first available backend from `audio_get_output(NULL)`.
- Config file override: `general.output_backend`.
<<<<<<< HEAD
- command-line override: `-o` / `--output`.
- Final use: `audio_get_output(config.output_name)` in `main`.

Result: command-line backend always wins when supplied.
=======
- CLI override: `-o` / `--output`.
- Final use: `audio_get_output(config.output_name)` in `main`.

Result: CLI backend always wins when supplied.
>>>>>>> mikebrady-development

### Example 2: Service Type (auto/classic/airplay2)
- Default: `APST_auto` in `main`.
- Config file override: `general.service_type`.
<<<<<<< HEAD
- command-line override: `--service-type`.
=======
- CLI override: `--service-type`.
>>>>>>> mikebrady-development
- Post-resolution logic:
  - If AirPlay 2 build and NQPTP is unavailable:
    - `auto` becomes forced classic
    - explicit `airplay2` causes fatal error
  - If NQPTP is available and mode is `auto`, it becomes `airplay2`.

Result: a user-requested mode is still subject to hard runtime capability checks.

### Example 3: Timeout and Session Interruption
- Default timeout initialized in `main`.
- Config file: `sessioncontrol.session_timeout` (and related flags).
<<<<<<< HEAD
- command-line override: `-t` / `--timeout`.
=======
- CLI override: `-t` / `--timeout`.
>>>>>>> mikebrady-development
- Normalization rules:
  - `0` means no timeout path and enables corresponding no-timeout behavior.
  - non-zero values below minimum threshold are warned and corrected.

<<<<<<< HEAD
Result: command-line wins, then safety normalization may still adjust invalid values.
=======
Result: CLI wins, then safety normalization may still adjust invalid values.
>>>>>>> mikebrady-development

### Example 4: Interpolation Mode
- Default depends on build features:
  - with soxr: `auto`
  - without soxr: `vernier`
- Config file override: `general.interpolation`.
<<<<<<< HEAD
- command-line override: `-S` / `--stuffing`.
=======
- CLI override: `-S` / `--stuffing`.
>>>>>>> mikebrady-development
- Validation:
  - `soxr` requested without soxr support yields warning/fatal depending on path.

Result: selected mode is constrained by compile-time feature availability.

### Example 5: Metadata and Cover Art
- Build-time default when metadata feature is enabled: metadata and cover art on.
- Config file overrides: `metadata.enabled`, `metadata.include_cover_art`.
<<<<<<< HEAD
- command-line controls: `-M`, `-g`.
- Consistency checks:
  - CLI `-g` is rejected if metadata is disabled.
  - MQTT cover publication is rejected unless cover art collection is enabled.

Result: precedence applies, then path-specific dependency checks enforce coherent configuration.

## Decision Logic Categories
After precedence is applied, [shairport.c](../shairport.c) runs a second layer of decision logic:
=======
- CLI controls: `-M`, `-g`.
- Consistency checks:
  - requesting cover art while metadata is disabled is rejected.

Result: precedence applies, then dependency checks enforce coherent configuration.

## Decision Logic Categories
After precedence is applied, [shairport.c](shairport.c) runs a second layer of decision logic:
>>>>>>> mikebrady-development

1. Range validation and normalization
   - numeric ranges for ports, delays, tolerances, timeout values
   - out-of-range values trigger warnings, correction, or fatal errors

2. Feature-gated settings
   - options requiring `CONFIG_SOXR`, `CONFIG_AIRPLAY_2`, etc.
   - unsupported selections are downgraded, warned, or rejected

3. Cross-setting consistency checks
   - mutually dependent settings validated together
   - examples: metadata vs cover art, MQTT vs metadata, daemonization combinations

4. Runtime environment constraints
   - external service availability (notably NQPTP for AirPlay 2)
   - service mode adjusted or aborted based on runtime checks

## Special Cases Worth Remembering
<<<<<<< HEAD
- Command-line options are intentionally parsed twice so command-line keeps highest precedence after config file load.
=======
- Command-line options are intentionally parsed twice so CLI keeps highest precedence after config file load.
>>>>>>> mikebrady-development
- "Highest precedence" does not bypass safety checks; invalid combinations can still be changed or rejected.
- Some deprecated options are accepted for compatibility but warned and redirected toward modern settings.

## Practical Operator Rule
For deterministic behavior:

1. Put stable defaults in config file.
<<<<<<< HEAD
2. Use command-line only for temporary overrides.
=======
2. Use CLI only for temporary overrides.
>>>>>>> mikebrady-development
3. Expect final values to be post-processed by validation, feature gates, and runtime dependency checks.

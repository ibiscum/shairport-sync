# Linux Configure Command Combinations

These are Linux-only `./configure` command lines intended to exercise sensible feature combinations for build testing. An SSL feature must always be included.

## Usage Notes

- Run each command from a clean tree (for example: `make distclean` between runs), or use separate build directories.
- Follow with build/test as needed, for example:
  - `make -j1`
  - `make -j1 check` (where supported in your environment)

---

## 1) Minimal Linux + ALSA + Tiny mDNS and variation of TLS implementation

```bash
# ecosystem maturity
./configure --with-os=linux --with-ssl=openssl --with-alsa --with-tinysvcmdns

# small footprint
./configure --with-os=linux --with-ssl=mbedtls --with-alsa --with-tinysvcmdns
```

## 2) Typical Linux Desktop/Server (ALSA + Avahi + Metadata + D-Bus + MPRIS)

```bash
./configure --with-os=linux --with-ssl=openssl --with-alsa --with-avahi --with-metadata --with-dbus-interface --with-mpris-interface
```

## 3) ALSA + SOXR + Metadata Pipe + MQTT

```bash
./configure --with-os=linux --with-ssl=openssl --with-alsa --with-avahi --with-soxr --with-metadata --with-metadata-pipe --with-mqtt-client
```

## 4) PulseAudio Backend

```bash
./configure --with-os=linux --with-ssl=openssl --with-pulseaudio --with-avahi --with-metadata
```

## 5) PipeWire Backend

```bash
./configure --with-os=linux --with-ssl=openssl --with-pipewire --with-avahi --with-metadata
```

## 6) Pipe Backend (named pipe output) + Tiny mDNS

```bash
./configure --with-os=linux --with-ssl=openssl --with-pipe --with-tinysvcmdns --with-metadata
```

## 7) AirPlay 2 + FFmpeg + Avahi

```bash
./configure --with-os=linux --with-ssl=openssl --with-airplay-2 --with-ffmpeg --with-avahi --with-alsa --with-metadata
```

## 8) Convolution DSP + ALSA + libsndfile Path

```bash
./configure --with-os=linux --with-ssl=openssl --with-alsa --with-convolution --with-avahi --with-metadata
```

## 9) External mDNS Publisher Path

```bash
./configure --with-os=linux --with-ssl=openssl --with-alsa --with-external-mdns --with-metadata
```

## 10) dns_sd Backend Path

```bash
./configure --with-os=linux --with-ssl=openssl --with-alsa --with-dns_sd --with-metadata
```

## 11) Stdout Backend Smoke Build

```bash
./configure --with-os=linux --with-ssl=openssl --with-stdout --with-tinysvcmdns
```

## 12) Full-Feature Linux Stress Combination

```bash
./configure --with-os=linux --with-ssl=openssl --with-alsa --with-avahi --with-soxr --with-metadata --with-metadata-pipe --with-metadata-multicast --with-dbus-interface --with-mpris-interface --with-mqtt-client --with-convolution --with-airplay-2 --with-ffmpeg
```

---

## Linux Dependency Matrix (Debian/Ubuntu and Fedora/RHEL)

Package names vary by distro/release; this is a practical baseline for CI and local build hosts.

### Base toolchain (all combinations)

- Debian/Ubuntu:
  - `build-essential autoconf automake libtool pkg-config git`
  - `libpopt-dev libconfig-dev libssl-dev`
- Fedora/RHEL:
  - `gcc gcc-c++ make autoconf automake libtool pkgconf-pkg-config git`
  - `popt-devel libconfig-devel openssl-devel`

### Feature-to-package mapping

- `--with-alsa`
  - Debian/Ubuntu: `libasound2-dev`
  - Fedora/RHEL: `alsa-lib-devel`
- `--with-avahi`
  - Debian/Ubuntu: `avahi-daemon libavahi-client-dev`
  - Fedora/RHEL: `avahi avahi-devel`
- `--with-tinysvcmdns`
  - No extra external dev package beyond base toolchain.
- `--with-dns_sd`
  - Debian/Ubuntu: `libavahi-compat-libdnssd-dev`
  - Fedora/RHEL: `avahi-compat-libdns_sd-devel`
- `--with-pulseaudio`
  - Debian/Ubuntu: `libpulse-dev`
  - Fedora/RHEL: `pulseaudio-libs-devel`
- `--with-pipewire`
  - Debian/Ubuntu: `libpipewire-0.3-dev`
  - Fedora/RHEL: `pipewire-devel`
- `--with-soxr`
  - Debian/Ubuntu: `libsoxr-dev`
  - Fedora/RHEL: `soxr-devel`
- `--with-convolution`
  - Debian/Ubuntu: `libsndfile1-dev`
  - Fedora/RHEL: `libsndfile-devel`
- `--with-mqtt-client`
  - Debian/Ubuntu: `libmosquitto-dev`
  - Fedora/RHEL: `mosquitto-devel`
- `--with-dbus-interface` / `--with-mpris-interface`
  - Debian/Ubuntu: `libdbus-1-dev libglib2.0-dev`
  - Fedora/RHEL: `dbus-devel glib2-devel`
- `--with-metadata`, `--with-airplay-2`, `--with-ffmpeg` (typical dependencies)
  - Debian/Ubuntu: `libplist-dev libsodium-dev libgcrypt-dev libavutil-dev libavcodec-dev libavformat-dev libswresample-dev`
  - Fedora/RHEL: `libplist-devel libsodium-devel libgcrypt-devel ffmpeg-devel`
- `--with-external-mdns`
  - Debian/Ubuntu: external publisher utility package such as `avahi-utils` if using Avahi CLI publishing.
  - Fedora/RHEL: external publisher utility package such as `avahi-tools`.

### Suggested install examples

- Debian/Ubuntu (broad superset for most combinations):

```bash
sudo apt update
sudo apt install --no-install-recommends \
  build-essential autoconf automake libtool pkg-config git \
  libpopt-dev libconfig-dev libssl-dev \
  libasound2-dev avahi-daemon libavahi-client-dev libavahi-compat-libdnssd-dev \
  libpulse-dev libpipewire-0.3-dev libsoxr-dev libsndfile1-dev \
  libmosquitto-dev libdbus-1-dev libglib2.0-dev \
  libplist-dev libsodium-dev libgcrypt-dev \
  libavutil-dev libavcodec-dev libavformat-dev libswresample-dev
```

- Fedora/RHEL (broad superset for most combinations):

```bash
sudo dnf install -y \
  gcc gcc-c++ make autoconf automake libtool pkgconf-pkg-config git \
  popt-devel libconfig-devel openssl-devel \
  alsa-lib-devel avahi avahi-devel avahi-compat-libdns_sd-devel \
  pulseaudio-libs-devel pipewire-devel soxr-devel libsndfile-devel \
  mosquitto-devel dbus-devel glib2-devel \
  libplist-devel libsodium-devel libgcrypt-devel ffmpeg-devel
```
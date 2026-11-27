# Design notes

## Goals

- Portable, dependency-free implementation of draft-ietf-avtcore-rtp-apv,
  usable from any RTP stack.
- First consumers: a GStreamer plugin (`rtpapvpay`, `rtpapvdepay`,
  probably `apvparse`) and libdatachannel-based applications.
- Reference and interop peer for other implementations, including a
  possible native FFmpeg `rtpdec_apv.c` / `rtpenc_apv.c`.

## Decisions

| Topic | Decision | Reason |
|---|---|---|
| Language | C99 | Readable by the maintainer; all known consumers are C or C++. A Rust GStreamer element, if upstream requires one, wraps the library through bindgen. |
| Build | CMake, exports CMake package config and pkg-config | Consumers are mostly CMake and vcpkg; Meson finds the library through pkg-config. |
| License | BSD-2-Clause | Compatible with FFmpeg and GStreamer (LGPL-2.1+), linked or copied. Apache-2.0 rejected: not compatible with LGPL-2.1-only code. |
| RTP header | Not owned | Host stacks build and parse it. The API takes sequence number, timestamp and marker explicitly. |
| Reordering | Not done | Depacketizer requires sequence order; a jitter buffer upstream reorders. |
| Memory | Allocation only in `create()` | Bounded by caller limits (`max_au_size`). A forged `au_size` cannot trigger large allocations. |
| Input errors | No assert or abort on input data | Errors are returned codes or loss events. Required for fuzzing. |
| Packetizer output | Scatter list into the caller's AU buffer | Zero copy for GStreamer sub-buffers; `apvrtp_payload_copy()` for stacks that need contiguous memory. |
| Depacketizer output | Raw bitstream AU including `au_size` | `data + 4` is `access_unit()` starting with `aPv1`, the form decoders take. |
| Global state | None | Deterministic behaviour; fuzz crashes reproduce. |

## Limits

- FC is 16 bits, so one AU spans at most 65536 payloads in simple mode.
  With 1200-byte payloads that is about 78 MB per AU. The default
  `max_au_size` (64 MiB) stays below this.
- RFC 9924 profiles limit `TileCols` and `TileRows` to 20, so a frame has
  at most 400 tiles. The low-delay packetizer plans per tile and can use
  fixed-size tables.

## Modules (planned)

| File | Content |
|---|---|
| `src/payload_header.c` | 3-byte header read and write |
| `src/bitstream.c` | Minimal RFC 9924 parser: `au_size`, signature, `pbu_size`, PBU header, frame header length, `tile_size` boundaries. Internal for now; public later if `apvparse` needs it. |
| `src/packetizer.c` | Simple and low-delay modes, FC planning, S flag (frame header compared with the previous AU, `capture_time_distance` excluded), optional H repetition |
| `src/depacketizer.c` | Reassembly, sequence and FC checks, loss events |

## Testing

- Unit tests per module.
- Round trip: packetize, then depacketize, compare with the input. With
  simulated loss, reordering after a jitter buffer, and duplication.
- Fuzzing: libFuzzer with ASan and UBSan (clang 21 is available) for the
  depacketizer and the bitstream parser. Each new parsing module lands
  with its fuzz target.
- Test streams: OpenAPV conformance vectors
  (`openapv/test/bitstream`), `oapv_app_enc` output, and FFmpeg
  `apv_vulkan` encoder output. Two encoders give different tile and PBU
  layouts.

## Toolchain for interop

| Component | Version | Note |
|---|---|---|
| GStreamer | 1.28 for development, 1.22 minimum | 1.22.12 is the EL9 system version. Only `GstRTPBasePayload` / `GstRTPBaseDepayload` are needed. Rebase onto `main` for an upstream merge request. |
| FFmpeg | master, pinned commit | `ff_apv_vulkan_encoder` is on master only; 9.0 has the APV decoder, Vulkan APV decode and the liboapv encoder. |
| gst-libav | to be checked | Without an APV caps mapping it registers `avdec_apv` with caps `video/x-gst-av-apv`. Software decode only; Vulkan paths are reachable through the `ffmpeg` CLI. FFmpeg 9 breaks the ABI; whether gst-libav 1.28 builds against it is untested. |
| Local GStreamer checkout | `/mnt/work/gstreamer/gstreamer`, branch 1.28 | The bundled FFmpeg subproject has no APV. |

## Open items

- Low-delay receive: tile-level events. Useful only with a decoder that
  accepts tiles incrementally.
- Custom allocator hooks for `create()`.
- GStreamer caps name: `video/x-apv` with `profile`, `level`, `band`.
- Upstream route for the GStreamer element (gst-plugins-bad in C, or
  gst-plugins-rs in Rust).

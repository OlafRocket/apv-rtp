# apvrtp

C99 library implementing the RTP payload format for APV (Advanced
Professional Video).

| Specification | Document |
|---|---|
| Payload format | [draft-ietf-avtcore-rtp-apv-01](https://datatracker.ietf.org/doc/draft-ietf-avtcore-rtp-apv/) |
| Bitstream | [RFC 9924](https://www.rfc-editor.org/rfc/rfc9924) |

## Status

Pre-alpha. The public API in `include/apvrtp/apvrtp.h` is a draft under
review; only version and status helpers are implemented.

## Scope

- Payload header read and write.
- Packetizer: raw bitstream AU in, payload scatter lists out. Simple and
  low-delay modes.
- Depacketizer: payloads in sequence order in, complete AUs and loss
  events out.

Not in scope: RTP header, jitter buffer, sockets, SDP. The host stack
(GStreamer, libdatachannel, others) provides these.

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j "$(($(nproc) - 2))"
ctest --test-dir build
```

| Option | Default | Effect |
|---|---|---|
| `BUILD_SHARED_LIBS` | `OFF` | Build a shared library instead of a static one |
| `APVRTP_BUILD_TESTS` | `ON` when top level | Build unit tests |
| `APVRTP_SANITIZE` | empty | Sanitizer list, e.g. `address,undefined` |
| `APVRTP_WARNINGS_AS_ERRORS` | `OFF` | Add `-Werror` or `/WX` |

## Consuming

CMake:

```cmake
find_package(apvrtp 0.1 REQUIRED)
target_link_libraries(app PRIVATE apvrtp::apvrtp)
```

pkg-config and Meson:

```meson
apvrtp_dep = dependency('apvrtp')
```

## Documentation

- `doc/design-notes.md`: design decisions and toolchain.
- `doc/draft-notes.md`: issues found in the draft, for AVTCORE feedback.

## License

BSD-2-Clause. See `LICENSE`.

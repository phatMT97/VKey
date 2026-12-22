# Sciter SDK

Copy your Sciter SDK here:
- `include/` - Sciter headers (sciter-x.h, sciter-x-window.hpp, etc.)
- `lib/` - Sciter libraries (.lib files)
- `bin/` - (optional) sciter.dll for runtime

## Required Files
```
extern/sciter/
├── include/
│   ├── sciter-x.h
│   ├── sciter-x-window.hpp
│   └── ... (other headers)
└── lib/
    └── sciter.lib
```

## Vendored binaries (current: 6.0.5.9)

These files are copied unmodified from the official SDK
<https://gitlab.com/sciter-engine/sciter-js-sdk>, release commit `d1e8836a`
("6.0.5.9"). VKey ships the **Direct2D** build (`bin/windows.d2d`), not the
default Skia build in `bin/windows/x64`, so its hash differs from that file.

| File | Upstream path | SHA-256 |
|---|---|---|
| `bin/sciter.dll` | `bin/windows.d2d/x64/sciter.dll` | `7199a9faf09b1b63a6c84f34e35b87447582ec0b3e5e7aa5a2524823e54b4aa2` |
| `bin/arm64/sciter.dll` | `bin/windows.d2d/arm64/sciter.dll` | `b59a9e903509e0afb7d8e0608b9c0224b40df752943993e9350b1708f1495f45` |
| `bin/packfolder.exe` | `bin/windows/packfolder.exe` | `808af99075c5ccabcbdf011f75422982eac72ebd7440c6a940c0eddc847e7f87` |

When bumping the SDK, update `VERSION`, `include/`, the binaries and this table
together.

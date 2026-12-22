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

## Vendored binaries (current: 6.0.5.6)

These files are copied unmodified from the official SDK
<https://gitlab.com/sciter-engine/sciter-js-sdk>, release commit `2435dd0b`
("6.0.5.6"). VKey ships the **Direct2D** build (`bin/windows.d2d`), not the
default Skia build in `bin/windows/x64`, so its hash differs from that file.

| File | Upstream path | SHA-256 |
|---|---|---|
| `bin/sciter.dll` | `bin/windows.d2d/x64/sciter.dll` | `49e77231f96127caf2c868e6a84acfb4167bdb661accda0ef54e8143a6037d9f` |
| `bin/arm64/sciter.dll` | `bin/windows.d2d/arm64/sciter.dll` | `d929da69b6ba63a25619ae6cc42bc1e14f84ac92fbe572198337232708ece795` |
| `bin/packfolder.exe` | `bin/windows/packfolder.exe` | `a4f361de1a11f03598bec6a7ebcfdecfe879456cbfbfe67026e6174cad3ed7e4` |

When bumping the SDK, update `VERSION`, `include/`, the binaries and this table
together.

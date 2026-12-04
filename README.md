# WiFiBoost Pro

WiFiBoost Pro is a Windows 10/11 x64 desktop application for Wi-Fi inspection and network diagnostics. The project uses C++20, Qt 6 Widgets, Windows Native Wi-Fi API and CMake.

## Current implementation

- Native Windows Wi-Fi interface discovery and scan (SSID, BSSID, signal quality, channel, PHY).
- Connected adapter overview.
- Reachability/latency diagnostics using ICMP Echo.
- Glass-inspired dark Qt interface with Russian UI.
- CMake + Visual Studio 2022 build workflow.

## Important limitations

Software cannot increase the physical transmit power or sensitivity of a Wi-Fi adapter. WiFiBoost reports actual radio/network state and provides safe, reversible diagnostics. It does not promise artificial speed increases or silently change driver/registry settings.

## Build (Windows 10/11, x64)

Requirements: Visual Studio 2022 (Desktop development with C++), CMake 3.24+, Qt 6.7+ (MSVC 2022 64-bit).

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="C:/Qt/6.7.3/msvc2022_64"
cmake --build build --config Release
```

Run `build/Release/WiFiBoost.exe`.

## Safety

Network tests send ordinary ICMP Echo requests to the configured target. Adapter tuning and DNS changes are not enabled until their behavior, rollback and permissions are implemented and tested.

## License

Proprietary project.
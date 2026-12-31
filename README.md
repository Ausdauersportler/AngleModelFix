# AngleModelFix

A small [Lilu](https://github.com/acidanthera/Lilu) plugin that reports a newer Mac model (`iMac20,1`) for `IOPlatformExpertDevice` `"model"` **only** to browser and Electron GPU processes (`Chrome`, `Chromium`, `Brave`, `Edge`, `Vivaldi`, `Opera`, `Arc`, `Electron`, `WebKit`, `Safari`, `Helper`), while keeping the real Mac model and SMBIOS for everything else.

## Why

On older OCLP-supported Macs with upgraded Metal-capable GPUs (e.g. AMD Navi RX 5500 XT or GCN W6170M), ANGLE's Metal backend checks `IOPlatformExpertDevice` `"model"` and rejects older Mac identifiers before Metal initializes. `AngleModelFix.kext` routes `IORegistryEntry::copyProperty(const OSSymbol *)` and `IORegistryEntry::copyProperty(const char *)` via Lilu so browsers and Electron apps get hardware-accelerated Metal WebGL and WebGPU without per-app helper wrappers, binary patching, or global SMBIOS spoofing.

## Verified On

- iMac12,2 + AMD Radeon RX 5500 XT (macOS Tahoe 26.7.2): Chrome 159 & Safari WebGL/WebGPU hardware accelerated; `ioreg` retains `iMac12,2`
- iMac11,3 + AMD FirePro W6170M (macOS Sequoia 15.8.5): Chrome 159 WebGL/WebGPU hardware accelerated; `ioreg` retains `iMac11,3`
- iMac11,1 + AMD Radeon RX 480 (Polaris): An outside tester confirmed that browser WebGL works with AngleModelFix alone; no impostor or compatibility patch needed.

## Boot Arguments

- `-amfoff`: Disable the plugin
- `-amfdbg`: Enable debug logging
- `-amfbeta`: Enable on unsupported macOS versions

## Building

Requires Xcode Command Line Tools, [MacKernelSDK](https://github.com/acidanthera/MacKernelSDK), and a built `Lilu.kext` (for `Contents/Resources` headers and `plugin_start.cpp`):

```bash
MAC_KERNEL_SDK=/path/to/MacKernelSDK \
LILU_RESOURCES=/path/to/Lilu.kext/Contents/Resources \
./build.sh
```

Output: `build/AngleModelFix.kext`.

## OpenCore `config.plist`

Copy `AngleModelFix.kext` into `EFI/OC/Kexts/` and add it under `Kernel` -> `Add` right after `Lilu.kext`:

```xml
<dict>
	<key>Arch</key>
	<string>x86_64</string>
	<key>BundlePath</key>
	<string>AngleModelFix.kext</string>
	<key>Comment</key>
	<string>Newer model for browser GPU processes only</string>
	<key>Enabled</key>
	<true/>
	<key>ExecutablePath</key>
	<string>Contents/MacOS/AngleModelFix</string>
	<key>MaxKernel</key>
	<string></string>
	<key>MinKernel</key>
	<string></string>
	<key>PlistPath</key>
	<string>Contents/Info.plist</string>
</dict>
```

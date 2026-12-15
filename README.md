<h1 align="center">
    <img src="docs/logo.webp" alt="ViceUnbound" width="640">
</h1>

Removes the altitude ceiling for aircraft and the map limit in GTA VI.

**Compatible with ViceHook (ScriptHook VI)** on PC ports of GTA VI, including larp-amd, running build 1.0.2.1 (the Xbox
build, PE timestamp 1794606036). On any other build the mod does nothing.

## Warning: the game can crash far from the map

Far from the map the game can crash with a GPU error. ViceUnbound only lifts the game's own limits; it does not make
those areas safe. Save before flying far.

## Support

ViceUnbound is free. If you'd like to support its development, you can donate on Ko-fi:

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/phkisnice)

## Requirements

- A PC port of GTA VI 1.0.2.1.
- **ViceHook** (ScriptHook VI) installed in your port's `mods` folder; ViceUnbound is a ViceHook script (`.asi`).

## Install

1. Copy `ViceUnbound.asi` into your port's `mods` folder, next to `ViceHook.dll`.
2. Start the game. `ViceHook.log` shows a `[ViceUnbound] ready 1.0.0: no altitude limit, no map limit` line, and a
   banner with the version appears at the top of the screen 20 seconds later.

There are no keys or settings. To update, close the game and replace the old `ViceUnbound.asi` with the new one. To
uninstall, close the game and delete the file.

## Build from source

Run `build.bat` (Visual Studio 2022 or newer, or the Build Tools, with the "Desktop development with C++"
workload). The output is `build\ViceUnbound.asi`. The ViceHook SDK is included in `sdk\vicehook`.

## Reporting bugs

Open an issue at [github.com/paulohenriquekavasouza/viceunbound/issues](https://github.com/paulohenriquekavasouza/viceunbound/issues)
with:

- **What happened and what you expected**, and the steps to reproduce it: the vehicle, where you were and what you did.
- **The `[ViceUnbound]` lines from `ViceHook.log`**, from the start of that session, pasted as text in a code block.
- **The versions**: ViceUnbound, ViceHook and the port you play on.
- **The other mods** in the `mods` folder. If you can, check whether it still happens with only ViceHook and
  ViceUnbound there.
- If the game crashed, the port's log from that session.

Search the open issues first: if yours is there, add your log to it instead of opening a new one.

## Credits

- [ViceHook](sdk/vicehook) SDK, MIT, by Ethan Aldrich: `sdk/vicehook` with its license and notice.
- GTA VI NativeDB from [ScriptHook VI](https://github.com/modpapi/scripthook-vi), CC BY 4.0, behind ViceHook's
  `natives.h`: native names and ids.

## License

ViceUnbound is released under the [MIT License](LICENSE). The ViceHook SDK in `sdk/vicehook` keeps its own license
and notice.

ViceUnbound is a fan-made mod. It is not affiliated with or endorsed by the game's developer or publisher.

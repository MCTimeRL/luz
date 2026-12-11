# ViceHook SDK headers (for LuzMenu)

- `natives.h`, `types.h`: copied unchanged from [ViceHook](https://github.com/0x000NULL/vicehook) `sdk/inc`, branch
  `v0.7` at 496b215. `natives.h` is generated from the GTA VI NativeDB of ScriptHook VI
  (https://github.com/modpapi/scripthook-vi), licensed under CC BY 4.0
  (https://creativecommons.org/licenses/by/4.0/); see its header. ViceHook itself is MIT licensed.
- `nativecaller.h`: LuzMenu's own. The same `vh::invoke` as ViceHook's, but calling ViceHook's native exports through
  pointers looked up at run time, so LuzMenu links nothing from ViceHook.

To update: copy `natives.h` and `types.h` again from ViceHook's `sdk/inc`; keep this `nativecaller.h`.

# Mod packages built into the Switch 2 NRO

`randomizer.dusk`: Dusklight Randomizer 1.0.6 with a `lib/switch-arm64/mod.so` (devkitA64 build of
TwilitRealm/dusklight-randomizer with `platforms/switch/patches/randomizer`), byte for byte the
package Alek's Ultimate NX Edition v1.2.0 ships in its NRO (`romfs:/res/mods/randomizer.dusk`).
SHA-256 `4ed580714ed5b22a64fda7c6049d8d28e6d3d962c817a46cbd1b27c9702ad11c`, the package
`src/dusk/mods/hardware_findings.inc` lists as tested on the console.

The `switch2-release` preset ships it through `ALEKS2_BUNDLED_MOD_PACKAGES`. The catalog's
Randomizer is a Linux build that this port refuses on purpose (it crashes in the game's
libstdc++), so without this package the Switch 2 build has no Randomizer at all.

Rebuild it with `platforms/switch/tools/build-h37-test-mods.sh` (`H37_TEST_MODS=randomizer`,
devkitA64 on PATH).

`dev.aleks2.cross_save.dusk`: Cloud Save 1.0.0 (Alek's cross-save between Switch, PC and Android, source in
`mods/cross_save`), byte for byte the package of Alek's v1.2.0 (in its NRO and as a release asset).
SHA-256 `dd9fa48c4593b0a46e950dd80d33619dd105d1d6a79e8a37203b6e8c8ae7b63e`. On the Switch the loader runs its
`lib/linux-aarch64` library, as in Alek's build.

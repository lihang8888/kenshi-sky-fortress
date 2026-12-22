FloatingBaseProbe - stage 1 load check

Enable FloatingBaseProbe in the Kenshi launcher, then launch normally.
When RE_Kenshi calls this plugin's startPlugin entry point, the plugin writes
load-check.txt beside its DLL and logs a message through KenshiLib.

This build does not move buildings, characters, or items.
Load the dedicated test save to ensure enabled mods have finished loading.

License: GPL-3.0-or-later. See the project LICENSE and THIRD_PARTY.md.

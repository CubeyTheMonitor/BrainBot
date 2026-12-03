# BrainShow v0.1 (PW-SH2 only)

An original 32-second procedural monochrome demo, rendered on a 120 BPM visual clock. No original Bad Apple video, soundtrack, or assets. No audio driver. Target 20 FPS; actual performance and display operation must be tested on hardware.

This is a modified U-Boot binary, **not** an AppMain.exe or Linux executable. It uses the upstream PW-SH2 board initialization, existing framebuffer and U-Boot timer. It stops before preboot/normal autoboot. No intentional persistent writes, no saveenv, no firmware flashing. This is an untested RAM-loaded experiment, not a firmware upgrade.

Use a separate FAT32 SD card (not your working Brainux card). Copy the already-working BrainLILO application directory from your SD into the same `アプリ` location on the spare card; use the original BrainLILO app from https://github.com/brain-hackers/brainlilo/releases if needed. Put the supplied LOADER directory at the root of that spare card. Launch BrainLILO from the stock CE application menu, using the documented BrainLILO method. Do not install an NK.bin or use firmware update / recovery modes. The demo should appear after U-Boot initialization. It lasts 32 seconds, then stops at the U-Boot console. Use normal device reset to return to CE; remove the spare card first if needed. If the screen is blank or the demo fails, reset and remove the card. Do not proceed with flash tools.

Upstream source is pinned to e8fc0d0cf39d9cd06245ef1777d1cf54258e5cb6 (https://github.com/brain-hackers/u-boot-brain). GPL-2.0-or-later; corresponding changes and renderer included under source/. Build script at https://github.com/CubeyTheMonitor/BrainBot/tree/main/brainshow.

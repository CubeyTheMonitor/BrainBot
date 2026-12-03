BrainBeat Vector (PW-SH2 only)

Do NOT replace the SD card's アプリ directory. Extract this archive elsewhere. Open your existing アプリ directory and copy ONLY the new BrainBeatVector folder into it. Existing BrainBeat and BrainLILO are not changed.

To test: copy the included sample BBV.BIN file to the FAT SD root (beside アプリ), then launch BrainBeatVector from Windows CE. It should draw two moving white shapes for six seconds. If BBV.BIN is missing, it plays the original BrainBeat demo. Reset as before.

For custom animation: open converter.html in a browser that permits local HTML and video file access, choose a video you own or have permission to use, convert, save BBV.BIN, and replace ONLY the sample BBV.BIN file. Safari's Files preview may not run local scripts; an Android browser or local web server may be needed. No copyrighted video or music supplied. This is a generic visual converter, not an exact music-video recreation; it encodes per-frame filled rectangles at 160x96 and renders them at 800x480 on the Sharp. The beat/music must currently play on another device. The new app reads only from SD; no firmware writes. Tested compilation and hardware are separate. If the SD stream cannot keep pace, frames may be skipped.

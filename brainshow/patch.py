#!/usr/bin/env python3
from pathlib import Path
import sys, shutil
root=Path(sys.argv[1])
here=Path(__file__).resolve().parent
cfb=root/"drivers/video/cfb_console.c"
main=root/"common/main.c"
shutil.copyfile(here/"brainshow.h", cfb.parent/"brainshow.h")
s=cfb.read_text()
assert "static GraphicDevice *pGD;" in s and "cfb_do_flush_cache" in s
s += r'''

/* BrainShow: uses the existing initialized framebuffer, no new MMIO. */
#include "brainshow.h"
#include <linux/delay.h>
#include <watchdog.h>
#include <console.h>
void brainshow_run(void)
{
    struct bs_canvas c;
    unsigned long start, elapsed;
    unsigned last = ~0u;
    if (!pGD || VIDEO_DATA_FORMAT != GDF_16BIT_565RGB ||
        VIDEO_PIXEL_SIZE != 2 || VIDEO_VISIBLE_COLS != 800 ||
        VIDEO_VISIBLE_ROWS != 480 || VIDEO_LINE_LEN < 1600 ||
        VIDEO_LINE_LEN % 2 || pGD->memSize < VIDEO_LINE_LEN * 480 ||
        !VIDEO_FB_ADRS) {
        puts("BrainShow: unsupported framebuffer; reset to exit.\n");
        return;
    }
    c.pixels = (bs_pixel *)VIDEO_FB_ADRS;
    c.w = VIDEO_VISIBLE_COLS;
    c.h = VIDEO_VISIBLE_ROWS;
    c.stride = VIDEO_LINE_LEN / 2;
    start = get_timer(0);
    for (;;) {
        WATCHDOG_RESET();
        elapsed = get_timer(start);
        if (elapsed >= BS_DURATION || ctrlc())
            break;
        if ((unsigned)(elapsed / 50) != last) {
            last = elapsed / 50;
            bs_render(&c, last * 50);
            if (cfb_do_flush_cache)
                flush_cache(VIDEO_FB_ADRS, VIDEO_SIZE);
        } else {
            udelay(1000);
        }
    }
    bs_clear(&c, 0);
    if (cfb_do_flush_cache)
        flush_cache(VIDEO_FB_ADRS, VIDEO_SIZE);
    puts("BrainShow finished. Reset to return to Windows CE.\n");
}
'''
cfb.write_text(s)
s=main.read_text()
needle="\tcli_init();"
assert s.count(needle)==1
# Stop before preboot / autoboot so this demo never boots Linux or executes
# the imported environment. No saveenv, flash writes or partition edits.
s=s.replace(needle,needle+r'''

	{
		extern void brainshow_run(void);
		brainshow_run();
	}
	/* Return to serial prompt, never automatically boot another OS. */
	cli_loop();
	return;
''')
main.write_text(s)

// SPLATSTORM X - Input Handler (18 LOC)
// Pad poll, deadzone, exit detection

#include <libpad.h>

static char pad_buf[256] __attribute__((aligned(64)));
static struct padButtonStatus pad_status;

void input_init(void)
{
    padInit(0);
    padPortOpen(0, 0, pad_buf);
    padSetMainMode(0, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_LOCK);
}

int input_poll(void)
{
    padRead(0, 0, &pad_status);
    
    // Exit on START+SELECT
    if ((pad_status.btns & PAD_START) && (pad_status.btns & PAD_SELECT)) {
        return 1;
    }
    
    // TODO: Camera controls with deadzone
    // if (abs(pad_status.ljoy_h - 128) > 32) camera_yaw += ...
    
    return 0;
}
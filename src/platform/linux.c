/*
 * The Linux port. src/platform/platform.h is the contract; this file is the
 * whole of the Linux side of it.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "platform.h"

/* ---- app activation ------------------------------------------------------- */

/* A new window gets its focus from the window manager: nothing to ask for. */
void platform_activate_ui(void)
{
}

/* ---- USB DISK MODE: the host side of the cable ---------------------------- */
/*
 * udisks2 plays the host. It is what the desktop itself mounts a USB stick
 * with, and it lets the user of an active session set up a loop device and
 * mount it without root. Elsewhere (ssh, a container) it refuses, attach
 * returns false and main.c says the mount failed.
 */

/* Run `cmd` and copy the first "/dev/loopN" it prints into `dev`. */
static bool loop_name(const char *cmd, char *dev, size_t cap)
{
    char out[1024], *at;
    bool found = false;
    FILE *h = popen(cmd, "r");

    if (!h) {
        return false;
    }
    while (fgets(out, sizeof out, h)) {
        if (!found && (at = strstr(out, "/dev/loop")) != NULL) {
            at[strspn(at, "/abcdefghijklmnopqrstuvwxyz0123456789")] = 0;
            snprintf(dev, cap, "%s", at);
            found = true;
        }
    }
    pclose(h);
    return found;
}

bool platform_disk_attach(const char *image, char *dev, size_t cap)
{
    char cmd[1024];

    if (cap) {
        dev[0] = 0;
    }
    /* Idempotent: an image that already has a loop device keeps it. */
    snprintf(cmd, sizeof cmd, "losetup -n -O NAME -j '%s' 2>/dev/null", image);
    if (!loop_name(cmd, dev, cap)) {
        snprintf(cmd, sizeof cmd,
                 "udisksctl loop-setup --no-user-interaction -f '%s' "
                 "2>/dev/null", image);
        if (!loop_name(cmd, dev, cap)) {
            return false;
        }
    }
    /*
     * The partition's node shows up a moment after the loop device, so try a
     * few times. A desktop that mounts new disks by itself may win the race,
     * which findmnt sees and which is just as good.
     */
    snprintf(cmd, sizeof cmd,
             "findmnt -S %sp1 >/dev/null 2>&1 || udisksctl mount "
             "--no-user-interaction -b %sp1 >/dev/null 2>&1", dev, dev);
    for (int tries = 0; tries < 5; tries++) {
        if (system(cmd) == 0) {
            return true;
        }
        usleep(50 * 1000);
    }
    platform_disk_detach(dev);
    dev[0] = 0;
    return false;
}

bool platform_disk_detach(const char *dev)
{
    char cmd[256];

    snprintf(cmd, sizeof cmd,
             "{ ! findmnt -S %sp1 || udisksctl unmount --no-user-interaction "
             "-b %sp1; } >/dev/null 2>&1 && "
             "udisksctl loop-delete --no-user-interaction -b %s "
             ">/dev/null 2>&1", dev, dev, dev);
    return system(cmd) == 0;
}

/* ---- --midi --------------------------------------------------------------- */

bool platform_midi_start(const char *sock_path, const char *name)
{
    (void)sock_path;
    (void)name;
    fprintf(stderr, "octemu: --midi: not ported to Linux yet "
                    "(src/platform/linux.c)\n");
    return false;
}

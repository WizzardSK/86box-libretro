/*
 * 86Box libretro core, Switch 2 (libounce): SLiRP needs glib, which libounce
 * doesn't have, so the NAT network is left out. A card set to SLiRP has no
 * host side, as with the null driver.
 */
#include <stdint.h>
#include <stdio.h>
#include <86box/86box.h>
#include <86box/device.h>
#include <86box/timer.h>
#include <86box/network.h>

int slirp_card_num = 2;

static void *
noslirp_init(const netcard_t *card, const uint8_t *mac_addr, void *priv, char *netdrv_errbuf)
{
    (void) card;
    (void) mac_addr;
    (void) priv;
    if (netdrv_errbuf)
        snprintf(netdrv_errbuf, NET_DRV_ERRBUF_SIZE, "SLiRP is not in the Switch 2 core");
    return NULL;
}

static void
noslirp_close(void *priv)
{
    (void) priv;
}

const netdrv_t net_slirp_drv = {
    .notify_in = NULL,
    .init      = noslirp_init,
    .close     = noslirp_close,
    .priv      = NULL
};

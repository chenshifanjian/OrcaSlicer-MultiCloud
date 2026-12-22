// SPDX-License-Identifier: AGPL-3.0-only
#include <cstdio>
#include "FlashNetworkIntfc.h"
int main() {
    const fnet_log_settings_t log{"/home", 1, FNET_LOG_LEVEL_OFF};
    fnet::FlashNetworkIntfc sdk("/vendor/bin/libFlashNetwork.so",
        "/vendor/resources/data/FLASHNETWORK9.DAT", log);
    std::puts(sdk.isOk() ? "FLASH_INIT_OK" : "FLASH_INIT_FAILED");
    return sdk.isOk() ? 0 : 1;
}

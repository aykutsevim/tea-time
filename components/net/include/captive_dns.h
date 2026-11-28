/*
 * Minimal UDP/53 captive-portal DNS responder (Core 0, no LVGL).
 * Contract: specs/007-wifi-provisioning/contracts/net-web-api.md §2
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Start UDP/53 captive DNS responder task pinned to Core 0, answering A/ANY queries with ipv4_be (network byte order).
 * Idempotent if already running. */
esp_err_t captive_dns_start(uint32_t ipv4_be);

/* Signal task to stop and close UDP/53 socket cleanly. Idempotent if already stopped. */
void captive_dns_stop(void);

#ifdef __cplusplus
}
#endif

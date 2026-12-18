/*
 * Core (ESP32-S3) <-> Limbs (RP2350/RP2040) link definitions.
 *
 * Both firmwares include this file, so the two sides can never disagree on
 * register numbers or message layout. Rules for anything added here:
 *   - plain C, fixed-width types (uint8_t, int16_t, ...) only
 *   - no compiler-specific packing; order fields so no padding is needed
 *   - bump SPRK_LINK_VERSION whenever the layout changes
 *
 * Transport (per the port interface spec): dedicated I2C bus,
 * ESP32-S3 GPIO 15/16, 1 MHz Fast-mode Plus.
 */
#pragma once

#include <stdint.h>

#define SPRK_LINK_VERSION 1u

/* Placeholder: define the co-processor I2C address and register map here. */

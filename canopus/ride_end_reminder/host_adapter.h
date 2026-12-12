#ifndef RIDE_REMINDER_HOST_ADAPTER_H
#define RIDE_REMINDER_HOST_ADAPTER_H

#include <stdint.h>

/* Test-only hardware boundary. Production control flow stays in the module. */
uint32_t word(uint32_t address);
uint16_t halfword(uint32_t address);
char reminder_host_byte(uintptr_t address);
void *add_event(uint32_t object, void (*cb)(void *), uint32_t code, void *data);
int remove_event(uint32_t object, void (*cb)(void *));
void set_style(uint32_t object, uint32_t property, uint32_t value, uint32_t selector);
void align(uint32_t object, uint32_t mode, int32_t x, int32_t y);
void set_size(uint32_t object, int32_t width, int32_t height);
void add_flags(uint32_t object, uint32_t flags);
void clear_flags(uint32_t object, uint32_t flags);
void update_layout(uint32_t object);
uint32_t resolve_font(uint32_t native_style);
void set_button_background(uint32_t object, uint32_t rgb);

#endif

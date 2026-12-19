/* A USB gamepad read straight from its /dev/ugenB.A node, beside the
 * console's own HID driver (which holds the interface but does nothing with
 * a device it does not know).
 *
 * Today: the 8BitDo Ultimate 2C 2.4G dongle (2dc8:301c). With no controller it
 * shows up as "8BitDo IDLE" and sends nothing useful; when the controller
 * connects it enumerates again, as "8BitDo Ultimate 2C Wireless Controller"
 * sending HID report 1 (DInput, map8bitdo.c), or, with the controller in
 * XInput mode, as 2dc8:310a with an Xbox 360 interface (mapxinput.c). Which
 * interface is read is chosen in usbdesc.c. Every re-enumeration ends the
 * open device, so the caller closes it and looks again.
 */
#ifndef OCTET_USBPAD_H
#define OCTET_USBPAD_H

#include "pad.h"

#include <stdint.h>

typedef struct usbpad usbpad;

/* Looks for a supported pad not open already. NULL if there is none right
 * now. Cheap enough to call every 100 ms: a node found not to be a pad is
 * not opened again for a while unless it changes. */
usbpad *usbpad_open(void);

/* Takes what came in. Returns 1 with *st updated when a controller report
 * arrived, 0 when nothing new, -1 when the device is gone (close it). */
int usbpad_poll(usbpad *u, pad_state *st);

void usbpad_close(usbpad *u);

/* Rumble, 0..255 per motor (large: strong and slow, small: fast). Sent on the
 * next usbpad_poll; only XInput pads with an OUT endpoint for now (the
 * 8BitDo USB Wireless Adapter 2 passes it on to PlayStation controllers). */
int  usbpad_can_rumble(const usbpad *u);
void usbpad_rumble(usbpad *u, uint8_t large, uint8_t small);
const char *usbpad_name(const usbpad *u);     /* the product, as the device names itself */
const char *usbpad_port_path(const usbpad *u); /* USB ports from the root, e.g. "1,2" */
const char *usbpad_mode(const usbpad *u);     /* "DInput" or "XInput" */
int  usbpad_is_pro_hid(const usbpad *u);      /* 0f0d:00c1 Switch HID pad */
int  usbpad_is_m30_xinput(const usbpad *u);   /* 8BitDo M30 2.4G dongle in XInput */
int  usbpad_recalibrate(usbpad *u);           /* Switch Pro sticks: take the centre again; 0 if not that pad */
int  usbpad_is_atari_cx(const usbpad *u);     /* 0e6a:4011 Atari CX Wireless: fire and a stick */

/* The Hyperkin Trooper V2 can use the PS5 layout or the Atari layout
 * (config.h "atari"). */
int  usbpad_can_atari(const usbpad *u);
void usbpad_set_atari(usbpad *u, int on);

/* The 8BitDo report 1 to a DualSense state. Returns 0 if it is not one. */
int usbpad_parse_8bitdo(const unsigned char *r, int n, pad_state *st);

/* The Ultimate 2C in DInput: L4 Create, R4 PS, View touchpad. */
int usbpad_parse_8bitdo_ultimate(const unsigned char *r, int n, pad_state *st);

/* The Atari CX Wireless Controller HID report to a DualSense state. Returns 0 if it is not one. */
int usbpad_parse_atari(const unsigned char *r, int n, pad_state *st);

/* The Hyperkin Trooper V2 (2e24:386a) HID report to a DualSense state.
 * atari_mode: 0 PS5 layout, 1 Atari layout (both fires and LB Cross). */
int usbpad_parse_atari_usbc(const unsigned char *r, int n, pad_state *st, int atari_mode);

/* 8BitDo M30 2.4G dongle (0ca3:0024) HID report to a DualSense state. 0 if it is not one. */
int usbpad_parse_m30(const unsigned char *r, int n, pad_state *st);

/* An XInput (Xbox 360) input report to a DualSense state. 0 if it is not one. */
int usbpad_parse_xinput(const unsigned char *r, int n, pad_state *st);

/* The 8BitDo M30 2.4G dongle in XInput (045e:028e, "Controller"): XInput
 * report, mapped like the M30 DInput mode (Start PS, Mode Options, - touchpad). */
int usbpad_parse_xinput_m30(const unsigned char *r, int n, pad_state *st);

/* A packet of the Xbox 360 Wireless Receiver: XW_INPUT with *st updated, a
 * controller joining or leaving the receiver, or XW_NONE for anything else. */
enum { XW_NONE = 0, XW_INPUT, XW_JOINED, XW_LEFT };
int usbpad_parse_xinput_wireless(const unsigned char *r, int n, pad_state *st);

/* What octet sends one controller of the receiver, X360W_OUT bytes each:
 * which controller is there (answered 08 80 or 08 00), the light of player
 * 1..4 (until it comes a paired controller blinks all four), rumble. */
#define X360W_OUT 12
void usbpad_x360w_inquiry(unsigned char p[X360W_OUT]);
void usbpad_x360w_led(int player, unsigned char p[X360W_OUT]);
void usbpad_x360w_rumble(uint8_t large, uint8_t small, unsigned char p[X360W_OUT]);

/* Closes what is kept open between pads: the Xbox 360 receivers, whose
 * controllers come and go as pads of their own. Every pad closed first. */
void usbpad_let_go(void);

#endif

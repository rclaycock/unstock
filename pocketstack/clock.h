/* SPDX-License-Identifier: GPL-3.0-or-later
 * FS is selected at build time. Delays store one second at half rate or
 * two seconds at quarter rate. Leave room for the moving tape heads. */
#pragma once
#ifndef FS
#define FS 44100
#endif
#if FS!=44100 && FS!=48000
#error "Build at 44100 or 48000"
#endif
#define STACK_FS FS
#define CLOCK_RATIO (FS/48000.f)
#define ECHO_N (FS/2+128)
#if FS==44100
#define REVERB_N 7931
#define AT_RATE(a,b) (b)
#else
#define REVERB_N 8627
#define AT_RATE(a,b) (a)
#endif

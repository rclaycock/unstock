// SPDX-License-Identifier: GPL-3.0-or-later
// Narrow host interface for the delay port, independent of the device.
#pragma once
#define FS 44100
typedef struct { unsigned delay; float d[8]; } Controls;
int mini_delay_valid(const Controls *p);
void mini_delay(__fp16 *history, float *samples, const Controls *p, unsigned fresh);
void mini_flick63(float *history, float *samples, const float *knobs, unsigned fresh);

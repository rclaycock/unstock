// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
enum { ADDRESS_COUNT=151, RESERVED_INDEX=64 };

// Keep the original low septet in place. Only addresses 128..151 have
// a second septet, always 1, immediately before the SysEx terminator.
static inline unsigned pf_address(const uint8_t *m,unsigned n,unsigned at,unsigned legacy){
    if(!m || n<2 || legacy<2 || at>=legacy-1 || legacy>n)return 0;
    if(n!=legacy && (n!=legacy+1 || m[n-2]!=1))return 0;
    if(m[at]>127)return 0;
    unsigned address=m[at]+(n==legacy?0u:128u);
    return address<=ADDRESS_COUNT && address!=RESERVED_INDEX+1 ? address : 0;
}

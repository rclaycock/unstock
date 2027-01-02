/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
enum { NO_DRIVE, DRIVE_SLOT_01, DRIVE_SLOT_02, DRIVE_SLOT_03, DRIVE_SLOT_04, DRIVE_SLOT_05, DRIVE_SLOT_06, DRIVE_SLOT_07, DRIVE_SLOT_08, DRIVE_SLOT_09, DRIVE_SLOT_10, DRIVE_LAST=DRIVE_SLOT_10 };
static inline unsigned drive_count44(unsigned id){
    static const unsigned char count[]={0,5,7,4,5,3,3,3,3,5,2};
    return id<=DRIVE_LAST?count[id]:0;
}
enum { BOOST=1, AMP=2, DELAY=4, REVERB=8, TREM=16 };
/* Active selection IDs match r51. Refuse unsupported presets at the boundary. */
enum { STUDIO_DELAY=0, TAPE_ECHO=1, TAPE=2, PLUS=3, STACK_DELAY=4, VALVE_ECHO=5, MULTI_HEAD_DELAY };
enum { NATIVE_ROOM=0, NATIVE_SPRING=1, TANK=2, CLASSIC=3, WASH=4, STUDIO_SPRING=5, ROOM=6, PLATE=7, AMBIENT=8 };
enum { ORIGINAL, HARMONIC, SMOOTH, OPTO, FOUR_STAGE_PHASE, PHOTO_PHASE, BROWN61, HARM_LITE, TUBE_VIB, WIDE_CHORUS };
/* High Cut 0 bypasses the stage, 1..17 select 4..12 kHz in 500 Hz steps. */
enum { CUT_DEFAULT=6, CUT_MAX=17 };
typedef struct {
    /* Six former zero padding octets in the delay and verb words.
       Stored as signed offsets so an old preset gives the calibrated defaults. */
    unsigned enabled,order;
    unsigned char delay;
    signed char shape,bias,bands;
    unsigned char verb;
    signed char valve,mix,brown_level;
    /* Both processors and stored presets use little endian. Legacy voices
       0..5 have zero high bytes. Zero trim is the calibrated +4 dB. */
    unsigned char voice, highcut;
    signed char phase_trim, vibe_trim;
    float boost_db,gain_db,level_db,eq[3],hz,amount,d[8],r[7];
    unsigned drive_id;
    float pedal[7];
} Controls;
#if __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error Check PM44 preset byte order
#endif
_Static_assert(sizeof(Controls)==144 && __builtin_offsetof(Controls,highcut)==17 && __builtin_offsetof(Controls,phase_trim)==18 &&
               __builtin_offsetof(Controls,boost_db)==20,"Keep the PM44 wire and flash layout");
enum { MOD_BASE_DB=4, MOD_MAX_DB=12 };
static inline int brown_valid(const Controls *p) {
    return (p->voice!=WIDE_CHORUS || (p->bias>=-1&&p->bias<=2)) && (p->voice!=HARM_LITE || (p->bias>=-6 && p->bias<=36)) && p->shape>=-100 && p->shape<=0 && p->bias>=-50 && p->bias<=50 &&
           p->bands>=-50 && p->bands<=50 && p->valve>=-50 && p->valve<=50 &&
           p->mix>=-100 && p->mix<=0 && p->brown_level>=-12 && p->brown_level<=12;
}
static inline int mod_levels_valid(const Controls *p) {
    return (unsigned)(p->phase_trim+MOD_BASE_DB+MOD_MAX_DB)<=2*MOD_MAX_DB &&
           (unsigned)(p->vibe_trim+MOD_BASE_DB+MOD_MAX_DB)<=2*MOD_MAX_DB;
}

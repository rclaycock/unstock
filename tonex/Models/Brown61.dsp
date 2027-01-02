// SPDX-License-Identifier: GPL-3.0-or-later
// Split-band audio path. The host computes the eight-sample grid targets and
// integrates the second output over each interval for shared cathode bias.
declare name "Brown 61";
t = library("time.lib");
current = ffunction(float f6tm_current(int), "time_ops.h", "");
clamp = ffunction(float f6tm_bound(float), "time_ops.h", "");
plate(grid) = t.keep(base+(index-float(i))*(current(i+1)-base))
with {
    index=clamp((t.keep(grid)+2.0)*64.0);
    i=int(index); base=current(i);
};
process(dry,g1,g2,lo,hi,trim,mix) = t.blend(dry,trim*(audio-dc),mix),audio
with {
    src=t.rc(.29002320186,dry);
    bottom=t.keep(src-t.rc(.0036104789966,src));
    low=t.keep(t.rc(.013428507430,bottom)*.34786193188)*lo;
    high=(src-t.rc(.076923076923,src))*hi;
    zero=t.keep(plate(g1)+plate(g2));
    half=t.keep(plate(g1+.5*(low'+low))+plate(g2+.5*(high'+high)))-zero;
    now=t.keep(t.keep(plate(g1+low)+plate(g2+high))-zero);
    audio=t.keep(.25*(now'+now)+.5*half);
    dc=t.pole(.00183,audio);
};

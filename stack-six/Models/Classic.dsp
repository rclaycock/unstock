// SPDX-License-Identifier: GPL-3.0-or-later
// Sine, Brown and Black. All filters keep running through a voice morph.
declare name "Stack Tremolo";
t=library("time.lib");
c=library("classic.lib");
biq(a,b,c2,d,e,x)=stage ~ _ with {
    direct=t.keep(t.keep(a*x+b*x')+c2*x'');
    stage(p)=t.keep(direct-d*p)-e*p';
};
process(dry,modulation,amplitude,harmonic,gain,mix) = t.blend(dry,gain*wet,mix)
with {
    lo=c.lo1*dry : + ~ *(c.lo0);
    hi=c.hi1*(dry-dry') : + ~ *(c.hi0);
    raw=t.keep(lo*(1+modulation)+hi*(1-modulation));
    hp=c.hp1*(raw-raw') : + ~ *(c.hp0);
    l=c.lp1*hp : + ~ *(c.lp0);
    sh=biq(c.shelf0,c.shelf1,c.shelf2,c.shelf3,c.shelf4,l);
    b=biq(c.body0,c.body1,c.body2,c.body3,c.body4,sh);
    top=biq(c.top0,c.top1,c.top2,c.top3,c.top4,b);
    wet=t.blend(amplitude*dry,1.2*top,harmonic);
};

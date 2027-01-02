// SPDX-License-Identifier: GPL-3.0-or-later
// The original three-band voice. The middle band stays in place.
declare name "HT Original";
t=library("time.lib");
process(dry,lfo,depth,gain,mix)=t.blend(dry,gain*wet,mix) with {
    low=t.pole(.0213675,dry);
    high=t.pole(.08994,dry);
    diff=t.keep(low+high)-dry;
    wet=dry+depth*(t.keep(.56*lfo)*diff-.39*dry);
};

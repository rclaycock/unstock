// SPDX-License-Identifier: GPL-3.0-or-later
// Optical time-varying optical load, AC coupling and amplifier.
declare name "Black 63";
t = library("time.lib");
process(dry,corner,atten,norm,mix) = t.blend(dry,t.keep(filtered*atten)*norm,mix)
with { filtered=dry-t.rc(corner,dry); };

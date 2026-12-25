// trinity_defs.h - shared (client + server) definitions for the Trinity
// renderer merged into Featureful.
//
// Trinity originally reused pev->effects bits 256..16384, which Featureful
// already uses (EF_NIGHTVISION, EF_SNIPERLASER, EF_NOREFLECTION,
// EF_MODEL_BRIGHT). They are moved above Featureful's bits here; delta.lst
// transmits 21 bits of "effects" so all of them reach the client.
#pragma once
#ifndef TRINITY_DEFS_H
#define TRINITY_DEFS_H

#define FL_ELIGHT				(1<<12)	// entity light (models only)
#define FL_DLIGHT				(1<<13)	// dynamic light
#define FL_SPOTLIGHT			(1<<14)	// projected spotlight
#define FL_WATERSHADER			(1<<15)	// func_water rendered by the water shader
#define FL_MIRROR				(1<<16)	// func_mirror
#define FL_NOSHADOW				(1<<17)	// don't cast projected shadows
#define FL_NOMODEL				(1<<18)	// light entity without a visible model
#define EF_TRINITY_CONVEYOR		(1<<19)	// scrolling "scroll*" textures on func_conveyor

#define TRINITY_EFFECTS_BITS	21

#ifndef MAX_ENT_LEAFS
#define MAX_ENT_LEAFS			48
#endif

// Trinity's extra studio texture flags (old Spirit/Trinity studio.h names)
#ifndef STUDIO_NF_ALPHATEST
#define STUDIO_NF_ALPHATEST		0x0040	// same bit as STUDIO_NF_TRANSPARENT (masked)
#endif
#ifndef STUDIO_NF_NOMIPMAP
#define STUDIO_NF_NOMIPMAP		0x0800
#endif

#endif // TRINITY_DEFS_H

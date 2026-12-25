// Ported from ArrangeMode: REBIRTH cl_dll/particles/particle_header.h (Battle Grounds particle
// system, LGPL 2.1, see third_party/rebirth). Everything is in namespace rb: PrimeXT's renderer
// in the same client has classes with the same names.
#ifndef PARTICLE_HEADER_H
#define PARTICLE_HEADER_H

#include <algorithm>
#include <vector>
#ifndef vec3_t
#define vec3_t Vector // REBIRTH SDK name
#endif

namespace rb {
using std::vector;
// lets do some forward declaring so we don't get into too much trouble
class CParticle;
class CParticleSystem;
class CParticleSystemManager;
}

// now the real headers
#include "rb_bg_particle_texture.h"
#include "rb_particle_defs.h"
#include "rb_bg_system_manager.h"
#include "rb_bg_particle_systems.h"
#include "rb_bg_particle.h"

namespace rb {
// percentage of particles we want
extern cvar_t* g_ParticleCount;
// are we debugging the particle system
extern cvar_t* g_ParticleDebug;
// how many sorts we are going to have a second
extern cvar_t* g_ParticleSorts;
// this player's position (REBIRTH set it in pm_shared; set by rb_client.cpp each frame)
extern vec3_t flPlayerOrigin;
// sets up ogl for all particles
void Particle_InitOpenGL( void );
// "closes" opengl again when drawing is done so we don't screw up settings for HL
void Particle_FinishOpenGL( void );
// loads a tga to a pointer
extern particle_texture_s * LoadTGA(particle_texture_s *pTexture, char* filename);
// this is the pointer that all particle systems add themselves to.
extern CParticleSystemManager *pParticleManager;
}

#endif

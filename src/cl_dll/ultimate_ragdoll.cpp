/*
ultimate_ragdoll.cpp - client ragdolls for Project: Ultimate (Bullet physics)

The moment a monster dies (Half-Life 2 style, no death animation; rag_deathanim 1
on the server brings the animation back) the server sends "Ragdoll" (start)
with the body's speed and the killing hit; the body is turned into a ragdoll:

  * one rigid body for every bone that has a real part of the mesh (fingers,
    clavicles and helper bones ride on their parent), shaped from the mesh
    itself (capsules for limbs, boxes for the torso and head) so any model
    works - Delta Particles NPCs, Half-Life's own, aliens - with no extra
    files;
  * cone-twist joints between them, limited around the death pose;
  * collision with the level (world mesh), with doors/lifts/trains (they
    move as kinematic bodies) and with other ragdolls;
  * hits on the corpse push the limb that was hit, explosions throw them,
    water slows them, and they float up to the surface and lie in it.

The renderer reads the bone matrices from here (StudioSetupBones), so gore
keeps working: a headless body stays headless, gibbing removes it. Where
the body comes to rest is sent back ("rag_pos") so the corpse can still be
shot and gibbed where you see it.

Idea and flow (death animation, then physics) after HL1RagdollMod
(GoldsrcPhysics); this is a new native implementation on Bullet 3.
*/

#include "btBulletDynamicsCommon.h"

#include "hud.h"
#include "cl_util.h"
#include "const.h"
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"
#include "parsemsg.h"
#include "pm_defs.h"
#include "ultimate_blood.h"
#include "event_api.h"

#include <vector>
#include <algorithm>
#include <math.h>
#include <string.h>
#include <ctype.h>

extern engine_studio_api_t IEngineStudio;

#ifndef SURF_DRAWTURB
#define SURF_DRAWTURB 0x10
#endif

#define RAG_SLOTS	256	// (64: after 64 deaths the oldest body was dropped and stood up again)
#define RAG_MAXPARTS	20
#define COL_WORLD	1
#define COL_RAG		2

enum { RAG_START = 1, RAG_KILL = 2, RAG_HIT = 3, RAG_BLAST = 4, RAG_BLASTONE = 5, RAG_KICK = 6, RAG_CARRY = 7 };

static cvar_t *rag_enable, *rag_max, *rag_debug, *rag_hitforce, *rag_blastforce, *rag_joint, *rag_shove, *rag_shove_min;

struct RagPart
{
	btRigidBody *body;
	btCollisionShape *shape;
	btDefaultMotionState *motion;
	float mass;
	char name[32];
};

struct Ragdoll
{
	bool used, pending, active, frozen;
	int index;
	model_t *model;
	int numbones;
	int part[MAXSTUDIOBONES];		// part that drives each bone
	btTransform offs[MAXSTUDIOBONES];	// bone = part * offs
	float frozenBones[MAXSTUDIOBONES][3][4];
	RagPart parts[RAG_MAXPARTS];
	int numparts;
	std::vector<btTypedConstraint *> joints;
	double startTime, nextSync, pendingSince;
	btVector3 syncPos, startPos;
	int serial;
	// pushes waiting for the body to be built (Half-Life 2 style death:
	// the body keeps its speed and gets the killing hit and blasts)
	bool kickVel, kickHit;
	btVector3 vel, hitPos, hitDir;
	float hitDmg;
	int numBlasts;
	int blood;		// 4 red / 8 alien: a blood pool when it comes to rest (ultimate_blood.cpp)
	bool pooled;
	btVector3 blastPos[4];
	float blastRadius[4], blastDmg[4];
	double localHit;	// the player's own shot hit it here (client ray): the server's echo of it is skipped
	double lastSync;
	bool carried;		// held by the player (USE, ultimate_carry.cpp): pulled to a point in front of the view
	float carryDist;
};
extern Vector v_origin, v_angles;

static Ragdoll g_rag[RAG_SLOTS];
static int g_ragSerial;

// physics world
static btDefaultCollisionConfiguration *g_cfg;
static btCollisionDispatcher *g_disp;
static btDbvtBroadphase *g_bp;
static btSequentialImpulseConstraintSolver *g_solver;
static btDiscreteDynamicsWorld *g_world;

// level geometry
static model_t *g_worldModel;
static btTriangleMesh *g_worldMesh;
static btBvhTriangleMeshShape *g_worldShape;
static btRigidBody *g_worldBody;

struct BrushShape { model_t *model; btTriangleMesh *mesh; btBvhTriangleMeshShape *shape; };
static std::vector<BrushShape> g_brushShapes;
#define RAG_MAXBRUSH 4096
static btRigidBody *g_brushBody[RAG_MAXBRUSH];
static model_t *g_brushModel[RAG_MAXBRUSH];

static double g_lastTime;

//=========================================================
struct RagFilter : public btOverlapFilterCallback
{
	bool needBroadphaseCollision( btBroadphaseProxy *a, btBroadphaseProxy *b ) const override
	{
		if( !( a->m_collisionFilterGroup & b->m_collisionFilterMask ) || !( b->m_collisionFilterGroup & a->m_collisionFilterMask ) )
			return false;
		if( ( a->m_collisionFilterGroup & COL_RAG ) && ( b->m_collisionFilterGroup & COL_RAG ) )
		{
			// parts of one body don't collide with each other (joints handle that)
			const btCollisionObject *oa = (const btCollisionObject *)a->m_clientObject;
			const btCollisionObject *ob = (const btCollisionObject *)b->m_clientObject;
			return oa->getUserIndex() != ob->getUserIndex();
		}
		return true;
	}
};
static RagFilter g_filter;

static float Gravity()
{
	float g = gEngfuncs.pfnGetCvarFloat( "sv_gravity" );
	return g > 0 ? g : 800.0f;
}

static void World_Create()
{
	if( g_world )
		return;
	g_cfg = new btDefaultCollisionConfiguration();
	g_disp = new btCollisionDispatcher( g_cfg );
	g_bp = new btDbvtBroadphase();
	g_solver = new btSequentialImpulseConstraintSolver();
	g_world = new btDiscreteDynamicsWorld( g_disp, g_bp, g_solver, g_cfg );
	g_world->getPairCache()->setOverlapFilterCallback( &g_filter );
	g_world->getSolverInfo().m_numIterations = 30;
	g_world->getSolverInfo().m_splitImpulse = 1;
	g_world->setGravity( btVector3( 0, 0, -Gravity() ) );
}

//=========================================================
// Level geometry
//=========================================================
static int AddModelSurfaces( btTriangleMesh *mesh, model_t *mod )
{
	int tris = 0;
	if( !mod || !mod->surfaces || !mod->surfedges || !mod->edges || !mod->vertexes )
		return 0;
	for( int i = 0; i < mod->nummodelsurfaces; i++ )
	{
		msurface_t *s = &mod->surfaces[mod->firstmodelsurface + i];
		if( s->flags & SURF_DRAWTURB )	// water surfaces aren't solid
			continue;
		if( s->numedges < 3 || s->numedges > 64 )
			continue;
		btVector3 v[64];
		for( int e = 0; e < s->numedges; e++ )
		{
			int se = mod->surfedges[s->firstedge + e];
			float *p;
			if( se >= 0 )
				p = mod->vertexes[mod->edges[se].v[0]].position;
			else
				p = mod->vertexes[mod->edges[-se].v[1]].position;
			v[e] = btVector3( p[0], p[1], p[2] );
		}
		for( int e = 1; e < s->numedges - 1; e++ )
		{
			mesh->addTriangle( v[0], v[e], v[e + 1], false );
			tris++;
		}
	}
	return tris;
}

static void Level_Free()
{
	for( int i = 0; i < RAG_MAXBRUSH; i++ )
	{
		if( g_brushBody[i] )
		{
			g_world->removeRigidBody( g_brushBody[i] );
			delete g_brushBody[i]->getMotionState();
			delete g_brushBody[i];
			g_brushBody[i] = NULL;
		}
		g_brushModel[i] = NULL;
	}
	for( size_t i = 0; i < g_brushShapes.size(); i++ )
	{
		delete g_brushShapes[i].shape;
		delete g_brushShapes[i].mesh;
	}
	g_brushShapes.clear();
	if( g_worldBody )
	{
		g_world->removeRigidBody( g_worldBody );
		delete g_worldBody;
		g_worldBody = NULL;
	}
	delete g_worldShape; g_worldShape = NULL;
	delete g_worldMesh; g_worldMesh = NULL;
	g_worldModel = NULL;
}

static bool Level_Ensure()
{
	World_Create();
	cl_entity_t *w = gEngfuncs.GetEntityByIndex( 0 );
	model_t *mod = w ? w->model : NULL;
	if( !mod )
		return false;
	if( mod == g_worldModel && g_worldBody )
		return true;
	Level_Free();
	g_worldModel = mod;
	g_worldMesh = new btTriangleMesh( true, false );
	int tris = AddModelSurfaces( g_worldMesh, mod );
	if( tris <= 0 )
	{
		delete g_worldMesh; g_worldMesh = NULL;
		return false;
	}
	g_worldShape = new btBvhTriangleMeshShape( g_worldMesh, true, true );
	btRigidBody::btRigidBodyConstructionInfo ci( 0, NULL, g_worldShape );
	ci.m_friction = 0.9f;
	ci.m_restitution = 0.0f;
	g_worldBody = new btRigidBody( ci );
	g_world->addRigidBody( g_worldBody, COL_WORLD, COL_RAG );
	if( rag_debug && rag_debug->value )
		gEngfuncs.Con_Printf( "ragdoll: level collision %d triangles\n", tris );
	return true;
}

static btBvhTriangleMeshShape *BrushShapeFor( model_t *mod )
{
	for( size_t i = 0; i < g_brushShapes.size(); i++ )
		if( g_brushShapes[i].model == mod )
			return g_brushShapes[i].shape;
	BrushShape bs;
	bs.model = mod;
	bs.mesh = new btTriangleMesh( true, false );
	bs.shape = NULL;
	if( AddModelSurfaces( bs.mesh, mod ) > 0 )
		bs.shape = new btBvhTriangleMeshShape( bs.mesh, true, true );
	g_brushShapes.push_back( bs );
	return bs.shape;
}

static btTransform EntTransform( cl_entity_t *ent )
{
	btMatrix3x3 m;
	m.setEulerZYX( ent->angles[2] * SIMD_RADS_PER_DEG, ent->angles[0] * SIMD_RADS_PER_DEG, ent->angles[1] * SIMD_RADS_PER_DEG );
	return btTransform( m, btVector3( ent->origin[0], ent->origin[1], ent->origin[2] ) );
}

// doors, lifts, trains, func_walls: kinematic bodies that follow the entity
static void Brushes_Update()
{
	cl_entity_t *pl = gEngfuncs.GetLocalPlayer();
	const int cur = pl ? pl->curstate.messagenum : 0;
	const int maxEnt = RAG_MAXBRUSH;
	for( int i = 1; i < maxEnt; i++ )
	{
		cl_entity_t *ent = gEngfuncs.GetEntityByIndex( i );
		bool want = ent && ent->model && ent->model->type == mod_brush && ent->model != g_worldModel
			&& ent->curstate.solid == SOLID_BSP && ent->curstate.messagenum == cur
			&& !( ent->curstate.skin < 0 && ent->curstate.skin != CONTENTS_SOLID )	// water, ladders
			&& ent->model->name[0] == '*';
		if( !want )
		{
			if( g_brushBody[i] && ( !ent || ent->model != g_brushModel[i] || ent->curstate.solid != SOLID_BSP ) )
			{
				g_world->removeRigidBody( g_brushBody[i] );
				delete g_brushBody[i]->getMotionState();
				delete g_brushBody[i];
				g_brushBody[i] = NULL;
				g_brushModel[i] = NULL;
			}
			continue;
		}
		if( !g_brushBody[i] )
		{
			btBvhTriangleMeshShape *shape = BrushShapeFor( ent->model );
			if( !shape )
				continue;
			btRigidBody::btRigidBodyConstructionInfo ci( 0, new btDefaultMotionState( EntTransform( ent ) ), shape );
			ci.m_friction = 0.9f;
			btRigidBody *b = new btRigidBody( ci );
			b->setCollisionFlags( b->getCollisionFlags() | btCollisionObject::CF_KINEMATIC_OBJECT );
			g_world->addRigidBody( b, COL_WORLD, COL_RAG );
			g_brushBody[i] = b;
			g_brushModel[i] = ent->model;
		}
		else
		{
			// a door/lift that moves wakes what lies on it; a still one lets it sleep
			btTransform cur, want = EntTransform( ent );
			g_brushBody[i]->getMotionState()->getWorldTransform( cur );
			if( ( cur.getOrigin() - want.getOrigin() ).length2() > 0.0001f || cur.getRotation().angleShortestPath( want.getRotation() ) > 0.0001f )
			{
				g_brushBody[i]->getMotionState()->setWorldTransform( want );
				g_brushBody[i]->activate( true );
			}
		}
	}
}

//=========================================================
// Ragdolls
//=========================================================
static Ragdoll *Rag_Find( int index )
{
	for( int i = 0; i < RAG_SLOTS; i++ )
		if( g_rag[i].used && g_rag[i].index == index )
			return &g_rag[i];
	return NULL;
}

static void Rag_RemoveBodies( Ragdoll &r )
{
	for( size_t j = 0; j < r.joints.size(); j++ )
	{
		g_world->removeConstraint( r.joints[j] );
		delete r.joints[j];
	}
	r.joints.clear();
	for( int i = 0; i < r.numparts; i++ )
	{
		if( r.parts[i].body )
		{
			g_world->removeRigidBody( r.parts[i].body );
			delete r.parts[i].body;
		}
		delete r.parts[i].motion;
		delete r.parts[i].shape;
		memset( &r.parts[i], 0, sizeof( r.parts[i] ) );
	}
	r.numparts = 0;
	r.active = false;
}

static void Rag_Free( Ragdoll &r )
{
	if( g_world )
		Rag_RemoveBodies( r );
	r.used = r.pending = r.active = r.frozen = r.carried = false;
	r.index = 0;
}

static void ToBt( const float m[3][4], btTransform &t )
{
	t.setBasis( btMatrix3x3( m[0][0], m[0][1], m[0][2], m[1][0], m[1][1], m[1][2], m[2][0], m[2][1], m[2][2] ) );
	t.setOrigin( btVector3( m[0][3], m[1][3], m[2][3] ) );
}

static void FromBt( const btTransform &t, float m[3][4] )
{
	const btMatrix3x3 &b = t.getBasis();
	for( int r = 0; r < 3; r++ )
	{
		m[r][0] = b[r][0]; m[r][1] = b[r][1]; m[r][2] = b[r][2];
		m[r][3] = t.getOrigin()[r];
	}
}

static float Percentile( std::vector<float> &v, float p )
{
	if( v.empty() )
		return 0;
	size_t k = (size_t)( p * ( v.size() - 1 ) );
	std::nth_element( v.begin(), v.begin() + k, v.end() );
	return v[k];
}

static bool Rag_Build( Ragdoll &r, cl_entity_t *ent, studiohdr_t *hdr, float ( *bt )[MAXSTUDIOBONES][3][4] )
{
	const int nb = hdr->numbones;
	if( nb < 2 || nb > MAXSTUDIOBONES )
		return false;
	mstudiobone_t *bones = (mstudiobone_t *)( (byte *)hdr + hdr->boneindex );

	static btTransform M[MAXSTUDIOBONES];
	for( int i = 0; i < nb; i++ )
	{
		ToBt( ( *bt )[i], M[i] );
		if( !M[i].getOrigin().fuzzyZero() && !( M[i].getOrigin().length2() < 1e12 ) )
			return false;
	}

	// mesh vertices of the current body (a headless body has no head verts)
	std::vector<std::vector<btVector3> > pts( nb );
	for( int i = 0; i < hdr->numbodyparts; i++ )
	{
		mstudiobodyparts_t *bp = (mstudiobodyparts_t *)( (byte *)hdr + hdr->bodypartindex ) + i;
		if( bp->nummodels <= 0 )
			continue;
		int idx = ( ent->curstate.body / ( bp->base ? bp->base : 1 ) ) % bp->nummodels;
		mstudiomodel_t *sm = (mstudiomodel_t *)( (byte *)hdr + bp->modelindex ) + idx;
		if( sm->numverts <= 0 )
			continue;
		byte *vb = (byte *)hdr + sm->vertinfoindex;
		float ( *vv )[3] = ( float ( * )[3] )( (byte *)hdr + sm->vertindex );
		for( int v = 0; v < sm->numverts; v++ )
		{
			int b = vb[v];
			if( b < nb )
				pts[b].push_back( M[b] * btVector3( vv[v][0], vv[v][1], vv[v][2] ) );
		}
	}

	// which bones get a body
	bool isBody[MAXSTUDIOBONES];
	int count[MAXSTUDIOBONES];
	int nbodies = 0;
	for( int i = 0; i < nb; i++ )
	{
		count[i] = (int)pts[i].size();
		isBody[i] = false;
	}
	// a 3ds Max biped (humans, zombies, vortigaunts, grunts...): the classic
	// ragdoll - pelvis, chest, head, upper/lower arms, hands, thighs, calves, feet.
	// Old and new biped bone names both work (L Leg / L Thigh, L Arm1 / L UpperArm...)
	static const char *s_szHumanoid[][5] = {
		{ "Bip01 Pelvis", NULL },
		{ "Bip01 Spine2", "Bip01 Spine1", "Bip01 Spine3", "Bip01 Spine", NULL },
		{ "Bip01 Head", NULL },
		{ "Bip01 L Thigh", "Bip01 L Leg", NULL }, { "Bip01 L Calf", "Bip01 L Leg1", NULL }, { "Bip01 L Foot", NULL },
		{ "Bip01 R Thigh", "Bip01 R Leg", NULL }, { "Bip01 R Calf", "Bip01 R Leg1", NULL }, { "Bip01 R Foot", NULL },
		{ "Bip01 L UpperArm", "Bip01 L Arm1", NULL }, { "Bip01 L Forearm", "Bip01 L Arm2", NULL }, { "Bip01 L Hand", NULL },
		{ "Bip01 R UpperArm", "Bip01 R Arm1", NULL }, { "Bip01 R Forearm", "Bip01 R Arm2", NULL }, { "Bip01 R Hand", NULL },
	};
	// "Bip01 L Leg", "Bip02 L Leg" (Delta Particles), "Bip01 L Thigh"...: compare what follows "BipNN "
	struct Local { static const char *Strip( const char *n ) {
		if( !strnicmp( n, "Bip", 3 ) ) { const char *sp = strchr( n, ' ' ); if( sp ) return sp + 1; }
		return n; } };
	for( size_t g = 0; g < sizeof( s_szHumanoid ) / sizeof( s_szHumanoid[0] ); g++ )
	{
		bool found = false;
		for( int n = 0; s_szHumanoid[g][n] && !found; n++ )
			for( int i = 0; i < nb && !found; i++ )
				if( !stricmp( Local::Strip( bones[i].name ), Local::Strip( s_szHumanoid[g][n] ) ) )
				{
					isBody[i] = true;
					found = true;
					nbodies++;
				}
	}
	if( nbodies < 6 )
	{
		// anything else: bones that carry some of the mesh and have some length
		nbodies = 0;
		for( int i = 0; i < nb; i++ )
		{
			float seg = 0;
			for( int j = i + 1; j < nb; j++ )
				if( bones[j].parent == i )
					seg = btMax( seg, ( M[j].getOrigin() - M[i].getOrigin() ).length() );
			isBody[i] = count[i] >= 4 && ( seg >= 3.0f || count[i] >= 10 );
			if( isBody[i] ) nbodies++;
		}
	}
	while( nbodies > RAG_MAXPARTS )
	{
		// merge the smallest body (that has a body above it) into its parent
		int best = -1;
		for( int i = 0; i < nb; i++ )
		{
			if( !isBody[i] ) continue;
			bool hasParent = false;
			for( int p = bones[i].parent; p >= 0; p = bones[p].parent )
				if( isBody[p] ) { hasParent = true; break; }
			if( hasParent && ( best < 0 || count[i] < count[best] ) )
				best = i;
		}
		if( best < 0 ) break;
		isBody[best] = false;
		int p = bones[best].parent;
		while( p >= 0 && !isBody[p] ) p = bones[p].parent;
		if( p >= 0 ) count[p] += count[best];
		nbodies--;
	}
	if( nbodies < 3 )
		return false;

	// driver body of every bone: itself, else the nearest body above it,
	// else (root helpers above the pelvis) the first body below it
	int drv[MAXSTUDIOBONES];
	for( int i = 0; i < nb; i++ )	// bones are stored parent-first
	{
		if( isBody[i] ) drv[i] = i;
		else drv[i] = bones[i].parent >= 0 ? drv[bones[i].parent] : -1;
	}
	for( int i = 0; i < nb; i++ )
	{
		if( drv[i] >= 0 ) continue;
		for( int j = i + 1; j < nb && drv[i] < 0; j++ )
		{
			if( !isBody[j] ) continue;
			for( int p = bones[j].parent; p >= 0; p = bones[p].parent )
				if( p == i ) { drv[i] = j; break; }
		}
		if( drv[i] < 0 )
			for( int j = 0; j < nb; j++ ) if( isBody[j] ) { drv[i] = j; break; }
	}

	// build the parts
	int partOfBone[MAXSTUDIOBONES];
	btTransform partT[RAG_MAXPARTS];
	r.numparts = 0;
	const float density = 0.02f;
	for( int b = 0; b < nb; b++ )
	{
		partOfBone[b] = -1;
		if( !isBody[b] ) continue;
		std::vector<btVector3> P;
		for( int i = 0; i < nb; i++ )
			if( drv[i] == b && isBody[i] == ( i == b ) )
				P.insert( P.end(), pts[i].begin(), pts[i].end() );
		if( P.size() < 4 ) { isBody[b] = false; continue; }

		// a limb (exactly one body hangs below it): capsule from this joint to the next
		int limbChild = -1, nchild = 0;
		for( int j = b + 1; j < nb; j++ )
		{
			if( !isBody[j] ) continue;
			int p = bones[j].parent;
			while( p >= 0 && !isBody[p] ) p = bones[p].parent;
			if( p == b ) { limbChild = j; nchild++; }
		}
		btVector3 segA = M[b].getOrigin();
		btVector3 segB = limbChild >= 0 ? M[limbChild].getOrigin() : segA;
		const float segLen = ( segB - segA ).length();
		if( nchild == 1 && segLen >= 4.0f )
		{
			btVector3 dir = ( segB - segA ) / segLen;
			std::vector<float> dist( P.size() );
			for( size_t k = 0; k < P.size(); k++ )
			{
				btVector3 d = P[k] - segA;
				float t = btClamped( d.dot( dir ), 0.0f, segLen );
				dist[k] = ( d - dir * t ).length();
			}
			float rad = btClamped( Percentile( dist, 0.5f ) * 0.9f, 1.2f, btMin( 7.0f, segLen * 0.4f ) );
			float len = btMax( 0.5f, segLen - rad );
			btVector3 up = fabs( dir.z() ) < 0.9f ? btVector3( 0, 0, 1 ) : btVector3( 1, 0, 0 );
			btVector3 y = up.cross( dir ).normalized(), z = dir.cross( y );
			btTransform T( btMatrix3x3( dir.x(), y.x(), z.x(), dir.y(), y.y(), z.y(), dir.z(), y.z(), z.z() ), ( segA + segB ) * 0.5f );
			RagPart &rp = r.parts[r.numparts];
			rp.shape = new btCapsuleShapeX( rad, len );
			float volume = SIMD_PI * rad * rad * ( len + 4.0f / 3.0f * rad );
			rp.mass = btMax( 0.5f, volume * density );
			btVector3 inertia;
			rp.shape->calculateLocalInertia( rp.mass, inertia );
			rp.motion = new btDefaultMotionState( T );
			btRigidBody::btRigidBodyConstructionInfo ci( rp.mass, rp.motion, rp.shape, inertia );
			ci.m_friction = 0.9f;
			ci.m_rollingFriction = 0.05f;
			ci.m_restitution = 0.0f;
			ci.m_linearDamping = 0.05f;
			ci.m_angularDamping = 0.5f;
			ci.m_linearSleepingThreshold = 6.0f;
			ci.m_angularSleepingThreshold = 1.2f;
			rp.body = new btRigidBody( ci );
			rp.body->setUserIndex( r.serial );
			rp.body->setCcdMotionThreshold( rad );
			rp.body->setCcdSweptSphereRadius( rad * 0.8f );
			strncpy( rp.name, bones[b].name, 31 ); rp.name[31] = 0;
			if( rag_debug && rag_debug->value > 1 )
				gEngfuncs.Con_Printf( "  part %s: limb r %.1f len %.1f mass %.1f\n", rp.name, rad, segLen, rp.mass );
			partT[r.numparts] = T;
			partOfBone[b] = r.numparts;
			r.numparts++;
			continue;
		}

		// principal axes of the part's vertices
		btVector3 c( 0, 0, 0 );
		for( size_t k = 0; k < P.size(); k++ ) c += P[k];
		c /= (btScalar)P.size();
		btMatrix3x3 cov;
		cov.setValue( 0, 0, 0, 0, 0, 0, 0, 0, 0 );
		for( size_t k = 0; k < P.size(); k++ )
		{
			btVector3 d = P[k] - c;
			for( int x = 0; x < 3; x++ ) for( int y = 0; y < 3; y++ ) cov[x][y] += d[x] * d[y];
		}
		btMatrix3x3 rot;
		rot.setIdentity();
		cov.diagonalize( rot, 0.0001f, 32 );
		btVector3 ax[3] = { rot.getColumn( 0 ), rot.getColumn( 1 ), rot.getColumn( 2 ) };
		float ev[3] = { cov[0][0], cov[1][1], cov[2][2] };
		for( int x = 0; x < 3; x++ ) for( int y = x + 1; y < 3; y++ )
			if( ev[y] > ev[x] ) { float t = ev[x]; ev[x] = ev[y]; ev[y] = t; btVector3 tv = ax[x]; ax[x] = ax[y]; ax[y] = tv; }
		ax[0].normalize(); ax[1] = ( ax[1] - ax[0] * ax[0].dot( ax[1] ) ).normalized(); ax[2] = ax[0].cross( ax[1] );

		// extents (5..95 percentile so stray vertices don't count)
		float lo[3], hi[3];
		for( int x = 0; x < 3; x++ )
		{
			std::vector<float> proj( P.size() );
			for( size_t k = 0; k < P.size(); k++ ) proj[k] = ( P[k] - c ).dot( ax[x] );
			lo[x] = Percentile( proj, 0.05f );
			hi[x] = Percentile( proj, 0.95f );
		}
		btVector3 center = c;
		float ext[3];
		for( int x = 0; x < 3; x++ )
		{
			center += ax[x] * ( ( lo[x] + hi[x] ) * 0.5f );
			ext[x] = btMax( 2.0f, ( hi[x] - lo[x] ) );
		}
		btMatrix3x3 basis( ax[0].x(), ax[1].x(), ax[2].x(),
				   ax[0].y(), ax[1].y(), ax[2].y(),
				   ax[0].z(), ax[1].z(), ax[2].z() );
		btTransform T( basis, center );

		RagPart &rp = r.parts[r.numparts];
		float volume;
		const float thick = btMax( ext[1], ext[2] );
		if( ext[0] > 2.0f * thick )
		{
			// limb: capsule along the long axis
			float rad = btMax( 1.0f, ( ext[1] + ext[2] ) * 0.25f * 0.85f );
			float len = btMax( 0.5f, ext[0] * 0.95f - 2 * rad );
			rp.shape = new btCapsuleShapeX( rad, len );
			volume = SIMD_PI * rad * rad * ( len + 4.0f / 3.0f * rad );
		}
		else
		{
			btVector3 he( ext[0] * 0.45f, ext[1] * 0.45f, ext[2] * 0.42f );
			he.setMax( btVector3( 1, 1, 1 ) );
			rp.shape = new btBoxShape( he );
			volume = 8 * he.x() * he.y() * he.z();
		}
		rp.mass = btMax( 0.5f, volume * density );
		btVector3 inertia;
		rp.shape->calculateLocalInertia( rp.mass, inertia );
		rp.motion = new btDefaultMotionState( T );
		btRigidBody::btRigidBodyConstructionInfo ci( rp.mass, rp.motion, rp.shape, inertia );
		ci.m_friction = 0.7f;	// 0.9 stopped a shoved body almost at once
		ci.m_rollingFriction = 0.05f;
		ci.m_restitution = 0.0f;
		ci.m_linearDamping = 0.05f;
		ci.m_angularDamping = 0.5f;
		ci.m_linearSleepingThreshold = 6.0f;
		ci.m_angularSleepingThreshold = 1.2f;
		rp.body = new btRigidBody( ci );
		rp.body->setUserIndex( r.serial );
		float minr = btMax( 1.0f, btMin( ext[1], ext[2] ) * 0.4f );
		rp.body->setCcdMotionThreshold( minr );
		rp.body->setCcdSweptSphereRadius( minr * 0.8f );
		strncpy( rp.name, bones[b].name, 31 ); rp.name[31] = 0;
		if( rag_debug && rag_debug->value > 1 )
			gEngfuncs.Con_Printf( "  part %s: %s mass %.1f ext %.1f %.1f %.1f\n", rp.name, ext[0] > 2.0f * thick ? "capsule" : "box", rp.mass, ext[0], ext[1], ext[2] );
		partT[r.numparts] = T;
		partOfBone[b] = r.numparts;
		r.numparts++;
	}
	if( r.numparts < 3 )
	{
		for( int i = 0; i < r.numparts; i++ ) { delete r.parts[i].body; delete r.parts[i].motion; delete r.parts[i].shape; }
		r.numparts = 0;
		return false;
	}

	// bones follow their part rigidly
	for( int i = 0; i < nb; i++ )
	{
		int d = drv[i];
		while( d >= 0 && partOfBone[d] < 0 ) d = bones[d].parent;
		if( d < 0 ) for( int j = 0; j < nb; j++ ) if( partOfBone[j] >= 0 ) { d = j; break; }
		r.part[i] = partOfBone[d];
		r.offs[i] = partT[r.part[i]].inverse() * M[i];
	}
	r.numbones = nb;

	// joints at the bone where a part hangs off its parent part
	const float swing = rag_joint ? rag_joint->value : 0.8f;
	for( int b = 0; b < nb; b++ )
	{
		if( partOfBone[b] < 0 ) continue;
		int p = bones[b].parent;
		while( p >= 0 && partOfBone[p] < 0 ) p = bones[p].parent;
		if( p < 0 ) continue;
		int A = partOfBone[p], B = partOfBone[b];
		if( A == B ) continue;
		btVector3 pivot = M[b].getOrigin();
		btVector3 dir = partT[B].getOrigin() - pivot;
		if( dir.length2() < 0.01f ) dir = pivot - partT[A].getOrigin();
		if( dir.length2() < 0.01f ) dir = btVector3( 0, 0, 1 );
		dir.normalize();
		btVector3 up = fabs( dir.z() ) < 0.9f ? btVector3( 0, 0, 1 ) : btVector3( 1, 0, 0 );
		btVector3 y = up.cross( dir ).normalized(), z = dir.cross( y );
		btTransform J( btMatrix3x3( dir.x(), y.x(), z.x(), dir.y(), y.y(), z.y(), dir.z(), y.z(), z.z() ), pivot );
		btTransform fa = partT[A].inverse() * J;
		btTransform fb = partT[B].inverse() * J;
		btConeTwistConstraint *c = new btConeTwistConstraint( *r.parts[A].body, *r.parts[B].body, fa, fb );
		// Half-Life 2 style limits by the kind of joint: spine and neck stiff,
		// shoulders and hips loose, elbows and knees bend but hardly twist
		float sw = swing, tw = swing * 0.5f;
		{
			char n[32]; strncpy( n, bones[b].name, 31 ); n[31] = 0;
			for( char *q = n; *q; q++ ) *q = tolower( *q );
			const float k = swing / 0.8f;
			if( strstr( n, "spine" ) || strstr( n, "pelvis" ) )	{ sw = 0.35f; tw = 0.25f; }
			else if( strstr( n, "neck" ) )				{ sw = 0.45f; tw = 0.35f; }
			else if( strstr( n, "head" ) )				{ sw = 0.55f; tw = 0.45f; }
			else if( strstr( n, "upperarm" ) || strstr( n, "clavicle" ) )	{ sw = 1.25f; tw = 0.6f; }
			else if( strstr( n, "forearm" ) )			{ sw = 1.15f; tw = 0.15f; }
			else if( strstr( n, "hand" ) )				{ sw = 0.7f; tw = 0.3f; }
			else if( strstr( n, "thigh" ) )				{ sw = 0.95f; tw = 0.3f; }
			else if( strstr( n, "calf" ) )				{ sw = 1.1f; tw = 0.1f; }
			else if( strstr( n, "foot" ) )				{ sw = 0.5f; tw = 0.2f; }
			sw *= k; tw *= k;
		}
		c->setLimit( sw, sw, tw, 0.8f, 0.3f, 1.0f );
		c->setDamping( 0.35f );
		r.joints.push_back( c );
	}

	for( int i = 0; i < r.numparts; i++ )
		g_world->addRigidBody( r.parts[i].body, COL_RAG, COL_WORLD | COL_RAG );
	for( size_t j = 0; j < r.joints.size(); j++ )
		g_world->addConstraint( r.joints[j], true );

	r.startPos = r.syncPos = partT[0].getOrigin();
	r.lastSync = 0;		// the first report goes out at once
	if( rag_debug && rag_debug->value )
		gEngfuncs.Con_Printf( "ragdoll: entity %d (%s) %d bones -> %d parts, %d joints\n", ent->index, ent->model->name, nb, r.numparts, (int)r.joints.size() );
	return true;
}

static void Rag_Freeze( Ragdoll &r )
{
	if( !r.active ) return;
	for( int i = 0; i < r.numbones; i++ )
	{
		btTransform t;
		r.parts[r.part[i]].motion->getWorldTransform( t );
		FromBt( t * r.offs[i], r.frozenBones[i] );
	}
	Rag_RemoveBodies( r );
	r.frozen = true;
}

static void Rag_ApplyKicks( Ragdoll &r );

// called at the end of StudioSetupBones: replace the animation with the physics
bool Rag_SetupBones( cl_entity_t *ent, model_t *model, studiohdr_t *hdr, float ( *bt )[MAXSTUDIOBONES][3][4] )
{
	if( !ent || ent->index <= 0 || !hdr || !bt )
		return false;
	Ragdoll *r = Rag_Find( ent->index );
	if( !r )
		return false;
	if( ent != gEngfuncs.GetEntityByIndex( ent->index ) || model != ent->model )
		return false;
	if( ( ent->curstate.effects & EF_NODRAW ) || ( r->model && r->model != ent->model ) )
	{
		Rag_Free( *r );
		return false;
	}
	if( r->pending )
	{
		r->pending = false;
		if( !rag_enable || rag_enable->value <= 0 || !Level_Ensure() || !Rag_Build( *r, ent, hdr, bt ) )
		{
			Rag_Free( *r );
			return false;
		}
		r->model = ent->model;
		r->active = true;
		r->startTime = gEngfuncs.GetClientTime();
		r->nextSync = r->startTime + 0.4;
		Rag_ApplyKicks( *r );
	}
	if( r->numbones != hdr->numbones )
		return false;
	if( r->frozen )
	{
		memcpy( *bt, r->frozenBones, sizeof( float ) * 12 * r->numbones );
		return true;
	}
	if( !r->active )
		return false;
	for( int i = 0; i < r->numbones; i++ )
	{
		btTransform t;
		r->parts[r->part[i]].motion->getWorldTransform( t );
		FromBt( t * r->offs[i], ( *bt )[i] );
	}
	return true;
}

static void Rag_Wake( Ragdoll &r )
{
	for( int i = 0; i < r.numparts; i++ )
		r.parts[i].body->activate( true );
}

static void Rag_Hit( Ragdoll &r, const btVector3 &pos, const btVector3 &dir, float dmg )
{
	if( !r.active || r.frozen ) return;
	int best = -1; float bd = 1e9f;
	for( int i = 0; i < r.numparts; i++ )
	{
		float d = ( r.parts[i].body->getCenterOfMassPosition() - pos ).length2();
		if( d < bd ) { bd = d; best = i; }
	}
	if( rag_debug && rag_debug->value )
	{
		const btVector3 c0 = r.parts[0].body->getCenterOfMassPosition();
		gEngfuncs.Con_Printf( "rag hit %d: dmg %.0f nearest part %d at %.0f (mass %.1f) body at %.0f %.0f %.0f\n", r.index, dmg, best, sqrtf( bd ), best >= 0 ? r.parts[best].mass : 0.0f, c0.x(), c0.y(), c0.z() );
	}
	if( best < 0 || bd > 64 * 64 ) return;
	float f = ( rag_hitforce ? rag_hitforce->value : 60.0f ) * dmg;
	f = btMin( f, 6000.0f );
	if( best >= 0 ) f = btMin( f, r.parts[best].mass * 450.0f );	// a light limb (a hand) isn't flung apart
	Rag_Wake( r );
	btRigidBody *b = r.parts[best].body;
	b->applyImpulse( dir * f, pos - b->getCenterOfMassPosition() );
	// the whole body is shoved along the hit, a little up so it slides instead of sticking to
	// the floor: each bullet of a burst moves it on, a crowbar blow or a shotgun blast knocks it
	// away (rag_push: speed per point of damage)
	// Every hit has to beat the floor's friction (the body slides ~0.8 g to a stop), so a
	// bullet gives the body at least rag_shove_min of speed: an SMG / M4 burst walks it
	// forward shot by shot, a crowbar blow (damage x4 on the server) knocks it a good way,
	// the shotgun's pellets add up into one big shove.
	btVector3 d = dir;
	d.setZ( 0.0f );
	if( d.length2() < 1e-4f ) d = dir;
	if( d.length2() < 1e-4f ) return;
	d.normalize();
	d.setZ( 0.28f );   // a little up: it slides instead of digging into the floor
	d.normalize();
	const float k = rag_shove ? rag_shove->value : 22.0f;
	const float dv = btMin( btMax( dmg * k, rag_shove_min ? rag_shove_min->value : 120.0f ), 450.0f );
	for( int i = 0; i < r.numparts; i++ )
	{
		btRigidBody *p = r.parts[i].body;
		p->applyCentralImpulse( d * dv * r.parts[i].mass );
		// hits pile up (a burst, 12 pellets): never faster than 520 along the floor
		btVector3 v = p->getLinearVelocity();
		btVector3 h( v.x(), v.y(), 0 );
		if( h.length() > 600.0f ) { h = h.normalized() * 600.0f; p->setLinearVelocity( btVector3( h.x(), h.y(), btMin( v.z(), 260.0f ))); }
	}
}

static void Rag_Blast( const btVector3 &pos, float radius, float dmg )
{
	if( radius <= 0 ) return;
	const float k = rag_blastforce ? rag_blastforce->value : 4.0f;
	for( int s = 0; s < RAG_SLOTS; s++ )
	{
		Ragdoll &r = g_rag[s];
		if( !r.used || !r.active || r.frozen ) continue;
		bool woke = false;
		for( int i = 0; i < r.numparts; i++ )
		{
			btRigidBody *b = r.parts[i].body;
			btVector3 d = b->getCenterOfMassPosition() - pos;
			float dist = d.length();
			if( dist >= radius ) continue;
			if( !woke ) { Rag_Wake( r ); woke = true; }
			d = dist > 0.1f ? d / dist : btVector3( 0, 0, 1 );
			d.setZ( d.z() + 0.4f );
			d.normalize();
			float v = btMin( dmg * k * ( 1.0f - dist / radius ), 650.0f );
			b->applyCentralImpulse( d * v * r.parts[i].mass );
		}
	}
}

static void Rag_BlastOne( Ragdoll &r, const btVector3 &pos, float radius, float dmg )
{
	if( !r.active || r.frozen || radius <= 0 ) return;
	const float k = rag_blastforce ? rag_blastforce->value : 4.0f;
	Rag_Wake( r );
	for( int i = 0; i < r.numparts; i++ )
	{
		btRigidBody *b = r.parts[i].body;
		btVector3 d = b->getCenterOfMassPosition() - pos;
		float dist = d.length();
		if( dist >= radius + 64 ) continue;
		d = dist > 0.1f ? d / dist : btVector3( 0, 0, 1 );
		d.setZ( d.z() + 0.5f );
		d.normalize();
		float v = btMin( dmg * k * btMax( 0.25f, 1.0f - dist / ( radius + 64 )), 650.0f );
		b->applyCentralImpulse( d * v * r.parts[i].mass );
	}
}

// the body was just built: give it the speed it died with and the killing push
static void Rag_ApplyKicks( Ragdoll &r )
{
	if( r.kickVel )
	{
		btVector3 v = r.vel;
		if( v.length() > 600.0f ) v = v.normalized() * 600.0f;
		for( int i = 0; i < r.numparts; i++ )
			r.parts[i].body->setLinearVelocity( v );
	}
	if( r.kickHit && r.hitDmg > 0 )
	{
		// the whole body is shoved along the shot, the limb that was hit most
		btVector3 dir = r.hitDir;
		if( dir.length2() > 0.001f ) dir.normalize();
		dir.setZ( dir.z() + 0.12f );
		const float dv = btMin( r.hitDmg * 3.0f, 240.0f ) * ( rag_hitforce ? rag_hitforce->value / 60.0f : 1.0f );
		for( int i = 0; i < r.numparts; i++ )
			r.parts[i].body->applyCentralImpulse( dir * dv * 0.5f * r.parts[i].mass );
		Rag_Hit( r, r.hitPos, r.hitDir, r.hitDmg );
	}
	for( int i = 0; i < r.numBlasts; i++ )
		Rag_BlastOne( r, r.blastPos[i], r.blastRadius[i], r.blastDmg[i] );
	r.kickVel = r.kickHit = false;
	r.numBlasts = 0;
}

// The player's own shots and melee blows, traced against the ragdolls themselves (ev_hldm.cpp).
// The server only sees the corpse in the pose it died in, so many shots at a body lying on
// the floor never reached it there; here every shot that visibly hits the body pushes it.
bool Rag_ShotHit( const float *src, const float *end, float dmg )
{
	if( !g_world || !rag_enable || rag_enable->value <= 0 ) return false;
	const btVector3 a( src[0], src[1], src[2] ), b( end[0], end[1], end[2] );
	btCollisionWorld::ClosestRayResultCallback cb( a, b );
	cb.m_collisionFilterGroup = COL_WORLD | COL_RAG;
	cb.m_collisionFilterMask = COL_WORLD | COL_RAG;
	g_world->rayTest( a, b, cb );
	if( !cb.hasHit() ) return false;
	for( int s = 0; s < RAG_SLOTS; s++ )
	{
		Ragdoll &r = g_rag[s];
		if( !r.used || !r.active ) continue;
		for( int i = 0; i < r.numparts; i++ )
			if( r.parts[i].body == cb.m_collisionObject )
			{
				btVector3 dir = b - a; dir.normalize();
				Rag_Hit( r, cb.m_hitPointWorld, dir, dmg );
				r.localHit = gEngfuncs.GetClientTime();
				if( rag_debug && rag_debug->value )
					gEngfuncs.Con_Printf( "rag shot %d: part %d dmg %.0f\n", r.index, i, dmg );
				return true;
			}
	}
	return false;
}

static int __MsgFunc_Ragdoll( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	int op = READ_BYTE();
	if( op == RAG_KICK )
	{
		// the player's kick (ultimate_postal.cpp): every ragdoll with a limb within 'radius' of
		// the foot is booted along 'dir' (found here, where the bodies really are - the server's
		// box stays where the monster died)
		btVector3 pos, dir;
		pos.setX( READ_COORD() ); pos.setY( READ_COORD() ); pos.setZ( READ_COORD() );
		dir.setX( READ_COORD() / 100.0f ); dir.setY( READ_COORD() / 100.0f ); dir.setZ( READ_COORD() / 100.0f );
		float radius = READ_SHORT();
		float dmg = READ_SHORT();
		if( !g_world ) return 1;
		for( int s = 0; s < RAG_SLOTS; s++ )
		{
			Ragdoll &rr = g_rag[s];
			if( !rr.used || !rr.active || rr.frozen ) continue;
			int best = -1; float bd = radius * radius;
			for( int i = 0; i < rr.numparts; i++ )
			{
				float d = ( rr.parts[i].body->getCenterOfMassPosition() - pos ).length2();
				if( d < bd ) { bd = d; best = i; }
			}
			if( best < 0 ) continue;
			if( rag_debug && rag_debug->value ) gEngfuncs.Con_Printf( "rag kick %d: part %d at %.0f\n", rr.index, best, sqrtf( bd ));
			// the whole body is shoved, every part at the same speed (a hard impulse on one light
			// limb - a vortigaunt's hand - tore the body apart into NaNs and it was dropped)
			Rag_Wake( rr );
			btVector3 d = dir; d.setZ( btMax( d.z(), 0.0f ) + 0.3f ); d.normalize();
			const float dv = btMin( dmg * 10.0f, 330.0f );
			for( int i = 0; i < rr.numparts; i++ )
			{
				btRigidBody *b = rr.parts[i].body;
				btVector3 v = b->getLinearVelocity() + d * dv * ( i == best ? 1.25f : 1.0f );
				if( v.length() > 500.0f ) v = v.normalized() * 500.0f;
				b->setLinearVelocity( v );
				b->setAngularVelocity( b->getAngularVelocity() * 0.5f );
			}
		}
		return 1;
	}
	if( op == RAG_BLAST )
	{
		btVector3 pos; pos.setX( READ_COORD() ); pos.setY( READ_COORD() ); pos.setZ( READ_COORD() );
		float radius = READ_SHORT();
		float dmg = READ_SHORT();
		if( g_world ) Rag_Blast( pos, radius, dmg );
		return 1;
	}
	int index = READ_SHORT();
	Ragdoll *r = Rag_Find( index );
	if( op == RAG_START )
	{
		if( !rag_enable || rag_enable->value <= 0 )
			return 1;
		if( r ) Rag_Free( *r );
		r = NULL;
		for( int i = 0; i < RAG_SLOTS && !r; i++ )
			if( !g_rag[i].used ) r = &g_rag[i];
		if( !r )
		{
			// all slots taken: drop the oldest
			int old = 0;
			for( int i = 1; i < RAG_SLOTS; i++ ) if( g_rag[i].serial < g_rag[old].serial ) old = i;
			Rag_Free( g_rag[old] );
			r = &g_rag[old];
		}
		r->used = r->pending = true;
		r->active = r->frozen = false;
		r->index = index;
		r->model = NULL;
		r->numparts = 0;
		r->serial = ++g_ragSerial;
		r->pendingSince = gEngfuncs.GetClientTime();
		r->kickVel = r->kickHit = false;
		r->numBlasts = 0;
		r->localHit = -10.0;
		int flags = READ_BYTE();
		r->blood = flags & ( 4 | 8 );
		r->pooled = false;
		if( flags & 1 )
		{
			r->vel.setX( READ_COORD() ); r->vel.setY( READ_COORD() ); r->vel.setZ( READ_COORD() );
			r->kickVel = true;
		}
		if( flags & 2 )
		{
			r->hitPos.setX( READ_COORD() ); r->hitPos.setY( READ_COORD() ); r->hitPos.setZ( READ_COORD() );
			r->hitDir.setX( READ_COORD() / 100.0f ); r->hitDir.setY( READ_COORD() / 100.0f ); r->hitDir.setZ( READ_COORD() / 100.0f );
			r->hitDmg = READ_SHORT();
			r->kickHit = true;
		}
		World_Create();
	}
	else if( op == RAG_BLASTONE )
	{
		btVector3 pos; pos.setX( READ_COORD() ); pos.setY( READ_COORD() ); pos.setZ( READ_COORD() );
		float radius = READ_SHORT();
		float dmg = READ_SHORT();
		if( r && r->pending && r->numBlasts < 4 )
		{
			r->blastPos[r->numBlasts] = pos; r->blastRadius[r->numBlasts] = radius; r->blastDmg[r->numBlasts] = dmg;
			r->numBlasts++;
		}
		else if( r ) Rag_BlastOne( *r, pos, radius, dmg );
	}
	else if( op == RAG_CARRY )
	{
		const int on = READ_BYTE();
		btVector3 v;
		if( on ) { const float d = READ_COORD(); if( r ) { r->carried = true; r->carryDist = d; } }
		else
		{
			v.setX( READ_COORD() ); v.setY( READ_COORD() ); v.setZ( READ_COORD() );
			if( r )
			{
				r->carried = false;
				if( r->active && !r->frozen )
					for( int i = 0; i < r->numparts; i++ ) { r->parts[i].body->activate( true ); r->parts[i].body->setLinearVelocity( v ); }
			}
		}
		if( rag_debug && rag_debug->value ) gEngfuncs.Con_Printf( "rag carry %d: %s\n", index, on ? "picked up" : "let go" );
	}
	else if( op == RAG_KILL )
	{
		if( r && rag_debug && rag_debug->value ) gEngfuncs.Con_Printf( "rag %d dropped: server removed the entity\n", r->index );
		if( r ) Rag_Free( *r );
	}
	else if( op == RAG_HIT )
	{
		btVector3 pos, dir;
		pos.setX( READ_COORD() ); pos.setY( READ_COORD() ); pos.setZ( READ_COORD() );
		dir.setX( READ_COORD() / 100.0f ); dir.setY( READ_COORD() / 100.0f ); dir.setZ( READ_COORD() / 100.0f );
		float dmg = READ_SHORT();
		if( r && gEngfuncs.GetClientTime() - r->localHit > 0.3 ) Rag_Hit( *r, pos, dir, dmg );	// not the echo of the player's own shot
	}
	return 1;
}

// once a frame, before the entities are drawn (HUD_CreateEntities)
void Rag_Frame()
{
	const double now = gEngfuncs.GetClientTime();
	double dt = now - g_lastTime;
	g_lastTime = now;
	if( !g_world )
		return;

	int active = 0;
	for( int s = 0; s < RAG_SLOTS; s++ )
	{
		Ragdoll &r = g_rag[s];
		if( !r.used ) continue;
		// (a body waits as long as it takes to be seen: it used to be dropped after 30 s, and
		// a corpse out of sight that long stood up in its idle pose when you came back)
		if( !r.active || r.frozen ) continue;
		cl_entity_t *ent = gEngfuncs.GetEntityByIndex( r.index );
		if( !ent || ent->model != r.model || ( ent->curstate.effects & EF_NODRAW ) )
		{
			if( rag_debug && rag_debug->value ) gEngfuncs.Con_Printf( "rag %d dropped: entity gone / model changed / nodraw\n", r.index );
			Rag_Free( r );
			continue;
		}
		active++;
	}
	if( !active )
		return;

	// too many: freeze the oldest in their pose
	const int maxRag = rag_max ? (int)rag_max->value : 24;
	while( active > maxRag && maxRag >= 0 )
	{
		int old = -1;
		// only a body that has come to rest is frozen: one frozen while it was still falling
		// stayed hanging in the air (c2a5, soldiers shot off the ledges over the water)
		for( int s = 0; s < RAG_SLOTS; s++ )
		{
			Ragdoll &q = g_rag[s];
			if( !q.used || !q.active || q.frozen || q.carried || ( old >= 0 && q.serial >= g_rag[old].serial ) ) continue;
			bool still = true;
			for( int i = 0; i < q.numparts && still; i++ )
				if( q.parts[i].body->isActive() && q.parts[i].body->getLinearVelocity().length2() > 25.0f * 25.0f ) still = false;
			if( still ) old = s;
		}
		if( old < 0 ) break;
		Rag_Freeze( g_rag[old] );
		active--;
	}

	if( dt <= 0 )	// paused
		return;
	if( dt > 0.1 ) dt = 0.1;

	Brushes_Update();
	g_world->setGravity( btVector3( 0, 0, -Gravity() ) );

	// water: slow, sink slowly
	const float g = Gravity();
	for( int s = 0; s < RAG_SLOTS; s++ )
	{
		Ragdoll &r = g_rag[s];
		if( !r.used || !r.active || r.frozen ) continue;
		for( int i = 0; i < r.numparts; i++ )
		{
			btRigidBody *b = r.parts[i].body;
			if( !b->isActive() ) continue;
			btVector3 c = b->getCenterOfMassPosition();
			float p[3] = { c.x(), c.y(), c.z() };
			int cont = gEngfuncs.PM_PointContents( p, NULL );
			if( cont == CONTENTS_WATER || cont == CONTENTS_SLIME || cont == CONTENTS_LAVA )
			{
				// a dead body floats (Project: Ultimate): it rises to the surface and lies in
				// it, the trunk a little higher than the arms and legs. The lift grows with
				// how deep the part is (to 16 units), so it settles just under the surface.
				float depth = 0.0f;
				for( ; depth < 16.0f; depth += 2.0f )
				{
					float q[3] = { p[0], p[1], p[2] + depth + 2.0f };
					if( gEngfuncs.PM_PointContents( q, NULL ) != cont ) break;
				}
				const float trunk = i == 0 || r.parts[i].mass >= r.parts[0].mass * 0.6f ? 1.0f : 0.0f;
				const float lift = btMin( 0.75f + depth * 0.04f + trunk * 0.12f, 1.45f );
				b->applyCentralForce( btVector3( 0, 0, r.parts[i].mass * g * lift ) );
				b->setDamping( 0.85f, 0.85f );
			}
			else
				b->setDamping( 0.05f, 0.5f );
		}
	}

	// carried bodies: the whole body is pulled (mass centre) to a point in front of the view, the
	// limbs hang and swing from it
	for( int s = 0; s < RAG_SLOTS; s++ )
	{
		Ragdoll &r = g_rag[s];
		if( !r.used || !r.active || r.frozen || !r.carried || r.numparts <= 0 ) continue;
		Vector fwd, right, up;
		gEngfuncs.pfnAngleVectors( v_angles, fwd, right, up );
		btVector3 target( v_origin.x + fwd.x * r.carryDist, v_origin.y + fwd.y * r.carryDist, v_origin.z + fwd.z * r.carryDist );
		float tend[3] = { target.x(), target.y(), target.z() }, tsta[3] = { v_origin.x, v_origin.y, v_origin.z };
		pmtrace_t *tr = gEngfuncs.PM_TraceLine( tsta, tend, PM_TRACELINE_PHYSENTSONLY, 2, -1 );
		if( tr && tr->fraction < 1.0f )
			target = btVector3( tr->endpos[0] - fwd.x * 8, tr->endpos[1] - fwd.y * 8, tr->endpos[2] - fwd.z * 8 );
		btVector3 c( 0, 0, 0 ); float m = 0;
		for( int i = 0; i < r.numparts; i++ ) { c += r.parts[i].body->getCenterOfMassPosition() * r.parts[i].mass; m += r.parts[i].mass; }
		c /= btMax( m, 0.001f );
		btVector3 v = ( target - c ) * 10.0f;
		if( v.length() > 900.0f ) v = v.normalized() * 900.0f;
		for( int i = 0; i < r.numparts; i++ )
		{
			btRigidBody *b = r.parts[i].body;
			b->activate( true );
			b->setLinearVelocity( b->getLinearVelocity() * 0.35f + v * 0.65f );
			b->setAngularVelocity( b->getAngularVelocity() * 0.85f );
		}
	}

	g_world->stepSimulation( (btScalar)dt, 8, 1.0f / 90.0f );

	// bodies that came to rest bleed into a pool (ultimate_blood.cpp)
	for( int s = 0; s < RAG_SLOTS; s++ )
	{
		Ragdoll &r = g_rag[s];
		if( !r.used || !r.active || r.frozen || !r.blood || r.pooled || r.numparts <= 0 || now - r.startTime < 1.2 )
			continue;
		btRigidBody *pelvis = r.parts[0].body;
		if( pelvis->getLinearVelocity().length() > 30.0f && now - r.startTime < 8.0 )
			continue;
		r.pooled = true;
		const btVector3 c = pelvis->getCenterOfMassPosition();
		UBlood_BodyRest( Vector( c.x(), c.y(), c.z() + 8 ), r.blood == 8 );
	}

	static double s_nextDbg;
	if( rag_debug && rag_debug->value > 1 && now > s_nextDbg )
	{
		s_nextDbg = now + 1.0;
		for( int s = 0; s < RAG_SLOTS; s++ )
		{
			Ragdoll &r = g_rag[s];
			if( !r.used || !r.active ) continue;
			{
				cl_entity_t *e = gEngfuncs.GetEntityByIndex( r.index );
				btVector3 c0 = r.parts[0].body->getCenterOfMassPosition();
				gEngfuncs.Con_Printf( "rag %d t=%.1f pelvis %.0f %.0f %.0f ent %.0f %.0f %.0f msg %d:", r.index, now - r.startTime, c0.x(), c0.y(), c0.z(),
					e ? e->origin[0] : 0, e ? e->origin[1] : 0, e ? e->origin[2] : 0, e ? e->curstate.messagenum : -1 );
			}
			for( int i = 0; i < r.numparts; i++ )
			{
				btRigidBody *b = r.parts[i].body;
				btVector3 c = b->getCenterOfMassPosition();
				gEngfuncs.Con_Printf( " [%s z%.0f v%.0f %d]", r.parts[i].name + ( strncmp( r.parts[i].name, "Bip0", 4 ) ? 0 : 6 ), c.z(), b->getLinearVelocity().length(), b->getActivationState() );
			}
			gEngfuncs.Con_Printf( "\n" );
		}
	}

	// tell the server where the bodies lie, and catch ones that fell out of the level
	for( int s = 0; s < RAG_SLOTS; s++ )
	{
		Ragdoll &r = g_rag[s];
		if( !r.used || !r.active || r.frozen ) continue;
		btVector3 c = r.parts[0].body->getCenterOfMassPosition();
		if( !( c.length2() < 1e10 ) || ( c - r.startPos ).length() > 4096 )
		{
			if( rag_debug && rag_debug->value ) gEngfuncs.Con_Printf( "rag %d dropped: out of the level / broken\n", r.index );
			Rag_Free( r );
			continue;
		}
		if( now >= r.nextSync )
		{
			r.nextSync = now + 0.3;
			if( ( c - r.syncPos ).length() > 12.0f || now - r.lastSync > 2.0 )
			{
				r.syncPos = c; r.lastSync = now;
				char cmd[96];
				snprintf( cmd, sizeof( cmd ), "rag_pos %d %.1f %.1f %.1f\n", r.index, c.x(), c.y(), c.z() );
				gEngfuncs.pfnServerCmd( cmd );
			}
		}
	}
}

void Rag_Reset()
{
	for( int i = 0; i < RAG_SLOTS; i++ )
		if( g_rag[i].used )
			Rag_Free( g_rag[i] );
	if( g_world )
		Level_Free();
	g_lastTime = 0;
}

static void Rag_InfoCmd()
{
	int n = 0, a = 0, f = 0, p = 0;
	for( int i = 0; i < RAG_SLOTS; i++ )
	{
		if( !g_rag[i].used ) continue;
		n++;
		if( g_rag[i].pending ) p++;
		if( g_rag[i].active ) a++;
		if( g_rag[i].frozen ) f++;
	}
	gEngfuncs.Con_Printf( "ragdolls: %d (%d simulated, %d frozen, %d waiting), level mesh %s\n", n, a, f, p, g_worldBody ? "yes" : "no" );
}

void Rag_Init()
{
	rag_enable = gEngfuncs.pfnRegisterVariable( "rag_enable", "1", FCVAR_ARCHIVE );
	rag_max = gEngfuncs.pfnRegisterVariable( "rag_max", "24", FCVAR_ARCHIVE );
	rag_debug = gEngfuncs.pfnRegisterVariable( "rag_debug", "0", 0 );
	rag_hitforce = gEngfuncs.pfnRegisterVariable( "rag_hitforce", "60", FCVAR_ARCHIVE );
	rag_shove = gEngfuncs.pfnRegisterVariable( "rag_push2", "22", FCVAR_ARCHIVE );
	rag_shove_min = gEngfuncs.pfnRegisterVariable( "rag_push_min", "120", FCVAR_ARCHIVE );
	rag_blastforce = gEngfuncs.pfnRegisterVariable( "rag_blastforce", "4", FCVAR_ARCHIVE );
	rag_joint = gEngfuncs.pfnRegisterVariable( "rag_joint", "0.8", FCVAR_ARCHIVE );
	gEngfuncs.pfnHookUserMsg( "Ragdoll", __MsgFunc_Ragdoll );
	gEngfuncs.pfnAddCommand( "rag_info", Rag_InfoCmd );
}

// PrimeXT renderer hooks (primext/client/render/gl_studio_draw.cpp, StudioSetupBones)
extern "C" int Ult_RagdollWants( int index )
{
	return index > 0 && Rag_Find( index ) != NULL;
}

// PrimeXT culling (gl_studio_draw.cpp StudioComputeBBox): where the ragdoll really lies.
// The renderer's box comes from the dead monster's origin and its animation; a body that
// came to rest away from it was culled when that box left the view - stand close to the
// body and look down at it, and it vanished.
extern "C" int Ult_RagdollBounds( int index, float *mins, float *maxs )
{
	Ragdoll *r = index > 0 ? Rag_Find( index ) : NULL;
	if( !r || ( !r->active && !r->frozen ) || r->numbones <= 0 )
		return 0;
	btVector3 lo( 1e9f, 1e9f, 1e9f ), hi( -1e9f, -1e9f, -1e9f );
	for( int i = 0; i < r->numbones; i++ )
	{
		btVector3 p;
		if( r->frozen )
			p = btVector3( r->frozenBones[i][0][3], r->frozenBones[i][1][3], r->frozenBones[i][2][3] );
		else
		{
			btTransform t;
			r->parts[r->part[i]].motion->getWorldTransform( t );
			p = ( t * r->offs[i] ).getOrigin();
		}
		lo.setMin( p ); hi.setMax( p );
	}
	if( !( lo.x() < hi.x() + 1 ) )
		return 0;
	for( int k = 0; k < 3; k++ )
	{
		mins[k] = lo[k] - 16.0f;	// the mesh around the bones
		maxs[k] = hi[k] + 16.0f;
	}
	return 1;
}

extern "C" int Ult_RagdollBones( cl_entity_t *ent, model_t *model, void *hdr, float ( *bones )[3][4] )
{
	return Rag_SetupBones( ent, model, (studiohdr_t *)hdr, ( float ( * )[MAXSTUDIOBONES][3][4] )bones ) ? 1 : 0;
}

/*
ultimate_physprops.cpp - Half-Life 2 style physics props (Project: Ultimate)

Movable boxes (func_pushable) and small loose crates (func_breakable, wood or
metal, nothing that a map names or triggers) become rigid bodies, simulated
on the server with Bullet:

  * they fall, tumble, spin and come to rest on a face; thrown or dropped
    boxes turn in the air, boxes knocked off ledges roll down;
  * bullets, melee hits and explosions push them; you push them by walking
    into them; the carry system (ultimate_carry.cpp) holds them with a spring
    and lets go with the throw's speed and some spin;
  * the level (world brushes) is a static triangle mesh read from the map's
    .bsp; doors, lifts, trains and other solid brush entities are kinematic
    bodies that follow the entity; players and monsters are kinematic boxes,
    so a box falling on you stops on you, and walking moves it;
  * wooden boxes float in water, the others sink (a func_pushable floats only
    when it is wooden and has a "buoyancy"); severed heads float;
  * impact sounds by material.

The entity follows the body: its brush model is drawn rotated (pev->angles)
around the box centre; for collision the entity is a box (SOLID_BBOX) around
the turned prop - exact when it rests on a face, so you can stand on it.
Props start asleep (stacks stay as the mapper built them) and wake up when
something touches, hits or blows them.

Cvars: phys_props (1 = on), phys_breakables (1 = loose crates too).
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "monsters.h"
#include "func_break.h"

#include "btBulletDynamicsCommon.h"
#include <vector>
#include <map>
#include <string>
#include <math.h>
#include <ctype.h>
#include <string.h>

cvar_t phys_props = { "phys_props", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t phys_breakables = { "phys_breakables", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t phys_debug = { "phys_debug", "0", FCVAR_SERVER };

#define COLG_STATIC	1
#define COLG_PROP	2
#define COLG_ACTOR	4
#define UI_PROP		1	// userIndex kinds (userIndex2 = slot / entindex)
#define UI_ACTOR	2
#define UI_BRUSH	3

struct Prop
{
	EHANDLE h;
	btRigidBody *body;
	btConvexInternalShape *shape;
	btDefaultMotionState *motion;
	Vector center;		// box centre in model space
	Vector half;
	float mass;
	bool floats;
	int material;
	bool carried;
	edict_t *carrier;
	Vector carryTarget;
	float carryYawOfs;
	float nextSound;
	Vector lastOrigin, lastAngles;
	bool studio;		// a studio model (gore_head): sphere, pitch drawn the other way
	float radius;
	std::map<int, float> inTriggers;
	float nextAirCheck = 0.0f;	// asleep: is there still something under it?
};

static btDefaultCollisionConfiguration *g_cfg;
static btCollisionDispatcher *g_disp;
static btDbvtBroadphase *g_bp;
static btSequentialImpulseConstraintSolver *g_solver;
static btDiscreteDynamicsWorld *g_world;
static std::vector<Prop *> g_props;
static std::string g_mapName;
static bool g_wantInit;
static float g_initTime;
static double g_lastTime;

// level geometry
struct ModelMesh { btTriangleMesh *mesh; btBvhTriangleMeshShape *shape; bool barrel; };
static std::vector<ModelMesh> g_models;	// index = brush model number
static btRigidBody *g_worldBody;
static std::map<int, btRigidBody *> g_brushBodies;	// entindex -> kinematic body
static std::map<int, btRigidBody *> g_actorBodies;	// entindex -> kinematic box
static std::map<int, Vector> g_actorSize;

struct PropFilter : public btOverlapFilterCallback
{
	bool needBroadphaseCollision( btBroadphaseProxy *a, btBroadphaseProxy *b ) const override
	{
		if( !( a->m_collisionFilterGroup & b->m_collisionFilterMask ) || !( b->m_collisionFilterGroup & a->m_collisionFilterMask ))
			return false;
		const btCollisionObject *oa = (const btCollisionObject *)a->m_clientObject;
		const btCollisionObject *ob = (const btCollisionObject *)b->m_clientObject;
		// a carried box does not hit the one who carries it
		const btCollisionObject *p = oa->getUserIndex() == UI_PROP ? oa : ob->getUserIndex() == UI_PROP ? ob : NULL;
		const btCollisionObject *q = p == oa ? ob : oa;
		if( p && q->getUserIndex() == UI_ACTOR )
		{
			Prop *pr = (Prop *)p->getUserPointer();
			if( pr && pr->carried && pr->carrier && ENTINDEX( pr->carrier ) == q->getUserIndex2() )
				return false;
		}
		return true;
	}
};
static PropFilter g_filter;

void Phys_RegisterCvars()
{
	CVAR_REGISTER( &phys_props );
	CVAR_REGISTER( &phys_breakables );
	CVAR_REGISTER( &phys_debug );
	extern void Phys_AddCommands(); Phys_AddCommands();
}

// ---------------------------------------------------------------------------
// angles <-> basis (Quake convention, as the engine draws and collides bmodels)
static btMatrix3x3 BasisFromAngles( const Vector &ang )
{
	Vector f, r, u;
	g_engfuncs.pfnAngleVectors( ang, f, r, u );
	return btMatrix3x3( f.x, -r.x, u.x, f.y, -r.y, u.y, f.z, -r.z, u.z );
}
static Vector AnglesFromBasis( const btMatrix3x3 &m )
{
	btVector3 f = m.getColumn( 0 ), l = m.getColumn( 1 ), u = m.getColumn( 2 );
	float pitch = asin( btClamped( -f.z(), -1.0f, 1.0f )) * 180.0f / M_PI;
	float yaw, roll;
	if( fabs( f.z()) < 0.9999f )
	{
		yaw = atan2( f.y(), f.x()) * 180.0f / M_PI;
		roll = atan2( l.z(), u.z()) * 180.0f / M_PI;
	}
	else
	{
		// looking straight up/down: fold roll into yaw
		yaw = atan2( -l.x(), l.y()) * 180.0f / M_PI;
		roll = 0;
	}
	return Vector( pitch, yaw, roll );
}
static btVector3 Bt( const Vector &v ) { return btVector3( v.x, v.y, v.z ); }
static Vector Vec( const btVector3 &v ) { return Vector( v.x(), v.y(), v.z() ); }

// ---------------------------------------------------------------------------
// the .bsp: faces of every brush model as triangles
static bool LoadMapMeshes()
{
	char path[256];
	snprintf( path, sizeof( path ), "maps/%s.bsp", STRING( gpGlobals->mapname ));
	int len = 0;
	byte *d = LOAD_FILE_FOR_ME( path, &len );
	if( !d )
		return false;
	auto lump = [&]( int i, int &ofs, int &n ) { ofs = *(int *)( d + 4 + i * 8 ); n = *(int *)( d + 8 + i * 8 ); };
	int vo, vl, fo, fl, eo, el, so, sl, mo, ml;
	lump( 3, vo, vl ); lump( 7, fo, fl ); lump( 12, eo, el ); lump( 13, so, sl ); lump( 14, mo, ml );
	const float *verts = (const float *)( d + vo );
	const unsigned short *edges = (const unsigned short *)( d + eo );
	const int *surfedges = (const int *)( d + so );
	const int nmodels = ml / 64;
	g_models.assign( nmodels, ModelMesh{ NULL, NULL, false } );
	int to, tl, xo, xl; lump( 2, to, tl ); lump( 6, xo, xl );
	const int ntex = *(int *)( d + to );
	for( int m = 0; m < nmodels; m++ )
	{
		const byte *mp = d + mo + m * 64;
		int firstface = *(int *)( mp + 56 ), numfaces = *(int *)( mp + 60 );
		btTriangleMesh *mesh = new btTriangleMesh();
		int tris = 0;
		for( int f = firstface; f < firstface + numfaces && f < fl / 20; f++ )
		{
			const byte *fp = d + fo + f * 20;
			int firstedge = *(int *)( fp + 4 ); int numedges = *(unsigned short *)( fp + 8 );
			{
				// barrels (round ones roll): texture name has "barrel"
				int ti = *(unsigned short *)( fp + 10 );
				int miptex = *(int *)( d + xo + ti * 40 + 32 );
				if( miptex >= 0 && miptex < ntex )
				{
					int mo2 = *(int *)( d + to + 4 + miptex * 4 );
					if( mo2 >= 0 )
					{
						char nm[17]; memcpy( nm, d + to + mo2, 16 ); nm[16] = 0;
						for( char *q = nm; *q; q++ ) *q = tolower( *q );
						if( strstr( nm, "barrel" )) g_models[m].barrel = true;
						// water and slime surfaces (and sky) are not solid: a floating barrel
						// was held back by a waterfall's face (c1a4g) and props bumped into
						// the underside of the surface
						if( nm[0] == '!' || nm[0] == '*' || !strncmp( nm, "sky", 3 )) continue;
					}
				}
			}
			if( numedges < 3 ) continue;
			btVector3 p[64]; int np = 0;
			for( int k = 0; k < numedges && np < 64; k++ )
			{
				int se = surfedges[firstedge + k];
				int vi = se >= 0 ? edges[se * 2] : edges[-se * 2 + 1];
				p[np++] = btVector3( verts[vi * 3], verts[vi * 3 + 1], verts[vi * 3 + 2] );
			}
			for( int k = 1; k < np - 1; k++ ) { mesh->addTriangle( p[0], p[k], p[k + 1] ); tris++; }
		}
		if( !tris ) { delete mesh; continue; }
		g_models[m].mesh = mesh;
		g_models[m].shape = new btBvhTriangleMeshShape( mesh, true );
		g_models[m].shape->setMargin( 0.5f );
	}
	FREE_FILE( d );
	return true;
}

static void World_Free()
{
	if( !g_world ) return;
	for( Prop *p : g_props )
	{
		if( p->body ) { g_world->removeRigidBody( p->body ); delete p->body; }
		delete p->motion; delete p->shape; delete p;
	}
	g_props.clear();
	auto freeMap = [&]( std::map<int, btRigidBody *> &m, bool ownShape ) {
		for( auto &kv : m )
		{
			g_world->removeRigidBody( kv.second );
			delete kv.second->getMotionState();
			if( ownShape ) delete kv.second->getCollisionShape();
			delete kv.second;
		}
		m.clear();
	};
	freeMap( g_brushBodies, false );
	freeMap( g_actorBodies, true );
	g_actorSize.clear();
	if( g_worldBody ) { g_world->removeRigidBody( g_worldBody ); delete g_worldBody->getMotionState(); delete g_worldBody; g_worldBody = NULL; }
	for( ModelMesh &mm : g_models ) { delete mm.shape; delete mm.mesh; }
	g_models.clear();
	delete g_world; delete g_solver; delete g_bp; delete g_disp; delete g_cfg;
	g_world = NULL; g_solver = NULL; g_bp = NULL; g_disp = NULL; g_cfg = NULL;
}

// ---------------------------------------------------------------------------
static int BrushModelNumber( CBaseEntity *e )
{
	const char *m = STRING( e->pev->model );
	return ( m && m[0] == '*' ) ? atoi( m + 1 ) : -1;
}

static Prop *PropFor( CBaseEntity *e )
{
	if( !e ) return NULL;
	for( Prop *p : g_props )
		if( (CBaseEntity *)p->h == e ) return p;
	return NULL;
}

static bool WantProp( CBaseEntity *e )
{
	if( FClassnameIs( e->pev, "func_pushable" ))
		// named pushables are part of the map's logic (the c1a0e sample cart,
		// puzzle blocks): they keep the original sliding behaviour
		// - and so are hidden ones (a render mode: c3a1u8's comlink dial, an invisible box that
		// rides the frequency needle into a "pushables only" trigger)
		return !FBitSet( e->pev->spawnflags, ( 1 << 24 )) && e->pev->solid != SOLID_NOT
			&& FStringNull( e->pev->targetname ) && FStringNull( e->pev->globalname )
			&& e->pev->rendermode == kRenderNormal;
	if( phys_breakables.value <= 0 || !FClassnameIs( e->pev, "func_breakable" ))
		return false;
	CBreakable *b = (CBreakable *)e;
	if( !FStringNull( e->pev->targetname ) || !FStringNull( e->pev->globalname ) || ( e->pev->solid != SOLID_BSP && e->pev->solid != SOLID_BBOX ))
		return false;
	if( FBitSet( e->pev->spawnflags, SF_BREAK_TRIGGER_ONLY | SF_BREAK_TOUCH | SF_BREAK_PRESSURE ))
		return false;
	if( e->pev->takedamage == DAMAGE_NO )
		return false;
	if( b->m_Material != matWood && b->m_Material != matMetal && b->m_Material != matCinderBlock )
		return false;
	if( e->pev->rendermode != kRenderNormal )
		return false;
	const Vector s = e->pev->size;
	if( s.x > 80 || s.y > 80 || s.z > 80 || s.x < 8 || s.y < 8 || s.z < 8 )
		return false;
	return true;
}

static void Prop_ToEntity( Prop *p )
{
	CBaseEntity *e = p->h;
	if( !e || !p->body ) return;
	btTransform t; p->motion->getWorldTransform( t );
	const btMatrix3x3 &R = t.getBasis();
	Vector ang = AnglesFromBasis( R );
	Vector org = Vec( t.getOrigin() - R * Bt( p->center ));
	if(( org - p->lastOrigin ).Length() < 0.05f && ( ang - p->lastAngles ).Length() < 0.05f )
		return;
	p->lastOrigin = org; p->lastAngles = ang;
	e->pev->angles = ang;
	if( p->studio )
	{
		// studio models draw pitch the other way round; a sphere's box doesn't turn
		e->pev->angles.x = -ang.x;
		const Vector pc = Vec( t.getOrigin()), r( p->radius, p->radius, p->radius );
		UTIL_SetSize( e->pev, pc - r - org, pc + r - org );
		UTIL_SetOrigin( e->pev, org );
		return;
	}
	// collision: the box around the turned prop (the engine can't collide a
	// turned brush whose model is not centred on its origin; a box rests on a
	// face, where this is exact)
	btVector3 h = Bt( p->half ), ext;
	for( int k = 0; k < 3; k++ )
		ext[k] = fabs( R[k][0] ) * h.x() + fabs( R[k][1] ) * h.y() + fabs( R[k][2] ) * h.z();
	Vector pc = Vec( t.getOrigin());
	UTIL_SetSize( e->pev, pc - Vec( ext ) - org, pc + Vec( ext ) - org );
	UTIL_SetOrigin( e->pev, org );
}

static btTransform PropTransformFromEntity( CBaseEntity *e, const Vector &center )
{
	btMatrix3x3 R = BasisFromAngles( e->pev->angles );
	return btTransform( R, Bt( e->pev->origin ) + R * Bt( center ));
}

static bool OverlapsStatic( btRigidBody *body )
{
	struct CB : public btCollisionWorld::ContactResultCallback
	{
		float worst = 0;
		btScalar addSingleResult( btManifoldPoint &cp, const btCollisionObjectWrapper *, int, int, const btCollisionObjectWrapper *, int, int ) override
		{
			worst = btMin( worst, cp.getDistance()); return 0;
		}
	} cb;
	if( g_worldBody ) g_world->contactPairTest( body, g_worldBody, cb );
	return cb.worst < -3.0f;
}

// A prop moves itself (the engine doesn't move it), so the engine never makes it touch the
// level's triggers: done here. Triggers that wait for a pushable (a box pushed into a slot:
// Uplinked's c3a1u3 pool) see it, and a trigger_push pushes it like the engine pushes a box.
static void Prop_Triggers( Prop *p )
{
	CBaseEntity *e = p->h;
	if( !e || p->studio ) return;
	CBaseEntity *list[64];
	// a little below and round it: a box resting on a floor reaches a trigger lying on it
	// (the engine's own pushables sit exactly on the floor)
	const int n = UTIL_EntitiesInBox( list, 64, e->pev->absmin - Vector( 2, 2, 4 ), e->pev->absmax + Vector( 2, 2, 1 ), 0 );
	Vector want( 0, 0, 0 ); float wsum = 0.0f;
	Vector sum( 0, 0, 0 ); int npush = 0;	// a floating prop: every current it is in, added up (as the engine does)
	for( int i = 0; i < n; i++ )
	{
		CBaseEntity *t = list[i];
		if( !t || t == e || t->pev->solid != SOLID_TRIGGER || strncmp( STRING( t->pev->classname ), "trigger_", 8 ))
			continue;
		if( FClassnameIs( t->pev, "trigger_push" ))
		{
			// its push, weighed by how much of the box is in it: two pushes facing each other
			// hold a box in the middle between them, like the engine's own pushables
			float ov = 1.0f;
			for( int k = 0; k < 3; k++ )
			{
				const float lo = Q_max( e->pev->absmin[k], t->pev->absmin[k] ), hi = Q_min( e->pev->absmax[k], t->pev->absmax[k] );
				const float sz = Q_max( 1.0f, e->pev->absmax[k] - e->pev->absmin[k] );
				if( k < 2 ) ov *= Q_max( 0.0f, Q_min( 1.0f, ( hi - lo ) / sz ));
			}
			ov = Q_max( ov, 0.05f );
			want = want + t->pev->movedir * (( t->pev->speed ? t->pev->speed : 100.0f ) * ov );
			{
				// a floating prop: the currents whose area its middle is in (a barrel pressed to
				// the wall between a down-current and a lift beyond it dives under, c1a4g)
				const btVector3 cc = p->body->getCenterOfMassPosition();
				if( cc.x() >= t->pev->absmin.x && cc.x() <= t->pev->absmax.x && cc.y() >= t->pev->absmin.y && cc.y() <= t->pev->absmax.y )
				{
					sum = sum + t->pev->movedir * ( t->pev->speed ? t->pev->speed : 100.0f ); npush++;
				}
			}
			wsum += ov;
			continue;
		}
		// the others once as it goes in: a box resting in a trigger doesn't keep firing it
		// (c3a1u3's slots toggle a multisource); a box settling at a trigger's edge slips in
		// and out, so it only counts as out after 0.5 s
		const int idx = t->entindex();
		auto it = p->inTriggers.find( idx );
		const bool wasIn = it != p->inTriggers.end() && gpGlobals->time - it->second < 0.5f;
		p->inTriggers[idx] = gpGlobals->time;
		if( !wasIn )
			t->Touch( e );
	}
	bool wetNow = false;
	if( npush && p->floats )
	{
		const Vector cw = Vec( p->body->getCenterOfMassPosition());
		const int c0 = UTIL_PointContents( cw ), c1 = UTIL_PointContents( cw - Vector( 0, 0, p->half.z ));
		wetNow = c0 == CONTENTS_WATER || c0 == CONTENTS_SLIME || c1 == CONTENTS_WATER || c1 == CONTENTS_SLIME;
	}
	if( npush && p->floats && !wetNow )
	{
		// out of the liquid (falling down a waterfall): the currents don't carry it through the air
	}
	else if( npush && p->floats )
	{
		// a floating barrel or box drifts along the current: its speed eases toward the
		// current's (round a corner it gets both currents' pushes and turns), it keeps
		// bobbing and turning freely
		btVector3 v = p->body->getLinearVelocity();
		const float k = 0.15f;
		v.setX( v.x() + ( sum.x - v.x()) * k ); v.setY( v.y() + ( sum.y - v.y()) * k );
		// only along the surface: the level's up and down currents are lifts for the player
		// (c1a4g's tank shaft) - a barrel must not be shot up through the air by them
		if( CVAR_GET_FLOAT( "developer" ) > 2 && RANDOM_LONG( 0, 200 ) == 0 )
		{
			const btVector3 cc = p->body->getCenterOfMassPosition();
			ALERT( at_console, "float push %d: sum %.0f %.0f %.0f at %.0f %.0f %.0f |", npush, sum.x, sum.y, sum.z, cc.x(), cc.y(), cc.z());
			for( int i = 0; i < n; i++ ) if( list[i] && FClassnameIs( list[i]->pev, "trigger_push" )) ALERT( at_console, " %s(%.1f %.1f %.1f x%.0f)", STRING( list[i]->pev->model ), list[i]->pev->movedir.x, list[i]->pev->movedir.y, list[i]->pev->movedir.z, list[i]->pev->speed );
			ALERT( at_console, "\n" );
		}
		p->body->setLinearVelocity( v );
		p->body->activate( true );
	}
	else if( wsum > 0.0f )
	{
		want = want * ( 1.0f / wsum );
		btVector3 v = p->body->getLinearVelocity();
		v.setX( want.x ); v.setY( want.y );
		if( fabs( want.z ) > 1.0f ) v.setZ( want.z );
		p->body->setLinearVelocity( v );
		// pushed like the engine's own pushable: upright and square to the level (a level
		// that slides a box into a slot needs it to fit)
		btTransform tr = p->body->getWorldTransform();
		Vector ang = AnglesFromBasis( tr.getBasis());
		ang.x = ang.z = 0.0f; ang.y = floorf( ang.y / 90.0f + 0.5f ) * 90.0f;
		btQuaternion qc, qw; tr.getBasis().getRotation( qc ); BasisFromAngles( ang ).getRotation( qw );
		if( qc.dot( qw ) < 0 ) qw = -qw;
		btQuaternion dq = qw * qc.inverse();
		float a = dq.getAngle(); if( a > SIMD_PI ) a -= SIMD_2_PI;
		p->body->setAngularVelocity( fabs( a ) > 0.01f ? dq.getAxis() * a * 8.0f : btVector3( 0, 0, 0 ));
		p->body->activate( true );
	}
}

static void Prop_Add( CBaseEntity *e )
{
	int mi = BrushModelNumber( e );
	if( mi <= 0 ) return;
	// model-space box: the brush model's bounds (pev->mins/maxs relative to origin)
	Vector mins = e->pev->mins, maxs = e->pev->maxs;
	if( e->pev->angles != g_vecZero )
	{
		// already turned (a saved game): the model's own bounds from the bsp
		if( mi < (int)g_models.size() && g_models[mi].mesh )
		{
			btVector3 a, b; g_models[mi].shape->getAabb( btTransform::getIdentity(), a, b );
			mins = Vec( a ) + Vector( 0.5, 0.5, 0.5 ); maxs = Vec( b ) - Vector( 0.5, 0.5, 0.5 );
		}
	}
	Prop *p = new Prop();
	p->h = e;
	p->center = ( mins + maxs ) * 0.5f;
	p->half = ( maxs - mins ) * 0.5f;
	if( p->half.x < 2 || p->half.y < 2 || p->half.z < 2 ) { delete p; return; }
	const float vol = p->half.x * p->half.y * p->half.z * 8.0f;
	int mat = FClassnameIs( e->pev, "func_breakable" ) || FClassnameIs( e->pev, "func_pushable" ) ? ((CBreakable *)e)->m_Material : matWood;
	p->material = mat;
	const float density = mat == matMetal ? 0.0016f : mat == matCinderBlock ? 0.0022f : 0.0008f;
	p->mass = btClamped( vol * density, 5.0f, 400.0f );
	// breakables: wooden ones float, the others sink
	// A pushable with "buoyancy" floats like in Half-Life (c1a4g's waste barrels on the slime)
	// unless it is metal or concrete: those sink (c3a1u3's metal boxes stay on the pool floor)
	if( FClassnameIs( e->pev, "func_pushable" ))
		p->floats = e->pev->skin > 0 && mat != matMetal && mat != matCinderBlock;
	else
		p->floats = mat == matWood;
	const bool barrel = mi < (int)g_models.size() && g_models[mi].barrel && fabs( p->half.x - p->half.y ) < 4.0f;
	if( barrel )
		p->shape = new btCylinderShapeZ( btVector3( btMax( 1.0f, p->half.x - 0.5f ), btMax( 1.0f, p->half.y - 0.5f ), btMax( 1.0f, p->half.z - 0.5f )));
	else
		p->shape = new btBoxShape( btVector3( btMax( 1.0f, p->half.x - 0.5f ), btMax( 1.0f, p->half.y - 0.5f ), btMax( 1.0f, p->half.z - 0.5f )));
	p->shape->setMargin( 0.5f );
	p->motion = new btDefaultMotionState( PropTransformFromEntity( e, p->center ));
	btVector3 inertia; p->shape->calculateLocalInertia( p->mass, inertia );
	btRigidBody::btRigidBodyConstructionInfo ci( p->mass, p->motion, p->shape, inertia );
	ci.m_friction = 0.7f;
	ci.m_rollingFriction = 0.02f;
	ci.m_restitution = 0.0f;	// Bullet multiplies the two bodies' restitution; the world is 1 (for the heads), props stay as dead as before
	ci.m_linearDamping = 0.02f;
	ci.m_angularDamping = 0.15f;
	ci.m_linearSleepingThreshold = 4.0f;
	ci.m_angularSleepingThreshold = 0.6f;
	p->body = new btRigidBody( ci );
	p->body->setUserIndex( UI_PROP );
	p->body->setUserPointer( p );
	const float minHalf = btMin( p->half.x, btMin( p->half.y, p->half.z ));
	p->body->setCcdMotionThreshold( minHalf * 0.5f );
	p->body->setCcdSweptSphereRadius( minHalf * 0.4f );
	g_world->addRigidBody( p->body, COLG_PROP, COLG_STATIC | COLG_PROP | COLG_ACTOR );
	// a crate stuck in a wall stays a normal crate
	if( OverlapsStatic( p->body ))
	{
		g_world->removeRigidBody( p->body );
		delete p->body; delete p->motion; delete p->shape; delete p;
		return;
	}
	p->body->forceActivationState( ISLAND_SLEEPING );
	p->body->setDeactivationTime( 0 );
	// the entity is now drawn and collided as a turning brush
	e->pev->solid = SOLID_BBOX;
	e->pev->movetype = MOVETYPE_NONE;	// we move it ourselves
	e->pev->velocity = e->pev->avelocity = g_vecZero;
	e->pev->gravity = 1.0f;
	p->lastOrigin = e->pev->origin + Vector( 1, 0, 0 ); p->lastAngles = e->pev->angles;
	Prop_ToEntity( p );
	g_props.push_back( p );
}

static void World_Init()
{
	World_Free();
	g_mapName = STRING( gpGlobals->mapname );
	if( !LoadMapMeshes())
		return;
	g_cfg = new btDefaultCollisionConfiguration();
	g_disp = new btCollisionDispatcher( g_cfg );
	g_bp = new btDbvtBroadphase();
	g_solver = new btSequentialImpulseConstraintSolver();
	g_world = new btDiscreteDynamicsWorld( g_disp, g_bp, g_solver, g_cfg );
	g_world->getPairCache()->setOverlapFilterCallback( &g_filter );
	g_world->getSolverInfo().m_numIterations = 20;
	g_world->getSolverInfo().m_splitImpulse = 1;
	g_world->setGravity( btVector3( 0, 0, -CVAR_GET_FLOAT( "sv_gravity" )));
	if( !g_models.empty() && g_models[0].shape )
	{
		btRigidBody::btRigidBodyConstructionInfo ci( 0, new btDefaultMotionState(), g_models[0].shape );
		ci.m_friction = 0.8f;
		ci.m_restitution = 1.0f;	// the bounce is the prop's own restitution (heads bounce like gibs)
		g_worldBody = new btRigidBody( ci );
		g_worldBody->setUserIndex( UI_BRUSH );
		g_world->addRigidBody( g_worldBody, COLG_STATIC, COLG_PROP );
	}
	int n = 0;
	for( int i = 1; i < gpGlobals->maxEntities; i++ )
	{
		edict_t *ed = INDEXENT( i );
		if( !ed || ed->free ) continue;
		CBaseEntity *e = CBaseEntity::Instance( ed );
		if( e && WantProp( e )) { Prop_Add( e ); n++; }
		else if( e && ( FClassnameIs( e->pev, "gore_head" ) || FClassnameIs( e->pev, "gib" )))
		{
			extern void Gore_HeadPhysics( CBaseEntity *pHead ); // a severed head or a picked-up gib from a saved game
			Gore_HeadPhysics( e );
		}
	}
	ALERT( at_console, "physics props: %d of %d candidates\n", (int)g_props.size(), n );
}

// ---------------------------------------------------------------------------
// kinematic things that move in the level
static void UpdateKinematic( float dt )
{
	std::map<int, bool> seenB, seenA;
	for( int i = 1; i < gpGlobals->maxEntities; i++ )
	{
		edict_t *ed = INDEXENT( i );
		if( !ed || ed->free ) continue;
		entvars_t *pev = &ed->v;
		if( FBitSet( pev->flags, FL_KILLME )) continue;
		CBaseEntity *e = CBaseEntity::Instance( ed );
		if( !e ) continue;
		// solid brush entities (doors, lifts, walls, breakables that stay)
		int mi = ( pev->solid == SOLID_BSP || pev->solid == SOLID_BBOX ) && !FBitSet( pev->effects, EF_NODRAW ) ? BrushModelNumber( e ) : -1;
		if( mi > 0 && mi < (int)g_models.size() && g_models[mi].shape && !PropFor( e ))
		{
			btRigidBody *&b = g_brushBodies[i];
			btTransform t( BasisFromAngles( pev->angles ), Bt( pev->origin ));
			if( !b )
			{
				btRigidBody::btRigidBodyConstructionInfo ci( 0, new btDefaultMotionState( t ), g_models[mi].shape );
				ci.m_friction = 0.7f;
				ci.m_restitution = 1.0f;
				b = new btRigidBody( ci );
				b->setCollisionFlags( b->getCollisionFlags() | btCollisionObject::CF_KINEMATIC_OBJECT );
				b->setActivationState( DISABLE_DEACTIVATION );
				b->setUserIndex( UI_BRUSH ); b->setUserIndex2( i );
				g_world->addRigidBody( b, COLG_STATIC, COLG_PROP );
			}
			else
			{
				btTransform old; b->getMotionState()->getWorldTransform( old );
				b->getMotionState()->setWorldTransform( t );
				b->setWorldTransform( t );
				b->setLinearVelocity( dt > 0 ? ( t.getOrigin() - old.getOrigin()) / dt : btVector3( 0, 0, 0 ));
			}
			seenB[i] = true;
			continue;
		}
		// players and live monsters: boxes
		bool actor = ( e->IsPlayer() && e->IsAlive()) || ( FBitSet( pev->flags, FL_MONSTER ) && pev->deadflag == DEAD_NO && pev->health > 0 && pev->solid != SOLID_NOT );
		if( actor && pev->solid != SOLID_NOT )
		{
			Vector half = ( pev->maxs - pev->mins ) * 0.5f;
			Vector c = pev->origin + ( pev->mins + pev->maxs ) * 0.5f;
			half.x += 2.0f; half.y += 2.0f;	// a little wider: walking into a box pushes it
			btRigidBody *&b = g_actorBodies[i];
			if( b && ( g_actorSize[i] - half ).Length() > 1.0f )
			{
				g_world->removeRigidBody( b ); delete b->getMotionState(); delete b->getCollisionShape(); delete b; b = NULL;
			}
			btTransform t( btMatrix3x3::getIdentity(), Bt( c ));
			if( !b )
			{
				btBoxShape *s = new btBoxShape( btVector3( btMax( 2.0f, half.x ), btMax( 2.0f, half.y ), btMax( 2.0f, half.z )));
				btRigidBody::btRigidBodyConstructionInfo ci( 0, new btDefaultMotionState( t ), s );
				ci.m_friction = 0.5f;
				b = new btRigidBody( ci );
				b->setCollisionFlags( b->getCollisionFlags() | btCollisionObject::CF_KINEMATIC_OBJECT );
				b->setActivationState( DISABLE_DEACTIVATION );
				b->setUserIndex( UI_ACTOR ); b->setUserIndex2( i );
				g_world->addRigidBody( b, COLG_ACTOR, COLG_PROP );
				g_actorSize[i] = half;
			}
			else
			{
				b->getMotionState()->setWorldTransform( t );
				b->setWorldTransform( t );
				b->setLinearVelocity( Bt( pev->velocity ));
			}
			seenA[i] = true;
		}
	}
	for( auto it = g_brushBodies.begin(); it != g_brushBodies.end(); )
	{
		if( !seenB.count( it->first ) && it->second ) { g_world->removeRigidBody( it->second ); delete it->second->getMotionState(); delete it->second; it = g_brushBodies.erase( it ); }
		else ++it;
	}
	for( auto it = g_actorBodies.begin(); it != g_actorBodies.end(); )
	{
		if( !seenA.count( it->first ) && it->second ) { g_world->removeRigidBody( it->second ); delete it->second->getMotionState(); delete it->second->getCollisionShape(); delete it->second; g_actorSize.erase( it->first ); it = g_actorBodies.erase( it ); }
		else ++it;
	}
}

static const char *ImpactSound( int mat )
{
	static char buf[64];
	switch( mat )
	{
	case matFlesh: snprintf( buf, sizeof( buf ), "debris/flesh%d.wav", RANDOM_LONG( 1, 7 )); break;
	case matMetal: snprintf( buf, sizeof( buf ), "debris/metal%d.wav", RANDOM_LONG( 1, 3 )); break;
	case matCinderBlock: snprintf( buf, sizeof( buf ), "debris/concrete%d.wav", RANDOM_LONG( 1, 3 )); break;
	default: snprintf( buf, sizeof( buf ), "debris/wood%d.wav", RANDOM_LONG( 1, 3 )); break;
	}
	return buf;
}

void Phys_Precache()
{
	for( int i = 1; i <= 3; i++ )
	{
		char s[64];
		snprintf( s, sizeof( s ), "debris/metal%d.wav", i ); PRECACHE_SOUND( STRING( ALLOC_STRING( s )));
		snprintf( s, sizeof( s ), "debris/concrete%d.wav", i ); PRECACHE_SOUND( STRING( ALLOC_STRING( s )));
		snprintf( s, sizeof( s ), "debris/wood%d.wav", i ); PRECACHE_SOUND( STRING( ALLOC_STRING( s )));
	}
	for( int i = 1; i <= 7; i++ ) // severed heads
	{
		char s[64];
		snprintf( s, sizeof( s ), "debris/flesh%d.wav", i ); PRECACHE_SOUND( STRING( ALLOC_STRING( s )));
	}
}

// ServerActivate: build the physics for the new level once it is running
void Phys_LevelStart()
{
	g_wantInit = true;
	g_initTime = gpGlobals->time + 0.3f;
}

void Phys_StartFrame()
{
	if( phys_props.value <= 0 )
	{
		if( g_world ) World_Free();
		return;
	}
	if( g_wantInit && gpGlobals->time >= g_initTime )
	{
		g_wantInit = false;
		World_Init();
		g_lastTime = gpGlobals->time;
	}
	if( !g_world || g_mapName != STRING( gpGlobals->mapname ))
		return;
	double dt = gpGlobals->time - g_lastTime;
	g_lastTime = gpGlobals->time;
	if( dt <= 0 ) return;
	if( dt > 0.1 ) dt = 0.1;

	// gone props
	for( size_t i = 0; i < g_props.size(); )
	{
		Prop *p = g_props[i];
		CBaseEntity *e = p->h;
		if( !e || e->pev->solid == SOLID_NOT || FBitSet( e->pev->effects, EF_NODRAW ) || FBitSet( e->pev->flags, FL_KILLME ))
		{
			g_world->removeRigidBody( p->body ); delete p->body; delete p->motion; delete p->shape; delete p;
			g_props.erase( g_props.begin() + i );
			continue;
		}
		i++;
	}

	UpdateKinematic( (float)dt );
	g_world->setGravity( btVector3( 0, 0, -CVAR_GET_FLOAT( "sv_gravity" )));

	const float g = CVAR_GET_FLOAT( "sv_gravity" );
	for( Prop *p : g_props )
	{
		btRigidBody *b = p->body;
		if( p->carried )
		{
			// held: a stiff spring to the point in front of the carrier, turning with his view
			CBaseEntity *c = CBaseEntity::Instance( p->carrier );
			if( !c ) { p->carried = false; continue; }
			b->activate( true );
			btVector3 pos = b->getCenterOfMassPosition();
			btVector3 v = ( Bt( p->carryTarget ) - pos ) * 14.0f + Bt( c->pev->velocity ) * 0.5f;
			if( v.length() > 1000.0f ) v = v.normalized() * 1000.0f;
			b->setLinearVelocity( v );
			// keep its yaw relative to the view, level it out slowly
			btMatrix3x3 R = b->getWorldTransform().getBasis();
			Vector want( 0, c->pev->v_angle.y + p->carryYawOfs, 0 );
			btQuaternion qc, qw; R.getRotation( qc ); BasisFromAngles( want ).getRotation( qw );
			if( qc.dot( qw ) < 0 ) qw = -qw;
			btQuaternion dq = qw * qc.inverse();
			btVector3 axis = dq.getAxis(); float angle = dq.getAngle();
			if( angle > SIMD_PI ) angle -= SIMD_2_PI;
			b->setAngularVelocity( axis * angle * 6.0f );
			b->setGravity( btVector3( 0, 0, 0 ));
			continue;
		}
		b->setGravity( btVector3( 0, 0, -g ));
		btVector3 c = b->getCenterOfMassPosition();
		const int cont = UTIL_PointContents( Vec( c ));
		if( !b->isActive())
		{
			// a floating prop asleep under the surface (placed there by the level - c1a4g's
			// waste barrels) wakes up and rises
			const int below = UTIL_PointContents( Vec( c ) - Vector( 0, 0, p->half.z ));
			if( p->floats && ( cont == CONTENTS_WATER || cont == CONTENTS_SLIME || below == CONTENTS_WATER || below == CONTENTS_SLIME ))
				b->activate( true );
			else if( !p->carried && !p->studio && gpGlobals->time >= p->nextAirCheck )
			{
				// a prop that fell asleep in the air (the level's own pushables settle at the
				// start before the physics takes them over - two of c1a4g's barrels hung over
				// the slime) falls again: nothing under its middle or its four lower corners
				p->nextAirCheck = gpGlobals->time + 1.0f + RANDOM_FLOAT( 0, 0.5f );
				CBaseEntity *e = p->h;
				int hits = 0;
				const Vector mid = Vec( c );
				const float dz = p->half.z + 6.0f;
				const Vector offs[5] = { Vector( 0, 0, 0 ), Vector( p->half.x * 0.8f, p->half.y * 0.8f, 0 ), Vector( -p->half.x * 0.8f, p->half.y * 0.8f, 0 ),
					Vector( p->half.x * 0.8f, -p->half.y * 0.8f, 0 ), Vector( -p->half.x * 0.8f, -p->half.y * 0.8f, 0 ) };
				for( const Vector &o : offs )
				{
					TraceResult tr;
					UTIL_TraceLine( mid + o, mid + o - Vector( 0, 0, dz ), ignore_monsters, e ? e->edict() : NULL, &tr );
					if( tr.flFraction < 1.0f ) hits++;
				}
				bool onProp = false;
				for( Prop *q : g_props )
					if( q != p && ( Vec( q->body->getCenterOfMassPosition()) - mid ).Length() < p->half.z + q->half.z + 8.0f && q->body->getCenterOfMassPosition().z() < c.z()) { onProp = true; break; }
				if( !hits && !onProp )
					b->activate( true );
				else
					continue;
			}
			else
				continue;
		}
		// water
		// a floating prop never falls asleep in a liquid: the level's currents (trigger_push in
		// the water - c1a4g's waste channels) keep it drifting along like in Half-Life
		if( p->floats )
		{
			const bool wet = cont == CONTENTS_WATER || cont == CONTENTS_SLIME
				|| UTIL_PointContents( Vec( c ) - Vector( 0, 0, p->half.z )) == CONTENTS_WATER
				|| UTIL_PointContents( Vec( c ) - Vector( 0, 0, p->half.z )) == CONTENTS_SLIME;
			if( wet ) b->setActivationState( DISABLE_DEACTIVATION );
			else if( b->getActivationState() == DISABLE_DEACTIVATION ) b->forceActivationState( ACTIVE_TAG );
		}
		if( cont == CONTENTS_WATER || cont == CONTENTS_SLIME )
		{
			if( p->floats )
			{
				// float up to the surface, bobbing: the lift follows how much of it is under
				// (sampled at 6 heights) - it rides about 60% under, like a real barrel, high
				// enough to be carried over a channel's lip by the current
				int under = 0;
				for( int k = 0; k < 6; k++ )
					if( UTIL_PointContents( Vec( c ) + Vector( 0, 0, p->half.z * ( -1.0f + ( k + 0.5f ) / 3.0f ))) == cont ) under++;
				b->applyCentralForce( btVector3( 0, 0, p->mass * g * 1.7f * ( under / 6.0f )));
				// calm bobbing: the slime holds it (it was springing up and down 40 units)
				btVector3 lv = b->getLinearVelocity();
				lv.setZ( lv.z() * 0.9f );
				b->setLinearVelocity( lv );
			}
			b->setDamping( p->floats ? 0.35f : 0.9f, p->floats ? 0.6f : 0.9f );	// floaters drift with the current
		}
		else
			b->setDamping( 0.02f, 0.15f );
	}

	g_world->stepSimulation( (btScalar)dt, 6, 1.0f / 120.0f );

	// impact sounds
	const int nm = g_disp->getNumManifolds();
	for( int i = 0; i < nm; i++ )
	{
		btPersistentManifold *m = g_disp->getManifoldByIndexInternal( i );
		const btCollisionObject *a = m->getBody0(), *bb = m->getBody1();
		Prop *p = a->getUserIndex() == UI_PROP ? (Prop *)a->getUserPointer() : bb->getUserIndex() == UI_PROP ? (Prop *)bb->getUserPointer() : NULL;
		if( !p || p->carried || gpGlobals->time < p->nextSound ) continue;
		float imp = 0;
		for( int k = 0; k < m->getNumContacts(); k++ ) imp = btMax( imp, m->getContactPoint( k ).getAppliedImpulse());
		const float speedImp = imp / p->mass;
		if( speedImp > 40.0f )
		{
			CBaseEntity *e = p->h;
			if( e )
			{
				float vol = btClamped( speedImp / 250.0f, 0.25f, 1.0f );
				EMIT_SOUND_DYN( e->edict(), CHAN_BODY, ImpactSound( p->material ), vol, ATTN_NORM, 0, RANDOM_LONG( 90, 110 ));
				if( p->material == matFlesh && m->getNumContacts() > 0 )
				{
					extern void Gore_HeadImpact( CBaseEntity *pHead, const Vector &pos, float speed );
					const btManifoldPoint &cp = m->getContactPoint( 0 );
					Gore_HeadImpact( e, Vec( a == p->body ? cp.getPositionWorldOnB() : cp.getPositionWorldOnA()), speedImp );
				}
			}
			p->nextSound = gpGlobals->time + 0.25f;
		}
	}

	for( Prop *p : g_props )
	{
		if( p->body->isActive() || p->carried )
		{
			Prop_ToEntity( p );
			Prop_Triggers( p );
		}
		else
		{
			// asleep: it hasn't moved, so it is still in the triggers it was in
			for( auto &kv : p->inTriggers )
				if( gpGlobals->time - kv.second < 0.5f ) kv.second = gpGlobals->time;
		}
		// fell out of the level: stop
		if( p->body->getCenterOfMassPosition().z() < -16000 )
		{
			p->body->setLinearVelocity( btVector3( 0, 0, 0 ));
			p->body->forceActivationState( ISLAND_SLEEPING );
		}
	}

	if( phys_debug.value > 0 )
	{
		static float next;
		if( gpGlobals->time > next )
		{
			next = gpGlobals->time + 1.0f;
			int act = 0; for( Prop *p : g_props ) act += p->body->isActive();
			ALERT( at_console, "phys: %d props (%d awake), %d brushes, %d actors\n", (int)g_props.size(), act, (int)g_brushBodies.size(), (int)g_actorBodies.size());
		}
	}
}

// ---------------------------------------------------------------------------
// pushes
bool Phys_IsProp( CBaseEntity *e ) { return g_world && PropFor( e ) != NULL; }
bool Phys_Ready() { return g_world != NULL && g_mapName == STRING( gpGlobals->mapname ); }

// A studio model entity as a ball (severed heads, ultimate_gore.cpp): center is the ball's
// centre in model space, vel/avel the starting speed (avel in degrees per second).
// slows a prop down (a head rolling on the floor: it isn't round, it stops soon)
// in water: thick drag and a slow sink (a severed head in a pool)
void Phys_WaterDrag( CBaseEntity *e )
{
	Prop *p = g_world ? PropFor( e ) : NULL;
	if( !p || p->carried ) return;
	btVector3 v = p->body->getLinearVelocity() * 0.6f;
	if( v.z() < -60.0f ) v.setZ( -60.0f );
	p->body->setLinearVelocity( v );
	p->body->setAngularVelocity( p->body->getAngularVelocity() * 0.6f );
	p->body->activate( true );
}
void Phys_Drag( CBaseEntity *e, float linear, float angular )
{
	Prop *p = g_world ? PropFor( e ) : NULL;
	if( !p || p->carried ) return;
	p->body->setLinearVelocity( p->body->getLinearVelocity() * linear );
	p->body->setAngularVelocity( p->body->getAngularVelocity() * angular );
}

// takes an entity out of the physics world, keeps it where it is (a carried severed head
// let go becomes a gib again); its speed and spin (degrees/s) are returned
void Phys_RemoveProp( CBaseEntity *e, Vector *pVel, Vector *pAVel )
{
	if( !g_world || !e ) return;
	for( size_t i = 0; i < g_props.size(); i++ )
	{
		Prop *p = g_props[i];
		if( (CBaseEntity *)p->h != e ) continue;
		Prop_ToEntity( p );
		if( pVel ) *pVel = Vec( p->body->getLinearVelocity());
		if( pAVel )
		{
			const btVector3 w = p->body->getAngularVelocity() * ( 180.0f / SIMD_PI );
			*pAVel = Vector( w.y(), w.z(), w.x());
		}
		g_world->removeRigidBody( p->body );
		delete p->body; delete p->motion; delete p->shape; delete p;
		g_props.erase( g_props.begin() + i );
		return;
	}
}

// a monster that just died (or lost its head): its box leaves the physics world now, not
// at the next update - a head spawned inside it would be shot out of it
void Phys_RemoveActor( CBaseEntity *e )
{
	if( !g_world || !e ) return;
	auto it = g_actorBodies.find( e->entindex());
	if( it == g_actorBodies.end() || !it->second ) return;
	g_world->removeRigidBody( it->second ); delete it->second->getMotionState(); delete it->second->getCollisionShape(); delete it->second;
	g_actorSize.erase( it->first );
	g_actorBodies.erase( it );
}

bool Phys_AddModelProp( CBaseEntity *e, const Vector &center, float radius, float mass, int material, const Vector &vel, const Vector &avel )
{
	if( !Phys_Ready() || !e || PropFor( e ))
		return false;
	Prop *p = new Prop();
	p->h = e;
	p->studio = true;
	p->radius = radius;
	p->center = center;
	p->half = Vector( radius, radius, radius );
	p->mass = mass;
	p->material = material;
	p->floats = true;		// a severed head floats up to the surface (Project: Ultimate)
	p->shape = new btSphereShape( radius );
	p->shape->setMargin( 0.5f );
	Vector ang = e->pev->angles; ang.x = -ang.x;	// studio pitch
	btMatrix3x3 R = BasisFromAngles( ang );
	p->motion = new btDefaultMotionState( btTransform( R, Bt( e->pev->origin ) + R * Bt( center )));
	btVector3 inertia; p->shape->calculateLocalInertia( mass, inertia );
	btRigidBody::btRigidBodyConstructionInfo ci( mass, p->motion, p->shape, inertia );
	ci.m_friction = 0.8f;
	// like a Half-Life gib (MOVETYPE_BOUNCE, friction 0.55): it tumbles through the air,
	// bounces back off walls and the floor at ~45% speed, doesn't roll like a ball but
	// slides to a stop, and then lies upright (Phys_GibSettle, like CGib::BounceGibTouch)
	ci.m_friction = 0.6f;
	ci.m_rollingFriction = 1.2f;	// rolls a little after it lands, then stops (Half-Life FX)
	ci.m_spinningFriction = 0.5f;
	ci.m_restitution = 0.4f;
	ci.m_linearDamping = 0.0f;
	ci.m_angularDamping = 0.1f;
	ci.m_linearSleepingThreshold = 3.0f;
	ci.m_angularSleepingThreshold = 0.5f;
	p->body = new btRigidBody( ci );
	p->body->setUserIndex( UI_PROP );
	p->body->setUserPointer( p );
	p->body->setCcdMotionThreshold( radius * 0.5f );
	p->body->setCcdSweptSphereRadius( radius * 0.4f );
	// heads and gibs: the world, brushes and other props - not the player or monsters (you walk
	// over them, they don't get kicked about or lift on your feet; Half-Life gibs don't block)
	g_world->addRigidBody( p->body, COLG_PROP, COLG_STATIC | COLG_PROP );
	p->body->setLinearVelocity( Bt( vel ));
	p->body->setAngularVelocity( Bt( avel ) * ( SIMD_PI / 180.0f ));
	p->body->activate( true );
	e->pev->solid = SOLID_TRIGGER;	// not solid to the player and monsters either (shots reach it via Gore_ShotHitsGibs)
	e->pev->movetype = MOVETYPE_NONE;
	e->pev->velocity = e->pev->avelocity = g_vecZero;
	p->lastOrigin = e->pev->origin + Vector( 1, 0, 0 ); p->lastAngles = e->pev->angles;
	Prop_ToEntity( p );
	g_props.push_back( p );
	return true;
}

// a studio model entity as a box (the G-Man's briefcase, gman.cpp): its origin is the box's
// centre, half its size
bool Phys_AddModelBox( CBaseEntity *e, const Vector &half, float mass, int material, const Vector &vel, const Vector &avel )
{
	if( !Phys_Ready() || !e || PropFor( e ))
		return false;
	Prop *p = new Prop();
	p->h = e;
	p->studio = true;
	const float radius = Q_min( half.x, Q_min( half.y, half.z ));
	p->radius = radius;
	p->center = g_vecZero;
	p->half = half;
	p->mass = mass;
	p->material = material;
	p->floats = false;	// metal: it sinks
	p->shape = new btBoxShape( Bt( half ));
	p->shape->setMargin( 0.5f );
	Vector ang = e->pev->angles; ang.x = -ang.x;	// studio pitch
	btMatrix3x3 R = BasisFromAngles( ang );
	p->motion = new btDefaultMotionState( btTransform( R, Bt( e->pev->origin )));
	btVector3 inertia; p->shape->calculateLocalInertia( mass, inertia );
	btRigidBody::btRigidBodyConstructionInfo ci( mass, p->motion, p->shape, inertia );
	ci.m_friction = 0.8f;
	// like a Half-Life gib (MOVETYPE_BOUNCE, friction 0.55): it tumbles through the air,
	// bounces back off walls and the floor at ~45% speed, doesn't roll like a ball but
	// slides to a stop, and then lies upright (Phys_GibSettle, like CGib::BounceGibTouch)
	ci.m_friction = 0.6f;
	ci.m_rollingFriction = 0.0f;
	ci.m_spinningFriction = 0.5f;
	ci.m_restitution = 0.25f;
	ci.m_linearDamping = 0.0f;
	ci.m_angularDamping = 0.1f;
	ci.m_linearSleepingThreshold = 3.0f;
	ci.m_angularSleepingThreshold = 0.5f;
	p->body = new btRigidBody( ci );
	p->body->setUserIndex( UI_PROP );
	p->body->setUserPointer( p );
	p->body->setCcdMotionThreshold( radius * 0.5f );
	p->body->setCcdSweptSphereRadius( radius * 0.4f );
	// heads and gibs: the world, brushes and other props - not the player or monsters (you walk
	// over them, they don't get kicked about or lift on your feet; Half-Life gibs don't block)
	g_world->addRigidBody( p->body, COLG_PROP, COLG_STATIC | COLG_PROP );
	p->body->setLinearVelocity( Bt( vel ));
	p->body->setAngularVelocity( Bt( avel ) * ( SIMD_PI / 180.0f ));
	p->body->activate( true );
	e->pev->solid = SOLID_TRIGGER;	// not solid to the player and monsters either (shots reach it via Gore_ShotHitsGibs)
	e->pev->movetype = MOVETYPE_NONE;
	e->pev->velocity = e->pev->avelocity = g_vecZero;
	p->lastOrigin = e->pev->origin + Vector( 1, 0, 0 ); p->lastAngles = e->pev->angles;
	Prop_ToEntity( p );
	g_props.push_back( p );
	return true;
}

// the ball's speed (for blood trails)
float Phys_Speed( CBaseEntity *e )
{
	Prop *p = PropFor( e );
	return p && p->body ? p->body->getLinearVelocity().length() : 0.0f;
}
bool Phys_IsCarried( CBaseEntity *e )
{
	Prop *p = PropFor( e );
	return p && p->carried;
}

void Phys_Hit( CBaseEntity *e, const Vector &pos, const Vector &dir, float dmg )
{
	Prop *p = g_world ? PropFor( e ) : NULL;
	if( !p || p->carried ) return;
	p->body->activate( true );
	const float imp = btMin( dmg * 30.0f, p->mass * 400.0f );
	p->body->applyImpulse( Bt( dir.Normalize()) * imp, Bt( pos ) - p->body->getCenterOfMassPosition());
}

void Phys_Explosion( const Vector &pos, float radius, float dmg )
{
	if( !g_world || radius <= 0 ) return;
	for( Prop *p : g_props )
	{
		if( p->carried ) continue;
		btVector3 c = p->body->getCenterOfMassPosition();
		btVector3 d = c - Bt( pos );
		float dist = d.length();
		if( dist > radius ) continue;
		TraceResult tr;
		UTIL_TraceLine( pos, Vec( c ), ignore_monsters, NULL, &tr );
		if( tr.flFraction < 1.0f && tr.pHit != ( (CBaseEntity *)p->h )->edict()) continue;
		d = dist > 1 ? d / dist : btVector3( 0, 0, 1 );
		d.setZ( d.z() + 0.35f ); d.normalize();
		float dv = btMin( dmg * 5.0f * ( 1.0f - dist / radius ), 900.0f );
		p->body->activate( true );
			// off-centre so it spins
		btVector3 ofs( RANDOM_FLOAT( -1, 1 ) * p->half.x * 0.5f, RANDOM_FLOAT( -1, 1 ) * p->half.y * 0.5f, RANDOM_FLOAT( -1, 1 ) * p->half.z * 0.5f );
		p->body->applyImpulse( d * dv * p->mass, ofs );
	}
}

// carrying (ultimate_carry.cpp)
bool Phys_Carry( CBaseEntity *e, CBaseEntity *pCarrier )
{
	Prop *p = g_world ? PropFor( e ) : NULL;
	if( !p ) return false;
	p->carried = true;
	p->carrier = pCarrier->edict();
	p->carryTarget = Vec( p->body->getCenterOfMassPosition());
	Vector ang = AnglesFromBasis( p->body->getWorldTransform().getBasis());
	p->carryYawOfs = UTIL_AngleMod( ang.y - pCarrier->pev->v_angle.y );
	p->body->activate( true );
	return true;
}
void Phys_CarryTarget( CBaseEntity *e, const Vector &target )
{
	Prop *p = g_world ? PropFor( e ) : NULL;
	if( p ) p->carryTarget = target;
}
void Phys_Release( CBaseEntity *e, const Vector &vel, bool thrown )
{
	Prop *p = g_world ? PropFor( e ) : NULL;
	if( !p ) return;
	p->carried = false;
	p->carrier = NULL;
	p->body->setGravity( btVector3( 0, 0, -CVAR_GET_FLOAT( "sv_gravity" )));
	p->body->setLinearVelocity( Bt( vel ));
	if( thrown )
		p->body->setAngularVelocity( btVector3( RANDOM_FLOAT( -4, 4 ), RANDOM_FLOAT( -4, 4 ), RANDOM_FLOAT( -2, 2 )));
	p->body->activate( true );
}
Vector Phys_Center( CBaseEntity *e )
{
	Prop *p = g_world ? PropFor( e ) : NULL;
	if( p ) return Vec( p->body->getCenterOfMassPosition());
	return ( e->pev->absmin + e->pev->absmax ) * 0.5f;
}
// puts a prop's centre at pos, at rest (a severed head that got into a wall goes back out)
void Phys_SetCenter( CBaseEntity *e, const Vector &pos )
{
	Prop *p = g_world ? PropFor( e ) : NULL;
	if( !p ) return;
	btTransform t = p->body->getWorldTransform();
	t.setOrigin( Bt( pos ));
	p->body->setWorldTransform( t );
	p->motion->setWorldTransform( t );
	p->body->setLinearVelocity( btVector3( 0, 0, 0 ));
	p->body->setAngularVelocity( btVector3( 0, 0, 0 ));
	p->body->activate( true );
	Prop_ToEntity( p );
}

// A gib-like prop that has come to rest on the floor lies the way a Half-Life gib does:
// pitch and roll back to 0 (a severed head stands on its neck), only its yaw kept, and
// still. Returns true when it settled.
bool Phys_GibSettle( CBaseEntity *e, bool upright, float maxSpeed )
{
	Prop *p = g_world ? PropFor( e ) : NULL;
	if( !p || p->carried || !p->studio ) return false;
	if( p->body->getLinearVelocity().length() > maxSpeed ) return false;
	const Vector c = Vec( p->body->getCenterOfMassPosition());
	TraceResult tr;
	UTIL_TraceLine( c, c - Vector( 0, 0, p->radius + 6.0f ), ignore_monsters, e->edict(), &tr );
	if( tr.flFraction >= 1.0f || tr.fStartSolid || tr.vecPlaneNormal.z < 0.7f ) return false;
	if( upright )
	{
		const Vector ang = AnglesFromBasis( p->body->getWorldTransform().getBasis());
		btTransform t( BasisFromAngles( Vector( 0, ang.y, 0 )), Bt( Vector( c.x, c.y, tr.vecEndPos.z + p->radius )));
		p->body->setWorldTransform( t );
		p->motion->setWorldTransform( t );
	}
	p->body->setLinearVelocity( btVector3( 0, 0, 0 ));
	p->body->setAngularVelocity( btVector3( 0, 0, 0 ));
	p->body->forceActivationState( ISLAND_SLEEPING );
	Prop_ToEntity( p );
	return true;
}

// developer: turns a prop so that its model axis "local" points along "dir" (gore_flip)
void Phys_PointAxis( CBaseEntity *e, const Vector &local, const Vector &dir )
{
	Prop *p = g_world ? PropFor( e ) : NULL;
	if( !p ) return;
	btTransform t = p->body->getWorldTransform();
	btVector3 cur = ( t.getBasis() * Bt( local )).normalized(), want = Bt( dir ).normalized();
	btVector3 axis = cur.cross( want );
	const float s = axis.length(), c = cur.dot( want );
	if( s > 1e-4f )
	{
		btQuaternion q( axis / s, btAtan2( s, c ));
		t.setBasis( btMatrix3x3( q ) * t.getBasis());
		p->body->setWorldTransform( t );
		p->motion->setWorldTransform( t );
	}
	p->body->setLinearVelocity( btVector3( 0, 0, 0 ));
	p->body->setAngularVelocity( btVector3( 0, 0, 0 ));
	Prop_ToEntity( p );
}
Vector Phys_Size( CBaseEntity *e )
{
	Prop *p = g_world ? PropFor( e ) : NULL;
	if( p ) return p->half * 2.0f;
	return e->pev->size;
}

// developer: phys_put x y z - moves the prop nearest to the player to (x y z), awake
static void Phys_PutCmd()
{
	CBaseEntity *pl = UTIL_PlayerByIndex( 1 );
	if( !pl || !g_world || CMD_ARGC() < 4 ) return;
	Prop *best = NULL; float bd = 1e9f;
	for( Prop *p : g_props )
	{
		if( p->studio ) continue;
		float d = ( Vec( p->body->getCenterOfMassPosition()) - pl->pev->origin ).Length();
		if( d < bd ) { bd = d; best = p; }
	}
	if( !best ) return;
	btTransform t = best->body->getWorldTransform();
	t.setOrigin( btVector3( atof( CMD_ARGV( 1 )), atof( CMD_ARGV( 2 )), atof( CMD_ARGV( 3 ))));
	best->body->setWorldTransform( t ); best->motion->setWorldTransform( t );
	best->body->setLinearVelocity( btVector3( 0, 0, 0 ));
	best->body->activate( true );
	ALERT( at_console, "phys_put: moved a %s\n", STRING( best->h->pev->classname ));
}

// developer: phys_kick [speed] - throws the prop nearest to the player up and away, spinning
static void Phys_KickCmd()
{
	CBaseEntity *pl = UTIL_PlayerByIndex( 1 );
	if( !pl || !g_world ) return;
	Prop *best = NULL; float bd = 1e9f;
	for( Prop *p : g_props )
	{
		float d = ( Vec( p->body->getCenterOfMassPosition()) - pl->pev->origin ).Length();
		if( d < bd ) { bd = d; best = p; }
	}
	if( !best ) { ALERT( at_console, "phys_kick: no props\n" ); return; }
	float sp = CMD_ARGC() > 1 ? atof( CMD_ARGV( 1 )) : 300.0f;
	btVector3 d = best->body->getCenterOfMassPosition() - Bt( pl->pev->origin ); d.setZ( 0 );
	if( d.length2() < 1 ) d = btVector3( 1, 0, 0 );
	d.normalize(); d.setZ( 1.2f );
	best->body->activate( true );
	best->body->setLinearVelocity( d * sp );
	best->body->setAngularVelocity( btVector3( 3, -2, 4 ));
	ALERT( at_console, "phys_kick: prop at %.0f units\n", bd );
}
// developer: phys_where - the nearest prop's centre, angles and the player's position
// dev: phys_scan x0 x1 y z0 z1 - contents along x (every 8) for heights z0..z1 (every 8)
static void Phys_ScanCmd()
{
	if( CMD_ARGC() < 6 ) return;
	float x0 = atof( CMD_ARGV( 1 )), x1 = atof( CMD_ARGV( 2 )), y = atof( CMD_ARGV( 3 )), z0 = atof( CMD_ARGV( 4 )), z1 = atof( CMD_ARGV( 5 ));
	for( float z = z1; z >= z0; z -= 8 )
	{
		char line[256]; int n = 0;
		for( float x = x0; x <= x1 && n < 250; x += 8 )
		{
			int c = UTIL_PointContents( Vector( x, y, z ));
			line[n++] = c == CONTENTS_SOLID ? '#' : c == CONTENTS_SLIME ? '~' : c == CONTENTS_WATER ? 'w' : c == CONTENTS_EMPTY ? '.' : '?';
		}
		line[n] = 0;
		ALERT( at_console, "scan z %5.0f %s\n", z, line );
	}
}
static void Phys_ScanYCmd()
{
	if( CMD_ARGC() < 6 ) return;
	float y0 = atof( CMD_ARGV( 1 )), y1 = atof( CMD_ARGV( 2 )), x = atof( CMD_ARGV( 3 )), z0 = atof( CMD_ARGV( 4 )), z1 = atof( CMD_ARGV( 5 ));
	for( float z = z1; z >= z0; z -= 8 )
	{
		char line[256]; int n = 0;
		for( float y = y0; y <= y1 && n < 250; y += 8 )
		{
			int c = UTIL_PointContents( Vector( x, y, z ));
			line[n++] = c == CONTENTS_SOLID ? '#' : c == CONTENTS_SLIME ? '~' : c == CONTENTS_WATER ? 'w' : c == CONTENTS_EMPTY ? '.' : '?';
		}
		line[n] = 0;
		ALERT( at_console, "scany z %5.0f %s\n", z, line );
	}
}
static void Phys_ListCmd()
{
	int n = 0;
	for( Prop *p : g_props )
	{
		Vector c = Vec( p->body->getCenterOfMassPosition());
		Vector v = Vec( p->body->getLinearVelocity());
		ALERT( at_console, "phys_list %d: %.0f %.0f %.0f vel %.0f %.0f %.0f awake %d\n", n++, c.x, c.y, c.z, v.x, v.y, v.z, p->body->isActive() ? 1 : 0 );
	}
}
static void Phys_WhereCmd()
{
	CBaseEntity *pl = UTIL_PlayerByIndex( 1 );
	if( !pl || !g_world ) return;
	Prop *best = NULL; float bd = 1e9f;
	for( Prop *p : g_props )
	{
		float d = ( Vec( p->body->getCenterOfMassPosition()) - pl->pev->origin ).Length();
		if( d < bd ) { bd = d; best = p; }
	}
	if( !best ) return;
	Vector c = Vec( best->body->getCenterOfMassPosition());
	CBaseEntity *e = best->h;
	ALERT( at_console, "phys_where: prop %.1f %.1f %.1f ang %.0f %.0f %.0f awake %d | player %.1f %.1f %.1f ground %s\n", c.x, c.y, c.z,
		e ? e->pev->angles.x : 0.f, e ? e->pev->angles.y : 0.f, e ? e->pev->angles.z : 0.f, best->body->isActive() ? 1 : 0,
		pl->pev->origin.x, pl->pev->origin.y, pl->pev->origin.z, pl->pev->groundentity ? STRING( pl->pev->groundentity->v.classname ) : "-" );
}
// developer: phys_trace - traces down onto the nearest prop (line and player hull)
static void Phys_TraceCmd()
{
	CBaseEntity *pl = UTIL_PlayerByIndex( 1 );
	if( !pl || !g_world ) return;
	Prop *best = NULL; float bd = 1e9f;
	for( Prop *p : g_props )
	{
		float d = ( Vec( p->body->getCenterOfMassPosition()) - pl->pev->origin ).Length();
		if( d < bd ) { bd = d; best = p; }
	}
	if( !best ) return;
	Vector c = Vec( best->body->getCenterOfMassPosition());
	for( int dy = -16; dy <= 16; dy += 16 )
	{
		TraceResult tr, th;
		Vector a = c + Vector( 0, dy, 100 ), b = c - Vector( 0, -dy, 100 );
		b = c + Vector( 0, dy, -100 );
		UTIL_TraceLine( a, b, ignore_monsters, pl->edict(), &tr );
		UTIL_TraceHull( a, b, ignore_monsters, human_hull, pl->edict(), &th );
		ALERT( at_console, "phys_trace dy %d: line z %.1f hit %s | hull z %.1f hit %s (prop centre z %.1f)\n", dy, tr.vecEndPos.z, tr.pHit ? STRING( tr.pHit->v.classname ) : "-",
			th.vecEndPos.z, th.pHit ? STRING( th.pHit->v.classname ) : "-", c.z );
	}
}
// developer: phys_boom [radius] [damage] - a push-only blast at the nearest prop (no damage)
static void Phys_BoomCmd()
{
	CBaseEntity *pl = UTIL_PlayerByIndex( 1 );
	if( !pl || !g_world ) return;
	Prop *best = NULL; float bd = 1e9f;
	for( Prop *p : g_props )
	{
		float d = ( Vec( p->body->getCenterOfMassPosition()) - pl->pev->origin ).Length();
		if( d < bd ) { bd = d; best = p; }
	}
	if( !best ) return;
	Vector c = Vec( best->body->getCenterOfMassPosition()) + Vector( RANDOM_FLOAT( -10, 10 ), RANDOM_FLOAT( -10, 10 ), -20 );
	Phys_Explosion( c, CMD_ARGC() > 1 ? atof( CMD_ARGV( 1 )) : 250.0f, CMD_ARGC() > 2 ? atof( CMD_ARGV( 2 )) : 100.0f );
	ALERT( at_console, "phys_boom at %.0f %.0f %.0f\n", c.x, c.y, c.z );
}
// dev: ult_fire <targetname> - fires a target as the player would (testing map logic)
static void Ult_FireCmd()
{
	if( CMD_ARGC() < 2 ) return;
	edict_t *pe = INDEXENT( 1 );
	CBaseEntity *pl = pe ? CBaseEntity::Instance( pe ) : NULL;
	FireTargets( CMD_ARGV( 1 ), pl, pl, USE_TOGGLE, 0 );
	ALERT( at_console, "ult_fire %s\n", CMD_ARGV( 1 ));
}
void Phys_AddCommands()
{
	g_engfuncs.pfnAddServerCommand( "ult_fire", Ult_FireCmd );
	{ extern void Ult_UpgradesCmd(); g_engfuncs.pfnAddServerCommand( "ult_upgrades", Ult_UpgradesCmd ); }
	{ extern void Ach_Init(); Ach_Init(); }
	g_engfuncs.pfnAddServerCommand( "phys_boom", Phys_BoomCmd );
	g_engfuncs.pfnAddServerCommand( "phys_trace", Phys_TraceCmd );
	g_engfuncs.pfnAddServerCommand( "phys_where", Phys_WhereCmd );
	g_engfuncs.pfnAddServerCommand( "phys_list", Phys_ListCmd );
	g_engfuncs.pfnAddServerCommand( "phys_scan", Phys_ScanCmd );
	g_engfuncs.pfnAddServerCommand( "phys_scany", Phys_ScanYCmd );
	g_engfuncs.pfnAddServerCommand( "phys_kick", Phys_KickCmd );
	g_engfuncs.pfnAddServerCommand( "phys_put", Phys_PutCmd );
}

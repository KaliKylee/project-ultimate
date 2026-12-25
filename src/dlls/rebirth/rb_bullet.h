// rb_bullet.h - REBIRTH's physical bullet entity ("bullet", cbase.h in REBIRTH):
// a fast projectile with a trail that some REBIRTH monsters fire.
#pragma once
namespace rb {
class CBullet : public CBaseEntity
{
public:
	void Spawn();
	void Precache();

	static void Shoot( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity );
	void Touch( CBaseEntity *pOther );
	void EXPORT Think();
	void EXPORT PreThink();

	int m_iTrail;

	static CBullet *BulletCreate();
};
}

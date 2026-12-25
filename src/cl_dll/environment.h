#pragma once
#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H

#include "wrect.h"
#include "cl_dll.h"
#include "com_model.h"

#include <vector>

class CPartRainDrop;
class CPartWind;

struct ParticleParams
{
	float minSize;
	float maxSize;
	Vector color;
	byte brightness;
	byte renderMode;
	short lightFlag;

	float GetSize() const;
};

struct WeatherData
{
	WeatherData();

	int entIndex;
	int flags;

	short intensity;
	float updatePeriod;
	short distance;

	short minHeight;
	short maxHeight;

	Vector location;

	Vector absmin;
	Vector absmax;

	float updateTime;

	bool IsLocalizedPoint() const;
	bool IsVolume() const;
	bool IsGlobal() const;
	bool AllowIndoors() const;
	bool DistanceIsRadius() const;
	bool NeedsPVSCheck() const;
	float RandomHeight() const;
	bool CanGoThroughBrushEntities() const;
	bool ShouldTraceWater() const;

	Vector GetWeatherOrigin(const Vector& globalWeatherOrigin) const;
	void GetBoundingBox(const Vector& weatherOrigin, Vector& mins, Vector& maxs) const;
	Vector GetRandomOrigin(const Vector& weatherOrigin) const;
};

struct RainData : public WeatherData
{
	RainData();

	ParticleParams raindropParticleParams;
	float raindropStretchY;
	float raindropMinSpeed;
	float raindropMaxSpeed;
	float raindropLife;

	float GetRaindropFallingSpeed() const;

	ParticleParams windParticleParams;
	float windpuffLife;

	ParticleParams splashParticleParams;
	ParticleParams rippleParticleParams;

	bool RaindropsAffectedByWind() const;
	bool WindPuffsAllowed() const;
	bool SplashesAllowed() const;
	bool RipplesAllowed() const;

	model_t* rainSprite;
	model_t* windPuffSprite;
	model_t* splashSprite;
	model_t* rippleSprite;
};

struct SnowData : public WeatherData
{
	SnowData();

	ParticleParams snowflakeParticleParams;
	byte snowflakeInitialBrightness;
	float snowflakeMinSpeed;
	float snowflakeMaxSpeed;
	float snowflakeLife;

	float GetSnowflakeFallingSpeed() const;

	bool SnowflakesAffectedByWind() const;

	model_t* snowSprite;
};

class CEnvironment
{
public:
	CEnvironment() = default;

	float GetOldTime() const { return m_flOldTime; }

	void Initialize();
	void Reset();
	void Clear();
	void Update();

	int MsgFunc_Rain(const char *pszName, int iSize, void *pbuf);
	int MsgFunc_Snow(const char *pszName, int iSize, void *pbuf);
	int MsgFunc_WeatherPos(const char *pszName, int iSize, void *pbuf);

private:
	void RemoveRain(int entIndex);
	void AddRain(const RainData& rainData);
	void RemoveSnow(int entIndex);
	void AddSnow(const SnowData& snowData);

	bool ShouldUpdateWind() const;
	void UpdateWind();
	void UpdateRain(const RainData& rainData);
	void UpdateSnow(const SnowData& snowData);
	void UpdateStorm(float clientTime);
	void SetRainLoop(const char* sample, float volume, bool& playing, float& lastVolume);

	CPartRainDrop* CreateRaindrop(const Vector& vecOrigin, const RainData& rainData);
	CPartWind* CreateWindParticle(const Vector& vecOrigin, const RainData& rainData);
	void CreateSnowFlake(const Vector& vecOrigin, const SnowData& snowData);

	model_t* LoadSprite(const char* spriteName);
private:
	Vector m_vecWeatherOrigin;

	model_t* m_pRainSprite = nullptr;
	model_t* m_pGasPuffSprite = nullptr;
	model_t* m_pRainSplash = nullptr;
	model_t* m_pRipple = nullptr;
	model_t* m_pSnowSprite = nullptr;

	Vector m_vecWind;

	Vector m_vecDesiredWindDirection;

	float m_flDesiredWindSpeed;
	float m_flNextWindChangeTime;

	float m_flOldTime;

	float m_flIdealYaw;
	float m_flWeatherValue;

	std::vector<RainData> m_rains;
	std::vector<SnowData> m_snows;

	// Project: Ultimate: storm - rain sound outside/indoors, lightning + thunder
	float m_flRainSample = 0.0f;	// share of raindrops that found the sky last update (0 = indoors)
	float m_flRainOutside = 0.0f;	// smoothed
	float m_flStormTime = 0.0f;
	float m_flRainVolumeTime = 0.0f;
	bool m_bRainOutPlaying = false, m_bRainInPlaying = false;
	float m_flRainOutVolume = 0.0f, m_flRainInVolume = 0.0f;
	float m_flNextLightning = 0.0f, m_flLightningStart = -100.0f, m_flLightningPower = 0.0f, m_flThunderTime = 0.0f;
	int m_iThunder = 0;

private:
	CEnvironment( const CEnvironment& ) = delete;
	CEnvironment& operator=( const CEnvironment& ) = delete;
};

extern CEnvironment g_Environment;

// Project: Ultimate: lightning flash 0..1 for the sky (gl_sky.cpp)
extern float g_flUltLightning;

#endif

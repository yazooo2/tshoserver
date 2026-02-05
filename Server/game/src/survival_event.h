// Server/game/src/survival_event.h
#pragma once

#include <set>
#include "event.h"

class CHARACTER;

class CSurvivalEvent
{
public:
	static CSurvivalEvent& Instance();

	void Initialize();
	void Destroy();

	void Tick();
	bool IsOpen() const;
	bool CanEnter() const;

	void OnCharacterDead(CHARACTER* ch);
	void OnFinalBossDead();

	bool Join(CHARACTER* ch);

	long GetOrCreateBracketMapIndex(int bracket);

	static bool IsSurvivalInstanceMap(long mapIndex)
	{
		return mapIndex >= (long)MAP_INDEX * 10000L
			&& mapIndex <  (long)(MAP_INDEX + 1) * 10000L;
	}

	int GetBracketByMapIndex(long mapIndex) const;

	bool IsFinalBossOnThisMap(long mapIndex, DWORD raceVnum) const;

	void ForceOpenNow(int openSeconds = OPEN_DURATION);
	void ForceCloseNow();
	void ForceReset();

private:
	CSurvivalEvent();
	~CSurvivalEvent();

	void Open();
	void Close();
	void Finish(bool rewardDone, const char* notice);

	void StartNextWave();
	void SpawnWave(int wave);
	void SpawnFinalBoss();

	const char* GetRegenWaveFileByMap(long mapIndex, int wave) const;
	const char* GetRegenFinalBossFileByMap(long mapIndex) const;

	void RewardWinners();
	void SetFlagOpen(bool on);

	bool HasAnyPcOnMap() const;

	void SendNotice(const char* msg);
	void WarpAllToTown();
	void PurgeEventMobs();

	int  GetBracketByLevel(int level) const;
	long GetBracketMapIndex(int bracket);
	void ResetBracketInstances();

private:
	enum EState
	{
		STATE_CLOSED = 0,
		STATE_OPEN,
		STATE_RUNNING,
		STATE_FINISHED,
	};

	EState m_state;

	unsigned int m_nextCycleTime;
	unsigned int m_openEndTime;
	unsigned int m_nextWaveTime;
	unsigned int m_finishEndTime;
	int m_currentWave;

	LPEVENT m_pkTickEvent;

	long m_instanceMapIndex[4];
	bool m_finalBossSpawned;

	int m_cached_survival_open;
	int m_cached_survival_open_end;
	int m_cached_survival_next_open;

	int m_cached_bracket_open[4];
	int m_cached_bracket_open_end[4];
	
public:
	static const int MAP_INDEX      = 10;
	static const int CENTER_X       = 24500;
	static const int CENTER_Y       = 255600;

	static const int OPEN_DURATION  = 120;
	static const int CYCLE_DURATION = 7200;
	static const int WAVE_COUNT     = 5;
	static const int WAVE_INTERVAL  = 30;

	static const DWORD FINAL_BOSS_VNUM_0 = 4825;
	static const DWORD FINAL_BOSS_VNUM_1 = 4826;
	static const DWORD FINAL_BOSS_VNUM_2 = 4827;
	static const DWORD FINAL_BOSS_VNUM_3 = 4828;

	static const DWORD WAVE_GROUP_1 = 101;
	static const DWORD WAVE_GROUP_2 = 102;
	static const DWORD WAVE_GROUP_3 = 103;
	static const DWORD WAVE_GROUP_4 = 104;

	static const char* REGEN_WAVE_1;
	static const char* REGEN_WAVE_2;
	static const char* REGEN_WAVE_3;
	static const char* REGEN_WAVE_4;
	static const char* REGEN_WAVE_5;

	static const char* REGEN_FINAL_BOSS;
};

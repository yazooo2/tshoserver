#include <map>
#include <vector>
#include <cstdint>
#include <ctime>
#include <string>
#include "event.h"

class CHARACTER;
typedef CHARACTER* LPCHARACTER;

class CWorldBossManager
{
public:
	static CWorldBossManager& Instance();

	void Initialize();
	void Destroy();

	bool SpawnNowAt(CHARACTER* ch, uint32_t bossVnum = 0);
	bool SpawnNow(long x = 0, long y = 0, uint32_t bossVnum = 0);

	void KillIfAlive();
	bool IsAlive() const;

	LPCHARACTER GetBossChar() const;
	uint32_t GetBossVID() const { return m_bossVID; }
	uint32_t GetBossVnum() const { return m_bossVnum; }

	void RegisterTeleporter(LPCHARACTER ch);
	
	void OnDamage(CHARACTER* victim, CHARACTER* attacker, int dam);
	void OnDead(CHARACTER* victim, CHARACTER* killer);

	void PrintInfo(CHARACTER* ch) const;

	void StartUpdateEvent();
	void StopUpdateEvent();
	void SendLiveUpdate();

	void ReturnAllTeleporters(const char* reason);

	struct SRankRow
	{
		uint32_t pid;
		uint64_t damage;
	};
	std::vector<SRankRow> GetTopN(int n) const;

public:
	static const int kMapIndex = 99;
	static const int kChannelOnly = 1;

	static const uint32_t kBossVnumHigh = 4820; // PVE HL (DRAGON BLEU)
	static const uint32_t kBossVnumLow  = 4821; // PVE LOW (Draenor)
	static const uint32_t kBossVnumPvp  = 4822; // PVP (SURA MN)

	static const uint32_t kRewardVnum = 70102;

	static const int kTopN = 5;
	static const int kRewardTopCount = 5;
	static const int kRewardOtherCount = 1;

	static const int kDefaultX = 1189977;
	static const int kDefaultY = 422484;

	static const int kLowMinLevel  = 15;
	static const int kLowMaxLevel  = 60;

	static const int kHighMinLevel = 60;
	static const int kHighMaxLevel = 120;

	static const int kPvpMinLevel  = 60;
	static const int kPvpMaxLevel  = 120;

	bool CanTeleportToWorldBoss(LPCHARACTER ch, std::string* outMsg = NULL) const;

	uint32_t GetActiveBossVnum() const;
public:
	void StartAutoScheduler();
	void StopAutoScheduler();

	int TryAutoSpawn();
	void OnTimeout();

private:
	CWorldBossManager();
	~CWorldBossManager();

	void ResetDamage();
	bool IsAllowedChannel() const;
	void AnnounceSpawn(CHARACTER* boss) const;
	void AnnounceDead(CHARACTER* boss) const;
	void GiveRewards(CHARACTER* boss);

private:
	uint32_t m_bossVID;
	bool m_inReward;
	LPEVENT m_pkUpdateEvent;
	LPEVENT m_pkAutoEvent;
	LPEVENT m_pkDespawnEvent;
	int m_lastAnnounceRemain;
	time_t m_spawnTime;
	int m_lastSpawnDay;
	uint32_t m_bossVnum;
	std::map<uint32_t, uint64_t> m_damageByPID;

	struct SReturnPos
	{
		long x;
		long y;
		long map;
	};
	std::map<uint32_t, SReturnPos> m_returnPosByPID;
};

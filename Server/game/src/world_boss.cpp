#include "stdafx.h"
#include "world_boss.h"
#include "char.h"
#include "char_manager.h"
#include "sectree_manager.h"
#include "desc.h"
#include "desc_manager.h"
#include "utils.h"
#include "locale_service.h"
#include "log.h"
#include "packet.h"
#include "event.h"
#include "questmanager.h"
#include "start_position.h"
#include <ctime>
#include <algorithm>

extern BYTE g_bChannel;
extern int passes_per_sec;

EVENTINFO(worldboss_auto_event_info)
{
	CWorldBossManager* pMgr;
};

EVENTFUNC(worldboss_auto_event)
{
	worldboss_auto_event_info* info = (worldboss_auto_event_info*)event->info;
	if (!info || !info->pMgr)
		return 0;

	int nextSec = info->pMgr->TryAutoSpawn();
	if (nextSec < 1)
		nextSec = 1;
	return PASSES_PER_SEC(nextSec);
}

EVENTINFO(worldboss_despawn_event_info)
{
	CWorldBossManager* pMgr;
};

EVENTFUNC(worldboss_despawn_event)
{
	worldboss_despawn_event_info* info = (worldboss_despawn_event_info*)event->info;
	if (!info || !info->pMgr)
		return 0;

	info->pMgr->OnTimeout();
	return 0;
}

EVENTINFO(worldboss_update_event_info)
{
	CWorldBossManager* pMgr;
};

EVENTFUNC(worldboss_update_event)
{
	worldboss_update_event_info* info = (worldboss_update_event_info*)event->info;
	if (!info || !info->pMgr)
		return 0;

	info->pMgr->SendLiveUpdate();

	return PASSES_PER_SEC(1);
}

EVENTINFO(worldboss_return_delay_event_info)
{
	CWorldBossManager* pMgr;
	char reason[16];
};

EVENTFUNC(worldboss_return_delay_event)
{
	worldboss_return_delay_event_info* info = (worldboss_return_delay_event_info*)event->info;
	if (!info || !info->pMgr)
		return 0;

	info->pMgr->ReturnAllTeleporters(info->reason);
	return 0;
}

CWorldBossManager& CWorldBossManager::Instance()
{
	static CWorldBossManager s;
	return s;
}

CWorldBossManager::CWorldBossManager()
	: m_bossVID(0)
	, m_inReward(false)
	, m_pkUpdateEvent(NULL)
	, m_pkAutoEvent(NULL)
	, m_pkDespawnEvent(NULL)
	, m_lastAnnounceRemain(-1)
	, m_spawnTime(0)
	, m_lastSpawnDay(0)
	, m_bossVnum(0)
{
}

CWorldBossManager::~CWorldBossManager()
{
}

void CWorldBossManager::Initialize()
{
	m_bossVID = 0;
	m_inReward = false;
	m_bossVnum = 0;

	quest::CQuestManager::instance().SetEventFlag("worldboss_tp", 0);

	StartAutoScheduler();
	ResetDamage();
	StopUpdateEvent();
	m_returnPosByPID.clear();
}

void CWorldBossManager::StartAutoScheduler()
{
	if (m_pkAutoEvent)
		return;

	worldboss_auto_event_info* info = AllocEventInfo<worldboss_auto_event_info>();
	info->pMgr = this;
	m_pkAutoEvent = event_create(worldboss_auto_event, info, PASSES_PER_SEC(1));
}

void CWorldBossManager::Destroy()
{
	StopAutoScheduler();
	KillIfAlive();
	ResetDamage();
	StopUpdateEvent();
	m_returnPosByPID.clear();
	quest::CQuestManager::instance().SetEventFlag("worldboss_tp", 0);
}

void CWorldBossManager::ResetDamage()
{
	m_damageByPID.clear();
}

struct SWorldBossSchedule
{
	int wday; // 0=dimanche
	int hour;
	int min;
	uint32_t boss_vnum;
};

static const SWorldBossSchedule s_worldBossSchedule[] =
{
	// Rotation demandé :
	// Lundi   -> Boss PVE HL (4820)
	// Mardi   -> Boss PVP    (4822)
	// Mercredi-> Boss PVE HL (4820)
	// Jeudi   -> Boss PVP    (4822)
	// Vendredi-> Boss PVE LOW(4821)
	// Samedi  -> Boss PVP    (4822)
	// Dimanche-> Boss PVE LOW(4821)
	{1, 20, 31, CWorldBossManager::kBossVnumHigh}, // Lundi
	{2, 05, 49, CWorldBossManager::kBossVnumPvp},  // Mardi
	{3, 05, 52, CWorldBossManager::kBossVnumHigh}, // Mercredi
	{4, 20, 0, CWorldBossManager::kBossVnumPvp},  // Jeudi
	{5, 18, 0, CWorldBossManager::kBossVnumLow}, // Vendredi
	{6, 20, 0, CWorldBossManager::kBossVnumPvp},  // Samedi
	{0, 18, 0, CWorldBossManager::kBossVnumLow},  // Dimanche
};

int CWorldBossManager::TryAutoSpawn()
{
	time_t now = time(nullptr);

	tm lt;
	localtime_r(&now, &lt);

	if (IsAlive())
	{
		return 30;
	}

	const int kGraceSec = 180;

	time_t bestTime = 0;
	uint32_t bestVnum = 0;
	int bestYday = -1;

	for (int dayOff = 0; dayOff <= 7; ++dayOff)
	{
		const int wday = (lt.tm_wday + dayOff) % 7;

		for (size_t i = 0; i < sizeof(s_worldBossSchedule) / sizeof(s_worldBossSchedule[0]); ++i)
		{
			if (s_worldBossSchedule[i].wday != wday)
				continue;

			tm t = lt;
			t.tm_mday += dayOff;
			t.tm_hour = s_worldBossSchedule[i].hour;
			t.tm_min  = s_worldBossSchedule[i].min;
			t.tm_sec  = 0;
			t.tm_isdst = -1;

			time_t tt = mktime(&t);
			if (tt <= 0)
				continue;

			if (dayOff == 0 && tt < now - kGraceSec)
				continue;

			if (bestTime == 0 || tt < bestTime)
			{
				bestTime = tt;
				bestVnum = s_worldBossSchedule[i].boss_vnum;
				bestYday = t.tm_yday;
			}
		}
	}

	if (bestTime == 0 || bestVnum == 0)
		return 60;

	long diff = (long)(bestTime - now);

	if (diff <= 0)
	{
		if (bestYday >= 0 && m_lastSpawnDay == bestYday)
		{
			return 60;
		}

		m_bossVnum = bestVnum;
		SpawnNow(0, 0, m_bossVnum);

		time_t after = time(nullptr);
		tm aft;
		localtime_r(&after, &aft);
		m_lastSpawnDay = aft.tm_yday;

		return 1;
	}

	if (diff < 1) diff = 1;
	if (diff > 3600 * 10) diff = 3600 * 10;
	return (int)diff;
}

bool CWorldBossManager::IsAllowedChannel() const
{
	return true;
}

bool CWorldBossManager::IsAlive() const
{
	if (m_bossVID == 0)
		return false;

	LPCHARACTER ch = CHARACTER_MANAGER::Instance().Find(m_bossVID);
	if (!ch)
		return false;

	if (ch->IsDead())
		return false;

	return true;
}

LPCHARACTER CWorldBossManager::GetBossChar() const
{
	if (m_bossVID == 0)
		return NULL;
	return CHARACTER_MANAGER::Instance().Find(m_bossVID);
}

void CWorldBossManager::StartUpdateEvent()
{
	if (m_pkUpdateEvent)
		return;

	worldboss_update_event_info* info = AllocEventInfo<worldboss_update_event_info>();
	info->pMgr = this;
	m_pkUpdateEvent = event_create(worldboss_update_event, info, PASSES_PER_SEC(1));
}

void CWorldBossManager::StopAutoScheduler()
{
	if (!m_pkAutoEvent)
		return;

	event_cancel(&m_pkAutoEvent);
	m_pkAutoEvent = NULL;
}

void CWorldBossManager::StopUpdateEvent()
{
	if (!m_pkUpdateEvent)
		return;

	event_cancel(&m_pkUpdateEvent);
	m_pkUpdateEvent = NULL;
}

std::vector<CWorldBossManager::SRankRow> CWorldBossManager::GetTopN(int n) const
{
	std::vector<SRankRow> rows;
	rows.reserve(m_damageByPID.size());

	for (std::map<uint32_t, uint64_t>::const_iterator it = m_damageByPID.begin(); it != m_damageByPID.end(); ++it)
	{
		SRankRow r;
		r.pid = it->first;
		r.damage = it->second;
		rows.push_back(r);
	}

	std::sort(rows.begin(), rows.end(),
		[](const SRankRow& a, const SRankRow& b) {
			if (a.damage != b.damage) return a.damage > b.damage;
			return a.pid < b.pid;
		});

	if ((int)rows.size() > n)
		rows.resize(n);

	return rows;
}

void CWorldBossManager::SendLiveUpdate()
{
	if (!IsAlive())
		return;

	LPCHARACTER boss = GetBossChar();
	if (!boss)
		return;

int elapsed = (int)(time(nullptr) - m_spawnTime);
int remain = 1800 - elapsed;

if (remain > 0 && remain % 300 == 0 && remain != m_lastAnnounceRemain)
{
	m_lastAnnounceRemain = remain;

	char buf[128];
	snprintf(buf, sizeof(buf),
		"[WORLD BOSS] - %d minutes restantes",
		remain / 60);
	BroadcastNotice(buf);
}

	const int mapIndex = (int)boss->GetMapIndex();
	if (mapIndex <= 0)
		return;

	std::vector<SRankRow> top = GetTopN(kTopN);

	const DESC_MANAGER::DESC_SET& set = DESC_MANAGER::instance().GetClientSet();
	for (DESC_MANAGER::DESC_SET::const_iterator it = set.begin(); it != set.end(); ++it)
	{
		LPDESC d = *it;
		if (!d)
			continue;

		LPCHARACTER ch = d->GetCharacter();
		if (!ch || !ch->IsPC())
			continue;

		if ((int)ch->GetMapIndex() != mapIndex)
			continue;

		const uint32_t pid = (uint32_t)ch->GetPlayerID();
		uint64_t my = 0;

		std::map<uint32_t, uint64_t>::const_iterator f = m_damageByPID.find(pid);
		if (f != m_damageByPID.end())
			my = f->second;

		TPacketGCWorldBossDmg p;
		memset(&p, 0, sizeof(p));
		p.header = HEADER_GC_WORLDBOSS_DMG;
		p.boss_vid = (DWORD)boss->GetVID();
		p.boss_vnum = (DWORD)boss->GetRaceNum();
		p.my_damage = my;

		p.top_count = (BYTE)MIN((int)top.size(), kTopN);

		for (int i = 0; i < (int)p.top_count; ++i)
		{
			const uint32_t rpid = top[i].pid;
			const uint64_t dmg = top[i].damage;

			const char* name = "(offline)";
			LPCHARACTER pc = CHARACTER_MANAGER::Instance().FindByPID(rpid);
			if (pc && pc->IsPC())
				name = pc->GetName();

			strlcpy(p.top[i].name, name, sizeof(p.top[i].name));
			p.top[i].damage = dmg;
		}

		d->Packet(&p, sizeof(p));
	}
}

bool CWorldBossManager::SpawnNow(long x, long y, uint32_t bossVnum)
{
	if (!IsAllowedChannel())
		return false;

	if (IsAlive())
		return false;

	if (bossVnum == 0)
		bossVnum = (m_bossVnum ? m_bossVnum : kBossVnumHigh);

	if (x <= 0) x = kDefaultX;
	if (y <= 0) y = kDefaultY;

	LPSECTREE_MAP pkMap = SECTREE_MANAGER::Instance().GetMap(kMapIndex);
	if (!pkMap)
		return false;

	LPCHARACTER boss = CHARACTER_MANAGER::Instance().SpawnMob(bossVnum, kMapIndex, x, y, 0, false, -1, false);

	if (!boss)
		return false;

	if (!boss->Show(kMapIndex, x, y, 0))
	{
		M2_DESTROY_CHARACTER(boss);
		return false;
	}

	m_bossVID = (uint32_t)boss->GetVID();
	m_bossVnum = (uint32_t)boss->GetRaceNum();
	m_inReward = false;
	ResetDamage();

	StartUpdateEvent();

	{
		quest::CQuestManager::instance().SetEventFlag("worldboss_tp", 1);
		quest::CQuestManager::instance().RequestSetEventFlag("worldboss_tp", 1);
	}

	m_spawnTime = time(nullptr);
	m_lastAnnounceRemain = -1;

	worldboss_despawn_event_info* info = AllocEventInfo<worldboss_despawn_event_info>();
	info->pMgr = this;
	m_pkDespawnEvent = event_create(worldboss_despawn_event, info, PASSES_PER_SEC(1800));

	AnnounceSpawn(boss);
	return true;
}

void CWorldBossManager::OnTimeout()
{
	worldboss_return_delay_event_info* rinfo = AllocEventInfo<worldboss_return_delay_event_info>();
	rinfo->pMgr = this;
	strlcpy(rinfo->reason, "timeout", sizeof(rinfo->reason));
	event_create(worldboss_return_delay_event, rinfo, PASSES_PER_SEC(30));

	quest::CQuestManager::instance().SetEventFlag("worldboss_tp", 0);
	quest::CQuestManager::instance().RequestSetEventFlag("worldboss_tp", 0);

	if (m_pkDespawnEvent)
	{
		event_cancel(&m_pkDespawnEvent);
		m_pkDespawnEvent = NULL;
	}

	if (!IsAlive())
		return;

	BroadcastNotice("[WORLD BOSS] - Le world boss a disparu (temps écoulé)");
	BroadcastNotice("[WORLDBOSS] - Vous allez maintenant être téléporter dans 30 secondes.");
	uint32_t oldVID = m_bossVID;
	m_bossVID = 0;
	m_bossVnum = 0;

	LPCHARACTER boss = CHARACTER_MANAGER::Instance().Find(oldVID);
	if (boss && !boss->IsDead())
		boss->Dead(NULL, true);

	ResetDamage();
}

bool CWorldBossManager::SpawnNowAt(CHARACTER* ch, uint32_t bossVnum)
{
	if (!ch)
		return false;

	if (!IsAllowedChannel())
		return false;

	if (IsAlive())
		return false;

	if ((int)ch->GetMapIndex() != kMapIndex)
		return false;

	const long x = ch->GetX();
	const long y = ch->GetY();
	const long z = ch->GetZ();

	if (bossVnum == 0)
		bossVnum = (m_bossVnum ? m_bossVnum : kBossVnumHigh);

	LPSECTREE_MAP pkMap = SECTREE_MANAGER::Instance().GetMap((int)ch->GetMapIndex());
	if (!pkMap)
		return false;

	LPCHARACTER boss = CHARACTER_MANAGER::Instance().SpawnMob(bossVnum, (int)ch->GetMapIndex(), x, y, z, false, (int)(ch->GetRotation() + 180), false);
	if (!boss)
		return false;

	if (!boss->Show((int)ch->GetMapIndex(), x, y, z))
	{
		M2_DESTROY_CHARACTER(boss);
		return false;
	}

	m_bossVID = (uint32_t)boss->GetVID();
	m_bossVnum = (uint32_t)boss->GetRaceNum();
	m_inReward = false;
	ResetDamage();

	StartUpdateEvent();

	quest::CQuestManager::instance().SetEventFlag("worldboss_tp", 1);
	quest::CQuestManager::instance().RequestSetEventFlag("worldboss_tp", 1);
	m_spawnTime = time(nullptr);
	m_lastAnnounceRemain = -1;

	if (m_pkDespawnEvent)
	{
		event_cancel(&m_pkDespawnEvent);
		m_pkDespawnEvent = NULL;
	}

	worldboss_despawn_event_info* info2 = AllocEventInfo<worldboss_despawn_event_info>();
	info2->pMgr = this;
	m_pkDespawnEvent = event_create(worldboss_despawn_event, info2, PASSES_PER_SEC(1800));

	return true;
}

void CWorldBossManager::KillIfAlive()
{
    quest::CQuestManager::instance().SetEventFlag("worldboss_tp", 0);
    quest::CQuestManager::instance().RequestSetEventFlag("worldboss_tp", 0);

    if (m_pkDespawnEvent)
    {
        event_cancel(&m_pkDespawnEvent);
        m_pkDespawnEvent = NULL;
    }

    StopUpdateEvent();

    if (m_bossVID == 0)
        return;

    LPCHARACTER boss = CHARACTER_MANAGER::Instance().Find(m_bossVID);
    if (!boss)
    {
        m_bossVID = 0;
        ResetDamage();
        m_returnPosByPID.clear();
        return;
    }

    boss->Dead(NULL, true);
}

void CWorldBossManager::OnDamage(CHARACTER* victim, CHARACTER* attacker, int dam)
{
	if (dam <= 0)
		return;
	if (m_inReward)
		return;
	if (!victim || !attacker)
		return;
	if (!attacker->IsPC())
		return;

	if (!victim->IsMonster())
		return;
	if (m_bossVnum == 0 || (uint32_t)victim->GetRaceNum() != m_bossVnum)
		return;
	if ((int)victim->GetMapIndex() != kMapIndex)
		return;

	if (m_bossVID != 0 && (uint32_t)victim->GetVID() != m_bossVID)
		return;

	const uint32_t pid = (uint32_t)attacker->GetPlayerID();
	if (pid == 0)
		return;

	m_damageByPID[pid] += (uint64_t)dam;
}

void CWorldBossManager::OnDead(CHARACTER* victim, CHARACTER* killer)
{
	if (!victim)
	{
		return;
	}

	if (!victim->IsMonster())
		return;
	if (m_bossVnum == 0 || (uint32_t)victim->GetRaceNum() != m_bossVnum)
		return;
	if ((int)victim->GetMapIndex() != kMapIndex)
		return;
	if (m_bossVID != 0 && (uint32_t)victim->GetVID() != m_bossVID)
		return;

	quest::CQuestManager::instance().SetEventFlag("worldboss_tp", 0);
	quest::CQuestManager::instance().RequestSetEventFlag("worldboss_tp", 0);

	if (m_pkDespawnEvent)
	{
		event_cancel(&m_pkDespawnEvent);
		m_pkDespawnEvent = NULL;
	}

	worldboss_return_delay_event_info* rinfo = AllocEventInfo<worldboss_return_delay_event_info>();
	rinfo->pMgr = this;
	strlcpy(rinfo->reason, "dead", sizeof(rinfo->reason));
	event_create(worldboss_return_delay_event, rinfo, PASSES_PER_SEC(30));

	StopUpdateEvent();
	AnnounceDead(victim);
	GiveRewards(victim);

	m_bossVID = 0;
	m_bossVnum = 0;

	int duration = (int)(time(nullptr) - m_spawnTime);
	char buf[128];
	snprintf(buf, sizeof(buf),
		"[WORLD BOSS] - Tué en %d min %d secondes !",
		duration / 60, duration % 60);
	BroadcastNotice(buf);

	BroadcastNotice("[WORLDBOSS] - Vous allez maintenant être téléporter dans 30secondes.");

	ResetDamage();
	m_inReward = false;
}

void CWorldBossManager::PrintInfo(CHARACTER* ch) const
{
	if (!ch)
		return;

	LPCHARACTER boss = (m_bossVID ? CHARACTER_MANAGER::Instance().Find(m_bossVID) : NULL);

	ch->ChatPacket(CHAT_TYPE_INFO,
		"[WORLD BOSS] - cfgMap=%d bossVnum=%u rewardVnum=%u alive=%d vid=%u contributors=%zu real(map=%ld x=%ld y=%ld)",
		kMapIndex, (unsigned)m_bossVnum, (unsigned)kRewardVnum,
		IsAlive() ? 1 : 0, (unsigned)m_bossVID, m_damageByPID.size(),
		boss ? boss->GetMapIndex() : -1,
		boss ? boss->GetX() : -1,
		boss ? boss->GetY() : -1);
}

void CWorldBossManager::AnnounceSpawn(CHARACTER* boss) const
{
	if (!boss)
		return;

	char buf[256];
	snprintf(buf, sizeof(buf), "[WORLD BOSS] - Le world boss vient d'apparaitre vnum=%u (map %d, CH%d) !",
		(unsigned)boss->GetRaceNum(), kMapIndex, (int)g_bChannel);
	BroadcastNotice(buf);
}

void CWorldBossManager::AnnounceDead(CHARACTER* boss) const
{
	(void)boss;

	char buf[256];
	snprintf(buf, sizeof(buf), "[WORLD BOSS] - Mort ! Distribution des rewards...");
	BroadcastNotice(buf);
}

void CWorldBossManager::GiveRewards(CHARACTER* boss)
{
	(void)boss;
	m_inReward = true;

	std::vector<SRankRow> sorted = GetTopN(999999);

	std::map<uint32_t, bool> isTop;
	int topCount = 0;
	for (size_t i = 0; i < sorted.size() && topCount < kTopN; ++i)
	{
		if (sorted[i].damage == 0)
			continue;
		isTop[sorted[i].pid] = true;
		++topCount;
	}

	for (size_t i = 0; i < sorted.size(); ++i)
	{
		if (sorted[i].damage == 0)
			continue;

		LPCHARACTER pc = CHARACTER_MANAGER::Instance().FindByPID(sorted[i].pid);
		if (!pc || !pc->IsPC())
			continue;

		const int count = (isTop.find(sorted[i].pid) != isTop.end()) ? kRewardTopCount : kRewardOtherCount;
		pc->AutoGiveItem(kRewardVnum, count);
	}

	ResetDamage();
	m_inReward = false;
}

uint32_t CWorldBossManager::GetActiveBossVnum() const
{
	if (!IsAlive())
		return 0;
	return m_bossVnum;
}

bool CWorldBossManager::CanTeleportToWorldBoss(LPCHARACTER ch, std::string* outMsg) const
{
	if (outMsg)
		outMsg->clear();

	if (!ch || !ch->IsPC())
	{
		if (outMsg) *outMsg = "[WORLD BOSS] - Aucun world boss n'est disponible.";
		return false;
	}

	if (quest::CQuestManager::instance().GetEventFlag("worldboss_tp") != 1)
	{
		if (outMsg) *outMsg = "[WORLD BOSS] - Aucun world boss n'est disponible pour le moment.";
		return false;
	}

	const uint32_t vnum = (uint32_t)m_bossVnum;

	int minLv = 0, maxLv = 0;
	if (vnum == kBossVnumLow)      { minLv = kLowMinLevel;  maxLv = kLowMaxLevel;  }
	else if (vnum == kBossVnumHigh){ minLv = kHighMinLevel; maxLv = kHighMaxLevel; }
	else if (vnum == kBossVnumPvp) { minLv = kPvpMinLevel;  maxLv = kPvpMaxLevel;  }
	else
	{
		if (outMsg) *outMsg = "[WORLD BOSS] - Type invalide.";
		return false;
	}

	const int lv = (int)ch->GetLevel();

	if (lv < minLv)
	{
		if (outMsg)
		{
			char buf[128];
			snprintf(buf, sizeof(buf), "[WORLD BOSS] - Ton niveau trop bas (%d). Requis: %d-%d.", lv, minLv, maxLv);
			*outMsg = buf;
		}
		return false;
	}

	if (lv > maxLv)
	{
		if (outMsg)
		{
			char buf[128];
			snprintf(buf, sizeof(buf), "[WORLD BOSS] - Ton niveau trop haut (%d). Requis: %d-%d.", lv, minLv, maxLv);
			*outMsg = buf;
		}
		return false;
	}

	return true;
}

void CWorldBossManager::RegisterTeleporter(LPCHARACTER ch)
{
	if (!ch || !ch->IsPC())
		return;

	const uint32_t pid = (uint32_t)ch->GetPlayerID();
	if (!pid)
		return;

	if (m_returnPosByPID.find(pid) != m_returnPosByPID.end())
		return;

	SReturnPos p;
	p.x = ch->GetX();
	p.y = ch->GetY();
	p.map = (long)ch->GetMapIndex();

	m_returnPosByPID.insert(std::make_pair(pid, p));

}

void CWorldBossManager::ReturnAllTeleporters(const char* reason)
{
	const DESC_MANAGER::DESC_SET& set = DESC_MANAGER::instance().GetClientSet();
	for (DESC_MANAGER::DESC_SET::const_iterator it = set.begin(); it != set.end(); ++it)
	{
		LPDESC d = *it;
		if (!d)
			continue;

		LPCHARACTER pc = d->GetCharacter();
		if (!pc || !pc->IsPC())
			continue;

		if ((int)pc->GetMapIndex() != kMapIndex)
			continue;

		const int empire = pc->GetEmpire();

		long map = g_start_map[empire];
		long x   = g_start_position[empire][0];
		long y   = g_start_position[empire][1];

		pc->WarpSet(x, y, map);
		pc->Stop();
	}

	m_returnPosByPID.clear();
}

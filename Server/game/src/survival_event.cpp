// Server/game/src/survival_event.cpp
#include "stdafx.h"

#include "survival_event.h"

#include <set>
#include <cstdio>

#include "config.h"
#include "char.h"
#include "char_manager.h"
#include "questmanager.h"
#include "desc.h"
#include "desc_manager.h"
#include "sectree_manager.h"
#include "regen.h"
#include "dungeon.h"
#include "buffi.h"

// Forward decl (déjà défini côté cmd / core)
extern void SendNoticeMap(const char* c_pszBuf, int nMapIndex, bool bBigFont);

// ------------------------------------------------------------
// Notice helper: broadcast ONLY to active survival instance maps
// ------------------------------------------------------------
static void SendNoticeSurvivalMaps(const char* msg, bool bigFont)
{
	if (!msg || !*msg)
		return;

	std::set<long> maps;

	const DESC_MANAGER::DESC_SET& cset = DESC_MANAGER::instance().GetClientSet();
	for (auto it = cset.begin(); it != cset.end(); ++it)
	{
		LPDESC d = *it;
		if (!d) continue;

		LPCHARACTER ch = d->GetCharacter();
		if (!ch || !ch->IsPC()) continue;

		const long mi = ch->GetMapIndex();
		if (!CSurvivalEvent::IsSurvivalInstanceMap(mi))
			continue;

		// On inclut aussi les morts (ils doivent voir les annonces)
		maps.insert(mi);
	}

	for (auto it = maps.begin(); it != maps.end(); ++it)
	{
		SendNoticeMap(msg, (int)(*it), bigFont);
	}
}
// ------------------------------------------------------------------
// Regen files (one-shot spawn per wave)
// ------------------------------------------------------------------
const char* CSurvivalEvent::REGEN_WAVE_1 = "data/survival/survival_wave1.txt";
const char* CSurvivalEvent::REGEN_WAVE_2 = "data/survival/survival_wave2.txt";
const char* CSurvivalEvent::REGEN_WAVE_3 = "data/survival/survival_wave3.txt";
const char* CSurvivalEvent::REGEN_WAVE_4 = "data/survival/survival_wave4.txt";
const char* CSurvivalEvent::REGEN_WAVE_5 = "data/survival/survival_wave5.txt";

// boss final séparé
const char* CSurvivalEvent::REGEN_FINAL_BOSS = "data/survival/survival_boss_final.txt";

// ------------------------------------------------------------------
// Naming (notices)
// ------------------------------------------------------------------
static const char* SURVIVAL_EVENT_TAG = "CRATERE DES FLAMMES"; // affiché comme: [CRATERE DES FLAMMES]
// ------------------------------------------------------------------
// Table-driven regen paths (pro-dev: avoid if/else duplication)
// ------------------------------------------------------------------
static const char* SURVIVAL_REGEN_WAVES[4][5] =
{
	{ "data/survival/1_40/survival_wave1.txt",  "data/survival/1_40/survival_wave2.txt",  "data/survival/1_40/survival_wave3.txt",  "data/survival/1_40/survival_wave4.txt",  "data/survival/1_40/survival_wave5.txt"  },
	{ "data/survival/41_60/survival_wave1.txt", "data/survival/41_60/survival_wave2.txt", "data/survival/41_60/survival_wave3.txt", "data/survival/41_60/survival_wave4.txt", "data/survival/41_60/survival_wave5.txt" },
	{ "data/survival/61_80/survival_wave1.txt", "data/survival/61_80/survival_wave2.txt", "data/survival/61_80/survival_wave3.txt", "data/survival/61_80/survival_wave4.txt", "data/survival/61_80/survival_wave5.txt" },
	{ "data/survival/81_120/survival_wave1.txt","data/survival/81_120/survival_wave2.txt","data/survival/81_120/survival_wave3.txt","data/survival/81_120/survival_wave4.txt","data/survival/81_120/survival_wave5.txt" }
};

static const char* SURVIVAL_REGEN_FINAL_BOSS[4] =
{
	"data/survival/1_40/survival_boss_final.txt",
	"data/survival/41_60/survival_boss_final.txt",
	"data/survival/61_80/survival_boss_final.txt",
	"data/survival/81_120/survival_boss_final.txt"
};

// ------------------------------------------------------------------
// Helper (NO extra files, inline style)
// ------------------------------------------------------------------
// static inline bool IS_SURVIVAL_INSTANCE_MAP(long mapIndex)
// {
	// Instance map index rule (like dungeons): base*10000 .. (base+1)*10000-1
	// return mapIndex >= (long)CSurvivalEvent::MAP_INDEX * 10000L
		// && mapIndex <  (long)(CSurvivalEvent::MAP_INDEX + 1) * 10000L;
// }

static inline int SURVIVAL_BRACKET_FROM_LEVEL(int level)
{
	// 1-39 => 0, 40-60 => 1, 61-79 => 2, 80-120 => 3
	if (level <= 39) return 0;
	if (level <= 60) return 1;
	if (level <= 79) return 2;
	return 3;
}

const char* CSurvivalEvent::GetRegenWaveFileByMap(long mapIndex, int wave) const
{
	int bracket = -1;

	for (int i = 0; i < 4; ++i)
	{
		if (m_instanceMapIndex[i] != 0 && m_instanceMapIndex[i] == mapIndex)
		{
			bracket = i;
			break;
		}
	}

	// fallback old paths if not a known bracket instance
	if (bracket < 0 || bracket >= 4)
	{
		if (wave == 1) return REGEN_WAVE_1;
		if (wave == 2) return REGEN_WAVE_2;
		if (wave == 3) return REGEN_WAVE_3;
		if (wave == 4) return REGEN_WAVE_4;
		if (wave == 5) return REGEN_WAVE_5;
		return nullptr;
	}

	if (wave < 1 || wave > 5)
		return nullptr;

	return SURVIVAL_REGEN_WAVES[bracket][wave - 1];
}


const char* CSurvivalEvent::GetRegenFinalBossFileByMap(long mapIndex) const
{
	int bracket = -1;

	for (int i = 0; i < 4; ++i)
	{
		if (m_instanceMapIndex[i] != 0 && m_instanceMapIndex[i] == mapIndex)
		{
			bracket = i;
			break;
		}
	}

	if (bracket < 0 || bracket >= 4)
		return REGEN_FINAL_BOSS; // fallback

	return SURVIVAL_REGEN_FINAL_BOSS[bracket];
}


int CSurvivalEvent::GetBracketByMapIndex(long mapIndex) const
{
	// mapIndex = instance map (10*10000+N). On match sur ce qu'on a créé.
	for (int i = 0; i < 4; ++i)
	{
		if (m_instanceMapIndex[i] != 0 && m_instanceMapIndex[i] == mapIndex)
			return i;
	}
	return -1;
}

bool CSurvivalEvent::IsFinalBossOnThisMap(long mapIndex, DWORD raceVnum) const
{
	const int b = GetBracketByMapIndex(mapIndex);
	if (b < 0)
		return false;

	if (b == 0) return raceVnum == FINAL_BOSS_VNUM_0;
	if (b == 1) return raceVnum == FINAL_BOSS_VNUM_1;
	if (b == 2) return raceVnum == FINAL_BOSS_VNUM_2;
	if (b == 3) return raceVnum == FINAL_BOSS_VNUM_3;
	return false;
}

// ------------------------------------------------------------
// Event tick (1 seconde)
// ------------------------------------------------------------
EVENTINFO(SurvivalTickEventInfo) { };

EVENTFUNC(survival_tick_event)
{
	CSurvivalEvent::Instance().Tick();
	return PASSES_PER_SEC(1);
}

// ------------------------------------------------------------
// Singleton
// ------------------------------------------------------------
CSurvivalEvent& CSurvivalEvent::Instance()
{
	static CSurvivalEvent s;
	return s;
}

CSurvivalEvent::CSurvivalEvent()
{
	m_state = STATE_CLOSED;

	const DWORD now = get_global_time();
	m_nextCycleTime = now + CYCLE_DURATION;
	m_openEndTime   = 0;
	m_nextWaveTime  = 0;
	m_finishEndTime = 0;
	m_currentWave   = 0;

	m_pkTickEvent = nullptr;

	for (int i = 0; i < 4; ++i)
		m_instanceMapIndex[i] = 0;

	m_finalBossSpawned = false;

	// ------------------------------------------------------------
	// Eventflag cache (avoid syslog spam + useless writes)
	// ------------------------------------------------------------
	m_cached_survival_open = -1;
	m_cached_survival_open_end = -1;
	m_cached_survival_next_open = -1;

	for (int i = 0; i < 4; ++i)
	{
		m_cached_bracket_open[i] = -1;
		m_cached_bracket_open_end[i] = -1;
	}

	// Initialize flags once (SetFlagOpen does "write only on change")
	SetFlagOpen(false);
}


CSurvivalEvent::~CSurvivalEvent()
{
	if (m_pkTickEvent)
		event_cancel(&m_pkTickEvent);
	m_pkTickEvent = nullptr;
}

void CSurvivalEvent::Initialize()
{
	sys_log(0, "[SURVIVAL] Initialized base_map=%d center=%d,%d", MAP_INDEX, CENTER_X, CENTER_Y);

	if (m_pkTickEvent)
		event_cancel(&m_pkTickEvent);

	SurvivalTickEventInfo* info = AllocEventInfo<SurvivalTickEventInfo>();
	m_pkTickEvent = event_create(survival_tick_event, info, PASSES_PER_SEC(1));
}

void CSurvivalEvent::Destroy()
{
	if (m_pkTickEvent)
		event_cancel(&m_pkTickEvent);
	m_pkTickEvent = nullptr;

	SetFlagOpen(false);
	ResetBracketInstances();
	m_finalBossSpawned = false;
}

bool CSurvivalEvent::IsOpen() const
{
	return m_state == STATE_OPEN;
}

bool CSurvivalEvent::CanEnter() const
{
	return m_state == STATE_OPEN && get_global_time() < m_openEndTime;
}

// ------------------------------------------------------------
// Bracket helpers
// ------------------------------------------------------------
int CSurvivalEvent::GetBracketByLevel(int level) const
{
	return SURVIVAL_BRACKET_FROM_LEVEL(level);
}

long CSurvivalEvent::GetBracketMapIndex(int bracket)
{
	if (bracket < 0 || bracket >= 4)
		return 0;
	return m_instanceMapIndex[bracket];
}

void CSurvivalEvent::ResetBracketInstances()
{
	for (int i = 0; i < 4; ++i)
		m_instanceMapIndex[i] = 0;
}

long CSurvivalEvent::GetOrCreateBracketMapIndex(int bracket)
{
	if (bracket < 0 || bracket >= 4)
		return 0;

	long mi = m_instanceMapIndex[bracket];

	if (mi != 0 && !CSurvivalEvent::IsSurvivalInstanceMap(mi))
		mi = 0;


	if (mi != 0)
	{
		LPSECTREE_MAP pk = SECTREE_MANAGER::instance().GetMap(mi);
		if (!pk)
			mi = 0;
	}

	if (mi == 0)
	{
		LPDUNGEON d = CDungeonManager::instance().Create(MAP_INDEX);
		if (!d)
		{
			sys_err("[SURVIVAL] GetOrCreateBracketMapIndex fail create bracket=%d base=%d", bracket, MAP_INDEX);
			return 0;
		}

		mi = d->GetMapIndex(); // 10*10000 + N
		m_instanceMapIndex[bracket] = mi;

		sys_log(0, "[SURVIVAL] Created bracket instance bracket=%d map=%ld", bracket, mi);
	}

	return mi;
}

// ------------------------------------------------------------
// Join (C++): même bracket => même mapIndex
// ------------------------------------------------------------
bool CSurvivalEvent::Join(CHARACTER* ch)
{
	if (!ch || !ch->IsPC())
		return false;

	sys_log(0, "[SURVIVAL] Join check CanEnter=%d state=%d now=%u openEnd=%u",
		CanEnter() ? 1 : 0, (int)m_state, get_global_time(), (unsigned)m_openEndTime);

	if (!CanEnter())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "[%s] Event fermé (CanEnter=false).", SURVIVAL_EVENT_TAG);
		return false;
	}

	{
		const int need = 100;
		int have = ch->GetQuestFlag("survival_letter.metin_kills");
		if (have < 0) have = 0;

		if (have < need)
		{
			ch->ChatPacket(CHAT_TYPE_INFO, "[%s] Accès refusé : %d Metin à tuer (%d restant).",
				SURVIVAL_EVENT_TAG, need, (need - have));
			return false;
		}
	}



	const int bracket = GetBracketByLevel(ch->GetLevel());
	sys_log(0, "[SURVIVAL] Join bracket=%d lv=%d", bracket, ch->GetLevel());

	const long mi = GetOrCreateBracketMapIndex(bracket);
	sys_log(0, "[SURVIVAL] Join GetOrCreateBracketMapIndex=%ld", mi);

	if (mi == 0)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "[%s] Impossible de créer l'instance (bracket=%d).", SURVIVAL_EVENT_TAG, bracket);
		return false;
	}

	if (ch->GetMapIndex() == mi)
		return true;

	// CENTER_X / CENTER_Y doivent être en coords "map" (ex: 2450) => *100
	const int x = CENTER_X;
	const int y = CENTER_Y;

	ch->SaveExitLocation();

#ifdef __BUFFI_SUPPORT__
	// 1) Désummon + désactive l’item (socket/active via Summon(false,true))
	BUFFI_MANAGER::Instance().Unsummon(ch);

	ch->RemoveAffect(AFF_BUFFI_HOSIN);
	ch->RemoveAffect(AFF_BUFFI_GICHEON);
	ch->RemoveAffect(AFF_BUFFI_KWAESOK);
	ch->RemoveAffect(AFF_BUFFI_JEUNGRYEOK);

	ch->RemoveAffect(180); // BUFFI HOSIN
	ch->RemoveAffect(181); // BUFFI GICHEON
	ch->RemoveAffect(182); // BUFFI KWAESOK
	ch->RemoveAffect(183); // BUFFI JEUNGRYEOK
#endif

	// IMPORTANT: WarpSet(map, x, y)
	ch->WarpSet(x, y, mi);
	ch->Stop();

	ch->SetQuestFlag("survival.lives", 2);

	ch->ChatPacket(CHAT_TYPE_NOTICE, "[%s] Tu as 2 vies. 1er mort = respawn. 2e mort = éliminé.", SURVIVAL_EVENT_TAG);
	ch->ChatPacket(CHAT_TYPE_INFO,   "[%s] Tu as 2 vies. 1er mort = respawn. 2e mort = éliminé.", SURVIVAL_EVENT_TAG);

	// Consume eligibility: require 100 metin again for next entry
	ch->SetQuestFlag("survival.metin_kills", 0);

	sys_log(0, "[SURVIVAL] Join pid=%u lv=%d bracket=%d -> map=%ld warp(%d,%d)",
		ch->GetPlayerID(), ch->GetLevel(), bracket, mi, x, y);

	
	return true;
}


// ------------------------------------------------------------
// Notice helper (broadcast to all PCs)
// ------------------------------------------------------------
void CSurvivalEvent::SendNotice(const char* msg)
{
	if (!msg || !*msg)
		return;

	const DESC_MANAGER::DESC_SET& cset = DESC_MANAGER::instance().GetClientSet();
	for (auto it = cset.begin(); it != cset.end(); ++it)
	{
		LPDESC d = *it;
		if (!d) continue;

		LPCHARACTER ch = d->GetCharacter();
		if (!ch || !ch->IsPC()) continue;

		ch->ChatPacket(CHAT_TYPE_NOTICE, "%s", msg);
	}
}

// ------------------------------------------------------------
// Flags (quest letter)
// ------------------------------------------------------------
void CSurvivalEvent::SetFlagOpen(bool on)
{
	const int nextOpen = (int)m_nextCycleTime;
	if (m_cached_survival_next_open != nextOpen)
	{
		quest::CQuestManager::instance().RequestSetEventFlag("survival_next_open", nextOpen);
		m_cached_survival_next_open = nextOpen;
	}

	const int openVal = on ? 1 : 0;
	const int openEnd = on ? (int)m_openEndTime : 0;

	if (m_cached_survival_open != openVal)
	{
		quest::CQuestManager::instance().RequestSetEventFlag("survival_open", openVal);
		m_cached_survival_open = openVal;
	}

	if (m_cached_survival_open_end != openEnd)
	{
		quest::CQuestManager::instance().RequestSetEventFlag("survival_open_end", openEnd);
		m_cached_survival_open_end = openEnd;
	}

	for (int i = 0; i < 4; ++i)
	{
		char flagOpen[64];
		char flagEnd[64];
		snprintf(flagOpen, sizeof(flagOpen), "survival_bracket%d_open", i);
		snprintf(flagEnd,  sizeof(flagEnd),  "survival_bracket%d_open_end", i);

		if (m_cached_bracket_open[i] != openVal)
		{
			quest::CQuestManager::instance().RequestSetEventFlag(flagOpen, openVal);
			m_cached_bracket_open[i] = openVal;
		}

		if (m_cached_bracket_open_end[i] != openEnd)
		{
			quest::CQuestManager::instance().RequestSetEventFlag(flagEnd, openEnd);
			m_cached_bracket_open_end[i] = openEnd;
		}
	}
}



// ------------------------------------------------------------
// Scan : at least 1 alive PC in ANY survival instance ?
// ------------------------------------------------------------
bool CSurvivalEvent::HasAnyPcOnMap() const
{
	const DESC_MANAGER::DESC_SET& cset = DESC_MANAGER::instance().GetClientSet();

	for (auto it = cset.begin(); it != cset.end(); ++it)
	{
		LPDESC d = *it;
		if (!d) continue;

		LPCHARACTER ch = d->GetCharacter();
		if (!ch || !ch->IsPC()) continue;

		const long mi = ch->GetMapIndex();
		if (!CSurvivalEvent::IsSurvivalInstanceMap(mi))
			continue;

		// Si vivant => OK
		if (!ch->IsDead())
			return true;

		// Si mort MAIS a encore une "chance de respawn" (avant consommation dans do_restart)
		const int lives = ch->GetQuestFlag("survival.lives");
		if (lives > 1)
			return true;
	}
	return false;
}


// ------------------------------------------------------------
// Warp all PCs out of ANY survival instance
// ------------------------------------------------------------
void CSurvivalEvent::WarpAllToTown()
{
	const DESC_MANAGER::DESC_SET& cset = DESC_MANAGER::instance().GetClientSet();

	for (auto it = cset.begin(); it != cset.end(); ++it)
	{
		LPDESC d = *it;
		if (!d) continue;

		LPCHARACTER ch = d->GetCharacter();
		if (!ch || !ch->IsPC()) continue;

		const long mi = ch->GetMapIndex();
		if (!CSurvivalEvent::IsSurvivalInstanceMap(mi))
			continue;

		long map = 1;
		int x = 4693 * 100;
		int y = 9642 * 100;

		switch (ch->GetEmpire())
		{
			case 1: map = 1;  x = 4693 * 100; y = 9642 * 100; break;
			case 2: map = 21; x = 557  * 100; y = 1579 * 100; break;
			case 3: map = 41; x = 9696 * 100; y = 2784 * 100; break;
			default: break;
		}

		// IMPORTANT: WarpSet(map, x, y)
		ch->WarpSet(x, y, map);
		ch->Stop();
	}
}

// ------------------------------------------------------------
// Purge mobs on each survival instance map currently loaded
// ------------------------------------------------------------
struct FPurgeSurvivalMobs
{
	void operator()(LPENTITY ent)
	{
		if (!ent) return;

		if (ent->IsType(ENTITY_CHARACTER))
		{
			LPCHARACTER ch = (LPCHARACTER)ent;
			if (!ch) return;

			if (ch->IsPC()) return;

			M2_DESTROY_CHARACTER(ch);
		}
	}
};

void CSurvivalEvent::PurgeEventMobs()
{
	std::set<long> maps;

	const DESC_MANAGER::DESC_SET& cset = DESC_MANAGER::instance().GetClientSet();
	for (auto it = cset.begin(); it != cset.end(); ++it)
	{
		LPDESC d = *it;
		if (!d) continue;

		LPCHARACTER ch = d->GetCharacter();
		if (!ch || !ch->IsPC()) continue;

		const long mi = ch->GetMapIndex();
		if (CSurvivalEvent::IsSurvivalInstanceMap(mi))
			maps.insert(mi);
	}

	for (auto it = maps.begin(); it != maps.end(); ++it)
	{
		LPSECTREE_MAP pkMap = SECTREE_MANAGER::instance().GetMap(*it);
		if (!pkMap) continue;

		FPurgeSurvivalMobs f;
		pkMap->for_each(f);

		sys_log(0, "[SURVIVAL] PurgeEventMobs done map=%ld", *it);
	}
}

// ------------------------------------------------------------
// Spawn boss final (regen séparé) sur toutes les instances actives
// ------------------------------------------------------------
void CSurvivalEvent::SpawnFinalBoss()
{
	std::set<long> maps;

	const DESC_MANAGER::DESC_SET& cset = DESC_MANAGER::instance().GetClientSet();
	for (auto it = cset.begin(); it != cset.end(); ++it)
	{
		LPDESC d = *it;
		if (!d) continue;

		LPCHARACTER ch = d->GetCharacter();
		if (!ch || !ch->IsPC()) continue;

		const long mi = ch->GetMapIndex();
		if (CSurvivalEvent::IsSurvivalInstanceMap(mi) && !ch->IsDead())
			maps.insert(mi);
	}

	if (maps.empty())
	{
		sys_log(0, "[SURVIVAL] SpawnFinalBoss: no active instance maps");
		return;
	}

	for (auto it = maps.begin(); it != maps.end(); ++it)
	{
		const long mapIndex = *it;

		const char* file = GetRegenFinalBossFileByMap(mapIndex);
		if (!file || !*file)
		{
			sys_err("[SURVIVAL] SpawnFinalBoss: missing regen file map=%ld", mapIndex);
			continue;
		}

		LPSECTREE_MAP pkMap = SECTREE_MANAGER::instance().GetMap(mapIndex);
		if (!pkMap)
		{
			sys_err("[SURVIVAL] SpawnFinalBoss: no sectree map=%ld", mapIndex);
			continue;
		}

		const int baseX = pkMap->m_setting.iBaseX;
		const int baseY = pkMap->m_setting.iBaseY;

		if (!regen_do(file, (int)mapIndex, baseX, baseY, NULL, true))
		{
			sys_err("[SURVIVAL] SpawnFinalBoss: regen_do failed file=%s map=%ld", file, mapIndex);
			continue;
		}

		sys_log(0, "[SURVIVAL] SpawnFinalBoss regen=%s map=%ld", file, mapIndex);
	}
}


// ------------------------------------------------------------
// Finish (short delay -> cleanup -> closed)
// ------------------------------------------------------------
void CSurvivalEvent::Finish(bool rewardDone, const char* notice)
{
	m_state = STATE_FINISHED;
	m_finishEndTime = get_global_time() + 10;

	m_openEndTime = 0;
	m_nextWaveTime = 0;
	m_currentWave = 0;

	SetFlagOpen(false);

	if (notice && *notice)
		SendNoticeSurvivalMaps(notice, true);


	sys_log(0, "[SURVIVAL] Finish reward=%d finishEnd=%u", rewardDone ? 1 : 0, m_finishEndTime);
}

// ------------------------------------------------------------
// Tick
// ------------------------------------------------------------
void CSurvivalEvent::Tick()
{
	const DWORD now = get_global_time();

	switch (m_state)
	{
		case STATE_CLOSED:
		{
			// No per-second eventflag writes here.
			// m_nextCycleTime is pushed via SetFlagOpen() when states change (Open/Finish/Force*)
			if (now >= m_nextCycleTime)
				Open();
			break;
		}

		case STATE_OPEN:
		{
			// No per-second open_end writes. open_end is set once in Open() via SetFlagOpen(true).
			if (now >= m_openEndTime)
				Close();
			break;
		}

		case STATE_RUNNING:
		{
			// boss spawn => pas de vagues => rien à faire ici
			if (m_finalBossSpawned)
				break;

			if (m_nextWaveTime == 0)
				m_nextWaveTime = now + 1;

			if (now >= m_nextWaveTime)
				StartNextWave();
			break;
		}

		case STATE_FINISHED:
		{
			if (m_finishEndTime == 0)
				m_finishEndTime = now + 5;

			if (now >= m_finishEndTime)
			{
				PurgeEventMobs();
				WarpAllToTown();

				m_state = STATE_CLOSED;
				m_nextCycleTime = now + CYCLE_DURATION;

				// Push survival_next_open ONLY when it changes
				SetFlagOpen(false);

				sys_log(0, "[SURVIVAL] FINISHED -> CLOSED next=%u", m_nextCycleTime);

				m_finishEndTime = 0;

				ResetBracketInstances();
				m_finalBossSpawned = false;
			}
			break;
		}

		default:
			break;
	}
}


// ------------------------------------------------------------
// Open/Close
// ------------------------------------------------------------
void CSurvivalEvent::Open()
{
	const DWORD now = get_global_time();

	m_state = STATE_OPEN;
	m_openEndTime = now + OPEN_DURATION;

	m_currentWave = 0;
	m_nextWaveTime = 0;
	m_finishEndTime = 0;

	m_nextCycleTime = now + CYCLE_DURATION;

	ResetBracketInstances();
	m_finalBossSpawned = false;

	SetFlagOpen(true);

	sys_log(0, "[SURVIVAL] OPEN %d sec end=%u next=%u", OPEN_DURATION, m_openEndTime, m_nextCycleTime);

	char msg[256];
	std::snprintf(msg, sizeof(msg), "[%s] Inscriptions ouvertes ! Clique sur la quête pour entrer.", SURVIVAL_EVENT_TAG);

	SendNotice(msg);
}

void CSurvivalEvent::Close()
{
	m_state = STATE_RUNNING;
	m_currentWave = 0;

	m_nextWaveTime = get_global_time() + 1;

	SetFlagOpen(false);

	sys_log(0, "[SURVIVAL] CLOSED -> RUNNING (waves)");

	char msg[256];
	std::snprintf(msg, sizeof(msg), "[%s] Inscriptions fermées. Les vagues commencent !", SURVIVAL_EVENT_TAG);

	SendNotice(msg);
}

// ------------------------------------------------------------
// Warp-out delayed (avoid death flow conflicts)
// ------------------------------------------------------------
EVENTINFO(SurvivalWarpOutEventInfo)
{
	DWORD pid;
	BYTE empire;
};

EVENTFUNC(survival_warp_out_event)
{
	SurvivalWarpOutEventInfo* info = dynamic_cast<SurvivalWarpOutEventInfo*>(event->info);
	if (!info)
		return 0;

	LPCHARACTER ch = CHARACTER_MANAGER::instance().FindByPID(info->pid);
	if (!ch || !ch->IsPC())
		return 0;

	if (!CSurvivalEvent::IsSurvivalInstanceMap(ch->GetMapIndex()))
		return 0;

	long map = 1;
	int x = 4693 * 100;
	int y = 9642 * 100;

	switch (info->empire)
	{
		case 1: map = 1;  x = 4693 * 100; y = 9642 * 100; break;
		case 2: map = 21; x = 557  * 100; y = 1579 * 100; break;
		case 3: map = 41; x = 9696 * 100; y = 2784 * 100; break;
		default: break;
	}

	// revive first, then warp
	if (ch->IsDead())
	{
		ch->RestartAtSamePos();
	}

	ch->WarpSet(x, y, map);
	ch->Stop();

	ch->SetQuestFlag("survival.warpout_pending", 0);

	sys_log(0, "[SURVIVAL] WarpOutEvent done pid=%u -> map=%ld (%d,%d)", ch->GetPlayerID(), map, x, y);
	return 0;
}

// ------------------------------------------------------------
// Player dead: kick ONLY if inside survival instance
// ------------------------------------------------------------
void CSurvivalEvent::OnCharacterDead(CHARACTER* ch)
{
	if (!ch || !ch->IsPC())
		return;

	const long mi = ch->GetMapIndex();
	if (!CSurvivalEvent::IsSurvivalInstanceMap(mi))
		return;

	// Evite de re-schedule plusieurs fois (multi-hit / double event)
	if (ch->GetQuestFlag("survival.warpout_pending") != 0)
		return;

	ch->SetQuestFlag("survival.warpout_pending", 1);

	SurvivalWarpOutEventInfo* info = AllocEventInfo<SurvivalWarpOutEventInfo>();
	info->pid = ch->GetPlayerID();
	info->empire = ch->GetEmpire();

	// 2 secondes = laisse le death flow finir proprement
	event_create(survival_warp_out_event, info, PASSES_PER_SEC(2));


	sys_log(0, "[SURVIVAL] OnCharacterDead pid=%u (warpout scheduled)", ch->GetPlayerID());
}

// ------------------------------------------------------------
// Final boss dead
// ------------------------------------------------------------
void CSurvivalEvent::OnFinalBossDead()
{
	if (m_state != STATE_RUNNING)
		return;

	RewardWinners();
}

// ------------------------------------------------------------
// Wave Flow
// ------------------------------------------------------------
void CSurvivalEvent::StartNextWave()
{
	sys_log(0, "[SURVIVAL] StartNextWave state=%d base=%d", (int)m_state, MAP_INDEX);

	if (!HasAnyPcOnMap())
	{
		sys_log(0, "[SURVIVAL] No PC in any instance => finish");

		char msg[256];
		std::snprintf(msg, sizeof(msg), "[%s] Fin de l'épreuve : aucun survivant.", SURVIVAL_EVENT_TAG);
		Finish(false, msg);
		return;
	}

	++m_currentWave;

	// après la dernière vague => spawn boss final (une seule fois)
	if (m_currentWave > WAVE_COUNT)
	{
		if (!m_finalBossSpawned)
		{
			m_finalBossSpawned = true;

			SpawnFinalBoss();

			char msg[256];
			std::snprintf(msg, sizeof(msg), "[%s] Le boss final apparaît !", SURVIVAL_EVENT_TAG);
			SendNoticeSurvivalMaps(msg, true);


			sys_log(0, "[SURVIVAL] Final boss spawned (regen=%s)", REGEN_FINAL_BOSS);

			// plus de vagues => stop timer des vagues
			m_nextWaveTime = 0;
			return;
		}

		sys_log(0, "[SURVIVAL] Final boss already spawned, waiting kill");
		m_nextWaveTime = 0;
		return;
	}

	SpawnWave(m_currentWave);

	m_nextWaveTime = get_global_time() + WAVE_INTERVAL;

	char msg[256];
	std::snprintf(msg, sizeof(msg), "[%s] Vague %d/%d : prépare-toi !", SURVIVAL_EVENT_TAG, m_currentWave, WAVE_COUNT);
	SendNoticeSurvivalMaps(msg, true);

	sys_log(0, "[SURVIVAL] Wave %d spawned (next in %d sec)", m_currentWave, WAVE_INTERVAL);
}

// ------------------------------------------------------------
// SpawnWave via regen file on ALL bracket instances
// ------------------------------------------------------------
void CSurvivalEvent::SpawnWave(int wave)
{
	std::set<long> maps;

	const DESC_MANAGER::DESC_SET& cset = DESC_MANAGER::instance().GetClientSet();
	for (auto it = cset.begin(); it != cset.end(); ++it)
	{
		LPDESC d = *it;
		if (!d) continue;

		LPCHARACTER ch = d->GetCharacter();
		if (!ch || !ch->IsPC()) continue;

		const long mi = ch->GetMapIndex();
		if (CSurvivalEvent::IsSurvivalInstanceMap(mi) && !ch->IsDead())
			maps.insert(mi);
	}

	if (maps.empty())
	{
		sys_log(0, "[SURVIVAL] SpawnWave: no active instance maps");
		return;
	}

	for (auto it = maps.begin(); it != maps.end(); ++it)
	{
		const long mapIndex = *it;

		const char* file = GetRegenWaveFileByMap(mapIndex, wave);
		if (!file || !*file)
		{
			sys_err("[SURVIVAL] SpawnWave: missing regen file wave=%d map=%ld", wave, mapIndex);
			continue;
		}

		LPSECTREE_MAP pkMap = SECTREE_MANAGER::instance().GetMap(mapIndex);
		if (!pkMap)
		{
			sys_err("[SURVIVAL] SpawnWave: no sectree map=%ld", mapIndex);
			continue;
		}

		const int baseX = pkMap->m_setting.iBaseX;
		const int baseY = pkMap->m_setting.iBaseY;

		if (!regen_do(file, (int)mapIndex, baseX, baseY, NULL, true))
		{
			sys_err("[SURVIVAL] SpawnWave: regen_do failed file=%s wave=%d map=%ld", file, wave, mapIndex);
			continue;
		}

		sys_log(0, "[SURVIVAL] SpawnWave wave=%d regen=%s map=%ld", wave, file, mapIndex);
	}
}


// ------------------------------------------------------------
// Reward winners (reward ALL alive PCs in ALL instances)
// ------------------------------------------------------------
void CSurvivalEvent::RewardWinners()
{
	// 1) Annonce AVANT distribution
	char mapMsg[256];
	std::snprintf(mapMsg, sizeof(mapMsg),
		"[%s] Boss final vaincu ! Distribution des récompenses...",
		SURVIVAL_EVENT_TAG);

	SendNoticeSurvivalMaps(mapMsg, true);

	int rewarded = 0;

	// 2) Distribution des récompenses
	const DESC_MANAGER::DESC_SET& cset = DESC_MANAGER::instance().GetClientSet();
	for (auto it = cset.begin(); it != cset.end(); ++it)
	{
		LPDESC d = *it;
		if (!d) continue;

		LPCHARACTER ch = d->GetCharacter();
		if (!ch || !ch->IsPC()) continue;

		const long mi = ch->GetMapIndex();
		if (!CSurvivalEvent::IsSurvivalInstanceMap(mi))
			continue;

		if (ch->IsDead())
			continue;

		ch->PointChange(POINT_GOLD, 10000000, true);
		ch->AutoGiveItem(80012, 1);

		const int roll = number(1, 100);
		if (roll <= 35)
			ch->AutoGiveItem(90127, 1);

		++rewarded;
	}

	sys_log(0, "[SURVIVAL] RewardWinners rewarded=%d", rewarded);

	// 3) Message final + cleanup
	char endMsg[256];
	std::snprintf(endMsg, sizeof(endMsg),
		"[%s] Récompenses distribuées aux survivants. Félicitations !",
		SURVIVAL_EVENT_TAG);

	Finish(true, endMsg);
}


// ------------------------------------------------------------
// GM helpers
// ------------------------------------------------------------
void CSurvivalEvent::ForceOpenNow(int openSeconds)
{
	if (openSeconds < 10) openSeconds = 10;
	if (openSeconds > 600) openSeconds = 600;

	m_state = STATE_OPEN;
	m_openEndTime = get_global_time() + (DWORD)openSeconds;

	m_currentWave = 0;
	m_nextWaveTime = 0;
	m_finishEndTime = 0;

	m_nextCycleTime = get_global_time() + CYCLE_DURATION;

	ResetBracketInstances();
	m_finalBossSpawned = false;

	SetFlagOpen(true);

	sys_log(0, "[SURVIVAL] ForceOpenNow sec=%d end=%u", openSeconds, m_openEndTime);

	char msg[256];
	std::snprintf(msg, sizeof(msg), "[%s] Ouverture forcée par le staff.", SURVIVAL_EVENT_TAG);
	SendNotice(msg);
}

void CSurvivalEvent::ForceCloseNow()
{
	if (m_state != STATE_OPEN)
	{
		sys_log(0, "[SURVIVAL] ForceCloseNow ignored state=%d", (int)m_state);
		return;
	}

	m_openEndTime = get_global_time();
	Close();

	sys_log(0, "[SURVIVAL] ForceCloseNow -> RUNNING");

	char msg[256];
	std::snprintf(msg, sizeof(msg), "[%s] Inscriptions fermées par le staff. Début immédiat.", SURVIVAL_EVENT_TAG);
	SendNotice(msg);
}

void CSurvivalEvent::ForceReset()
{
	m_state = STATE_CLOSED;
	m_currentWave = 0;
	m_openEndTime = 0;
	m_nextWaveTime = 0;
	m_finishEndTime = 0;
	m_nextCycleTime = get_global_time() + CYCLE_DURATION;

	SetFlagOpen(false);

	ResetBracketInstances();
	m_finalBossSpawned = false;

	sys_log(0, "[SURVIVAL] ForceReset next=%u", m_nextCycleTime);

	char msg[256];
	std::snprintf(msg, sizeof(msg), "[%s] Événement réinitialisé par le staff.", SURVIVAL_EVENT_TAG);
	SendNotice(msg);
}

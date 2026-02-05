#include "stdafx.h"
#include "constants.h"
#include "utils.h"
#include "desc.h"
#include "char.h"
#include "char_manager.h"
#include "mob_manager.h"
#include "party.h"
#include "regen.h"
#include "p2p.h"
#include "dungeon.h"
#include "db.h"
#include "config.h"
#include "xmas_event.h"
#include "questmanager.h"
#include "questlua.h"
#include "locale_service.h"
#include "item_manager.h"
#include "priv_manager.h"
#include "guild.h"

#ifndef __GNUC__
#include <boost/bind.hpp>
#endif

CHARACTER_MANAGER::CHARACTER_MANAGER() :
	m_iVIDCount(0),
	m_pkChrSelectedStone(NULL),
	m_bUsePendingDestroy(false)
{
	RegisterRaceNum(xmas::MOB_XMAS_FIRWORK_SELLER_VNUM);
	RegisterRaceNum(xmas::MOB_SANTA_VNUM);
	RegisterRaceNum(xmas::MOB_XMAS_TREE_VNUM);

	m_iMobItemRate = 100;
	m_iMobDamageRate = 100;
	m_iMobGoldAmountRate = 100;
	m_iMobGoldDropRate = 100;
	m_iMobExpRate = 100;

	m_iMobItemRatePremium = 100;
	m_iMobGoldAmountRatePremium = 100;
	m_iMobGoldDropRatePremium = 100;
	m_iMobExpRatePremium = 100;
	
	m_iUserDamageRate = 100;
	m_iUserDamageRatePremium = 100;
#ifdef ENABLE_REWARD_SYSTEM
	m_rewardData.clear();
#endif
#ifdef __RANKING_SYSTEM__
	rank_data.clear();
#endif
}

CHARACTER_MANAGER::~CHARACTER_MANAGER()
{
	Destroy();
}

void CHARACTER_MANAGER::Destroy()
{
#ifdef ENABLE_ITEMSHOP
	m_IShopManager.clear();
#endif
	itertype(m_map_pkChrByVID) it = m_map_pkChrByVID.begin();
	while (it != m_map_pkChrByVID.end()) {
		LPCHARACTER ch = it->second;
		M2_DESTROY_CHARACTER(ch); // m_map_pkChrByVID is changed here
		it = m_map_pkChrByVID.begin();
	}
#ifdef ENABLE_REWARD_SYSTEM
	m_rewardData.clear();
#endif
}

void CHARACTER_MANAGER::GracefulShutdown()
{
	NAME_MAP::iterator it = m_map_pkPCChr.begin();

	while (it != m_map_pkPCChr.end())
		(it++)->second->Disconnect("GracefulShutdown");
}

DWORD CHARACTER_MANAGER::AllocVID()
{
	++m_iVIDCount;
	return m_iVIDCount;
}

LPCHARACTER CHARACTER_MANAGER::CreateCharacter(const char * name, DWORD dwPID)
{
	DWORD dwVID = AllocVID();

#ifdef M2_USE_POOL
	LPCHARACTER ch = pool_.Construct();
#else
	LPCHARACTER ch = M2_NEW CHARACTER;
#endif
	ch->Create(name, dwVID, dwPID ? true : false);

	m_map_pkChrByVID.insert(std::make_pair(dwVID, ch));

	if (dwPID)
	{
		char szName[CHARACTER_NAME_MAX_LEN + 1];
		str_lower(name, szName, sizeof(szName));

		m_map_pkPCChr.insert(NAME_MAP::value_type(szName, ch));
		m_map_pkChrByPID.insert(std::make_pair(dwPID, ch));
	}

	return (ch);
}

#ifndef DEBUG_ALLOC
void CHARACTER_MANAGER::DestroyCharacter(LPCHARACTER ch)
#else
void CHARACTER_MANAGER::DestroyCharacter(LPCHARACTER ch, const char* file, size_t line)
#endif
{
	if (!ch)
		return;

	// <Factor> Check whether it has been already deleted or not.
	itertype(m_map_pkChrByVID) it = m_map_pkChrByVID.find(ch->GetVID());
	if (it == m_map_pkChrByVID.end()) {
		sys_err("[CHARACTER_MANAGER::DestroyCharacter] <Factor> %d not found", (long)(ch->GetVID()));
		return; // prevent duplicated destrunction
	}

	// ´øÀü¿¡ ¼Ò¼ÓµÈ ¸ó½ºÅÍ´Â ´øÀü¿¡¼­µµ »èÁ¦ÇÏµµ·Ï.
	if (ch->IsNPC() && !ch->IsPet() && ch->GetRider() == NULL)
	{
		if (ch->GetDungeon())
		{
			ch->GetDungeon()->DeadCharacter(ch);
		}
	}

	if (m_bUsePendingDestroy)
	{
		m_set_pkChrPendingDestroy.insert(ch);
		return;
	}

	m_map_pkChrByVID.erase(it);

	if (true == ch->IsPC())
	{
		char szName[CHARACTER_NAME_MAX_LEN + 1];

		str_lower(ch->GetName(), szName, sizeof(szName));

		NAME_MAP::iterator it = m_map_pkPCChr.find(szName);

		if (m_map_pkPCChr.end() != it)
			m_map_pkPCChr.erase(it);
	}

	if (0 != ch->GetPlayerID())
	{
		itertype(m_map_pkChrByPID) it = m_map_pkChrByPID.find(ch->GetPlayerID());

		if (m_map_pkChrByPID.end() != it)
		{
			m_map_pkChrByPID.erase(it);
		}
	}

	UnregisterRaceNumMap(ch);

	RemoveFromStateList(ch);

#ifdef M2_USE_POOL
	pool_.Destroy(ch);
#else
#ifndef DEBUG_ALLOC
	M2_DELETE(ch);
#else
	M2_DELETE_EX(ch, file, line);
#endif
#endif
}

LPCHARACTER CHARACTER_MANAGER::Find(DWORD dwVID)
{
	itertype(m_map_pkChrByVID) it = m_map_pkChrByVID.find(dwVID);

	if (m_map_pkChrByVID.end() == it)
		return NULL;
	
	// <Factor> Added sanity check
	LPCHARACTER found = it->second;
	if (found != NULL && dwVID != (DWORD)found->GetVID()) {
		sys_err("[CHARACTER_MANAGER::Find] <Factor> %u != %u", dwVID, (DWORD)found->GetVID());
		return NULL;
	}
	return found;
}

LPCHARACTER CHARACTER_MANAGER::Find(const VID & vid)
{
	LPCHARACTER tch = Find((DWORD) vid);

	if (!tch || tch->GetVID() != vid)
		return NULL;

	return tch;
}

LPCHARACTER CHARACTER_MANAGER::FindByPID(DWORD dwPID)
{
	itertype(m_map_pkChrByPID) it = m_map_pkChrByPID.find(dwPID);

	if (m_map_pkChrByPID.end() == it)
		return NULL;

	// <Factor> Added sanity check
	LPCHARACTER found = it->second;
	if (found != NULL && dwPID != found->GetPlayerID()) {
		sys_err("[CHARACTER_MANAGER::FindByPID] <Factor> %u != %u", dwPID, found->GetPlayerID());
		return NULL;
	}
	return found;
}

LPCHARACTER CHARACTER_MANAGER::FindPC(const char * name)
{
	char szName[CHARACTER_NAME_MAX_LEN + 1];
	str_lower(name, szName, sizeof(szName));
	NAME_MAP::iterator it = m_map_pkPCChr.find(szName);

	if (it == m_map_pkPCChr.end())
		return NULL;

	// <Factor> Added sanity check
	LPCHARACTER found = it->second;
	if (found != NULL && strncasecmp(szName, found->GetName(), CHARACTER_NAME_MAX_LEN) != 0) {
		sys_err("[CHARACTER_MANAGER::FindPC] <Factor> %s != %s", name, found->GetName());
		return NULL;
	}
	return found;
}

LPCHARACTER CHARACTER_MANAGER::SpawnMobRandomPosition(DWORD dwVnum, long lMapIndex)
{
	// ¿Ö±¸ ½ºÆùÇÒÁö¸»Áö¸¦ °áÁ¤ÇÒ ¼ö ÀÖ°ÔÇÔ
	{
		if (dwVnum == 5001 && !quest::CQuestManager::instance().GetEventFlag("japan_regen"))
		{
			sys_log(1, "WAEGU[5001] regen disabled.");
			return NULL;
		}
	}

	// ÇØÅÂ¸¦ ½ºÆùÇÒÁö ¸»Áö¸¦ °áÁ¤ÇÒ ¼ö ÀÖ°Ô ÇÔ
	{
		if (dwVnum == 5002 && !quest::CQuestManager::instance().GetEventFlag("newyear_mob"))
		{
			sys_log(1, "HAETAE (new-year-mob) [5002] regen disabled.");
			return NULL;
		}
	}

	// ±¤º¹Àý ÀÌº¥Æ® 
	{
		if (dwVnum == 5004 && !quest::CQuestManager::instance().GetEventFlag("independence_day"))
		{
			sys_log(1, "INDEPENDECE DAY [5004] regen disabled.");
			return NULL;
		}
	}

	const CMob * pkMob = CMobManager::instance().Get(dwVnum);

	if (!pkMob)
	{
		sys_err("no mob data for vnum %u", dwVnum);
		return NULL;
	}

	if (!map_allow_find(lMapIndex))
	{
		sys_err("not allowed map %u", lMapIndex);
		return NULL;
	}

	LPSECTREE_MAP pkSectreeMap = SECTREE_MANAGER::instance().GetMap(lMapIndex);
	if (pkSectreeMap == NULL) {
		return NULL;
	}

	int i;
	long x, y;
	for (i=0; i<2000; i++)
	{
		x = number(1, (pkSectreeMap->m_setting.iWidth / 100)  - 1) * 100 + pkSectreeMap->m_setting.iBaseX;
		y = number(1, (pkSectreeMap->m_setting.iHeight / 100) - 1) * 100 + pkSectreeMap->m_setting.iBaseY;
		//LPSECTREE tree = SECTREE_MANAGER::instance().Get(lMapIndex, x, y);
		LPSECTREE tree = pkSectreeMap->Find(x, y);

		if (!tree)
			continue;

		DWORD dwAttr = tree->GetAttribute(x, y);

        if (dwVnum != 20113)
        {
            if (IS_SET(dwAttr, ATTR_BLOCK | ATTR_OBJECT))
                continue;

            if (IS_SET(dwAttr, ATTR_BANPK))
                continue;
        }

		break;
	}

	if (i == 2000)
	{
		sys_err("cannot find valid location");
		return NULL;
	}

	LPSECTREE sectree = SECTREE_MANAGER::instance().Get(lMapIndex, x, y);

	if (!sectree)
	{
		sys_log(0, "SpawnMobRandomPosition: cannot create monster at non-exist sectree %d x %d (map %d)", x, y, lMapIndex);
		return NULL;
	}

	LPCHARACTER ch = CHARACTER_MANAGER::instance().CreateCharacter(pkMob->m_table.szLocaleName);

	if (!ch)
	{
		sys_log(0, "SpawnMobRandomPosition: cannot create new character");
		return NULL;
	}

	ch->SetProto(pkMob);

	// if mob is npc with no empire assigned, assign to empire of map
	if (pkMob->m_table.bType == CHAR_TYPE_NPC || pkMob->m_table.bType == CHAR_TYPE_PET)
		if (ch->GetEmpire() == 0)
			ch->SetEmpire(SECTREE_MANAGER::instance().GetEmpireFromMapIndex(lMapIndex));

	ch->SetRotation(number(0, 360));

	if (!ch->Show(lMapIndex, x, y, 0, false))
	{
		M2_DESTROY_CHARACTER(ch);
		sys_err(0, "SpawnMobRandomPosition: cannot show monster");
		return NULL;
	}

	char buf[512+1];
	long local_x = x - pkSectreeMap->m_setting.iBaseX;
	long local_y = y - pkSectreeMap->m_setting.iBaseY;
	snprintf(buf, sizeof(buf), "spawn %s[%d] random position at %ld %ld %ld %ld (time: %d)", ch->GetName(), dwVnum, x, y, local_x, local_y, get_global_time());
	
	if (test_server)
		SendNotice(buf);

	sys_log(0, buf);
	return (ch);
}

LPCHARACTER CHARACTER_MANAGER::SpawnMob(DWORD dwVnum, long lMapIndex, long x, long y, long z, bool bSpawnMotion, int iRot, bool bShow)
{
	const CMob * pkMob = CMobManager::instance().Get(dwVnum);
	if (!pkMob)
	{
		sys_err("SpawnMob: no mob data for vnum %u", dwVnum);
		return NULL;
	}

	if (pkMob->m_table.bType == CHAR_TYPE_STONE)
	{
		EVMetinStone * pkEvStone = CMobManager::instance().GetEvStone(dwVnum);
		if (pkEvStone)
		{
			std::random_device r;
			std::default_random_engine e1(r());
			std::uniform_real_distribution<double> uniform(0.0, 100.0);

			if (pkEvStone->proba >= uniform(e1))
			{
				dwVnum = pkEvStone->dstVnum;
			}

			pkMob = CMobManager::instance().Get(dwVnum);
			if (!pkMob)
			{
				sys_err("SpawnMob: no mob data for vnum (EV STONE) %u", dwVnum);
				return NULL;
			}
		}
	}

	if (!(pkMob->m_table.bType == CHAR_TYPE_NPC ||
	      pkMob->m_table.bType == CHAR_TYPE_WARP ||
	      pkMob->m_table.bType == CHAR_TYPE_GOTO ||
	      pkMob->m_table.bType == CHAR_TYPE_HORSE ||
	      pkMob->m_table.bType == CHAR_TYPE_PET
	) || mining::IsVeinOfOre (dwVnum))
    {
        LPSECTREE tree = SECTREE_MANAGER::instance().Get(lMapIndex, x, y);

        if (!tree)
        {
            sys_log(0, "no sectree for spawn at %d %d mobvnum %d mapindex %d", x, y, dwVnum, lMapIndex);
            return NULL;
        }

        DWORD dwAttr = tree->GetAttribute(x, y);

        bool is_set = false;

        if (mining::IsVeinOfOre(dwVnum))
            is_set = IS_SET(dwAttr, ATTR_BLOCK);
        else
            is_set = IS_SET(dwAttr, ATTR_BLOCK | ATTR_OBJECT);

        if (is_set && pkMob->m_table.bType != CHAR_TYPE_HORSE)
        {
            static bool s_isLog = quest::CQuestManager::instance().GetEventFlag("spawn_block_log");
            static DWORD s_nextTime = get_global_time() + 10000;

            DWORD curTime = get_global_time();

            if (curTime > s_nextTime)
            {
                s_nextTime = curTime;
                s_isLog = quest::CQuestManager::instance().GetEventFlag("spawn_block_log");
            }

            if (s_isLog)
                sys_log(0, "SpawnMob: BLOCKED position for spawn %s %u at %d %d (attr %u)", pkMob->m_table.szName, dwVnum, x, y, dwAttr);
            return NULL;
        }

        if (IS_SET(dwAttr, ATTR_BANPK) && pkMob->m_table.bType != CHAR_TYPE_HORSE)
        {
            sys_log(0, "SpawnMob: BAN_PK position for mob spawn %s %u at %d %d", pkMob->m_table.szName, dwVnum, x, y);
            return NULL;
        }
    }

 	LPSECTREE sectree = SECTREE_MANAGER::instance().Get(lMapIndex, x, y);

	if (!sectree)
	{
		sys_log(0, "SpawnMob: cannot create monster at non-exist sectree %d x %d (map %d)", x, y, lMapIndex);
		return NULL;
	}

	LPCHARACTER ch = CHARACTER_MANAGER::instance().CreateCharacter(pkMob->m_table.szLocaleName);

	if (!ch)
	{
		sys_log(0, "SpawnMob: cannot create new character");
		return NULL;
	}

	if (iRot == -1)
		iRot = number(0, 360);

	ch->SetProto(pkMob);

	// if mob is npc with no empire assigned, assign to empire of map
	if (pkMob->m_table.bType == CHAR_TYPE_NPC || pkMob->m_table.bType == CHAR_TYPE_PET)
		if (ch->GetEmpire() == 0)
			ch->SetEmpire(SECTREE_MANAGER::instance().GetEmpireFromMapIndex(lMapIndex));

	ch->SetRotation(iRot);
	if (bShow && !ch->Show(lMapIndex, x, y, z, bSpawnMotion))
	{
		M2_DESTROY_CHARACTER(ch);
		sys_log(0, "SpawnMob: cannot show monster");
		return NULL;
	}

	return (ch);
}

LPCHARACTER CHARACTER_MANAGER::SpawnMobRange(DWORD dwVnum, long lMapIndex, int sx, int sy, int ex, int ey, bool bIsException, bool bSpawnMotion, bool bAggressive )
{
	const CMob * pkMob = CMobManager::instance().Get(dwVnum);

	if (!pkMob)
		return NULL;

	if (pkMob->m_table.bType == CHAR_TYPE_STONE
#ifdef ENABLE_DEFENSAWE_SHIP
	|| dwVnum == 6512
#endif
	)	// µ¹Àº ¹«Á¶°Ç SPAWN ¸ð¼ÇÀÌ ÀÖ´Ù.
		bSpawnMotion = true;

	int i = 16;

	while (i--)
	{
		int x = number(sx, ex);
		int y = number(sy, ey);
		/*
		   if (bIsException)
		   if (is_regen_exception(x, y))
		   continue;
		 */
		LPCHARACTER ch = SpawnMob(dwVnum, lMapIndex, x, y, 0, bSpawnMotion);

		if (ch)
		{
			sys_log(1, "MOB_SPAWN: %s(%d) %dx%d", ch->GetName(), (DWORD) ch->GetVID(), ch->GetX(), ch->GetY());
			if ( bAggressive )
				ch->SetAggressive();
			return (ch);
		}
	}

	return NULL;
}

void CHARACTER_MANAGER::SelectStone(LPCHARACTER pkChr)
{
	m_pkChrSelectedStone = pkChr;
}

bool CHARACTER_MANAGER::SpawnMoveGroup(DWORD dwVnum, long lMapIndex, int sx, int sy, int ex, int ey, int tx, int ty, LPREGEN pkRegen, bool bAggressive_)
{
	CMobGroup * pkGroup = CMobManager::Instance().GetGroup(dwVnum);

	if (!pkGroup)
	{
		sys_err("NOT_EXIST_GROUP_VNUM(%u) Map(%u) ", dwVnum, lMapIndex);
		return false;
	}

	LPCHARACTER pkChrMaster = NULL;
	LPPARTY pkParty = NULL;

	const std::vector<DWORD> & c_rdwMembers = pkGroup->GetMemberVector();

	bool bSpawnedByStone = false;
	bool bAggressive = bAggressive_;

	if (m_pkChrSelectedStone)
	{
		bSpawnedByStone = true;
		if (m_pkChrSelectedStone->GetDungeon())
			bAggressive = true;
	}

	for (DWORD i = 0; i < c_rdwMembers.size(); ++i)
	{
		LPCHARACTER tch = SpawnMobRange(c_rdwMembers[i], lMapIndex, sx, sy, ex, ey, true, bSpawnedByStone);

		if (!tch)
		{
			if (i == 0)	// ¸ø¸¸µç ¸ó½ºÅÍ°¡ ´ëÀåÀÏ °æ¿ì¿¡´Â ±×³É ½ÇÆÐ
				return false;

			continue;
		}

		sx = tch->GetX() - number(300, 500);
		sy = tch->GetY() - number(300, 500);
		ex = tch->GetX() + number(300, 500);
		ey = tch->GetY() + number(300, 500);

		if (m_pkChrSelectedStone)
			tch->SetStone(m_pkChrSelectedStone);
		else if (pkParty)
		{
			pkParty->Join(tch->GetVID());
			pkParty->Link(tch);
		}
		else if (!pkChrMaster)
		{
			pkChrMaster = tch;
			pkChrMaster->SetRegen(pkRegen);

			pkParty = CPartyManager::instance().CreateParty(pkChrMaster);
		}
		if (bAggressive)
			tch->SetAggressive();

		if (tch->Goto(tx, ty))
			tch->SendMovePacket(FUNC_WAIT, 0, 0, 0, 0);
	}

	return true;
}

bool CHARACTER_MANAGER::SpawnGroupGroup(DWORD dwVnum, long lMapIndex, int sx, int sy, int ex, int ey, LPREGEN pkRegen, bool bAggressive_, LPDUNGEON pDungeon)
{
	const DWORD dwGroupID = CMobManager::Instance().GetGroupFromGroupGroup(dwVnum);

	if( dwGroupID != 0 )
	{
		return SpawnGroup(dwGroupID, lMapIndex, sx, sy, ex, ey, pkRegen, bAggressive_, pDungeon);
	}
	else
	{
		sys_err( "NOT_EXIST_GROUP_GROUP_VNUM(%u) MAP(%ld)", dwVnum, lMapIndex );
		return false;
	}
}

LPCHARACTER CHARACTER_MANAGER::SpawnGroup(DWORD dwVnum, long lMapIndex, int sx, int sy, int ex, int ey, LPREGEN pkRegen, bool bAggressive_, LPDUNGEON pDungeon)
{
    CMobGroup * pkGroup = CMobManager::Instance().GetGroup(dwVnum);

    if (!pkGroup)
    {
        sys_err("NOT_EXIST_GROUP_VNUM(%u) Map(%u) ", dwVnum, lMapIndex);
        return NULL;
    }

    LPCHARACTER pkChrMaster = NULL;
    LPPARTY pkParty = NULL;

    const std::vector<DWORD> & c_rdwMembers = pkGroup->GetMemberVector();

    bool bSpawnedByStone = false;
    bool bAggressive = bAggressive_;

    if (m_pkChrSelectedStone)
    {
        bSpawnedByStone = true;

        if (m_pkChrSelectedStone->GetDungeon())
            bAggressive = true;
    }

    LPCHARACTER chLeader = NULL;

    for (DWORD i = 0; i < c_rdwMembers.size(); ++i)
    {
        LPCHARACTER tch = SpawnMobRange(c_rdwMembers[i], lMapIndex, sx, sy, ex, ey, true, bSpawnedByStone);

        if (!tch)
        {
            if (i == 0)
                return NULL;

            continue;
        }

        if (i == 0)
            chLeader = tch;

        tch->SetDungeon(pDungeon);

        sx = tch->GetX() - number(300, 500);
        sy = tch->GetY() - number(300, 500);
        ex = tch->GetX() + number(300, 500);
        ey = tch->GetY() + number(300, 500);

        if (m_pkChrSelectedStone)
        {
            tch->SetStone(m_pkChrSelectedStone);

            if (CMobManager::instance().IsEVStone(m_pkChrSelectedStone->GetRaceNum()))
            {
                tch->StartDestroyMetinStoneEvent();
            }
        }
        else if (pkParty)
        {
            pkParty->Join(tch->GetVID());
            pkParty->Link(tch);
        }
        else if (!pkChrMaster)
        {
            pkChrMaster = tch;
            pkChrMaster->SetRegen(pkRegen);

            pkParty = CPartyManager::instance().CreateParty(pkChrMaster);
        }

        if (bAggressive)
            tch->SetAggressive();
    }

    return chLeader;
}


struct FuncUpdateAndResetChatCounter
{
	void operator () (LPCHARACTER ch)
	{
		ch->ResetChatCounter();
		ch->CFSM::Update();
	}
};

void CHARACTER_MANAGER::Update(int iPulse)
{
	using namespace std;
#if defined(__GNUC__) && !defined(__clang__)
	using namespace __gnu_cxx;
#endif

	BeginPendingDestroy();

	// PC Ä³¸¯ÅÍ ¾÷µ¥ÀÌÆ®
	{
		if (!m_map_pkPCChr.empty())
		{
			// ÄÁÅ×ÀÌ³Ê º¹»ç
			CHARACTER_VECTOR v;
			v.reserve(m_map_pkPCChr.size());
#if defined(__GNUC__) && !defined(__clang__)
			transform(m_map_pkPCChr.begin(), m_map_pkPCChr.end(), back_inserter(v), select2nd<NAME_MAP::value_type>());
#else
			transform(m_map_pkPCChr.begin(), m_map_pkPCChr.end(), back_inserter(v), bind(&NAME_MAP::value_type::second, placeholders::_1));
#endif

			if (0 == (iPulse % PASSES_PER_SEC(5)))
			{
				FuncUpdateAndResetChatCounter f;
				for_each(v.begin(), v.end(), f);
			}
			else
			{
				//for_each(v.begin(), v.end(), mem_fun(&CFSM::Update));
				for_each(v.begin(), v.end(), bind(&CHARACTER::UpdateCharacter, placeholders::_1, iPulse));
			}
		}

//		for_each_pc(bind2nd(mem_fun(&CHARACTER::UpdateCharacter), iPulse));
	}

	// ¸ó½ºÅÍ ¾÷µ¥ÀÌÆ®
	{
		if (!m_set_pkChrState.empty())
		{
			CHARACTER_VECTOR v;
			v.reserve(m_set_pkChrState.size());
#if defined(__GNUC__) && !defined(__clang__)
			transform(m_set_pkChrState.begin(), m_set_pkChrState.end(), back_inserter(v), identity<CHARACTER_SET::value_type>());
#else
			v.insert(v.end(), m_set_pkChrState.begin(), m_set_pkChrState.end());
#endif
			for_each(v.begin(), v.end(), bind(&CHARACTER::UpdateStateMachine, placeholders::_1, iPulse));
		}
	}

	// »êÅ¸ µû·Î ¾÷µ¥ÀÌÆ®
	{
		CharacterVectorInteractor i;

		if (CHARACTER_MANAGER::instance().GetCharactersByRaceNum(xmas::MOB_SANTA_VNUM, i))
		{
			for_each(i.begin(), i.end(),
					bind(&CHARACTER::UpdateStateMachine, placeholders::_1, iPulse));
		}
	}

	// 1½Ã°£¿¡ ÇÑ¹ø¾¿ ¸÷ »ç³É °³¼ö ±â·Ï 
	if (0 == (iPulse % PASSES_PER_SEC(3600)))
	{
		for (itertype(m_map_dwMobKillCount) it = m_map_dwMobKillCount.begin(); it != m_map_dwMobKillCount.end(); ++it)
			DBManager::instance().SendMoneyLog(MONEY_LOG_MONSTER_KILL, it->first, it->second);
			
		m_map_dwMobKillCount.clear();
	}

	// Å×½ºÆ® ¼­¹ö¿¡¼­´Â 60ÃÊ¸¶´Ù Ä³¸¯ÅÍ °³¼ö¸¦ ¼¾´Ù
	if (test_server && 0 == (iPulse % PASSES_PER_SEC(60)))
		sys_log(0, "CHARACTER COUNT vid %zu pid %zu", m_map_pkChrByVID.size(), m_map_pkChrByPID.size());

	// Áö¿¬µÈ DestroyCharacter ÇÏ±â
	FlushPendingDestroy();
}

void CHARACTER_MANAGER::ProcessDelayedSave()
{
	CHARACTER_SET::iterator it = m_set_pkChrForDelayedSave.begin();

	while (it != m_set_pkChrForDelayedSave.end())
	{
		LPCHARACTER pkChr = *it++;
		pkChr->SaveReal();
	}

	m_set_pkChrForDelayedSave.clear();
}

bool CHARACTER_MANAGER::AddToStateList(LPCHARACTER ch)
{
	assert(ch != NULL);

	CHARACTER_SET::iterator it = m_set_pkChrState.find(ch);

	if (it == m_set_pkChrState.end())
	{
		m_set_pkChrState.insert(ch);
		return true;
	}

	return false;
}

void CHARACTER_MANAGER::RemoveFromStateList(LPCHARACTER ch)
{
	CHARACTER_SET::iterator it = m_set_pkChrState.find(ch);

	if (it != m_set_pkChrState.end())
	{
		//sys_log(0, "RemoveFromStateList %p", ch);
		m_set_pkChrState.erase(it);
	}
}

void CHARACTER_MANAGER::DelayedSave(LPCHARACTER ch)
{
	m_set_pkChrForDelayedSave.insert(ch);
}

bool CHARACTER_MANAGER::FlushDelayedSave(LPCHARACTER ch)
{
	CHARACTER_SET::iterator it = m_set_pkChrForDelayedSave.find(ch);

	if (it == m_set_pkChrForDelayedSave.end())
		return false;

	m_set_pkChrForDelayedSave.erase(it);
	ch->SaveReal();
	return true;
}

void CHARACTER_MANAGER::RegisterForMonsterLog(LPCHARACTER ch)
{
	m_set_pkChrMonsterLog.insert(ch);
}

void CHARACTER_MANAGER::UnregisterForMonsterLog(LPCHARACTER ch)
{
	m_set_pkChrMonsterLog.erase(ch);
}

void CHARACTER_MANAGER::PacketMonsterLog(LPCHARACTER ch, const void* buf, int size)
{
	itertype(m_set_pkChrMonsterLog) it;

	for (it = m_set_pkChrMonsterLog.begin(); it!=m_set_pkChrMonsterLog.end();++it)
	{
		LPCHARACTER c = *it;

		if (ch && DISTANCE_APPROX(c->GetX()-ch->GetX(), c->GetY()-ch->GetY())>6000)
			continue;

		LPDESC d = c->GetDesc();

		if (d)
			d->Packet(buf, size);
	}
}

void CHARACTER_MANAGER::KillLog(DWORD dwVnum)
{
	const DWORD SEND_LIMIT = 10000;

	itertype(m_map_dwMobKillCount) it = m_map_dwMobKillCount.find(dwVnum);

	if (it == m_map_dwMobKillCount.end())
		m_map_dwMobKillCount.insert(std::make_pair(dwVnum, 1));
	else
	{
		++it->second;

		if (it->second > SEND_LIMIT)
		{
			DBManager::instance().SendMoneyLog(MONEY_LOG_MONSTER_KILL, it->first, it->second);
			m_map_dwMobKillCount.erase(it);
		}
	}
}

void CHARACTER_MANAGER::RegisterRaceNum(DWORD dwVnum)
{
	m_set_dwRegisteredRaceNum.insert(dwVnum);
}

void CHARACTER_MANAGER::RegisterRaceNumMap(LPCHARACTER ch)
{
	DWORD dwVnum = ch->GetRaceNum();

	if (m_set_dwRegisteredRaceNum.find(dwVnum) != m_set_dwRegisteredRaceNum.end()) // µî·ÏµÈ ¹øÈ£ ÀÌ¸é
	{
		sys_log(0, "RegisterRaceNumMap %s %u", ch->GetName(), dwVnum);
		m_map_pkChrByRaceNum[dwVnum].insert(ch);
	}
}

void CHARACTER_MANAGER::UnregisterRaceNumMap(LPCHARACTER ch)
{
	DWORD dwVnum = ch->GetRaceNum();

	itertype(m_map_pkChrByRaceNum) it = m_map_pkChrByRaceNum.find(dwVnum);

	if (it != m_map_pkChrByRaceNum.end())
		it->second.erase(ch);
}

bool CHARACTER_MANAGER::GetCharactersByRaceNum(DWORD dwRaceNum, CharacterVectorInteractor & i)
{
	std::map<DWORD, CHARACTER_SET>::iterator it = m_map_pkChrByRaceNum.find(dwRaceNum);

	if (it == m_map_pkChrByRaceNum.end())
		return false;

	// ÄÁÅ×ÀÌ³Ê º¹»ç
	i = it->second;
	return true;
}

#define FIND_JOB_WARRIOR_0	(1 << 3)
#define FIND_JOB_WARRIOR_1	(1 << 4)
#define FIND_JOB_WARRIOR_2	(1 << 5)
#define FIND_JOB_WARRIOR	(FIND_JOB_WARRIOR_0 | FIND_JOB_WARRIOR_1 | FIND_JOB_WARRIOR_2)
#define FIND_JOB_ASSASSIN_0	(1 << 6)
#define FIND_JOB_ASSASSIN_1	(1 << 7)
#define FIND_JOB_ASSASSIN_2	(1 << 8)
#define FIND_JOB_ASSASSIN	(FIND_JOB_ASSASSIN_0 | FIND_JOB_ASSASSIN_1 | FIND_JOB_ASSASSIN_2)
#define FIND_JOB_SURA_0		(1 << 9)
#define FIND_JOB_SURA_1		(1 << 10)
#define FIND_JOB_SURA_2		(1 << 11)
#define FIND_JOB_SURA		(FIND_JOB_SURA_0 | FIND_JOB_SURA_1 | FIND_JOB_SURA_2)
#define FIND_JOB_SHAMAN_0	(1 << 12)
#define FIND_JOB_SHAMAN_1	(1 << 13)
#define FIND_JOB_SHAMAN_2	(1 << 14)
#define FIND_JOB_SHAMAN		(FIND_JOB_SHAMAN_0 | FIND_JOB_SHAMAN_1 | FIND_JOB_SHAMAN_2)

//
// (job+1)*3+(skill_group)
//
LPCHARACTER CHARACTER_MANAGER::FindSpecifyPC(unsigned int uiJobFlag, long lMapIndex, LPCHARACTER except, int iMinLevel, int iMaxLevel)
{
	LPCHARACTER chFind = NULL;
	itertype(m_map_pkChrByPID) it;
	int n = 0;

	for (it = m_map_pkChrByPID.begin(); it != m_map_pkChrByPID.end(); ++it)
	{
		LPCHARACTER ch = it->second;

		if (ch == except)
			continue;

		if (ch->GetLevel() < iMinLevel)
			continue;

		if (ch->GetLevel() > iMaxLevel)
			continue;

		if (ch->GetMapIndex() != lMapIndex)
			continue;

		if (uiJobFlag)
		{
			unsigned int uiChrJob = (1 << ((ch->GetJob() + 1) * 3 + ch->GetSkillGroup()));

			if (!IS_SET(uiJobFlag, uiChrJob))
				continue;
		}

		if (!chFind || number(1, ++n) == 1)
			chFind = ch;
	}

	return chFind;
}

int CHARACTER_MANAGER::GetMobItemRate(LPCHARACTER ch)	
{ 
	//PREVENT_TOXICATION_FOR_CHINA
	if ( LC_IsNewCIBN() )
	{
		if ( ch->IsOverTime( OT_3HOUR ) )
		{
			if (ch && ch->GetPremiumRemainSeconds(PREMIUM_ITEM) > 0)
				return m_iMobItemRatePremium/2;
			return m_iMobItemRate/2; 
		}
		else if ( ch->IsOverTime( OT_5HOUR ) )
		{
			return 0;
		}
	}
	//END_PREVENT_TOXICATION_FOR_CHINA
	if (ch && ch->GetPremiumRemainSeconds(PREMIUM_ITEM) > 0)
		return m_iMobItemRatePremium;
	return m_iMobItemRate; 
}

int CHARACTER_MANAGER::GetMobDamageRate(LPCHARACTER ch)	
{ 
	return m_iMobDamageRate; 
}

int CHARACTER_MANAGER::GetMobGoldAmountRate(LPCHARACTER ch)
{ 
	if ( !ch )
		return m_iMobGoldAmountRate;

	//PREVENT_TOXICATION_FOR_CHINA
	if ( LC_IsNewCIBN() )
	{
		if ( ch->IsOverTime( OT_3HOUR ) )
		{
			if (ch && ch->GetPremiumRemainSeconds(PREMIUM_GOLD) > 0)
				return m_iMobGoldAmountRatePremium/2;
			return m_iMobGoldAmountRate/2; 
		}
		else if ( ch->IsOverTime( OT_5HOUR ) )
		{
			return 0;
		}
	}
	//END_PREVENT_TOXICATION_FOR_CHINA
	if (ch && ch->GetPremiumRemainSeconds(PREMIUM_GOLD) > 0)
		return m_iMobGoldAmountRatePremium;
	return m_iMobGoldAmountRate; 
}

int CHARACTER_MANAGER::GetMobGoldDropRate(LPCHARACTER ch)
{
	if ( !ch )
		return m_iMobGoldDropRate;

	//PREVENT_TOXICATION_FOR_CHINA
	if ( LC_IsNewCIBN() )
	{
		if ( ch->IsOverTime( OT_3HOUR ) )
		{
			if (ch && ch->GetPremiumRemainSeconds(PREMIUM_GOLD) > 0)
				return m_iMobGoldDropRatePremium/2;
			return m_iMobGoldDropRate/2;
		}
		else if ( ch->IsOverTime( OT_5HOUR ) )
		{
			return 0;
		}
	}
	//END_PREVENT_TOXICATION_FOR_CHINA
	
	if (ch && ch->GetPremiumRemainSeconds(PREMIUM_GOLD) > 0)
		return m_iMobGoldDropRatePremium;
	return m_iMobGoldDropRate;
}

int CHARACTER_MANAGER::GetMobExpRate(LPCHARACTER ch)
{ 
	if ( !ch )
		return m_iMobExpRate;

	if ( LC_IsNewCIBN() )
	{
		if ( ch->IsOverTime( OT_3HOUR ) )
		{
			if (ch && ch->GetPremiumRemainSeconds(PREMIUM_EXP) > 0)
				return m_iMobExpRatePremium/2;
			return m_iMobExpRate/2; 
		}
		else if ( ch->IsOverTime( OT_5HOUR ) )
		{
			return 0;
		}
	}
	if (ch && ch->GetPremiumRemainSeconds(PREMIUM_EXP) > 0)
		return m_iMobExpRatePremium;
	return m_iMobExpRate; 
}

int	CHARACTER_MANAGER::GetUserDamageRate(LPCHARACTER ch)
{
	if (!ch)
		return m_iUserDamageRate;

	if (ch && ch->GetPremiumRemainSeconds(PREMIUM_EXP) > 0)
		return m_iUserDamageRatePremium;

	return m_iUserDamageRate;
}

void CHARACTER_MANAGER::SendScriptToMap(long lMapIndex, const std::string & s)
{
	LPSECTREE_MAP pSecMap = SECTREE_MANAGER::instance().GetMap(lMapIndex);

	if (NULL == pSecMap)
		return;

	struct packet_script p;

	p.header = HEADER_GC_SCRIPT;
	p.skin = 1;
	p.src_size = s.size();

	quest::FSendPacket f;
	p.size = p.src_size + sizeof(struct packet_script);
	f.buf.write(&p, sizeof(struct packet_script));
	f.buf.write(&s[0], s.size());

	pSecMap->for_each(f);
}

bool CHARACTER_MANAGER::BeginPendingDestroy()
{
	// Begin ÀÌ ÈÄ¿¡ BeginÀ» ¶Ç ÇÏ´Â °æ¿ì¿¡ Flush ÇÏÁö ¾Ê´Â ±â´É Áö¿øÀ» À§ÇØ
	// ÀÌ¹Ì ½ÃÀÛµÇ¾îÀÖÀ¸¸é false ¸®ÅÏ Ã³¸®
	if (m_bUsePendingDestroy)
		return false;

	m_bUsePendingDestroy = true;
	return true;
}

void CHARACTER_MANAGER::FlushPendingDestroy()
{
	using namespace std;

	m_bUsePendingDestroy = false; // ÇÃ·¡±×¸¦ ¸ÕÀú ¼³Á¤ÇØ¾ß ½ÇÁ¦ Destroy Ã³¸®°¡ µÊ

	if (!m_set_pkChrPendingDestroy.empty())
	{
		sys_log(0, "FlushPendingDestroy size %d", m_set_pkChrPendingDestroy.size());
		
		CHARACTER_SET::iterator it = m_set_pkChrPendingDestroy.begin(),
			end = m_set_pkChrPendingDestroy.end();
		for ( ; it != end; ++it) {
			M2_DESTROY_CHARACTER(*it);
		}

		m_set_pkChrPendingDestroy.clear();
	}
}

void BroadcastNoticeEx(bool bFlag, const char* c_pszBuf, ...)
{
	char szChatBuf[CHAT_MAX_LEN + 1];
	va_list args;
	va_start(args, c_pszBuf);
	vsnprintf(szChatBuf, sizeof(szChatBuf), c_pszBuf, args);
	va_end(args);
	BroadcastNotice(szChatBuf);
}

#ifdef __BACK_DUNGEON__
bool CHARACTER_MANAGER::CheckBackDungeon(LPCHARACTER ch, BYTE checkType, DWORD mapIdx)
{
	if (!ch && checkType != BACK_DUNGEON_REMOVE)
		return false;

	// std::map<DWORD, std::map<std::pair<DWORD, WORD>, std::vector<DWORD>>> m_mapbackDungeon;

	if (checkType == BACK_DUNGEON_SAVE)
	{
		const DWORD dungeonIdx = ch->GetMapIndex();
		if (dungeonIdx < 10000)
			return false;
		LPDUNGEON dungeon = CDungeonManager::Instance().FindByMapIndex(dungeonIdx);
		if (!dungeon)
			return false;
		if (dungeon->GetFlag("can_back_dungeon") != 1)
			return false;
		const DWORD mapIdx = dungeonIdx / 10000;
		auto it = m_mapbackDungeon.find(mapIdx);
		if (it == m_mapbackDungeon.end())
		{
			std::map<std::pair<DWORD, WORD>, std::vector<DWORD>> m_mapList;
			m_mapbackDungeon.emplace(mapIdx, m_mapList);
			it = m_mapbackDungeon.find(mapIdx);
		}
		auto itDungeon = it->second.find(std::make_pair(dungeonIdx, mother_port));
		if (itDungeon == it->second.end())
		{
			std::vector<DWORD> m_pidList;
			it->second.emplace(std::make_pair(dungeonIdx, mother_port), m_pidList);
			itDungeon = it->second.find(std::make_pair(dungeonIdx, mother_port));
		}
		if(std::find(itDungeon->second.begin(), itDungeon->second.end(),ch->GetPlayerID()) == itDungeon->second.end())
			itDungeon->second.emplace_back(ch->GetPlayerID());
	}
	else if (checkType == BACK_DUNGEON_REMOVE)
	{
		if (mapIdx < 10000)
			return false;

		auto it = m_mapbackDungeon.find(mapIdx / 10000);
		if (it != m_mapbackDungeon.end())
		{
			for (auto& [dungeonData, playerList] : it->second)
			{
				if (mapIdx == dungeonData.first)
				{
					it->second.erase(dungeonData);
					return true;
				}
			}
		}
	}
	else if (checkType == BACK_DUNGEON_CHECK || checkType == BACK_DUNGEON_WARP)
	{
		const DWORD curretMapIdx = ch->GetMapIndex();
		if (curretMapIdx > 10000)
			return false;

		int wukongLimit = ch->GetQuestFlag("wukong.currentLimit");
		int nephriteLimit = ch->GetQuestFlag("nephrite_cave.currentLimit");
		int devilTowerLimit = ch->GetQuestFlag("deviltower_zone.currentLimit");
		int atlantisLimit = ch->GetQuestFlag("atlantis_ruins.currentLimit");
		int cristalcaveLimit = ch->GetQuestFlag("crystal_dungeon.currentLimit");
		int baronneLimit = ch->GetQuestFlag("baronne.currentLimit");
		int catatowerLimit = ch->GetQuestFlag("devilcatacomb_zone.currentLimit");
		int vikingLimit = ch->GetQuestFlag("viking_dungeon.currentLimit");
		int altarLimit = ch->GetQuestFlag("egypt_altar.currentLimit");
		//int beranLimit = ch->GetQuestFlag("deviltower_zone.currentLimit");
		//int razadorLimit = ch->GetQuestFlag("nephrite_cave.currentLimit");
		//int nemereLimit = ch->GetQuestFlag("deviltower_zone.currentLimit");
		//int jotunLimit = ch->GetQuestFlag("nephrite_cave.currentLimit");
		//int hydraLimit = ch->GetQuestFlag("deviltower_zone.currentLimit");
		//int meleyLimit = ch->GetQuestFlag("nephrite_cave.currentLimit");

		const std::map<DWORD, std::vector<DWORD>> m_baseToDungeonIdx = {
			{
				3, // map2 baseMapidx
				{
					57,//wukong_dungeon
				},
			},
			{
				23, // map2 baseMapidx
				{
					57,//wukong_dungeon
				},
			},
			{
				43, // map2 baseMapidx
				{
					57,//wukong_dungeon
				},
			},
			{
				64, //map orc baseMapidx
				{
					52, //nephrit_cave
				},
			},
			{
				65, // baseMapidx
				{
					66,//devil-tower
					216,//catacomb_dungeon
				},
			},
			{
				63, // baseMapidx
				{
					56,//atlantis_ruins
				},
			},
			{
				62, // mapfeu baseMapidx
				{
					51,//crystal_dungeon
					351, // purgatory_dungeon
				},
			},
			{
				217, // v3 baseMapidx
				{
					217, // baronne_dungeon
				},
			},
			{
				61, // sohan baseMapidx
				{
					58,//viking_dungeon
					352, // snow_dungeon
				},
			},
			{
				73, // sohan baseMapidx
				{
					208,//dragon_lair_dungeon
				},
			},
			{
				353, //map foret enchantée
				{
					353, //erebus_dungeon
				},
			},
			{
				304, //map montagne du tonerre
				{
					59, //egypt_altar
				},
			}
		};

		const auto itBase = m_baseToDungeonIdx.find(curretMapIdx);
		if (itBase != m_baseToDungeonIdx.end())
		{
			for (const auto& dungeonIdx : itBase->second)
			{
				auto it = m_mapbackDungeon.find(dungeonIdx);
				if (it != m_mapbackDungeon.end())
				{
					for (auto& [dungeonData, playerList] : it->second)
					{
						LPDUNGEON dungeon = CDungeonManager::Instance().FindByMapIndex(dungeonData.first);

						bool limitReached = false;
						if (dungeonIdx == 57 && wukongLimit >= 5)
							limitReached = true;
						else if (dungeonIdx == 52 && nephriteLimit >= 5)
							limitReached = true;
						else if (dungeonIdx == 66 && devilTowerLimit >= 5)
							limitReached = true;
						else if (dungeonIdx == 56 && atlantisLimit >= 5)
							limitReached = true;
						else if (dungeonIdx == 51 && cristalcaveLimit >= 5)
							limitReached = true;
						else if (dungeonIdx == 217 && baronneLimit >= 5)
							limitReached = true;
						else if (dungeonIdx == 216 && catatowerLimit >= 5)
							limitReached = true;
						else if (dungeonIdx == 58 && vikingLimit >= 5)
							limitReached = true;
						else if (dungeonIdx == 59 && altarLimit >= 5)
							limitReached = true;
							
						if (limitReached)
							continue;
					
						if (std::find(playerList.begin(), playerList.end(), ch->GetPlayerID()) == playerList.end())
							continue;
						else if (!dungeon)
							continue;
						else if (dungeon->GetFlag("can_back_dungeon") != 1)
							continue;

						if (checkType == BACK_DUNGEON_WARP)
						{
							if (mapIdx == dungeonData.first)
							{
								ch->WarpSet(dungeon->GetFlag("LAST_X"), dungeon->GetFlag("LAST_Y"), dungeonData.first);
								return true;
							}
						}
						else
							ch->ChatPacket(CHAT_TYPE_COMMAND, "ReJoinDungeonDialog %d", dungeonData.first);
					}
				}
			}
		}
	}
	return false;
}
#endif

CharacterVectorInteractor::CharacterVectorInteractor(const CHARACTER_SET & r)
{
	using namespace std;
#if defined(__GNUC__) && !defined(__clang__)
	using namespace __gnu_cxx;
#endif

	reserve(r.size());
#if defined(__GNUC__) && !defined(__clang__)
	transform(r.begin(), r.end(), back_inserter(*this), identity<CHARACTER_SET::value_type>());
#else
	insert(end(), r.begin(), r.end());
#endif

	if (CHARACTER_MANAGER::instance().BeginPendingDestroy())
		m_bMyBegin = true;
}

CharacterVectorInteractor::~CharacterVectorInteractor()
{
	if (m_bMyBegin)
		CHARACTER_MANAGER::instance().FlushPendingDestroy();
}

#ifdef ENABLE_ITEMSHOP
#include "desc_client.h"
#include "desc_manager.h"
void CHARACTER_MANAGER::LoadItemShopLogReal(LPCHARACTER ch, const char* c_pData)
{
	if (!ch)
		return;

	BYTE subIndex = ITEMSHOP_LOG;

	const int logCount = *(int*)c_pData;
	c_pData += sizeof(int);
	std::vector<TIShopLogData> m_vec;
	if (logCount)
	{
		for (DWORD j = 0; j < logCount; ++j)
		{
			const TIShopLogData logData = *(TIShopLogData*)c_pData;
			m_vec.emplace_back(logData);
			c_pData += sizeof(TIShopLogData);
		}
	}

	TPacketGCItemShop p;
	p.header = HEADER_GC_ITEMSHOP;
	p.size = sizeof(TPacketGCItemShop) + sizeof(BYTE) + sizeof(int) + (sizeof(TIShopLogData) * logCount);

	TEMP_BUFFER buf;
	buf.write(&p, sizeof(TPacketGCItemShop));
	buf.write(&subIndex, sizeof(BYTE));
	buf.write(&logCount, sizeof(int));
	if(logCount)
		buf.write(m_vec.data(), sizeof(TIShopLogData)* logCount);
	
	ch->GetDesc()->Packet(buf.read_peek(), buf.size());
}
void CHARACTER_MANAGER::LoadItemShopLog(LPCHARACTER ch)
{
	BYTE subIndex = ITEMSHOP_LOG;
	DWORD accountID = ch->GetDesc()->GetAccountTable().id;

	db_clientdesc->DBPacketHeader(HEADER_GD_ITEMSHOP, ch->GetDesc()->GetHandle(), sizeof(BYTE)+sizeof(DWORD));
	db_clientdesc->Packet(&subIndex, sizeof(BYTE));
	db_clientdesc->Packet(&accountID, sizeof(DWORD));
}
void CHARACTER_MANAGER::LoadItemShopData(LPCHARACTER ch, bool isAll)
{
	TEMP_BUFFER buf;
	TPacketGCItemShop p;
	p.header = HEADER_GC_ITEMSHOP;
	
	long long dragonCoin = ch->GetDragonCoin();

	if (isAll)
	{

		int calculateSize = 0;
		BYTE subIndex = ITEMSHOP_LOAD;
		calculateSize += sizeof(BYTE);

		calculateSize += sizeof(long long);//dragon coin
		calculateSize += sizeof(int);//updatetime

		int categoryTotalSize = m_IShopManager.size();
		calculateSize += sizeof(int);

		if (m_IShopManager.size())
		{
			for (auto it = m_IShopManager.begin(); it != m_IShopManager.end(); ++it)
			{
				// BYTE categoryIndex = it->first;
				calculateSize += sizeof(BYTE);
				// BYTE categorySize = it->second.size();
				calculateSize += sizeof(BYTE);

				if (it->second.size())
				{
					for (auto itEx = it->second.begin(); itEx != it->second.end(); ++itEx)
					{
						// BYTE categorySubIndex = itEx->first;
						calculateSize += sizeof(BYTE);
						BYTE categorySubSize = itEx->second.size();
						calculateSize += sizeof(BYTE);
						if (categorySubSize)
							calculateSize += sizeof(TIShopData) * categorySubSize;
					}
				}
			}
		}

		
		p.size = sizeof(TPacketGCItemShop) + calculateSize;

		
		buf.write(&p, sizeof(TPacketGCItemShop));
		buf.write(&subIndex, sizeof(BYTE));
		buf.write(&dragonCoin, sizeof(long long));
		buf.write(&itemshopUpdateTime, sizeof(int));
		buf.write(&categoryTotalSize, sizeof(int));

		if (m_IShopManager.size())
		{
			for (auto it = m_IShopManager.begin(); it != m_IShopManager.end(); ++it)
			{
				BYTE categoryIndex = it->first;
				buf.write(&categoryIndex, sizeof(BYTE));
				BYTE categorySize = it->second.size();
				buf.write(&categorySize, sizeof(BYTE));
				if (it->second.size())
				{
					for (auto itEx = it->second.begin(); itEx != it->second.end(); ++itEx)
					{
						BYTE categorySubIndex = itEx->first;
						buf.write(&categorySubIndex, sizeof(BYTE));
						BYTE categorySubSize = itEx->second.size();
						buf.write(&categorySubSize, sizeof(BYTE));
						if (categorySubSize)
							buf.write(itEx->second.data(), sizeof(TIShopData) * categorySubSize);
					}
				}
			}
		}
	}
	else
	{
		p.size = sizeof(TPacketGCItemShop) + sizeof(BYTE)+sizeof(int)+sizeof(int);
		buf.write(&p, sizeof(TPacketGCItemShop));
		BYTE subIndex = ITEMSHOP_LOAD;
		buf.write(&subIndex, sizeof(BYTE));
		buf.write(&dragonCoin, sizeof(long long));
		buf.write(&itemshopUpdateTime, sizeof(int));
		int categoryTotalSize = 9999;
		buf.write(&categoryTotalSize, sizeof(int));
	}
	ch->GetDesc()->Packet(buf.read_peek(), buf.size());
}
void CHARACTER_MANAGER::LoadItemShopBuyReal(LPCHARACTER ch, const char* c_pData)
{
	if (!ch)
		return;
	const BYTE returnType = *(BYTE*)c_pData;
	c_pData += sizeof(BYTE);

	if (returnType == 0)
	{
		//ch->ChatPacket(CHAT_TYPE_INFO, "991");
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("991"));
		return;
	}
	else if (returnType == 1)
	{
		const int weekMaxCount = *(int*)c_pData;
		c_pData += sizeof(int);
		//ch->ChatPacket(CHAT_TYPE_INFO, "994 %d", weekMaxCount);
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("994"), weekMaxCount);
		return;
	}
	else if (returnType == 2)
	{
		const int monthMaxCount = *(int*)c_pData;
		c_pData += sizeof(int);
		//ch->ChatPacket(CHAT_TYPE_INFO, "995 %d", monthMaxCount);
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("995"), monthMaxCount);
		return;
	}

	const bool isOpenLog = *(bool*)c_pData;
	c_pData += sizeof(bool);

	const DWORD itemVnum = *(DWORD*)c_pData;
	c_pData += sizeof(DWORD);

	const int itemCount = *(int*)c_pData;
	c_pData += sizeof(int);

	const long long itemPrice = *(long long*)c_pData;
	c_pData += sizeof(long long);

#ifdef ENABLE_ITEMSHOP_TO_INVENTORY
	ch->AutoGiveItem(itemVnum, itemCount);
#endif

	TEMP_BUFFER buf;
	TPacketGCItemShop p;
	p.header = HEADER_GC_ITEMSHOP;
	p.size = sizeof(TPacketGCItemShop) + sizeof(BYTE) + sizeof(long long) + sizeof(bool);

	if(isOpenLog)
		p.size += sizeof(TIShopLogData);

	BYTE subIndex = ITEMSHOP_DRAGONCOIN;
	long long dragonCoin = ch->GetDragonCoin();

	buf.write(&p, sizeof(TPacketGCItemShop));
	buf.write(&subIndex, sizeof(BYTE));
	buf.write(&dragonCoin, sizeof(long long));
	buf.write(&isOpenLog, sizeof(bool));
	if (isOpenLog)
	{
		const TIShopLogData logData = *(TIShopLogData*)c_pData;
		c_pData += sizeof(TIShopLogData);

		buf.write(&logData, sizeof(TIShopLogData));
	}
	ch->GetDesc()->Packet(buf.read_peek(), buf.size());

	TItemTable* pItem = ITEM_MANAGER::instance().GetTable(itemVnum);
	if(!pItem)
		return;
	if(itemCount > 1)
		//ch->ChatPacket(CHAT_TYPE_INFO, "992 I%d %d %lld", itemVnum, itemCount, itemPrice);
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("992"), pItem->szLocaleName, itemCount, itemPrice);
	else
		//ch->ChatPacket(CHAT_TYPE_INFO, "993 I%d %lld", itemVnum, itemPrice);
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("993"), pItem->szLocaleName, itemPrice);
}
void CHARACTER_MANAGER::LoadItemShopBuy(LPCHARACTER ch, int itemID, int itemCount)
{
	if (itemCount > 20)
		return;

	if (m_IShopManager.size())
	{
		for (auto it = m_IShopManager.begin(); it != m_IShopManager.end(); ++it)
		{
			if (it->second.size())
			{
				for (auto itEx = it->second.begin(); itEx != it->second.end(); ++itEx)
				{
					if (itEx->second.size())
					{
						for (auto itReal = itEx->second.begin(); itReal != itEx->second.end(); ++itReal)
						{
							const TIShopData& itemData = *itReal;
							if (itemData.id == itemID)
							{
								DWORD dragonCoin = ch->GetDragonCoin();
								long long itemPrice = itemData.itemPrice*itemCount;
								if (itemData.discount > 0)
									itemPrice = long((float(itemData.itemPrice) / 100.0) * float(100 - itemData.discount));

								if (itemPrice > dragonCoin)
								{
									//ch->ChatPacket(CHAT_TYPE_INFO, "991");
									ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("991"));
									return;
								}

								DWORD accountID = ch->GetDesc()->GetAccountTable().id;
								BYTE subIndex = ITEMSHOP_BUY;
								char playerName[CHARACTER_NAME_MAX_LEN + 1];
								strlcpy(playerName, ch->GetName(), sizeof(playerName));

								char ipAdress[16];
								strlcpy(ipAdress, ch->GetDesc()->GetHostName(), sizeof(ipAdress));

								TEMP_BUFFER buf;
								buf.write(&subIndex, sizeof(BYTE));
								buf.write(&accountID, sizeof(DWORD));
								buf.write(&playerName, sizeof(playerName));
								buf.write(&ipAdress, sizeof(ipAdress));
								buf.write(&itemID, sizeof(int));
								buf.write(&itemCount, sizeof(int));
								bool isLogOpen = (ch->GetProtectTime("itemshop.log") == 1)?true:false;
								buf.write(&isLogOpen, sizeof(bool));

								db_clientdesc->DBPacketHeader(HEADER_GD_ITEMSHOP, ch->GetDesc()->GetHandle(), buf.size());
								db_clientdesc->Packet(buf.read_peek(), buf.size());

								return;
							}
						}
					}
				}
			}
		}
	}


}
void RefreshItemShop(LPDESC d)
{
	LPCHARACTER ch = d->GetCharacter();
	if (!ch)
		return;
	if (ch->GetProtectTime("itemshop.load") == 1)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("990"));
		CHARACTER_MANAGER::Instance().LoadItemShopData(ch, true);
	}
}
void CHARACTER_MANAGER::LoadItemShopData(const char* c_pData)
{
	m_IShopManager.clear();

	const int updateTime = *(int*)c_pData;
	c_pData += sizeof(int);

	const bool isManuelUpdate = *(bool*)c_pData;
	c_pData += sizeof(bool);

	const int categoryTotalSize = *(int*)c_pData;
	c_pData += sizeof(int);

	itemshopUpdateTime = updateTime;

	for (DWORD j = 0; j < categoryTotalSize; ++j)
	{
		const BYTE categoryIndex = *(BYTE*)c_pData;
		c_pData += sizeof(BYTE);
		const BYTE categorySize = *(BYTE*)c_pData;
		c_pData += sizeof(BYTE);

		std::map<BYTE, std::vector<TIShopData>> m_map;
		m_map.clear();

		for (DWORD x = 0; x < categorySize; ++x)
		{
			const BYTE categorySubIndex = *(BYTE*)c_pData;
			c_pData += sizeof(BYTE);

			const BYTE categorySubSize = *(BYTE*)c_pData;
			c_pData += sizeof(BYTE);

			std::vector<TIShopData> m_vec;
			m_vec.clear();

			for (DWORD b = 0; b < categorySubSize; ++b)
			{
				const TIShopData itemData = *(TIShopData*)c_pData;

				m_vec.emplace_back(itemData);
				c_pData += sizeof(TIShopData);
			}

			if(m_vec.size())
				m_map.emplace(categorySubIndex, m_vec);
		}
		if(m_map.size())
			m_IShopManager.emplace(categoryIndex, m_map);
	}

	if (isManuelUpdate)
	{
		const DESC_MANAGER::DESC_SET& c_ref_set = DESC_MANAGER::instance().GetClientSet();
		std::for_each(c_ref_set.begin(), c_ref_set.end(), RefreshItemShop);
	}
}
#endif


#ifdef __DUNGEON_INFO__
bool sortByTime(const TDungeonRank& a, const TDungeonRank& b){return a.value < b.value;}
bool sortByVal(const TDungeonRank& a, const TDungeonRank& b){return a.value > b.value;}
void CHARACTER_MANAGER::SendDungeonRank(LPCHARACTER ch, DWORD mobIdx, BYTE rankIdx)
{
	const auto it = m_mapDungeonList.find(mobIdx);
	if (it == m_mapDungeonList.end())
		return;

	bool reLoad = false;

	auto itMob = m_mapDungeonRank.find(mobIdx);
	if (itMob == m_mapDungeonRank.end())
	{
		std::map<BYTE, std::pair<std::vector<TDungeonRank>, int>> m_data;
		m_mapDungeonRank.emplace(mobIdx, m_data);
		itMob = m_mapDungeonRank.find(mobIdx);
		reLoad = true;
	}

	auto itRank = itMob->second.find(rankIdx);
	if (itRank == itMob->second.end())
	{
		reLoad = true;
		std::pair<std::vector<TDungeonRank>, int> m_vec;
		itMob->second.emplace(rankIdx, m_vec);
		itRank = itMob->second.find(rankIdx);
	}

	if (!reLoad && itRank->second.second < time(0))
		reLoad = true;


	if (reLoad)
	{
		itRank->second.first.clear();
		char szQuery[1024];
		if(rankIdx == 0)
			snprintf(szQuery, sizeof(szQuery), "SELECT dwPID, lValue FROM quest WHERE szName = 'dungeon' and szState = '%u_completed' and lValue > 0 ORDER BY lValue DESC LIMIT 10", mobIdx);
		else if(rankIdx == 1)
			snprintf(szQuery, sizeof(szQuery), "SELECT dwPID, lValue FROM quest WHERE szName = 'dungeon' and szState = '%u_fastest' and lValue > 0 ORDER BY lValue ASC LIMIT 10", mobIdx);
		else if (rankIdx == 2)
			snprintf(szQuery, sizeof(szQuery), "SELECT dwPID, lValue FROM quest WHERE szName = 'dungeon' and szState = '%u_damage' and lValue > 0 ORDER BY lValue DESC LIMIT 10", mobIdx);

		std::unique_ptr<SQLMsg> pMsg(DBManager::Instance().DirectQuery(szQuery));
		if (pMsg->Get()->pSQLResult)
		{
			MYSQL_ROW mRow;
			while (NULL != (mRow = mysql_fetch_row(pMsg->Get()->pSQLResult)))
			{
				TDungeonRank dungeonRank;
				memset(&dungeonRank, 0, sizeof(dungeonRank));
				DWORD playerID;
				str_to_number(playerID, mRow[0]);
				str_to_number(dungeonRank.value, mRow[1]);
				snprintf(szQuery, sizeof(szQuery), "SELECT name, level FROM player WHERE id = %d", playerID);
				std::unique_ptr<SQLMsg> pMsg2(DBManager::instance().DirectQuery(szQuery));
				MYSQL_ROW  playerRow = mysql_fetch_row(pMsg2->Get()->pSQLResult);
				if (playerRow)
				{
					strlcpy(dungeonRank.name, playerRow[0], sizeof(dungeonRank.name));
					str_to_number(dungeonRank.level, playerRow[1]);
				}
				itRank->second.first.emplace_back(dungeonRank);
			}
			if (itRank->second.first.size())
			{
				if(rankIdx == 1)
					std::sort(itRank->second.first.begin(), itRank->second.first.end(), sortByTime);
				else
					std::sort(itRank->second.first.begin(), itRank->second.first.end(), sortByVal);
			}
		}
		itRank->second.second = time(0) + (60 * 5);
	}

	std::string cmd("");

	for (BYTE j = 0; j < itRank->second.first.size(); ++j)
	{
		const auto& rank = itRank->second.first[j];

		cmd += rank.name;
		cmd += "|";
		cmd += std::to_string(rank.value);
		cmd += "|";
		cmd += std::to_string(rank.level);
		cmd += "#";
	}
	if (cmd == "")
		cmd = "-";
	ch->ChatPacket(CHAT_TYPE_COMMAND, "dungeon_log_info %u %u %s", mobIdx, rankIdx, cmd.c_str());
}
#endif


#ifdef ENABLE_REWARD_SYSTEM
const char* GetRewardIndexToString(BYTE rewardIndex)
{
	std::map<BYTE, std::string> rewardNames = {
		{REWARD_60,"REWARD_60"},
		{REWARD_75,"REWARD_75"},
		{REWARD_90,"REWARD_90"},
		{REWARD_105,"REWARD_105"},
		{REWARD_120,"REWARD_120"},
		{REWARD_PET_81,"REWARD_PET_81"},
		{REWARD_PET_105,"REWARD_PET_105"},
		{REWARD_PET_120,"REWARD_PET_120"},
		{REWARD_LEGENDARY_SKILL_SET,"REWARD_LEGENDARY_SKILL_SET"},
		{REWARD_WUKONG,"REWARD_WUKONG"},
		{REWARD_NEPHRITE,"REWARD_NEPHRITE"},
		{REWARD_TOWER,"REWARD_TOWER"},
		{REWARD_ATLANTIS,"REWARD_ATLANTIS"},
		{REWARD_CRYSTAL_DRAGON,"REWARD_CRYSTAL_DRAGON"},
		{REWARD_BARONNE,"REWARD_BARONNE"},
		{REWARD_AZRAEL,"REWARD_AZRAEL"},
		{REWARD_VIKING,"REWARD_VIKING"},
		{REWARD_BERAN,"REWARD_BERAN"},
		{REWARD_RAZADOR,"REWARD_RAZADOR"},
		{REWARD_NEMERE,"REWARD_NEMERE"},
		{REWARD_JOTUN,"REWARD_JOTUN"},
		{REWARD_HYDRA,"REWARD_HYDRA"},
		{REWARD_MELEY,"REWARD_MELEY"},
		{REWARD_BIOLO,"REWARD_BIOLO"},
		{REWARD_BATTLEPASS,"REWARD_BATTLEPASS"},
		{REWARD_ACCE,"REWARD_ACCE"},
		{REWARD_TITAN,"REWARD_TITAN"},
		{REWARD_SOUL_CRYSTAL,"REWARD_SOUL_CRYSTAL"},
		{REWARD_BELT_30,"REWARD_BELT_30"},
		{REWARD_BELT_50,"REWARD_BELT_50"},
		{REWARD_PENDANT,"REWARD_PENDANT"},
		{REWARD_AVERAGE,"REWARD_AVERAGE"},
		{REWARD_SKILL,"REWARD_SKILL"},
		{REWARD_BOSS,"REWARD_BOSS"},
		{REWARD_METIN,"REWARD_METIN"},
		{REWARD_METIN_ELITE,"REWARD_METIN_ELITE"},
		{REWARD_ENERGY_CRYSTAL,"REWARD_ENERGY_CRYSTAL"},
		{REWARD_AWAKE_30,"REWARD_AWAKE_30"},
		{REWARD_AWAKE_75,"REWARD_AWAKE_75"},
		{REWARD_TOURMALINE,"REWARD_TOURMALINE"},
		{REWARD_EGYPT_ALTAR,"REWARD_EGYPT_ALTAR"},
	};
	auto it = rewardNames.find(rewardIndex);
	if (it != rewardNames.end())
		return it->second.c_str();
	return 0;
}
BYTE GetRewardIndex(const char* szRewardName)
{
	std::map<std::string, BYTE> rewardNames = {
		{"REWARD_60",REWARD_60},
		{"REWARD_75",REWARD_75},
		{"REWARD_90",REWARD_90},
		{"REWARD_105",REWARD_105},
		{"REWARD_120",REWARD_120},
		{"REWARD_PET_81",REWARD_PET_81},
		{"REWARD_PET_105",REWARD_PET_105},
		{"REWARD_PET_120",REWARD_PET_120},
		{"REWARD_LEGENDARY_SKILL_SET",REWARD_LEGENDARY_SKILL_SET},
		{"REWARD_WUKONG",REWARD_WUKONG},
		{"REWARD_NEPHRITE",REWARD_NEPHRITE},
		{"REWARD_TOWER",REWARD_TOWER},
		{"REWARD_ATLANTIS",REWARD_ATLANTIS},
		{"REWARD_CRYSTAL_DRAGON",REWARD_CRYSTAL_DRAGON},
		{"REWARD_BARONNE",REWARD_BARONNE},
		{"REWARD_AZRAEL",REWARD_AZRAEL},
		{"REWARD_VIKING",REWARD_VIKING},
		{"REWARD_BERAN",REWARD_BERAN},
		{"REWARD_RAZADOR",REWARD_RAZADOR},
		{"REWARD_NEMERE",REWARD_NEMERE},
		{"REWARD_JOTUN",REWARD_JOTUN},
		{"REWARD_HYDRA",REWARD_HYDRA},
		{"REWARD_MELEY",REWARD_MELEY},
		{"REWARD_BIOLO",REWARD_BIOLO},
		{"REWARD_BATTLEPASS",REWARD_BATTLEPASS},
		{"REWARD_ACCE",REWARD_ACCE},
		{"REWARD_TITAN",REWARD_TITAN},
		{"REWARD_SOUL_CRYSTAL",REWARD_SOUL_CRYSTAL},
		{"REWARD_BELT_30",REWARD_BELT_30},
		{"REWARD_BELT_50",REWARD_BELT_50},
		{"REWARD_PENDANT",REWARD_PENDANT},
		{"REWARD_AVERAGE",REWARD_AVERAGE},
		{"REWARD_SKILL",REWARD_SKILL},
		{"REWARD_BOSS",REWARD_BOSS},
		{"REWARD_METIN",REWARD_METIN},
		{"REWARD_METIN_ELITE",REWARD_METIN_ELITE},
		{"REWARD_ENERGY_CRYSTAL",REWARD_ENERGY_CRYSTAL},
		{"REWARD_AWAKE_30",REWARD_AWAKE_30},
		{"REWARD_AWAKE_75",REWARD_AWAKE_75},
		{"REWARD_TOURMALINE",REWARD_TOURMALINE},
		{"REWARD_EGYPT_ALTAR",REWARD_EGYPT_ALTAR},
	};
	auto it = rewardNames.find(szRewardName);
	if (it != rewardNames.end())
		return it->second;
	return 0;
}
void CHARACTER_MANAGER::LoadRewardData()
{
	m_rewardData.clear();

	char szQuery[QUERY_MAX_LEN];
	snprintf(szQuery, sizeof(szQuery), "SELECT rewardIndex, lc_text, playerName, itemVnum0, itemCount0, itemVnum1, itemCount1, itemVnum2, itemCount2 FROM reward_table");
	std::unique_ptr<SQLMsg> pMsg(DBManager::instance().DirectQuery(szQuery));

	if (pMsg->Get()->uiNumRows != 0)
	{
		MYSQL_ROW row = NULL;
		while ((row = mysql_fetch_row(pMsg->Get()->pSQLResult)) != NULL)
		{
			int col = 0;
			TRewardInfo p;
			p.m_rewardItems.clear();

			char rewardName[50];
			DWORD rewardIndex;
			strlcpy(rewardName, row[col++], sizeof(rewardName));
			rewardIndex = GetRewardIndex(rewardName);

			strlcpy(p.lc_text, row[col++], sizeof(p.lc_text));
			strlcpy(p.playerName, row[col++], sizeof(p.playerName));
			for (BYTE j = 0; j < 3; ++j)
			{
				DWORD itemVnum, itemCount;
				str_to_number(itemVnum, row[col++]);
				str_to_number(itemCount, row[col++]);
				p.m_rewardItems.emplace_back(itemVnum, itemCount);
			}
			m_rewardData.emplace(rewardIndex, p);
		}
	}
}
bool CHARACTER_MANAGER::IsRewardEmpty(BYTE rewardIndex)
{
	auto it = m_rewardData.find(rewardIndex);
	if (it != m_rewardData.end())
	{
		if (strcmp(it->second.playerName, "") == 0)
			return true;
	}
	return false;
}
void CHARACTER_MANAGER::SendRewardInfo(LPCHARACTER ch)
{
	ch->SetProtectTime("RewardInfo", 1);
	std::string cmd="";//12
	if (m_rewardData.size())
	{
		for (auto it = m_rewardData.begin(); it != m_rewardData.end(); ++it)
		{
			if (strlen(it->second.playerName) > 1)
			{
				char text[60];
				snprintf(text, sizeof(text), "%d|%s#", it->first, it->second.playerName);
				cmd += text;
			}
			if (strlen(cmd.c_str()) + 12 > CHAT_MAX_LEN - 30)
			{
				ch->ChatPacket(CHAT_TYPE_COMMAND, "RewardInfo %s", cmd.c_str());
				cmd = "";
			}
		}
		if (strlen(cmd.c_str()) > 1)
			ch->ChatPacket(CHAT_TYPE_COMMAND, "RewardInfo %s", cmd.c_str());
	}
}

struct RewardForEach
{
	void operator() (LPDESC d)
	{
		LPCHARACTER ch = d->GetCharacter();
		if (ch == NULL)
			return;
		else if (ch->GetProtectTime("RewardInfo") != 1)
			return;
		CHARACTER_MANAGER::Instance().SendRewardInfo(ch);
	}
};
void CHARACTER_MANAGER::SetRewardData(BYTE rewardIndex, const char* playerName, bool isP2P)
{
	if (!IsRewardEmpty(rewardIndex))
		return;

	auto it = m_rewardData.find(rewardIndex);
	if (it == m_rewardData.end())
		return;
	TRewardInfo& rewardInfo = it->second;
	strlcpy(rewardInfo.playerName, playerName, sizeof(rewardInfo.playerName));

	if (isP2P)
	{
		LPCHARACTER ch = FindPC(playerName);
		if (ch)
		{
			for (DWORD j = 0; j < rewardInfo.m_rewardItems.size(); ++j)
				ch->AutoGiveItem(rewardInfo.m_rewardItems[j].first, rewardInfo.m_rewardItems[j].second);
		}

		char msg[CHAT_MAX_LEN+1];
		snprintf(msg, sizeof(msg), LC_TEXT(it->second.lc_text), playerName);
		//snprintf(msg, sizeof(msg), rewardInfo.lc_text, playerName);
		BroadcastNotice(msg);

		TPacketGGRewardInfo p;
		p.bHeader = HEADER_GG_REWARD_INFO;
		p.rewardIndex = rewardIndex;
		strlcpy(p.playerName, playerName, sizeof(p.playerName));
		P2P_MANAGER::Instance().Send(&p, sizeof(p));

		char szQuery[1024];
		snprintf(szQuery, sizeof(szQuery), "UPDATE reward_table SET playerName = '%s' WHERE lc_text = '%s'", playerName, rewardInfo.lc_text);
		std::unique_ptr<SQLMsg> pMsg(DBManager::instance().DirectQuery(szQuery));
	}
	const DESC_MANAGER::DESC_SET& c_ref_set = DESC_MANAGER::instance().GetClientSet();
	std::for_each(c_ref_set.begin(), c_ref_set.end(), RewardForEach());
}
#endif

#ifdef __RANKING_SYSTEM__
bool CHARACTER_MANAGER::GetRankData(BYTE rankIndex, std::vector<TRanking>& list)
{
	list.clear();
	auto it = rank_data.find(rankIndex);
	if (it == rank_data.end())
		return false;
	for (BYTE j = 0; j < it->second.size(); ++j)
		list.emplace_back(it->second[j]);
	return true;
}
bool CompareValue(TRanking i, TRanking j)
{
	return (i.value > j.value);
}
void CHARACTER_MANAGER::SetRankData(const char* c_pData)
{
	rank_data.clear();
	const BYTE rankTotalSize = *(BYTE*)c_pData;
	c_pData += sizeof(BYTE);

	for(DWORD j=0;j<rankTotalSize;++j)
	{
		const BYTE rankIndex = *(BYTE*)c_pData;
		c_pData += sizeof(BYTE);
		const BYTE rankSize = *(BYTE*)c_pData;
		c_pData += sizeof(BYTE);

		if(rankSize >0)
		{
			std::vector<TRanking> m_vec;
			for(DWORD x=0;x<rankSize;++x)
			{
				const TRanking rankData = *(TRanking*)c_pData;
				m_vec.emplace_back(rankData);
				c_pData += sizeof(TRanking);
			}
			
			std::stable_sort(m_vec.begin(), m_vec.end(), CompareValue);
			for(DWORD x=0;x<m_vec.size();++x)
				m_vec[x].index = x+1;
			rank_data.emplace(rankIndex, m_vec);
		}
	}
}
#endif

#ifdef ENABLE_EVENT_MANAGER
#include "item_manager.h"
#include "item.h"
#include "desc_client.h"
#include "desc_manager.h"
void CHARACTER_MANAGER::ClearEventData()
{
	m_eventData.clear();
}
void CHARACTER_MANAGER::CheckBonusEvent(LPCHARACTER ch)
{
	const TEventManagerData* eventPtr = CheckEventIsActive(BONUS_EVENT, ch->GetEmpire());
	if (eventPtr)
		ch->ApplyPoint(eventPtr->value[0], eventPtr->value[1]);
}
const TEventManagerData* CHARACTER_MANAGER::CheckEventIsActive(BYTE eventIndex, BYTE empireIndex)
{
	for (const auto& [dayIndex, dayVector] : m_eventData)
	{
		for (const auto& eventData : dayVector)
		{
			if (eventData.eventIndex == eventIndex)
			{
				if (eventData.channelFlag != 0)
					if (eventData.channelFlag != g_bChannel)
						continue;
				if (eventData.empireFlag != 0 && empireIndex != 0)
					if (eventData.empireFlag != empireIndex)
						continue;

				if(eventData.eventStatus == true)
					return &eventData;
			}
		}
	}
	return NULL;
}
void CHARACTER_MANAGER::CheckEventForDrop(LPCHARACTER pkChr, LPCHARACTER pkKiller, std::vector<LPITEM>& vec_item)
{
	const BYTE killerEmpire = pkKiller->GetEmpire();
	const TEventManagerData* eventPtr = NULL;
	LPITEM rewardItem = NULL;

	if (pkChr->IsStone())
	{
		eventPtr = CheckEventIsActive(DOUBLE_METIN_LOOT_EVENT, killerEmpire);
		if (eventPtr)
		{
			std::vector<LPITEM> m_cache;
			for (const auto& vItem : vec_item)
			{
				rewardItem = ITEM_MANAGER::Instance().CreateItem(vItem->GetVnum(), vItem->GetCount(), 0, true);
				if (rewardItem) m_cache.emplace_back(rewardItem);
			}
			for (const auto& rItem : m_cache)
				vec_item.emplace_back(rItem);
		}
	}

	if (pkChr->GetMobRank() == MOB_RANK_BOSS && !pkChr->IsDungeonBoss())
	{
		eventPtr = CheckEventIsActive(DOUBLE_BOSS_LOOT_EVENT, killerEmpire);
		if (eventPtr)
		{
			std::vector<LPITEM> m_cache;
			for (const auto& vItem : vec_item)
			{
				rewardItem = ITEM_MANAGER::Instance().CreateItem(vItem->GetVnum(), vItem->GetCount(), 0, true);
				if (rewardItem) m_cache.emplace_back(rewardItem);
			}
			for (const auto& rItem : m_cache)
				vec_item.emplace_back(rItem);
		}
	}

	if (pkChr->IsDungeonBoss())
	{
		eventPtr = CheckEventIsActive(DOUBLE_DUNGEON_LOOT_EVENT, killerEmpire);
		if (eventPtr)
		{
			const int prob = number(1, 100);
			if (prob < 35)
			{
				std::vector<LPITEM> m_cache;
				for (const auto& vItem : vec_item)
				{
					rewardItem = ITEM_MANAGER::Instance().CreateItem(vItem->GetVnum(), vItem->GetCount(), 0, true);
					if (rewardItem) m_cache.emplace_back(rewardItem);
				}
				for (const auto& rItem : m_cache)
					vec_item.emplace_back(rItem);
			}
		}
	}

	// wheel of fortune start
	eventPtr = CheckEventIsActive(WHEEL_OF_FORTUNE_EVENT, killerEmpire);
	if (eventPtr)
	{
		const int expiration_date = eventPtr->value[2];
		if (pkChr->GetMobRank() == MOB_RANK_KING && pkChr->GetLevel() < 70)
		{
			LPITEM item = ITEM_MANAGER::Instance().CreateItem(506024, 1, 0, true);
			if (item) 
			{
				item->SetSocket(0, expiration_date, false);
				vec_item.emplace_back(item);
			}
		}
		else if (pkChr->GetMobRank() == MOB_RANK_KING && pkChr->GetLevel() >= 70 && pkChr->GetLevel() < 90)
		{
			LPITEM item = ITEM_MANAGER::Instance().CreateItem(506024, 2, 0, true);
			if (item) 
			{
				item->SetSocket(0, expiration_date, false);
				vec_item.emplace_back(item);
			}
		}
		else if (pkChr->GetMobRank() == MOB_RANK_KING && pkChr->GetLevel() >= 90)
		{
			LPITEM item = ITEM_MANAGER::Instance().CreateItem(506024, 4, 0, true);
			if (item) 
			{
				item->SetSocket(0, expiration_date, false);
				vec_item.emplace_back(item);
			}
		}
		else if (pkChr->GetRaceNum() == 693 || pkChr->GetRaceNum() == 1093 || pkChr->GetRaceNum() == 2092 )
		{
			LPITEM item = ITEM_MANAGER::Instance().CreateItem(506024, 50, 0, true);
			if (item) 
			{
				item->SetSocket(0, expiration_date, false);
				vec_item.emplace_back(item);
			}
		}
		else if (pkChr->GetRaceNum() == 2493 || pkChr->GetRaceNum() == 2598 )
		{
			LPITEM item = ITEM_MANAGER::Instance().CreateItem(506024, 100, 0, true);
			if (item) 
			{
				item->SetSocket(0, expiration_date, false);
				vec_item.emplace_back(item);
			}
		}
		else if (pkChr->GetRaceNum() == 6192 || pkChr->GetRaceNum() == 6191 || pkChr->GetRaceNum() == 6091 || pkChr->GetRaceNum() == 4469 || pkChr->GetRaceNum() == 3965)
		{
			LPITEM item = ITEM_MANAGER::Instance().CreateItem(506025, 1, 0, true);
			if (item) 
			{
				item->SetSocket(0, expiration_date, false);
				vec_item.emplace_back(item);
			}
		}
		else if (pkChr->GetRaceNum() == 6500 || pkChr->GetRaceNum() == 6501)
		{
			LPITEM item = ITEM_MANAGER::Instance().CreateItem(506025, 1, 0, true);
			if (item) 
			{
				item->SetSocket(0, expiration_date, false);
				vec_item.emplace_back(item);
			}
			LPITEM item2 = ITEM_MANAGER::Instance().CreateItem(506024, 100, 0, true);
			if (item2) 
			{
				item2->SetSocket(0, expiration_date, false);
				vec_item.emplace_back(item2);
			}
		}
	}
	// wheel of fortune end

	eventPtr = CheckEventIsActive(MOONLIGHT_EVENT, killerEmpire);
	if (eventPtr)
	{
		const int prob = number(1, 1000);
		const int success_prob = eventPtr->value[3];
		const int expiration_date = eventPtr->value[2];
		if (prob < success_prob)
		{
			// If your moonlight item vnum is different change 50011!
			LPITEM item = ITEM_MANAGER::Instance().CreateItem(50011, 1, 0, true);
			if (item) 
			{
				item->SetSocket(0, expiration_date, false);
				vec_item.emplace_back(item);
			}
		}
	}

	eventPtr = CheckEventIsActive(HEXAGONAL_EVENT, killerEmpire);
	if (eventPtr)
	{
		const int prob = number(1, 1000);
		const int success_prob = eventPtr->value[3];
		const int expiration_date = eventPtr->value[2];
		if (prob < success_prob)
		{
			// If your hexagonal item vnum is different change 50037!
			LPITEM item = ITEM_MANAGER::Instance().CreateItem(50037, 1, 0, true);
			if (item) 
			{
				item->SetSocket(0, expiration_date, false);
				vec_item.emplace_back(item);
			}
		}
	}

	eventPtr = CheckEventIsActive(OKEY_EVENT, killerEmpire);
	if (eventPtr)
	{
		const int prob = number(1, 10000);
		const int success_prob = eventPtr->value[3];
		const int expiration_date = eventPtr->value[2];
		if (prob < success_prob)
		{
			LPITEM item = ITEM_MANAGER::Instance().CreateItem(79505, 1, 0, true);
			if (item)
			{
				item->SetSocket(0, expiration_date, false);
				vec_item.emplace_back(item);
			}
		}
	}

	eventPtr = CheckEventIsActive(GOLD_MANNY_EVENT, killerEmpire);
	if (eventPtr)
	{
		if (pkChr->IsStone())
		{
			const int prob = number(1, 10000);
			const int success_prob = eventPtr->value[3];

			if (prob < success_prob)
			{
				if (quest::CQuestManager::instance().GetEventFlag("legendary_manny_count") > 0)
				{
					LPITEM item = ITEM_MANAGER::Instance().CreateItem(79505, 1, 0, true);
					if (item)
					{
						vec_item.emplace_back(item);
						quest::CQuestManager::instance().RequestSetEventFlag("legendary_manny_count", (quest::CQuestManager::instance().GetEventFlag("legendary_manny_count") - 1));
					}
				}
			}
		}
	}
}

void CHARACTER_MANAGER::CompareEventSendData(TEMP_BUFFER* buf)
{
	const BYTE dayCount = m_eventData.size();
	const BYTE subIndex = EVENT_MANAGER_LOAD;
	const int cur_Time = time(NULL);
	TPacketGCEventManager p;
	p.header = HEADER_GC_EVENT_MANAGER;
	p.size = sizeof(TPacketGCEventManager) + sizeof(BYTE)+sizeof(BYTE)+sizeof(int);
	for (const auto& [dayIndex, dayData] : m_eventData)
	{
		const BYTE dayEventCount = dayData.size();
		p.size += sizeof(BYTE) + sizeof(BYTE) + (dayEventCount * sizeof(TEventManagerData));
	}
	buf->write(&p, sizeof(TPacketGCEventManager));
	buf->write(&subIndex, sizeof(BYTE));
	buf->write(&dayCount, sizeof(BYTE));
	buf->write(&cur_Time, sizeof(int));
	for (const auto& [dayIndex, dayData] : m_eventData)
	{
		const BYTE dayEventCount = dayData.size();
		buf->write(&dayIndex, sizeof(BYTE));
		buf->write(&dayEventCount, sizeof(BYTE));
		if (dayEventCount > 0)
			buf->write(dayData.data(), dayEventCount * sizeof(TEventManagerData));
	}
}
void CHARACTER_MANAGER::UpdateAllPlayerEventData()
{
	TEMP_BUFFER buf;
	CompareEventSendData(&buf);
	const DESC_MANAGER::DESC_SET& c_ref_set = DESC_MANAGER::instance().GetClientSet();
	for (const auto& desc : c_ref_set)
	{
		if (!desc->GetCharacter())
			continue;
		desc->Packet(buf.read_peek(), buf.size());
	}
}
void CHARACTER_MANAGER::SendDataPlayer(LPCHARACTER ch)
{
	auto desc = ch->GetDesc();
	if (!desc)
		return;
	TEMP_BUFFER buf;
	CompareEventSendData(&buf);
	desc->Packet(buf.read_peek(), buf.size());
}
bool CHARACTER_MANAGER::CloseEventManuel(BYTE eventIndex)
{
	auto eventPtr = CheckEventIsActive(eventIndex);
	if (eventPtr != NULL)
	{
		const BYTE subHeader = EVENT_MANAGER_REMOVE_EVENT;
		db_clientdesc->DBPacketHeader(HEADER_GD_EVENT_MANAGER, 0, sizeof(BYTE)+sizeof(WORD));
		db_clientdesc->Packet(&subHeader, sizeof(BYTE));
		db_clientdesc->Packet(&eventPtr->eventID, sizeof(WORD));
		return true;
	}
	return false;
}

void CHARACTER_MANAGER::SendEventStatusMessage(LPCHARACTER ch, const TEventManagerData* eventData, bool eventStatus) {
	const std::map<BYTE, std::pair<std::string, std::string>> m_eventText = {
		{BONUS_EVENT, {"761", "762"}},
		{DOUBLE_BOSS_LOOT_EVENT, {"763", "764"}},
		{DOUBLE_METIN_LOOT_EVENT, {"765", "766"}},
		{DUNGEON_TICKET_LOOT_EVENT, {"771", "772"}},
		{MOONLIGHT_EVENT, {"773", "774"}},
		{HEXAGONAL_EVENT, {"HEXAGONAL_1", "HEXAGONAL_0"}},
		{DOUBLE_DUNGEON_LOOT_EVENT, {"DUNGEON_DROP_1", "DUNGEON_DROP_0"}},
		{DOUBLE_ORE_DROP_EVENT, {"ORE_DROP_1", "ORE_DROP_0"}},
		{DOUBLE_FISH_DROP_EVENT, {"FISH_DROP_1", "FISH_DROP_0"}},
		{BLESSING_EVENT, {"BLESSING_EVENT_1", "BLESSING_EVENT_0"}},
		{ELITE_SPAWN_EVENT, {"ELITE_SPAWN_EVENT_1", "ELITE_SPAWN_EVENT_0"}},
		{WORLDBOSS_SPAWN_EVENT, {"WORLDBOSS_SPAWN_EVENT_1", "WORLDBOSS_SPAWN_EVENT_0"}},
		{STAGE_EVENT, {"STAGE_EVENT_1", "STAGE_EVENT_0"}},
		{AVERAGE_63_EVENT, {"AVERAGE_63_EVENT_1", "AVERAGE_63_EVENT_0"}},
	};

	const auto it = m_eventText.find(eventData->eventIndex);
	if (it != m_eventText.end()) {
		if (eventStatus) {
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT(it->second.first.c_str()));  // Message pour le début
		} else {
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT(it->second.second.c_str())); // Message pour la fin
		}
	}
}

void CHARACTER_MANAGER::SetEventStatus(const WORD eventID, const bool eventStatus, const int endTime, const char* endTimeText)
{
	//eventStatus - 0-deactive  // 1-active

	TEventManagerData* eventData = NULL;
	for (auto it = m_eventData.begin(); it != m_eventData.end(); ++it)
	{
		if (it->second.size())
		{
			for (DWORD j = 0; j < it->second.size(); ++j)
			{
				TEventManagerData& pData = it->second[j];
				if (pData.eventID == eventID)
				{
					eventData = &pData;
					break;
				}
			}
		}
	}
	if (eventData == NULL)
		return;
	eventData->eventStatus = eventStatus;

#ifdef ENABLE_EVENT_MANAGER
	if (eventData->eventIndex == ELITE_SPAWN_EVENT)
	{
		char szEvMetinstonesFileName[256];
		snprintf(szEvMetinstonesFileName, sizeof(szEvMetinstonesFileName),
				 "%s/ev_metinstones.txt", LocaleService_GetBasePath().c_str());

		CMobManager::instance().LoadEVMetinStones(szEvMetinstonesFileName);
	}
#endif

	eventData->endTime = endTime;
	strlcpy(eventData->endTimeText, endTimeText, sizeof(eventData->endTimeText));

	const DESC_MANAGER::DESC_SET& c_ref_set = DESC_MANAGER::instance().GetClientSet();

	for (const auto& desc : c_ref_set) {
		LPCHARACTER ch = desc->GetCharacter();
		if (!ch)
			continue;
		if (eventData->empireFlag != 0 && eventData->empireFlag != ch->GetEmpire())
			continue;
		if (eventData->channelFlag != 0 && eventData->channelFlag != g_bChannel)
			return;

		// Envoie le message d'ouverture ou de fermeture d'événement
		SendEventStatusMessage(ch, eventData, eventStatus);

		if (eventData->eventIndex == BONUS_EVENT && !eventStatus) {
			const long value = eventData->value[1];
			ch->ApplyPoint(eventData->value[0], -value);
			ch->ComputePoints();
		}
	}

	const int now = time(0);
	const BYTE subIndex = EVENT_MANAGER_EVENT_STATUS;
	
	TPacketGCEventManager p;
	p.header = HEADER_GC_EVENT_MANAGER;
	p.size = sizeof(TPacketGCEventManager)+sizeof(BYTE)+sizeof(WORD)+sizeof(bool)+sizeof(int)+sizeof(int)+sizeof(eventData->endTimeText);
	
	TEMP_BUFFER buf;
	buf.write(&p, sizeof(TPacketGCEventManager));
	buf.write(&subIndex, sizeof(BYTE));
	buf.write(&eventData->eventID, sizeof(WORD));
	buf.write(&eventData->eventStatus, sizeof(bool));
	buf.write(&eventData->endTime, sizeof(int));
	buf.write(&eventData->endTimeText, sizeof(eventData->endTimeText));
	buf.write(&now, sizeof(int));

	for (const auto& desc : c_ref_set)
	{
		if (!desc->GetCharacter())
			continue;
		desc->Packet(buf.read_peek(), buf.size());
	}

}
void CHARACTER_MANAGER::SetEventData(BYTE dayIndex, const std::vector<TEventManagerData>& m_data)
{
	const auto it = m_eventData.find(dayIndex);
	if (it == m_eventData.end())
		m_eventData.emplace(dayIndex, m_data);
	else
	{
		it->second.clear();
		for (const auto& newEvents : m_data)
			it->second.emplace_back(newEvents);
	}
}
#endif

#ifdef __BATTLE_PASS__
#include "text_file_loader.h"
WORD CHARACTER_MANAGER::GetBattlePassTotalEXP(WORD wLevel)
{
	if (wLevel == 0)
		return 1000;
	
	auto iter = m_map_battle_pass_max_exp.find(wLevel);
	if (iter != m_map_battle_pass_max_exp.end())
		return iter->second;

	return 0;
}

void CHARACTER_MANAGER::LoadConfigBattlePass()
{
	if (g_bAuthServer)
		return;
	
	m_vec_battle_pass.clear();
	m_map_battle_pass_max_exp.clear();
	m_vec_battle_pass_rewards.clear();
	
	CTextFileLoader loader;

	char c_pszFileName[156];
	snprintf(c_pszFileName, sizeof(c_pszFileName), "%s/battle_pass.txt", LocaleService_GetBasePath().c_str());

	if (!loader.Load(c_pszFileName))
		return;
	
	std::string stName;
	
	for (DWORD i = 0; i < loader.GetChildNodeCount(); ++i)
	{
		loader.SetChildNode(i);
		loader.GetCurrentNodeName(&stName);

		int is_rewards_config = 0;
		loader.GetTokenInteger("is_config", &is_rewards_config);
		
		if (is_rewards_config == 1)
		{
			char buf[32 + 1];
			
			TTokenVector * pTok;
			for (int k = 1; k < 30; ++k)
			{
				snprintf(buf, sizeof(buf), "free_%d", k);
				if (loader.GetTokenVector(buf, &pTok))
				{
					int vnum = 0; int count = 0; int iNecessaryLevel = 0;
					str_to_number(vnum, pTok->at(0).c_str());
					str_to_number(count, pTok->at(1).c_str());
					str_to_number(iNecessaryLevel, pTok->at(2).c_str());
				
					SInfoRewardBattlePass sMissionR;		
					sMissionR.vnum = vnum;
					sMissionR.count = count;
					sMissionR.iNecessaryLevel = iNecessaryLevel;
					sMissionR.bIsForPremium = false;
					
					m_vec_battle_pass_rewards.push_back(sMissionR);
				}
				
				snprintf(buf, sizeof(buf), "premium_%d", k);
				if (loader.GetTokenVector(buf, &pTok))
				{
					int vnum = 0; int count = 0; int iNecessaryLevel = 0;
					str_to_number(vnum, pTok->at(0).c_str());
					str_to_number(count, pTok->at(1).c_str());
					str_to_number(iNecessaryLevel, pTok->at(2).c_str());
				
					SInfoRewardBattlePass sMissionR;		
					sMissionR.vnum = vnum;
					sMissionR.count = count;
					sMissionR.iNecessaryLevel = iNecessaryLevel;
					sMissionR.bIsForPremium = true;
					
					m_vec_battle_pass_rewards.push_back(sMissionR);
				}
				
				snprintf(buf, sizeof(buf), "max_exp_lv_%d", k);
				if (loader.GetTokenVector(buf, &pTok))
				{
					int iMaxEXP = 0;
					str_to_number(iMaxEXP, pTok->at(0).c_str());
					m_map_battle_pass_max_exp[k] = iMaxEXP;
				}
				
			}
		}
		else
		{
			int iType = 0;
			if (!loader.GetTokenInteger("type", &iType))
			{
				sys_err("ReadBattlePassTable : Syntax error %s : no type, node %s", c_pszFileName, stName.c_str());
				loader.SetParentNode();
				return;
			}

			int iUniqueMissionID = 0;
			if (!loader.GetTokenInteger("mission_id", &iUniqueMissionID))
			{
				sys_err("ReadBattlePassTable : Syntax error %s : no mission_id, node %s", c_pszFileName, stName.c_str());
				loader.SetParentNode();
				return;
			}

			int category_mission = 0;
			if (!loader.GetTokenInteger("category", &category_mission))
			{
				sys_err("ReadBattlePassTable : Syntax error %s : no category, node %s", c_pszFileName, stName.c_str());
				loader.SetParentNode();
				return;
			}

			int is_premium = 0;
			if (!loader.GetTokenInteger("is_premium", &is_premium))
			{
				sys_err("ReadBattlePassTable : Syntax error %s : no is_premium, node %s", c_pszFileName, stName.c_str());
				loader.SetParentNode();
				return;
			}

			int iVnum = 0;
			if (!loader.GetTokenInteger("vnum", &iVnum))
			{
				sys_err("ReadBattlePassTable : Syntax error %s : no vnum, node %s", c_pszFileName, stName.c_str());
				loader.SetParentNode();
				return;
			}

			int iCount = 0;
			if (!loader.GetTokenInteger("count", &iCount))
			{
				sys_err("ReadBattlePassTable : Syntax error %s : no count, node %s", c_pszFileName, stName.c_str());
				loader.SetParentNode();
				return;
			}

			int iEXP = 0;
			if (!loader.GetTokenInteger("exp", &iEXP))
			{
				sys_err("ReadBattlePassTable : Syntax error %s : no exp, node %s", c_pszFileName, stName.c_str());
				loader.SetParentNode();
				return;
			}

			SInfoBattlePassConfig sMission;
			
			sMission.type = iType;
			sMission.iUniqueMissionID = iUniqueMissionID;
			sMission.bIndexCategory = category_mission;
			sMission.is_premium = is_premium;
			sMission.vnum  = iVnum;
			sMission.count = iCount;
			sMission.iEXP = iEXP;

			m_vec_battle_pass.push_back(sMission);
		}

		loader.SetParentNode();
	}
}
#endif

#ifdef __STAGE_EVENT__
/*
#include <iomanip>
#include <sstream>
char* strptime(const char* s,
	const char* f,
	struct tm* tm) {
	std::istringstream input(s);
	input.imbue(std::locale(setlocale(LC_ALL, nullptr)));
	input >> std::get_time(tm, f);
	if (input.fail())
		return nullptr;
	return (char*)(s + input.tellg());
}
int datetounix(const char* date)
{
	struct tm tm;
	if (strptime(date, "%Y-%m-%d %H:%M:%S", &tm) != NULL)
	{
		const time_t epoch = mktime(&tm);
		return epoch;
	}
	return time(0);
}
*/

bool CHARACTER_MANAGER::CheckStageRewardStatus(LPCHARACTER ch, BYTE rewardIdx)
{
	for (auto it = m_mapStageEvent.begin(); it != m_mapStageEvent.end(); ++it)
	{
		const auto stageEvent = &it->second;
		for (BYTE i = 0; i < STAGE_COUNT; ++i)
		{
			if (stageEvent->stage[i].rewardIdx == rewardIdx)
				if(GetStageValue(ch, i, stageEvent, false) >= stageEvent->stage[i].argument[1] && (GetStageValue(ch, i, stageEvent, false, true) - time(0)) > 0)
					return true;
		}
	}
	return false;
}
void CHARACTER_MANAGER::CheckStageReward(LPCHARACTER ch)
{
	for (auto it = m_mapStageEvent.begin(); it != m_mapStageEvent.end(); ++it)
	{
		const auto stageEvent = &it->second;
		for (BYTE i = 0; i < STAGE_COUNT; ++i)
		{
			if (GetStageValue(ch, i, stageEvent, true, true))
				continue;

			if (GetStageValue(ch, i, stageEvent, false, false) >= stageEvent->stage[i].argument[1])//check is done
			{
				const long long leftTime = GetStageValue(ch, i, stageEvent, false, true) - time(0);//check left time
				if (leftTime > 0)
				{
					if (stageEvent->stage[i].rewardIdx == STAGE_REWARD_YANG)
					{
						ch->PointChange(POINT_GOLD, stageEvent->stage[i].rewardData[0]);
						ch->ChatPacket(CHAT_TYPE_INFO, "Your earn %u yang from stave event.", stageEvent->stage[i].rewardData[0]);
					}
					else if (stageEvent->stage[i].rewardIdx == STAGE_REWARD_ITEM)
					{
						ch->AutoGiveItem(stageEvent->stage[i].rewardData[0], stageEvent->stage[i].rewardData[1]);
						ch->ChatPacket(CHAT_TYPE_INFO, "Stage event gived your item reward.");
					}
					else if (stageEvent->stage[i].rewardIdx == STAGE_REWARD_BONUS)
					{
						ch->AddAffect(AFFECT_STAGE_EVENT, aApplyInfo[stageEvent->stage[i].rewardData[0]].bPointType, stageEvent->stage[i].rewardData[1], AFF_NONE, leftTime, 0, false);
						ch->ChatPacket(CHAT_TYPE_INFO, "Stage event gived your bonus reward.");
					}
					SetStageValue(ch, i, stageEvent, true, 1, true);
				}
			}
			else
				break;
		}
	}
}
void CHARACTER_MANAGER::SetStaveEvent(LPCHARACTER ch, BYTE bIdx, DWORD arg, long long count)
{
	if (!ch || count <= 0)
		return;
	auto stageEvent = GetCurrentStageEvent(ch->GetEmpire());
	if (!stageEvent)
		return;
	if (!ch->GetGuild() && stageEvent->stageType == STAGE_TYPE_GUILD)
		return;
	
	for (BYTE i = 0; i < STAGE_COUNT; ++i)
	{
		const long long totalVal = GetStageValue(ch, i, stageEvent, false), playerVal = GetStageValue(ch, i, stageEvent, true);
		if (stageEvent->stage[i].missionIdx != bIdx)
		{
			if (totalVal < stageEvent->stage[i].argument[1])
				return;
			continue;
		}
		else
		{
			if (totalVal >= stageEvent->stage[i].argument[1] || (stageEvent->stage[i].argument[2] != 0 && playerVal >= stageEvent->stage[i].argument[2]))
				return;
		}

		if ((stageEvent->stage[i].argument[0] != 0 && stageEvent->stage[i].argument[0] != arg))
			continue;

		const long long totalNeedValue = stageEvent->stage[i].argument[1];
		const long long soloNeedValue = stageEvent->stage[i].argument[2];

		if (bIdx == STAGE_MISSION_GIVING)
		{
			long long itemCount = static_cast<long long>(ch->CountSpecifyItem(stageEvent->stage[i].argument[0]));
			if (!itemCount)
			{
				ch->ChatPacket(CHAT_TYPE_INFO, "You don't has any item.");
				return;
			}

			if (itemCount < count)
				count = itemCount;

			if (soloNeedValue != 0 && playerVal + count > soloNeedValue)
				count = soloNeedValue - playerVal;

			if (count > totalNeedValue)
				count = totalNeedValue - playerVal;

			ch->ChatPacket(CHAT_TYPE_INFO, "You gived %u item.", count);
			ch->RemoveSpecifyItem(stageEvent->stage[i].argument[0], count);
		}
		else
		{
			if (soloNeedValue != 0 && playerVal + count > soloNeedValue)
				count = soloNeedValue - playerVal;

			if (count > totalNeedValue)
				count = totalNeedValue - playerVal;
		}

		const long long lastVal = totalVal + count > stageEvent->stage[i].argument[1] ? stageEvent->stage[i].argument[1] : totalVal + count;
		const long long myVal = (stageEvent->stage[i].argument[2] != 0 && playerVal + count > stageEvent->stage[i].argument[2]) ? stageEvent->stage[i].argument[2] : playerVal + count;

		SetStageValue(ch, i, stageEvent, false, lastVal);
		SetStageValue(ch, i, stageEvent, true, myVal);

		if (lastVal >= stageEvent->stage[i].argument[1])
		{
			SetStageValue(ch, i, stageEvent, false, time(0) + stageEvent->stage[i].rewardData[2], true);

			if (stageEvent->stageType == STAGE_TYPE_SOLO || stageEvent->stageType == STAGE_TYPE_HWID || stageEvent->stageType == STAGE_TYPE_IP)
				ch->ChatPacket(CHAT_TYPE_INFO, "Stage %d is done.", i + 1);
			else if (stageEvent->stageType == STAGE_TYPE_GLOBAL)
				{
					char notice[128];
					snprintf(notice, sizeof(notice), "Stage %d est terminé pour toute la communauté !", i + 1);
					SendNotice(notice);
				}
			else if (stageEvent->stageType == STAGE_TYPE_EMPIRE)
				SendNoticeMap("Stage %d is done for %d empire.", i + 1, ch->GetEmpire());
			else if (stageEvent->stageType == STAGE_TYPE_GUILD)
				ch->GetGuild()->NotifyGuildMaster("Stage event is going next.");

			if (STAGE_TYPE_SOLO != stageEvent->stageType)
			{
				const DESC_MANAGER::DESC_SET& c_ref_set = DESC_MANAGER::instance().GetClientSet();
				for (const auto& desc : c_ref_set)
				{
					LPCHARACTER onlinePlayer = desc->GetCharacter();
					if (!onlinePlayer)
						continue;
					if (stageEvent->stageType == STAGE_TYPE_EMPIRE)
					{
						if (onlinePlayer->GetEmpire() != ch->GetEmpire())
							continue;
					}
					else if (stageEvent->stageType == STAGE_TYPE_HWID)
					{
						// if (std::string(onlinePlayer->GetDesc()->GetHWID()) != std::string(ch->GetDesc()->GetHWID()))
							continue;
					}
					else if (stageEvent->stageType == STAGE_TYPE_IP)
					{
						if (std::string(onlinePlayer->GetDesc()->GetHostName()) != std::string(ch->GetDesc()->GetHostName()))
							continue;
					}
					else if (stageEvent->stageType == STAGE_TYPE_GUILD)
					{
						if (onlinePlayer->GetGuild() != ch->GetGuild())
							continue;
					}
					// else if (stageEvent->stageType == STAGE_TYPE_GLOBAL)
					// {
						// if (onlinePlayer->GetDesc() != ch->GetDesc())
							// continue;
					// }
					if (onlinePlayer->GetProtectTime("stage_loaded"))
						SendStageEventData(onlinePlayer);

					CheckStageReward(onlinePlayer);
				}
			}
			else
			{
				if (ch->GetProtectTime("stage_loaded"))
					SendStageEventData(ch);
				CheckStageReward(ch);
			}
		}
		else
		{
			if (ch->GetProtectTime("stage_loaded"))
				ch->ChatPacket(CHAT_TYPE_COMMAND, "StageSetStep %u %lld %lld %lld", i, lastVal, myVal, stageEvent->stage[i].rewardData[2]);
		}
		return;
	}
}

void CHARACTER_MANAGER::LoadStageEvent()
{
	TStageEvent first;
	first.id = 0; // need unique id for stage event!
	first.stageType = STAGE_TYPE_GLOBAL; // STAGE_TYPE_SOLO - STAGE_TYPE_GUILD

	//<First-Stage>
	first.stage[0].missionIdx = STAGE_MISSION_GIVING;
	first.stage[0].argument[0] = 50025; // Vnum
	first.stage[0].argument[1] = 1000;// Count
	first.stage[0].argument[2] = 100000;// MaxPerPlayer

	first.stage[0].rewardIdx = STAGE_REWARD_BONUS;
	first.stage[0].rewardData[0] = APPLY_ATTBONUS_MONSTER;//APPLY
	first.stage[0].rewardData[1] = 20;
	first.stage[0].rewardData[2] = 60 * 60 * 24 * 7;//time

	//<Second-Stage>
	first.stage[1].missionIdx = STAGE_MISSION_GIVING;
	first.stage[1].argument[0] = 50024; // Vnum
	first.stage[1].argument[1] = 1000;// Count
	first.stage[1].argument[2] = 100000;// MaxPerPlayer

	first.stage[1].rewardIdx = STAGE_REWARD_BONUS;
	first.stage[1].rewardData[0] = APPLY_MAX_HP;//point_id
	first.stage[1].rewardData[1] = 2000;
	first.stage[1].rewardData[2] = 60 * 60 * 24 * 7;//time

	//<Third-Stage>
	first.stage[2].missionIdx = STAGE_MISSION_GIVING;
	first.stage[2].argument[0] = 50031; // Vnum
	first.stage[2].argument[1] = 1000;// Count
	first.stage[2].argument[2] = 100000;// MaxPerPlayer

	first.stage[2].rewardIdx = STAGE_REWARD_ITEM;
	first.stage[2].rewardData[0] = 51001;
	first.stage[2].rewardData[1] = 250;
	first.stage[2].rewardData[2] = 60 * 60 * 24 * 7;//time

	//<Fourth-Stage>
	first.stage[3].missionIdx = STAGE_MISSION_GIVING;
	first.stage[3].argument[0] = 51501; // itemIdx
	first.stage[3].argument[1] = 5000; // itemCount
	first.stage[3].argument[2] = 100000; // a player can give max!

	first.stage[3].rewardIdx = STAGE_REWARD_ITEM;
	first.stage[3].rewardData[0] = 51501; //itemIdx
	first.stage[3].rewardData[1] = 2000; //itemCount
	first.stage[3].rewardData[2] = 60 * 60 * 24 * 7;//time

	m_mapStageEvent.emplace(first.id, first);
}

void CHARACTER_MANAGER::SetStageValue(LPCHARACTER ch, BYTE bStageIdx, const TStageEvent* stageEvent, bool bPlayerVal, long long val, bool isStageIdx)
{
	if (stageEvent)
	{
		char filename[250];
		int iLen = snprintf(filename, sizeof(filename), "share/stage/%u/%u%s", stageEvent->id, bStageIdx, isStageIdx ? "_stage" : "");

		if (stageEvent->stageType == STAGE_TYPE_SOLO)
			iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_%u", ch->GetPlayerID());
		else if (stageEvent->stageType == STAGE_TYPE_GLOBAL)
			iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_all");
		else if (stageEvent->stageType == STAGE_TYPE_EMPIRE)
			iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_%u", ch->GetEmpire());
		// else if (stageEvent->stageType == STAGE_TYPE_HWID)
			// iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_%s", ch->GetDesc()->GetHWID());
		else if (stageEvent->stageType == STAGE_TYPE_IP)
			iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_%s", ch->GetDesc()->GetHostName());
		else if (stageEvent->stageType == STAGE_TYPE_GUILD)
		{
			if (!ch->GetGuild())
				return;
			iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_%u", ch->GetGuild()->GetID());
		}
		
		if (bPlayerVal)
			iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_%u", ch->GetPlayerID());

		FILE* fp;
		if ((fp = fopen(filename, "w+")) != NULL)
		{
			fprintf(fp, "%lld", val);
			fclose(fp);
		}
	}
}

long long CHARACTER_MANAGER::GetStageValue(LPCHARACTER ch, BYTE bStageIdx, const TStageEvent* stageEvent, bool bPlayerVal, bool isStageIdx)
{
	long long val = 0;
	if (stageEvent)
	{
		char filename[250];
		int iLen = snprintf(filename, sizeof(filename), "share/stage/%u/%u%s", stageEvent->id, bStageIdx, isStageIdx ? "_stage" : "");

		if (stageEvent->stageType == STAGE_TYPE_SOLO)
			iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_%u", ch->GetPlayerID());
		else if (stageEvent->stageType == STAGE_TYPE_GLOBAL)
			iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_all");
		else if (stageEvent->stageType == STAGE_TYPE_EMPIRE)
			iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_%u", ch->GetEmpire());
		// else if (stageEvent->stageType == STAGE_TYPE_HWID)
			// iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_%s", ch->GetDesc()->GetHWID());
		else if (stageEvent->stageType == STAGE_TYPE_IP)
			iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_%s", ch->GetDesc()->GetHostName());
		else if (stageEvent->stageType == STAGE_TYPE_GUILD)
		{
			if (!ch->GetGuild())
				return 0;
			iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_%u", ch->GetGuild()->GetID());
		}
	
		if (bPlayerVal)
			iLen += snprintf(filename + iLen, sizeof(filename) - iLen, "_%u", ch->GetPlayerID());

		FILE* fp;
		if ((fp = fopen(filename, "r")) != NULL)
		{
			char	one_line[256];
			while (fgets(one_line, 256, fp))
				break;
			if (!str_to_number(val, one_line))
				val = 0;
			fclose(fp);
		}
	}
	return val;
}
const TStageEvent* CHARACTER_MANAGER::GetCurrentStageEvent(BYTE bEmpireIdx)
{
	const auto stageEvent = CheckEventIsActive(STAGE_EVENT, bEmpireIdx);
	if (stageEvent)
	{
		const auto it = m_mapStageEvent.find(stageEvent->value[0]);
		return it != m_mapStageEvent.end() ? &it->second : NULL;
	}
	return NULL;
}

void CHARACTER_MANAGER::SendStageEventData(LPCHARACTER ch)
{
	if (!ch)
		return;
	auto stageEvent = GetCurrentStageEvent(ch->GetEmpire());
	if (!stageEvent)
		return;

	ch->SetProtectTime("stage_loaded", 1);

	std::string command("");
	command += std::to_string(stageEvent->stageType);
	command += "$";
	
	for (BYTE i = 0; i < STAGE_COUNT; ++i)
	{
		command += std::to_string(stageEvent->stage[i].missionIdx);
		command += "#";

		command += std::to_string(stageEvent->stage[i].rewardIdx);
		command += "#";

		command += std::to_string(GetStageValue(ch, i, stageEvent, false));
		command += "#";

		command += std::to_string(GetStageValue(ch, i, stageEvent, true));
		command += "#";

		const bool stageDone = GetStageValue(ch, i, stageEvent, false) >= stageEvent->stage[i].argument[1] ? true : false;

		for (BYTE x = 0; x < 3; ++x)
		{
			command += std::to_string(stageEvent->stage[i].argument[x]);
			command += "#";
			if (x == 2 && stageDone)
				command += std::to_string(GetStageValue(ch, i, stageEvent, false, true) - time(0));
			else
				command += std::to_string(stageEvent->stage[i].rewardData[x]);
			if(x < 2)
				command += "#";
		}
		command += "$";
	}
	ch->ChatPacket(CHAT_TYPE_COMMAND, "StageSet %s", command.c_str());
}
#endif


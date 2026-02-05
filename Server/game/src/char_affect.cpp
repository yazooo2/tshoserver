#include "stdafx.h"

#include "config.h"
#include "char.h"
#include "char_manager.h"
#include "affect.h"
#include "packet.h"
#include "buffer_manager.h"
#include "desc_client.h"
#include "battle.h"
#include "guild.h"
#include "utils.h"
#include "locale_service.h"
#include "lua_incl.h"
#include "arena.h"
#include "horsename_manager.h"
#include "item.h"
#include "DragonSoul.h"

#ifdef USE_DAY_CHANGE_MGR
#include "day_change_mgr.hpp"
#endif

// #define IS_PREMIUM_USER_AFFECT(type) \
    // ( (type) >= AFFECT_PREMIUM_START && (type) <= AFFECT_PREMIUM_END )

// #define IS_NO_SAVE_AFFECT(type) \
    // ( ((type) == AFFECT_WAR_FLAG) || \
      // ((type) == AFFECT_REVIVE_INVISIBLE) || \
      // ((type) == AFFECT_AUTO_USE) || \
      // IS_PREMIUM_USER_AFFECT(type) )

// #define IS_NO_CLEAR_ON_DEATH_AFFECT(type) \
    // ( ((type) == AFFECT_BLOCK_CHAT) || \
      // ((type) == AFFECT_PREMIUM_USER) || \
      // ((type) == AFFECT_AUTO_USE) || \
      // ((type) >= 500 && (type) < 600) || \
      // ((type) >= AFFECT_VOTE_START && (type) <= AFFECT_VOTE_END) )

// #define IS_NO_SAVE_AFFECT(type) ((type) == AFFECT_WAR_FLAG || (type) == AFFECT_REVIVE_INVISIBLE || (type) == AFFECT_AUTO_USE || ((type) >= AFFECT_PREMIUM_START && (type) <= AFFECT_PREMIUM_END))
// #define IS_NO_CLEAR_ON_DEATH_AFFECT(type) ((type) == AFFECT_BLOCK_CHAT || ((type) == AFFECT_PREMIUM_USER || ((type) == AFFECT_AUTO_USE || ((type) >= 500 && (type) < 600) || (type) == POINT_ATT_SPEED && (type) == POINT_MOV_SPEED  || ((type) >= AFFECT_VOTE_START && (type) <= AFFECT_VOTE_END))

#ifdef RENEWAL_PICKUP_AFFECT
bool IsRealTimeAffect(DWORD affectType)
{
	switch(affectType)
	{
		case AFFECT_PICKUP_ENABLE:
		case AFFECT_PICKUP_DEACTIVE:
		case AFFECT_AUTO_DESTROY:
		case AFFECT_AUTO_DESTROY_DEACTIVE:
		case AFFECT_AUTO_SELL:
		case AFFECT_AUTO_SELL_DEACTIVE:
		case AFFECT_AUTO_METIN_FARM:
			return true;
	}
	return false;
}
#endif

void SendAffectRemovePacket(LPDESC d, DWORD pid, DWORD type, BYTE point)
{
	TPacketGCAffectRemove ptoc;
	ptoc.bHeader	= HEADER_GC_AFFECT_REMOVE;
	ptoc.dwType		= type;
	ptoc.bApplyOn	= point;
	d->Packet(&ptoc, sizeof(TPacketGCAffectRemove));

	TPacketGDRemoveAffect ptod;
	ptod.dwPID		= pid;
	ptod.dwType		= type;
	ptod.bApplyOn	= point;
	db_clientdesc->DBPacket(HEADER_GD_REMOVE_AFFECT, 0, &ptod, sizeof(ptod));
}

void SendAffectAddPacket(LPDESC d, CAffect * pkAff)
{
	TPacketGCAffectAdd ptoc;
	ptoc.bHeader		= HEADER_GC_AFFECT_ADD;
	ptoc.elem.dwType		= pkAff->dwType;
	ptoc.elem.bApplyOn		= pkAff->bApplyOn;
	ptoc.elem.lApplyValue	= pkAff->lApplyValue;
	ptoc.elem.dwFlag		= pkAff->dwFlag;
#ifdef RENEWAL_PICKUP_AFFECT
	ptoc.elem.lDuration = IsRealTimeAffect(pkAff->dwType) ? pkAff->lDuration - time(0) : pkAff->lDuration;
#else
	ptoc.elem.lDuration = pkAff->lDuration;
#endif

	long duration = ptoc.elem.lDuration;
	if (pkAff->dwType >= AFFECT_VOTE_START && pkAff->dwType <= AFFECT_VOTE_END)
		duration -= get_global_time();
	
	ptoc.elem.lDuration = duration;

	ptoc.elem.lSPCost		= pkAff->lSPCost;
	d->Packet(&ptoc, sizeof(TPacketGCAffectAdd));
    // DBG
    if (pkAff->dwType == AFFECT_AUTO_USE) {
        sys_log(0, "[AUTOHUNT][GC_ADD] pid=%u type=AFFECT_AUTO_USE dur_send=%d (raw=%d,adj=%d)",
           d->GetCharacter() ? d->GetCharacter()->GetPlayerID() : 0,
            (int)ptoc.elem.lDuration, (int)pkAff->lDuration, (int)duration);
    }
}


////////////////////////////////////////////////////////////////////
// Affect
CAffect * CHARACTER::FindAffect(DWORD dwType, BYTE bApply) const
{
	itertype(m_list_pkAffect) it = m_list_pkAffect.begin();

	while (it != m_list_pkAffect.end())
	{
		CAffect * pkAffect = *it++;

		if (pkAffect->dwType == dwType && (bApply == APPLY_NONE || bApply == pkAffect->bApplyOn))
			return pkAffect;
	}

	return NULL;
}

EVENTFUNC(affect_event)
{
	char_event_info* info = dynamic_cast<char_event_info*>( event->info );

	if ( info == NULL )
	{
		sys_err( "affect_event> <Factor> Null pointer" );
		return 0;
	}

	LPCHARACTER ch = info->ch;

	if (ch == NULL) { // <Factor>
		return 0;
	}

	if (!ch->UpdateAffect())
		return 0;
	else
		return passes_per_sec; // 1ÃÊ
}

bool CHARACTER::UpdateAffect()
{
	// affect_event ¿¡¼­ Ã³¸®ÇÒ ÀÏÀº ¾Æ´ÏÁö¸¸, 1ÃÊÂ¥¸® ÀÌº¥Æ®¿¡¼­ Ã³¸®ÇÏ´Â °ÍÀÌ
	// ÀÌ°Í »ÓÀÌ¶ó ¿©±â¼­ ¹°¾à Ã³¸®¸¦ ÇÑ´Ù.
	if (GetPoint(POINT_HP_RECOVERY) > 0)
	{
		if (GetMaxHP() <= GetHP())
		{
			PointChange(POINT_HP_RECOVERY, -GetPoint(POINT_HP_RECOVERY));
		}
		else
		{
			int iVal = 0;

			if (LC_IsYMIR())
			{
				iVal = MIN(GetPoint(POINT_HP_RECOVERY), GetMaxHP() * 9 / 100);
			}
			else
			{
				iVal = MIN(GetPoint(POINT_HP_RECOVERY), GetMaxHP() * 7 / 100);
			}

			PointChange(POINT_HP, iVal);
			PointChange(POINT_HP_RECOVERY, -iVal);
		}
	}

	if (GetPoint(POINT_SP_RECOVERY) > 0)
	{
		if (GetMaxSP() <= GetSP())
			PointChange(POINT_SP_RECOVERY, -GetPoint(POINT_SP_RECOVERY));
		else 
		{
			int iVal;

			if (!g_iUseLocale)
				iVal = MIN(GetPoint(POINT_SP_RECOVERY), GetMaxSP() * 7 / 100);
			else
				iVal = MIN(GetPoint(POINT_SP_RECOVERY), GetMaxSP() * 7 / 100);

			PointChange(POINT_SP, iVal);
			PointChange(POINT_SP_RECOVERY, -iVal);
		}
	}

	if (GetPoint(POINT_HP_RECOVER_CONTINUE) > 0)
	{
		PointChange(POINT_HP, GetPoint(POINT_HP_RECOVER_CONTINUE));
	}

	if (GetPoint(POINT_SP_RECOVER_CONTINUE) > 0)
	{
		PointChange(POINT_SP, GetPoint(POINT_SP_RECOVER_CONTINUE));
	}

	AutoRecoveryItemProcess( AFFECT_AUTO_HP_RECOVERY );
	AutoRecoveryItemProcess( AFFECT_AUTO_SP_RECOVERY );

#ifdef __LEADERSHIP__BONUS__
	if (GetParty() && FindAffect(AFF_LEADERSHIP))
		RemoveAffect(AFF_LEADERSHIP);
#endif

	// ½ºÅ×¹Ì³ª È¸º¹
	if (GetMaxStamina() > GetStamina())
	{
		int iSec = (get_dword_time() - GetStopTime()) / 3000;
		if (iSec)
			PointChange(POINT_STAMINA, GetMaxStamina()/1);    
	}

	// ProcessAffect´Â affect°¡ ¾øÀ¸¸é true¸¦ ¸®ÅÏÇÑ´Ù.
	if (ProcessAffect())
		if (GetPoint(POINT_HP_RECOVERY) == 0 && GetPoint(POINT_SP_RECOVERY) == 0 && GetStamina() == GetMaxStamina())
		{
			m_pkAffectEvent = NULL;
			return false;
		}

	return true;
}

void CHARACTER::StartAffectEvent()
{
	if (m_pkAffectEvent)
		return;

	char_event_info* info = AllocEventInfo<char_event_info>();
	info->ch = this;
	m_pkAffectEvent = event_create(affect_event, info, passes_per_sec);
	sys_log(1, "StartAffectEvent %s %p %p", GetName(), this, get_pointer(m_pkAffectEvent));
}

void CHARACTER::ClearAffect(bool bSave)
{
	TAffectFlag afOld = m_afAffectFlag;
	WORD	wMovSpd = GetPoint(POINT_MOV_SPEED);
	WORD	wAttSpd = GetPoint(POINT_ATT_SPEED);

	itertype(m_list_pkAffect) it = m_list_pkAffect.begin();

	while (it != m_list_pkAffect.end())
	{
		CAffect * pkAff = *it;

		if (bSave)
		{
			if ( IS_NO_CLEAR_ON_DEATH_AFFECT(pkAff->dwType) || IS_NO_SAVE_AFFECT(pkAff->dwType) )
			{
				++it;
				continue;
			}

#if defined(__AUTOMATIC_HUNTING_SYSTEM__) && !defined(USE_PREMIUM_AFFECT)
			if (pkAff->dwType == AFFECT_AUTO_USE
				 || pkAff->dwType == AFFECT_AUTO_HUNT)
			{
				++it;
				continue;
			}
#endif

			if (pkAff->dwType == AFFECT_AUTO_DESTROY)
			{
				++it;
				continue;
			}

			if (pkAff->dwType == AFFECT_AUTO_SELL)
			{
				++it;
				continue;
			}

#ifdef RENEWAL_PICKUP_AFFECT
			if(IsRealTimeAffect(pkAff->dwType))
			{
				++it;
				continue;
			}
#endif

#ifdef __SKILL_TREE__
			if (pkAff->dwType == AFFECT_SKILL_TREE)
			{
				++it;
				continue;
			}
#endif

#ifdef __LEADERSHIP__BONUS__
			if (pkAff->dwType == AFF_LEADERSHIP)
			{
				++it;
				continue;
			}
#endif

#ifdef __STAGE_EVENT__
			if (pkAff->dwType == AFFECT_STAGE_EVENT)
			{
				++it;
				continue;
			}
#endif

			if (IsPC())
			{
				SendAffectRemovePacket(GetDesc(), GetPlayerID(), pkAff->dwType, pkAff->bApplyOn);
			}
		}

		ComputeAffect(pkAff, false);

		it = m_list_pkAffect.erase(it);
		CAffect::Release(pkAff);
	}

	if (afOld != m_afAffectFlag ||
			wMovSpd != GetPoint(POINT_MOV_SPEED) ||
			wAttSpd != GetPoint(POINT_ATT_SPEED))
		UpdatePacket();

	CheckMaximumPoints();

	if (m_list_pkAffect.empty())
		event_cancel(&m_pkAffectEvent);
}

int CHARACTER::ProcessAffect()
{
	bool	bDiff	= false;
	CAffect	*pkAff	= NULL;

	//
	// ???? ??
	//
	for (int i = 0; i <= PREMIUM_MAX_NUM; ++i)
	{
		int aff_idx = i + AFFECT_PREMIUM_START;

		pkAff = FindAffect(aff_idx);

		if (!pkAff)
			continue;

		int remain = GetPremiumRemainSeconds(i);

		if (remain < 0)
		{
			RemoveAffect(aff_idx);
			bDiff = true;
		}
		else
			pkAff->lDuration = remain + 1;
	}
	

	////////// HAIR_AFFECT
	pkAff = FindAffect(AFFECT_HAIR);
	if (pkAff)
	{
		// IF HAIR_LIMIT_TIME() < CURRENT_TIME()
		if ( this->GetQuestFlag("hair.limit_time") < get_global_time())
		{
			// SET HAIR NORMAL
			this->SetPart(PART_HAIR, 0);
			// REMOVE HAIR AFFECT
			RemoveAffect(AFFECT_HAIR);
		}
		else
		{
			// INCREASE AFFECT DURATION
			++(pkAff->lDuration);
		}
	}
	////////// HAIR_AFFECT
	//

	CHorseNameManager::instance().Validate(this);

	TAffectFlag afOld = m_afAffectFlag;
	int lMovSpd = GetPoint(POINT_MOV_SPEED);
	int lAttSpd = GetPoint(POINT_ATT_SPEED);

#if defined(USE_PREMIUM_AFFECT) && defined(__AUTOMATIC_HUNTING_SYSTEM__) && defined(USE_AUTOMATIC_HUNTING_RENEWED)
	bool bRemoveAffectAutoUse = false;
#endif

	itertype(m_list_pkAffect) it;

	it = m_list_pkAffect.begin();

	while (it != m_list_pkAffect.end())
	{
		pkAff = *it;

		bool bEnd = false;

		if (pkAff->dwType >= GUILD_SKILL_START && pkAff->dwType <= GUILD_SKILL_END)
		{
			if (!GetGuild() || !GetGuild()->UnderAnyWar())
				bEnd = true;
		}

		if (pkAff->lSPCost > 0)
		{
			if (GetSP() < pkAff->lSPCost)
				bEnd = true;
			else
				PointChange(POINT_SP, -pkAff->lSPCost);
		}

#if defined(__AUTOMATIC_HUNTING_SYSTEM__) && defined(USE_AUTOMATIC_HUNTING_RENEWED)
		if (pkAff->dwType == AFFECT_AUTO_USE)
		{
		#ifdef USE_DAY_CHANGE_MGR
			const int today = CDayChangeMgr::Instance().GetTodayNum();
		#else
			const int today = GetTodayNum();
		#endif
			if (today != GetAutoHuntLastDay())
			{
				SetAutoHuntLastDay(today);
				SetAutoHuntUsedTime(0, true);
                sys_log(0, "[AUTOHUNT][TICK] Day change -> reset used. pid=%u", GetPlayerID());
                SetAutoHuntUsedTime(0, true); // ne touche pas au pool persistant
			}
			else
			{
				const int limit = GetDailyAutoHuntLimit();
				int used = GetAutoHuntUsedTime();
				if (used < limit)
                {
                    SetAutoHuntUsedTime(used + 1, true);
                    // log allégé: une ligne par 10s pour éviter le spam
                    if (((used + 1) % 10) == 0) {
                        sys_log(0, "[AUTOHUNT][TICK] pid=%u used=%d limit=%d remain=%d",
                            GetPlayerID(), used + 1, limit, std::max(0, limit - (used + 1)));
                    }
                }
                else {
                    sys_log(0, "[AUTOHUNT][TICK] pid=%u at limit used=%d limit=%d", GetPlayerID(), used, limit);
                }
			}
		}
#endif

		// AFFECT_DURATION_BUG_FIX

		// if ( --pkAff->lDuration <= 0 )
		// {
			// bEnd = true;
		// }

		// const int leftTime = (IsRealTimeAffect(pkAff->dwType)) ? (pkAff->lDuration-time(0)) : (--pkAff->lDuration);

		// if (leftTime <= 0)
			// bEnd = true;

int leftTime = 0;

#ifdef RENEWAL_PICKUP_AFFECT
if (IsRealTimeAffect(pkAff->dwType))
{
	leftTime = (int)(pkAff->lDuration - time(0));
}
else
#endif
if (pkAff->dwType >= AFFECT_VOTE_START && pkAff->dwType <= AFFECT_VOTE_END)
{
	// Vote = timestamp fin stocké en dur
	leftTime = (int)((long)pkAff->lDuration - (long)get_global_time());
}
else
{
	// Normal = secondes restantes
	leftTime = (int)(--pkAff->lDuration);
}

if (leftTime <= 0)
	bEnd = true;


		// END_AFFECT_DURATION_BUG_FIX

		if (bEnd)
		{
			it = m_list_pkAffect.erase(it);
			ComputeAffect(pkAff, false);
			bDiff = true;
			if (IsPC())
			{
				SendAffectRemovePacket(GetDesc(), GetPlayerID(), pkAff->dwType, pkAff->bApplyOn);
#if defined(USE_PREMIUM_AFFECT) && defined(__AUTOMATIC_HUNTING_SYSTEM__) && defined(USE_AUTOMATIC_HUNTING_RENEWED)
				if (IS_PREMIUM_USER_AFFECT(pkAff->dwType))
				{
					bRemoveAffectAutoUse = true;

					SetAutoHuntUsedTime(GetDailyAutoHuntLimit());

					for (uint8_t uiTypeIndex = AUTO_ONOFF_POTION; uiTypeIndex < AUTO_ONOFF_MAX; uiTypeIndex++)
					{
						SetAutoUseType(uiTypeIndex, false);
					}

					ChatPacket(CHAT_TYPE_COMMAND, "auto_onoff 0");
					ChatPacket(CHAT_TYPE_COMMAND, "autohunt_stat %d", GetAutoHuntUsedTime());

					Save();
				}
#endif
#if defined(__AUTOMATIC_HUNTING_SYSTEM__) && defined(USE_AUTOMATIC_HUNTING_RENEWED)
				if (pkAff->dwType == AFFECT_AUTO_USE)
				{
                    sys_log(0, "[AUTOHUNT][AFFECT_END] pid=%u reason=duration_end used=%d limit=%d",
                        GetPlayerID(), GetAutoHuntUsedTime(), GetDailyAutoHuntLimit());
					ChatPacket(CHAT_TYPE_COMMAND, "auto_onoff 0");
					ChatPacket(CHAT_TYPE_COMMAND, "autohunt_stat %d", GetAutoHuntUsedTime());
				}
#endif
			}

			CAffect::Release(pkAff);

			continue;
		}

		++it;
	}

	if (bDiff)
	{
		if (afOld != m_afAffectFlag ||
				lMovSpd != GetPoint(POINT_MOV_SPEED) ||
				lAttSpd != GetPoint(POINT_ATT_SPEED))
		{
			UpdatePacket();
		}

		CheckMaximumPoints();
	}

#if defined(USE_PREMIUM_AFFECT) && defined(__AUTOMATIC_HUNTING_SYSTEM__) && defined(USE_AUTOMATIC_HUNTING_RENEWED)
	if (bRemoveAffectAutoUse)
	{
		RemoveAffect(AFFECT_AUTO_USE);
	}
#endif

	if (m_list_pkAffect.empty())
		return true;

	return false;
}


void CHARACTER::SaveAffect()
{
	TPacketGDAddAffect p;

	itertype(m_list_pkAffect) it = m_list_pkAffect.begin();

	while (it != m_list_pkAffect.end())
	{
		CAffect * pkAff = *it++;

		if (IS_NO_SAVE_AFFECT(pkAff->dwType))
			continue;

		sys_log(1, "AFFECT_SAVE: %u %u %d %d", pkAff->dwType, pkAff->bApplyOn, pkAff->lApplyValue, pkAff->lDuration);

		p.dwPID			= GetPlayerID();
		p.elem.dwType		= pkAff->dwType;
		p.elem.bApplyOn		= pkAff->bApplyOn;
		p.elem.lApplyValue	= pkAff->lApplyValue;
		p.elem.dwFlag		= pkAff->dwFlag;
		p.elem.lDuration	= pkAff->lDuration;
		p.elem.lSPCost		= pkAff->lSPCost;
		db_clientdesc->DBPacket(HEADER_GD_ADD_AFFECT, 0, &p, sizeof(p));
	}
}

EVENTINFO(load_affect_login_event_info)
{
	DWORD pid;
	DWORD count;
	char* data;

	load_affect_login_event_info()
	: pid( 0 )
	, count( 0 )
	, data( 0 )
	{
	}
};

EVENTFUNC(load_affect_login_event)
{
	load_affect_login_event_info* info = dynamic_cast<load_affect_login_event_info*>( event->info );

	if ( info == NULL )
	{
		sys_err( "load_affect_login_event_info> <Factor> Null pointer" );
		return 0;
	}

	DWORD dwPID = info->pid;
	LPCHARACTER ch = CHARACTER_MANAGER::instance().FindByPID(dwPID);

	if (!ch)
	{
		M2_DELETE_ARRAY(info->data);
		return 0;
	}

	LPDESC d = ch->GetDesc();

	if (!d)
	{
		M2_DELETE_ARRAY(info->data);
		return 0;
	}

	if (d->IsPhase(PHASE_HANDSHAKE) ||
			d->IsPhase(PHASE_LOGIN) ||
			d->IsPhase(PHASE_SELECT) ||
			d->IsPhase(PHASE_DEAD) ||
			d->IsPhase(PHASE_LOADING))
	{
		return PASSES_PER_SEC(1);
	}
	else if (d->IsPhase(PHASE_CLOSE))
	{
		M2_DELETE_ARRAY(info->data);
		return 0;
	}
	else if (d->IsPhase(PHASE_GAME))
	{
		sys_log(1, "Affect Load by Event");
		ch->LoadAffect(info->count, (TPacketAffectElement*)info->data);
		M2_DELETE_ARRAY(info->data);
		return 0;
	}
	else
	{
		sys_err("input_db.cpp:quest_login_event INVALID PHASE pid %d", ch->GetPlayerID());
		M2_DELETE_ARRAY(info->data);
		return 0;
	}
}

void CHARACTER::LoadAffect(DWORD dwCount, TPacketAffectElement * pElements)
{
	m_bIsLoadedAffect = false;

	if (!GetDesc()->IsPhase(PHASE_GAME))
	{
		if (test_server)
			sys_log(0, "LOAD_AFFECT: Creating Event", GetName(), dwCount);

		load_affect_login_event_info* info = AllocEventInfo<load_affect_login_event_info>();

		info->pid = GetPlayerID();
		info->count = dwCount;
		info->data = M2_NEW char[sizeof(TPacketAffectElement) * dwCount];
		thecore_memcpy(info->data, pElements, sizeof(TPacketAffectElement) * dwCount);

		event_create(load_affect_login_event, info, PASSES_PER_SEC(1));

		return;
	}

	ClearAffect(true);

	if (test_server)
		sys_log(0, "LOAD_AFFECT: %s count %d", GetName(), dwCount);

	TAffectFlag afOld = m_afAffectFlag;

	int lMovSpd = GetPoint(POINT_MOV_SPEED);
	int lAttSpd = GetPoint(POINT_ATT_SPEED);

	for (DWORD i = 0; i < dwCount; ++i, ++pElements)
	{
		// ???? ???????.
		if (pElements->dwType == SKILL_MUYEONG)
			continue;

		if (AFFECT_AUTO_HP_RECOVERY == pElements->dwType || AFFECT_AUTO_SP_RECOVERY == pElements->dwType)
		{
			LPITEM item = FindItemByID( pElements->dwFlag );

			if (NULL == item)
				continue;

			item->Lock(true);
		}

#if defined(__BL_OFFICIAL_LOOT_FILTER__) && defined(__PREMIUM_LOOT_FILTER__)
		if (AFFECT_LOOTING_SYSTEM == pElements->dwType)
		{
			SetLootFilter();
		}
#endif

		if (pElements->bApplyOn >= POINT_MAX_NUM)
		{
			sys_err("invalid affect data %s ApplyOn %u ApplyValue %d",
					GetName(), pElements->bApplyOn, pElements->lApplyValue);
			continue;
		}

		if (test_server)
		{
			sys_log(0, "Load Affect : Affect %s %d %d", GetName(), pElements->dwType, pElements->bApplyOn );
		}

		CAffect* pkAff = CAffect::Acquire();
		m_list_pkAffect.push_back(pkAff);

		pkAff->dwType		= pElements->dwType;
		pkAff->bApplyOn		= pElements->bApplyOn;
		pkAff->lApplyValue	= pElements->lApplyValue;
		pkAff->dwFlag		= pElements->dwFlag;
		pkAff->lDuration	= pElements->lDuration;
		pkAff->lSPCost		= pElements->lSPCost;

		SendAffectAddPacket(GetDesc(), pkAff);

		ComputeAffect(pkAff, true);
	
	
	}

	if ( CArenaManager::instance().IsArenaMap(GetMapIndex()) == true )
	{
		RemoveGoodAffect();
	}

	if (afOld != m_afAffectFlag || lMovSpd != GetPoint(POINT_MOV_SPEED) || lAttSpd != GetPoint(POINT_ATT_SPEED))
	{
		UpdatePacket();
	}

	StartAffectEvent();

	m_bIsLoadedAffect = true;

	// ??? ?? ?? ? ???
	DragonSoul_Initialize();
#if defined(__AUTOMATIC_HUNTING_SYSTEM__) && defined(USE_AUTOMATIC_HUNTING_RENEWED)
	AutoHunt_Initialize();
#endif
#ifdef __SKILL_TREE__
	SendSkillTreeData();
#endif
#ifdef __STAGE_EVENT__
	CHARACTER_MANAGER::Instance().CheckStageReward(this);
#endif
}

bool CHARACTER::AddAffect(DWORD dwType, BYTE bApplyOn, int lApplyValue, DWORD dwFlag, int lDuration, int lSPCost, bool bOverride, bool IsCube )
{
    struct BuffPair {
        DWORD normalSkill, buffiSkill;
    } buffPairs[] = {
        {SKILL_HOSIN, SKILL_BUFFI_HOSIN},
        {SKILL_GICHEON, SKILL_BUFFI_GICHEON},
        {SKILL_KWAESOK, SKILL_BUFFI_KWAESOK},
        {SKILL_JEUNGRYEOK, SKILL_BUFFI_JEUNGRYEO}
    };

    for (const auto& pair : buffPairs) {
        if (dwType == pair.normalSkill || dwType == pair.buffiSkill) {
            CAffect *pAffNormal = FindAffect(pair.normalSkill);
            CAffect *pAffBuffi = FindAffect(pair.buffiSkill);
            
            if (dwType == pair.normalSkill && pAffBuffi) {
                if (lApplyValue > pAffBuffi->lApplyValue) {
                    RemoveAffect(pAffBuffi);
                } else {
                    return false;
                }
            } else if (dwType == pair.buffiSkill && pAffNormal) {
                if (lApplyValue > pAffNormal->lApplyValue) {
                    RemoveAffect(pAffNormal);
                } else {
                    return false;
                }
            }
            break;
        }
    }
	
#ifdef ENABLE_ANTI_EXP
	if (dwType == AFFECT_EXP_CURSE && lDuration > 1)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("anti_exp_acik"));
	}
#endif

	// CHAT_BLOCK
	if (dwType == AFFECT_BLOCK_CHAT && lDuration > 1)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("??? ??? ??? ?? ?????."));
	}
	// END_OF_CHAT_BLOCK

#if defined(__BL_OFFICIAL_LOOT_FILTER__) && defined(__PREMIUM_LOOT_FILTER__)
	if (dwType == AFFECT_LOOTING_SYSTEM)
	{
		SetLootFilter();
	}
#endif

	if (lDuration == 0)
	{
		sys_err("Character::AddAffect lDuration == 0 type %d", lDuration, dwType);
		lDuration = 1;
	}

#ifdef ENABLE_IGNORE_LOWER_BUFFS
	switch (dwType)
	{
		case SKILL_HOSIN:
		case SKILL_REFLECT:
		case SKILL_GICHEON:
		case SKILL_JEONGEOP:
		case SKILL_KWAESOK:
		case SKILL_JEUNGRYEOK:
		case SKILL_BUFFI_HOSIN:
		case SKILL_BUFFI_GICHEON:
		case SKILL_BUFFI_KWAESOK:
		case SKILL_BUFFI_JEUNGRYEO:
		{
			const CAffect * pkAffect = FindAffect(dwType);
			if (!pkAffect)
				break;
				
			if (lApplyValue < pkAffect->lApplyValue)
			{
				return false;
			}
		}
		break;
		default:
			break;
	}
#endif

	CAffect * pkAff = NULL;

	if (IsCube)
		pkAff = FindAffect(dwType,bApplyOn);
	else
		pkAff = FindAffect(dwType);

	if (dwFlag == AFF_STUN)
	{
		if (m_posDest.x != GetX() || m_posDest.y != GetY())
		{
			m_posDest.x = m_posStart.x = GetX();
			m_posDest.y = m_posStart.y = GetY();
			battle_end(this);

			SyncPacket();
		}
	}

	if (pkAff && bOverride)
	{
		ComputeAffect(pkAff, false);

		if (GetDesc())
			SendAffectRemovePacket(GetDesc(), GetPlayerID(), pkAff->dwType, pkAff->bApplyOn);
	}
	else
	{
		pkAff = CAffect::Acquire();
		m_list_pkAffect.push_back(pkAff);

	}

	sys_log(1, "AddAffect %s type %d apply %d %d flag %u duration %d", GetName(), dwType, bApplyOn, lApplyValue, dwFlag, lDuration);
	sys_log(0, "AddAffect %s type %d apply %d %d flag %u duration %d", GetName(), dwType, bApplyOn, lApplyValue, dwFlag, lDuration);

	pkAff->dwType	= dwType;
	pkAff->bApplyOn	= bApplyOn;
	pkAff->lApplyValue	= lApplyValue;
	pkAff->dwFlag	= dwFlag;
#ifdef RENEWAL_PICKUP_AFFECT
	if (IsRealTimeAffect(dwType))
	{
		long lRealTimeDur = time(0) + lDuration;
		pkAff->lDuration = (lDuration >= INFINITE_AFFECT_DURATION) ? lDuration : lRealTimeDur;
	}
	else 
	{
		pkAff->lDuration = lDuration;
	}
#else
	pkAff->lDuration = lDuration;
#endif
	pkAff->lSPCost	= lSPCost;

	WORD wMovSpd = GetPoint(POINT_MOV_SPEED);
	WORD wAttSpd = GetPoint(POINT_ATT_SPEED);

	ComputeAffect(pkAff, true);

	if (pkAff->dwFlag || wMovSpd != GetPoint(POINT_MOV_SPEED) || wAttSpd != GetPoint(POINT_ATT_SPEED))
		UpdatePacket();

	StartAffectEvent();

	if (IsPC())
	{
		SendAffectAddPacket(GetDesc(), pkAff);

		if (IS_NO_SAVE_AFFECT(pkAff->dwType))
			return true;

		TPacketGDAddAffect p;
		p.dwPID			= GetPlayerID();
		p.elem.dwType		= pkAff->dwType;
		p.elem.bApplyOn		= pkAff->bApplyOn;
		p.elem.lApplyValue	= pkAff->lApplyValue;
		p.elem.dwFlag		= pkAff->dwFlag;
		p.elem.lDuration	= pkAff->lDuration;
		p.elem.lSPCost		= pkAff->lSPCost;
		db_clientdesc->DBPacket(HEADER_GD_ADD_AFFECT, 0, &p, sizeof(p));
	}

	return true;
}

void CHARACTER::RefreshAffect()
{
	itertype(m_list_pkAffect) it = m_list_pkAffect.begin();

	while (it != m_list_pkAffect.end())
	{
		CAffect * pkAff = *it++;
		ComputeAffect(pkAff, true);
	}
}

void CHARACTER::ComputeAffect(CAffect * pkAff, bool bAdd)
{
	if (bAdd && pkAff->dwType >= GUILD_SKILL_START && pkAff->dwType <= GUILD_SKILL_END)	
	{
		if (!GetGuild())
			return;

		if (!GetGuild()->UnderAnyWar())
			return;
	}

	if (pkAff->dwFlag)
	{
		if (!bAdd)
			m_afAffectFlag.Reset(pkAff->dwFlag);
		else
			m_afAffectFlag.Set(pkAff->dwFlag);
	}

#ifdef __LEADERSHIP__BONUS__
		if (pkAff->dwType == AFF_LEADERSHIP)
		{
			if (!bAdd)
			{
				SetPoint(POINT_PARTY_ATTACKER_BONUS,		0);
				SetPoint(POINT_PARTY_TANKER_BONUS,			0);
				SetPoint(POINT_PARTY_BUFFER_BONUS,			0);
				SetPoint(POINT_PARTY_SKILL_MASTER_BONUS,	0);
				SetPoint(POINT_PARTY_DEFENDER_BONUS,		0);
				SetPoint(POINT_PARTY_HASTE_BONUS,			0);

				ComputeBattlePoints();
				UpdatePacket();
				PointsPacket();
			}
			else
			{
				if (GetPoint(pkAff->bApplyOn) <= 0)
					SetPoint(pkAff->bApplyOn, pkAff->lApplyValue);

				ComputeBattlePoints();
				UpdatePacket();
				PointsPacket();
			}
			return;
		}
#endif

	if (bAdd)
		PointChange(pkAff->bApplyOn, pkAff->lApplyValue);
	else
		PointChange(pkAff->bApplyOn, -pkAff->lApplyValue);

	if (pkAff->dwType == SKILL_MUYEONG)
	{
		if (bAdd)
			StartMuyeongEvent();
		else
			StopMuyeongEvent();
	}
}

bool CHARACTER::RemoveAffect(CAffect * pkAff)
{
	if (!pkAff)
		return false;

	// AFFECT_BUF_FIX
	m_list_pkAffect.remove(pkAff);
	// END_OF_AFFECT_BUF_FIX

	ComputeAffect(pkAff, false);

	if (AFFECT_REVIVE_INVISIBLE != pkAff->dwType)
		ComputePoints();
	else
		UpdatePacket();

#if defined(__BL_OFFICIAL_LOOT_FILTER__) && defined(__PREMIUM_LOOT_FILTER__)
	if (pkAff->dwType == AFFECT_LOOTING_SYSTEM)
	{
		ClearLootFilter();
	}
#endif

	if (test_server)
		sys_log(0, "AFFECT_REMOVE: %s (flag %u apply: %u)", GetName(), pkAff->dwFlag, pkAff->bApplyOn);

	if (IsPC())
	{
		SendAffectRemovePacket(GetDesc(), GetPlayerID(), pkAff->dwType, pkAff->bApplyOn);
#if defined(USE_PREMIUM_AFFECT) && defined(__AUTOMATIC_HUNTING_SYSTEM__) && defined(USE_AUTOMATIC_HUNTING_RENEWED)
		if (IS_PREMIUM_USER_AFFECT(pkAff->dwType))
		{
			RemoveAffect(AFFECT_AUTO_USE);

			SetAutoHuntUsedTime(GetDailyAutoHuntLimit());

			for (uint8_t uiTypeIndex = AUTO_ONOFF_POTION; uiTypeIndex < AUTO_ONOFF_MAX; uiTypeIndex++)
			{
				SetAutoUseType(uiTypeIndex, false);
			}

			ChatPacket(CHAT_TYPE_COMMAND, "auto_onoff 0");
			ChatPacket(CHAT_TYPE_COMMAND, "autohunt_stat %d", GetAutoHuntUsedTime());

			Save();
		}
#endif
	}

	CAffect::Release(pkAff);
	return true;
}

bool CHARACTER::RemoveAffect(DWORD dwType)
{

#ifdef ENABLE_ANTI_EXP
	if (dwType == AFFECT_EXP_CURSE)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("anti_exp_kapali"));
	}
#endif

	// CHAT_BLOCK
	if (dwType == AFFECT_BLOCK_CHAT)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("?? ??? ?????."));
	}
	// END_OF_CHAT_BLOCK

	bool flag = false;

	CAffect * pkAff;

	while ((pkAff = FindAffect(dwType)))
	{
		RemoveAffect(pkAff);
		flag = true;
	}

	return flag;
}

bool CHARACTER::IsAffectFlag(DWORD dwAff) const
{
	return m_afAffectFlag.IsSet(dwAff);
}

void CHARACTER::RemoveGoodAffect()
{
	// RemoveAffect(AFFECT_MOV_SPEED);
	// RemoveAffect(AFFECT_ATT_SPEED);
	RemoveAffect(AFFECT_STR);
	RemoveAffect(AFFECT_DEX);
	RemoveAffect(AFFECT_INT);
	RemoveAffect(AFFECT_CON);
	RemoveAffect(AFFECT_CHINA_FIREWORK);

	RemoveAffect(SKILL_JEONGWI);
	RemoveAffect(SKILL_GEOMKYUNG);
	RemoveAffect(SKILL_CHUNKEON);
	RemoveAffect(SKILL_EUNHYUNG);
	RemoveAffect(SKILL_GYEONGGONG);
	RemoveAffect(SKILL_GWIGEOM);
	RemoveAffect(SKILL_TERROR);
	RemoveAffect(SKILL_JUMAGAP);
	RemoveAffect(SKILL_MANASHILED);
	RemoveAffect(SKILL_HOSIN);
	RemoveAffect(SKILL_REFLECT);
	RemoveAffect(SKILL_KWAESOK);
	RemoveAffect(SKILL_JEUNGRYEOK);
	RemoveAffect(SKILL_GICHEON);
	RemoveAffect(SKILL_BUFFI_HOSIN);
	RemoveAffect(SKILL_BUFFI_GICHEON);
	RemoveAffect(SKILL_BUFFI_KWAESOK);
	RemoveAffect(SKILL_BUFFI_JEUNGRYEO);
}

bool CHARACTER::IsGoodAffect(BYTE bAffectType) const
{
	switch (bAffectType)
	{
		// case (AFFECT_MOV_SPEED):
		// case (AFFECT_ATT_SPEED):
		case (AFFECT_STR):
		case (AFFECT_DEX):
		case (AFFECT_INT):
		case (AFFECT_CON):
		case (AFFECT_CHINA_FIREWORK):

		case (SKILL_JEONGWI):
		case (SKILL_GEOMKYUNG):
		case (SKILL_CHUNKEON):
		case (SKILL_EUNHYUNG):
		case (SKILL_GYEONGGONG):
		case (SKILL_GWIGEOM):
		case (SKILL_TERROR):
		case (SKILL_JUMAGAP):
		case (SKILL_MANASHILED):
		case (SKILL_HOSIN):
		case (SKILL_REFLECT):
		case (SKILL_KWAESOK):
		case (SKILL_JEUNGRYEOK):
		case (SKILL_GICHEON):
		case (SKILL_BUFFI_HOSIN):
		case (SKILL_BUFFI_GICHEON):
		case (SKILL_BUFFI_KWAESOK):
		case (SKILL_BUFFI_JEUNGRYEO):
			return true;
	}
	return false;
}

void CHARACTER::RemoveBadAffect()
{
	// ?
	RemovePoison();
	RemoveFire();

	// ??           : Value%? ???? 5?? ?? ?? ?? ????. (??? 1/2 ??? ??)               AFF_STUN
	RemoveAffect(AFFECT_STUN);

	// ???         : Value%? ???? ??/?? ?? ????. ???? ?? ??? ??? ?? ? ???   AFF_SLOW
	RemoveAffect(AFFECT_SLOW);

	// ????
	RemoveAffect(SKILL_TUSOK);

	// ??
	//RemoveAffect(SKILL_CURSE);

	// ???
	//RemoveAffect(SKILL_PABUP);

	// ??           : Value%? ???? ?????. 2?                                                       AFF_FAINT
	//RemoveAffect(AFFECT_FAINT);

	// ????       : Value%? ???? ????? ?????. 5?? -40                                      AFF_WEB
	//RemoveAffect(AFFECT_WEB);

	// ???         : Value%? ???? 10?? ????. (??? ??)                                        AFF_SLEEP
	//RemoveAffect(AFFECT_SLEEP);

	// ??           : Value%? ???? ??/?? ?? ?????. ???? ?? ??? ??? ?? ? ??? AFF_CURSE
	//RemoveAffect(AFFECT_CURSE);

	// ??           : Value%? ???? 4?? ?????.                                                     AFF_PARA
	//RemoveAffect(AFFECT_PARALYZE);

	// ????       : ?? ??
	//RemoveAffect(SKILL_BUDONG);
}
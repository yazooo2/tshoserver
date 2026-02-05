#include "stdafx.h"
#ifdef __FreeBSD__
#include <md5.h>
#else
#include "../../libthecore/include/xmd5.h"
#endif

#include "utils.h"
#include "config.h"
#include "desc_client.h"
#include "desc_manager.h"
#include "char.h"
#include "char_manager.h"
#include "motion.h"
#include "packet.h"
#include "affect.h"
#include "pvp.h"
#include "start_position.h"
#include "party.h"
#include "guild_manager.h"
#include "p2p.h"
#include "dungeon.h"
#include "messenger_manager.h"
#include "war_map.h"
#include "questmanager.h"
#include "item_manager.h"
#include "monarch.h"
#include "mob_manager.h"
#include "dev_log.h"
#include "item.h"
#include "arena.h"
#include "buffer_manager.h"
#include "unique_item.h"
#include "threeway_war.h"
#include "log.h"
#include "constants.h"
#include "../../common/VnumHelper.h"
#include "skill.h"
#include "world_boss.h"
#include "survival_event.h"

#ifdef USE_DAY_CHANGE_MGR
#include "day_change_mgr.hpp"
#endif
#include "map_location.h"
#include "guild.h"
extern int g_server_id;

extern int g_nPortalLimitTime;

#ifdef ENABLE_REWARD_SYSTEM
ACMD(do_update_reward_data)
{
	CHARACTER_MANAGER::Instance().SendRewardInfo(ch);
}
#endif

#ifdef __PENDANT__
ACMD(do_pendant)
{
	std::vector<std::string> vecArgs;
	split_argument(argument, vecArgs);
	if (vecArgs.size() < 2) { return; }
	else if (vecArgs[1] == "set")
	{
		if (vecArgs.size() < 3) { return; }
		WORD uPageIdx;
		if (!str_to_number(uPageIdx, vecArgs[2].c_str()))
			return;
		else if (uPageIdx > 1)
			return;
		else if (ch->GetProtectTime("lastPendantClick") > time(0))
			return;
		else if (ch->GetQuestFlag("pendant.idx") == uPageIdx)
			return;
		ch->SetProtectTime("lastPendantClick", time(0) + 2);
		if (ch->GetQuestFlag("pendant.opened") == 0)
		{
			if (ch->CountSpecifyItem(97057) < 5)
			{
				ch->ChatPacket(CHAT_TYPE_INFO, "You don't has enought item");
				return;
			}
			ch->RemoveSpecifyItem(97057, 5);
			ch->SetQuestFlag("pendant.opened", 1);
		}
		ch->SetQuestFlag("pendant.idx", uPageIdx);
		ch->ChatPacket(CHAT_TYPE_COMMAND, "SetPendantPageIdx %d %d", uPageIdx, 1);
		ch->ComputePoints();
	}
}
#endif


#ifdef __DUNGEON_INFO__
ACMD(do_dungeon_info)
{
	std::vector<std::string> vecArgs;
	split_argument(argument, vecArgs);
	if (vecArgs.size() < 2) { return; }
	else if (vecArgs[1] == "rank")
	{
		if (vecArgs.size() < 4) { return; }
		DWORD mobIdx, rankIdx;
		if (!str_to_number(mobIdx, vecArgs[2].c_str()) || !str_to_number(rankIdx, vecArgs[3].c_str()))
			return;
		CHARACTER_MANAGER::Instance().SendDungeonRank(ch, mobIdx, rankIdx);
	}
	else if (vecArgs[1] == "test_cooldown" && ch->IsGM())
	{
		ch->SetQuestFlag("jotun.cooldown", time(0) + 30);
		ch->SetQuestFlag("hydra.cooldown", time(0) + 60);
		ch->SetQuestFlag("meley.cooldown", time(0) + 90);
		ch->SendDungeonCooldown(0);
	}
	else if (vecArgs[1] == "update" && ch->IsGM())
		ch->SendDungeonCooldown(0);
}
#endif

#ifdef __BACK_DUNGEON__
ACMD(do_back_dungeon)
{
	std::vector<std::string> vecArgs;
	split_argument(argument, vecArgs);
	if (vecArgs.size() < 2) { return; }
	DWORD mapIdx;
	if (!str_to_number(mapIdx, vecArgs[1].c_str()))
		return;
	CHARACTER_MANAGER::Instance().CheckBackDungeon(ch, BACK_DUNGEON_WARP, mapIdx);
}
#endif

ACMD(do_user_horse_ride)
{
	if (ch->IsObserverMode())
		return;

	if (ch->IsDead() || ch->IsStun())
		return;

	if (ch->IsHorseRiding() == false)
	{
		// ¸»ÀÌ ¾Æ´Ñ ´Ù¸¥Å»°ÍÀ» Å¸°íÀÖ´Ù.
		if (ch->GetMountVnum())
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ¹Ì Å»°ÍÀ» ÀÌ¿ëÁßÀÔ´Ï´Ù."));
			return;
		}

		if (ch->GetHorse() == NULL)
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸»À» ¸ÕÀú ¼ÒÈ¯ÇØÁÖ¼¼¿ä."));
			return;
		}

		ch->StartRiding();
	}
	else
	{
		ch->StopRiding();
	}
}

ACMD(do_user_horse_back)
{
	if (ch->GetHorse() != NULL)
	{
		ch->DisableHorseItem();
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸»À» µ¹·Áº¸³Â½À´Ï´Ù."));
	}
	else if (ch->IsHorseRiding() == true)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸»¿¡¼­ ¸ÕÀú ³»·Á¾ß ÇÕ´Ï´Ù."));
	}
	else
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸»À» ¸ÕÀú ¼ÒÈ¯ÇØÁÖ¼¼¿ä."));
	}
}

ACMD(do_user_horse_feed)
{
	// °³ÀÎ»óÁ¡À» ¿¬ »óÅÂ¿¡¼­´Â ¸» ¸ÔÀÌ¸¦ ÁÙ ¼ö ¾ø´Ù.
	if (ch->GetMyShop())
		return;

	if (ch->GetHorse() == NULL)
	{
		if (ch->IsHorseRiding() == false)
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸»À» ¸ÕÀú ¼ÒÈ¯ÇØÁÖ¼¼¿ä."));
		else
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸»À» Åº »óÅÂ¿¡¼­´Â ¸ÔÀÌ¸¦ ÁÙ ¼ö ¾ø½À´Ï´Ù."));
		return;
	}

	DWORD dwFood = ch->GetHorseGrade() + 50054 - 1;

	if (ch->CountSpecifyItem(dwFood) > 0)
	{
		ch->RemoveSpecifyItem(dwFood, 1);
		ch->FeedHorse();
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸»¿¡°Ô %s%s ÁÖ¾ú½À´Ï´Ù."), 
				ITEM_MANAGER::instance().GetTable(dwFood)->szLocaleName,
				g_iUseLocale ? "" : under_han(ITEM_MANAGER::instance().GetTable(dwFood)->szLocaleName) ? LC_TEXT("À»") : LC_TEXT("¸¦"));
	}
	else
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%s ¾ÆÀÌÅÛÀÌ ÇÊ¿äÇÕ´Ï´Ù"), ITEM_MANAGER::instance().GetTable(dwFood)->szLocaleName);
	}
}

#ifdef ENABLE_ANTI_EXP
ACMD(do_anti_exverusta)
{
	if (ch->FindAffect(AFFECT_EXP_CURSE))
	{
		ch->RemoveAffect(AFFECT_EXP_CURSE);
	}
	else
	{
		ch->AddAffect(AFFECT_EXP_CURSE, POINT_NONE, 0, AFF_NONE, INFINITE_AFFECT_DURATION, 0, true);
	}
}
#endif


#define MAX_REASON_LEN		128

EVENTINFO(TimedEventInfo)
{
	DynamicCharacterPtr ch;
	int		subcmd;
	int         	left_second;
	char		szReason[MAX_REASON_LEN];

	TimedEventInfo() 
	: ch()
	, subcmd( 0 )
	, left_second( 0 )
	{
		::memset( szReason, 0, MAX_REASON_LEN );
	}
};

struct SendDisconnectFunc
{
	void operator () (LPDESC d)
	{
		if (d->GetCharacter())
		{
			if (d->GetCharacter()->GetGMLevel() == GM_PLAYER)
				d->GetCharacter()->ChatPacket(CHAT_TYPE_COMMAND, "quit Shutdown(SendDisconnectFunc)");
		}
	}
};

struct DisconnectFunc
{
	void operator () (LPDESC d)
	{
		if (d->GetType() == DESC_TYPE_CONNECTOR)
			return;

		if (d->IsPhase(PHASE_P2P))
			return;

		if (d->GetCharacter())
			d->GetCharacter()->Disconnect("Shutdown(DisconnectFunc)");

		d->SetPhase(PHASE_CLOSE);
	}
};

EVENTINFO(shutdown_event_data)
{
	int seconds;

	shutdown_event_data()
	: seconds( 0 )
	{
	}
};

EVENTFUNC(shutdown_event)
{
	shutdown_event_data* info = dynamic_cast<shutdown_event_data*>( event->info );

	if ( info == NULL )
	{
		sys_err( "shutdown_event> <Factor> Null pointer" );
		return 0;
	}

	int * pSec = & (info->seconds);

	if (*pSec < 0)
	{
		sys_log(0, "shutdown_event sec %d", *pSec);

		if (--*pSec == -10)
		{
			const DESC_MANAGER::DESC_SET & c_set_desc = DESC_MANAGER::instance().GetClientSet();
			std::for_each(c_set_desc.begin(), c_set_desc.end(), DisconnectFunc());
			return passes_per_sec;
		}
		else if (*pSec < -10)
			return 0;

		return passes_per_sec;
	}
	else if (*pSec == 0)
	{
		const DESC_MANAGER::DESC_SET & c_set_desc = DESC_MANAGER::instance().GetClientSet();
		std::for_each(c_set_desc.begin(), c_set_desc.end(), SendDisconnectFunc());
		g_bNoMoreClient = true;
		--*pSec;
		return passes_per_sec;
	}
	else
	{
		char buf[64];
		snprintf(buf, sizeof(buf), LC_TEXT("¼Ë´Ù¿îÀÌ %dÃÊ ³²¾Ò½À´Ï´Ù."), *pSec);
		SendNotice(buf);

		--*pSec;
		return passes_per_sec;
	}
}

void Shutdown(int iSec)
{
	if (g_bNoMoreClient)
	{
		thecore_shutdown();
		return;
	}

	CWarMapManager::instance().OnShutdown();

	char buf[64];
	snprintf(buf, sizeof(buf), LC_TEXT("%dÃÊ ÈÄ °ÔÀÓÀÌ ¼Ë´Ù¿î µË´Ï´Ù."), iSec);

	SendNotice(buf);

	shutdown_event_data* info = AllocEventInfo<shutdown_event_data>();
	info->seconds = iSec;

	event_create(shutdown_event, info, 1);
}

ACMD(do_shutdown)
{
	if (NULL == ch)
	{
		sys_err("Accept shutdown command from %s.", ch->GetName());
	}
	TPacketGGShutdown p;
	p.bHeader = HEADER_GG_SHUTDOWN;
	P2P_MANAGER::instance().Send(&p, sizeof(TPacketGGShutdown));

	Shutdown(10);
}

EVENTFUNC(timed_event)
{
	TimedEventInfo * info = dynamic_cast<TimedEventInfo *>( event->info );
	
	if ( info == NULL )
	{
		sys_err( "timed_event> <Factor> Null pointer" );
		return 0;
	}

	LPCHARACTER	ch = info->ch;
	if (ch == NULL) { // <Factor>
		return 0;
	}
	LPDESC d = ch->GetDesc();

	if (info->left_second <= 0)
	{
		ch->m_pkTimedEvent = NULL;

		if (true == LC_IsEurope() || true == LC_IsYMIR() || true == LC_IsKorea())
		{
			switch (info->subcmd)
			{
				case SCMD_LOGOUT:
				case SCMD_QUIT:
				case SCMD_PHASE_SELECT:
					{
						TPacketNeedLoginLogInfo acc_info;
						acc_info.dwPlayerID = ch->GetDesc()->GetAccountTable().id;

						db_clientdesc->DBPacket( HEADER_GD_VALID_LOGOUT, 0, &acc_info, sizeof(acc_info) );

						LogManager::instance().DetailLoginLog( false, ch );
					}
					break;
			}
		}

		switch (info->subcmd)
		{
			case SCMD_LOGOUT:
				if (d)
					d->SetPhase(PHASE_CLOSE);
				break;

			case SCMD_QUIT:
				ch->ChatPacket(CHAT_TYPE_COMMAND, "quit");
				break;

			case SCMD_PHASE_SELECT:
				{
					ch->Disconnect("timed_event - SCMD_PHASE_SELECT");

					if (d)
					{
						d->SetPhase(PHASE_SELECT);
					}
				}
				break;
		}

		return 0;
	}
	else
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%dÃÊ ³²¾Ò½À´Ï´Ù."), info->left_second);
		--info->left_second;
	}

	return PASSES_PER_SEC(1);
}

ACMD(do_cmd)
{
	if (ch->m_pkTimedEvent)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Ãë¼Ò µÇ¾ú½À´Ï´Ù."));
		event_cancel(&ch->m_pkTimedEvent);
		return;
	}

	switch (subcmd)
	{
		case SCMD_LOGOUT:
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("·Î±×ÀÎ È­¸éÀ¸·Î µ¹¾Æ °©´Ï´Ù. Àá½Ã¸¸ ±â´Ù¸®¼¼¿ä."));
			break;

		case SCMD_QUIT:
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°ÔÀÓÀ» Á¾·á ÇÕ´Ï´Ù. Àá½Ã¸¸ ±â´Ù¸®¼¼¿ä."));
			break;

		case SCMD_PHASE_SELECT:
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Ä³¸¯ÅÍ¸¦ ÀüÈ¯ ÇÕ´Ï´Ù. Àá½Ã¸¸ ±â´Ù¸®¼¼¿ä."));
			break;
	}

	int nExitLimitTime = 10;

	if (ch->IsHack(false, true, nExitLimitTime) &&
		false == CThreeWayWar::instance().IsSungZiMapIndex(ch->GetMapIndex()) &&
	   	(!ch->GetWarMap() || ch->GetWarMap()->GetType() == GUILD_WAR_TYPE_FLAG))
	{
		return;
	}
	
	switch (subcmd)
	{
		case SCMD_LOGOUT:
		case SCMD_QUIT:
		case SCMD_PHASE_SELECT:
			{
				TimedEventInfo* info = AllocEventInfo<TimedEventInfo>();

				{
					if (ch->IsPosition(POS_FIGHTING))
						info->left_second = 10;
					else
						info->left_second = 3;
				}

				info->ch		= ch;
				info->subcmd		= subcmd;
				strlcpy(info->szReason, argument, sizeof(info->szReason));

				ch->m_pkTimedEvent	= event_create(timed_event, info, 1);
			}
			break;
	}
}

ACMD(do_mount)
{

}

ACMD(do_fishing)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
		return;

	ch->SetRotation(atof(arg1));
	ch->fishing();
}

ACMD(do_console)
{
	ch->ChatPacket(CHAT_TYPE_COMMAND, "ConsoleEnable");
}

ACMD(do_restart)
{
	if (false == ch->IsDead())
	{
		ch->ChatPacket(CHAT_TYPE_COMMAND, "CloseRestartWindow");
		ch->StartRecoveryEvent();
		return;
	}

	if (NULL == ch->m_pkDeadEvent)
		return;

	int iTimeToDead = (event_time(ch->m_pkDeadEvent) / passes_per_sec);

	if (subcmd != SCMD_RESTART_TOWN && (!ch->GetWarMap() || ch->GetWarMap()->GetType() == GUILD_WAR_TYPE_FLAG))
	{
		if (!test_server && ch->GetMapIndex() != 192)
		{
			if (ch->IsHack())
			{
				//¼ºÁö ¸ÊÀÏ°æ¿ì¿¡´Â Ã¼Å© ÇÏÁö ¾Ê´Â´Ù.
				if (false == CThreeWayWar::instance().IsSungZiMapIndex(ch->GetMapIndex()))
				{
					ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÁ÷ Àç½ÃÀÛ ÇÒ ¼ö ¾ø½À´Ï´Ù. (%dÃÊ ³²À½)"), iTimeToDead - (180 - g_nPortalLimitTime));
					return;
				}
			}

			if (iTimeToDead > 170)
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÁ÷ Àç½ÃÀÛ ÇÒ ¼ö ¾ø½À´Ï´Ù. (%dÃÊ ³²À½)"), iTimeToDead - 170);
				return;
			}
		}
	}

	//PREVENT_HACK
	//DESC : Ã¢°í, ±³È¯ Ã¢ ÈÄ Æ÷Å»À» »ç¿ëÇÏ´Â ¹ö±×¿¡ ÀÌ¿ëµÉ¼ö ÀÖ¾î¼­
	//		ÄðÅ¸ÀÓÀ» Ãß°¡ 
	if (subcmd == SCMD_RESTART_TOWN)
	{
		if (ch->IsHack())
		{
			//±æµå¸Ê, ¼ºÁö¸Ê¿¡¼­´Â Ã¼Å© ÇÏÁö ¾Ê´Â´Ù.
			if ((!ch->GetWarMap() || ch->GetWarMap()->GetType() == GUILD_WAR_TYPE_FLAG) ||
			   	false == CThreeWayWar::instance().IsSungZiMapIndex(ch->GetMapIndex()))
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÁ÷ Àç½ÃÀÛ ÇÒ ¼ö ¾ø½À´Ï´Ù. (%dÃÊ ³²À½)"), iTimeToDead - (180 - g_nPortalLimitTime));
				return;
			}
		}

		if (iTimeToDead > 173)
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÁ÷ ¸¶À»¿¡¼­ Àç½ÃÀÛ ÇÒ ¼ö ¾ø½À´Ï´Ù. (%d ÃÊ ³²À½)"), iTimeToDead - 173);
			return;
		}
	}
	//END_PREVENT_HACK

	ch->ChatPacket(CHAT_TYPE_COMMAND, "CloseRestartWindow");

	ch->GetDesc()->SetPhase(PHASE_GAME);
	ch->SetPosition(POS_STANDING);
	ch->StartRecoveryEvent();

	if (ch->IsPC() && CSurvivalEvent::IsSurvivalInstanceMap(ch->GetMapIndex()))
	{
		subcmd = SCMD_RESTART_HERE;

		int lives = ch->GetQuestFlag("survival.lives");
		if (lives <= 0)
			lives = 2;

		lives -= 1;
		if (lives < 0)
			lives = 0;

		ch->SetQuestFlag("survival.lives", lives);
		ch->ChatPacket(CHAT_TYPE_NOTICE, "[%s] Respawn utilisé. Il te reste %d vie.", "CRATERE DES FLAMMES", lives);
	}
	//FORKED_LOAD
	//DESC: »ï°Å¸® ÀüÅõ½Ã ºÎÈ°À» ÇÒ°æ¿ì ¸ÊÀÇ ÀÔ±¸°¡ ¾Æ´Ñ »ï°Å¸® ÀüÅõÀÇ ½ÃÀÛÁöÁ¡À¸·Î ÀÌµ¿ÇÏ°Ô µÈ´Ù.
	if (1 == quest::CQuestManager::instance().GetEventFlag("threeway_war"))
	{
		if (subcmd == SCMD_RESTART_TOWN || subcmd == SCMD_RESTART_HERE)
		{
			if (true == CThreeWayWar::instance().IsThreeWayWarMapIndex(ch->GetMapIndex()) &&
					false == CThreeWayWar::instance().IsSungZiMapIndex(ch->GetMapIndex()))
			{
				ch->WarpSet(EMPIRE_START_X(ch->GetEmpire()), EMPIRE_START_Y(ch->GetEmpire()));

				ch->ReviveInvisible(5);	

				ch->PointChange(POINT_HP, ch->GetMaxHP() - ch->GetHP());
				ch->PointChange(POINT_SP, ch->GetMaxSP() - ch->GetSP());

				return;
			}

			//¼ºÁö 
			if (true == CThreeWayWar::instance().IsSungZiMapIndex(ch->GetMapIndex()))
			{
				if (CThreeWayWar::instance().GetReviveTokenForPlayer(ch->GetPlayerID()) <= 0)
				{
					ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ºÁö¿¡¼­ ºÎÈ° ±âÈ¸¸¦ ¸ðµÎ ÀÒ¾ú½À´Ï´Ù! ¸¶À»·Î ÀÌµ¿ÇÕ´Ï´Ù!"));
					ch->WarpSet(EMPIRE_START_X(ch->GetEmpire()), EMPIRE_START_Y(ch->GetEmpire()));
				}
				else
				{
					ch->Show(ch->GetMapIndex(), GetSungziStartX(ch->GetEmpire()), GetSungziStartY(ch->GetEmpire()));
				}

				ch->PointChange(POINT_HP, ch->GetMaxHP() - ch->GetHP());
				ch->PointChange(POINT_SP, ch->GetMaxSP() - ch->GetSP());
				ch->ReviveInvisible(5);

				return;
			}
		}
	}
	//END_FORKED_LOAD

	if (ch->GetDungeon())
		ch->GetDungeon()->UseRevive(ch);

	if (ch->GetWarMap() && !ch->IsObserverMode())
	{
		CWarMap * pMap = ch->GetWarMap();
		DWORD dwGuildOpponent = pMap ? pMap->GetGuildOpponent(ch) : 0;

		if (dwGuildOpponent)
		{
			switch (subcmd)
			{
				case SCMD_RESTART_TOWN:
					sys_log(0, "do_restart: restart town");
					PIXEL_POSITION pos;

					if (CWarMapManager::instance().GetStartPosition(ch->GetMapIndex(), ch->GetGuild()->GetID() < dwGuildOpponent ? 0 : 1, pos))
						ch->Show(ch->GetMapIndex(), pos.x, pos.y);
					else
						ch->ExitToSavedLocation();

					ch->PointChange(POINT_HP, ch->GetMaxHP() - ch->GetHP());
					ch->PointChange(POINT_SP, ch->GetMaxSP() - ch->GetSP());
					ch->ReviveInvisible(5);			

					break;

				case SCMD_RESTART_HERE:
					sys_log(0, "do_restart: restart here");
					ch->RestartAtSamePos();
					//ch->Show(ch->GetMapIndex(), ch->GetX(), ch->GetY());
					ch->PointChange(POINT_HP, ch->GetMaxHP() - ch->GetHP());
					ch->PointChange(POINT_SP, ch->GetMaxSP() - ch->GetSP());
					ch->ReviveInvisible(5);			

					break;
			}

			return;
		}
	}

	switch (subcmd)
	{
		case SCMD_RESTART_TOWN:
			sys_log(0, "do_restart: restart town");
			PIXEL_POSITION pos;

			if (SECTREE_MANAGER::instance().GetRecallPositionByEmpire(ch->GetMapIndex(), ch->GetEmpire(), pos))
				ch->WarpSet(pos.x, pos.y);
			else
				ch->WarpSet(EMPIRE_START_X(ch->GetEmpire()), EMPIRE_START_Y(ch->GetEmpire()));

			ch->PointChange(POINT_HP, 50 - ch->GetHP());
			ch->DeathPenalty(1);
			break;

		case SCMD_RESTART_HERE:
			sys_log(0, "do_restart: restart here");
			ch->RestartAtSamePos();
			
			if (ch->GetMapIndex() == 192)
			{
				ch->PointChange(POINT_HP, ch->GetMaxHP() - ch->GetHP());
				ch->PointChange(POINT_SP, ch->GetMaxSP() - ch->GetSP());
				ch->DeathPenalty(1);
			}
			else
			{
				//ch->Show(ch->GetMapIndex(), ch->GetX(), ch->GetY());
				ch->PointChange(POINT_HP, 50 - ch->GetHP());
				ch->DeathPenalty(0);
			}
			
			ch->ReviveInvisible(5);

			break;
	}
}

#define MAX_STAT 90

ACMD(do_stat_reset)
{
	ch->PointChange(POINT_STAT_RESET_COUNT, 12 - ch->GetPoint(POINT_STAT_RESET_COUNT));
}

ACMD(do_stat_minus)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
		return;

	if (ch->IsPolymorphed())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("µÐ°© Áß¿¡´Â ´É·ÂÀ» ¿Ã¸± ¼ö ¾ø½À´Ï´Ù."));
		return;
	}

	if (ch->GetPoint(POINT_STAT_RESET_COUNT) <= 0)
		return;

	BYTE pointType = POINT_NONE;

	if (!strcmp(arg1, "st"))
	{
		if (ch->GetRealPoint(POINT_ST) <= JobInitialPoints[ch->GetJob()].st)
			return;
		pointType = POINT_ST;
	}
	else if (!strcmp(arg1, "dx"))
	{
		if (ch->GetRealPoint(POINT_DX) <= JobInitialPoints[ch->GetJob()].dx)
			return;
		pointType = POINT_DX;
	}
	else if (!strcmp(arg1, "ht"))
	{
		if (ch->GetRealPoint(POINT_HT) <= JobInitialPoints[ch->GetJob()].ht)
			return;
		pointType = POINT_HT;
	}
	else if (!strcmp(arg1, "iq"))
	{
		if (ch->GetRealPoint(POINT_IQ) <= JobInitialPoints[ch->GetJob()].iq)
			return;
		pointType = POINT_IQ;
	}
	else
		return;

	ch->SetRealPoint(pointType, ch->GetRealPoint(pointType) - 1);
	ch->PointChange(pointType, -1);

	if (pointType == POINT_IQ)
	{
		ch->PointChange(POINT_MAX_SP, 0);
	}
	else if (pointType == POINT_HT)
	{
		ch->PointChange(POINT_MAX_HP, 0);
	}
	
	ch->PointChange(POINT_STAT, +1);
	ch->PointChange(POINT_STAT_RESET_COUNT, -1);
}

ACMD(do_stat)
{
	char arg1[256], arg2[256];
	two_arguments(argument, arg1, sizeof(arg1), arg2, sizeof(arg2));

	if (!*arg1)
		return;

	if (ch->IsPolymorphed())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("µÐ°© Áß¿¡´Â ´É·ÂÀ» ¿Ã¸± ¼ö ¾ø½À´Ï´Ù."));
		return;
	}
	
	DWORD dwAddCount = 1;
	
	if (*arg2)
	{
		str_to_number(dwAddCount, arg2);
	}
	
	DWORD dwAvailablePoints = ch->GetPoint(POINT_STAT);

	if (dwAvailablePoints <= 0)
		return;
	
	dwAddCount = MIN(dwAvailablePoints, dwAddCount);

	BYTE idx = 0;
	
	if (!strcmp(arg1, "st"))
		idx = POINT_ST;
	else if (!strcmp(arg1, "dx"))
		idx = POINT_DX;
	else if (!strcmp(arg1, "ht"))
		idx = POINT_HT;
	else if (!strcmp(arg1, "iq"))
		idx = POINT_IQ;
	else
		return;
	
	DWORD dwCurrentValue = ch->GetRealPoint(idx);

	if (dwCurrentValue >= MAX_STAT)
		return;
	
	dwAddCount = MIN(dwAddCount, MAX_STAT - dwCurrentValue);

	ch->SetRealPoint(idx, ch->GetRealPoint(idx) + dwAddCount);
	ch->PointChange(idx, dwAddCount);

	if (idx == POINT_IQ)
	{
		ch->PointChange(POINT_MAX_SP, 0);
	}
	else if (idx == POINT_HT)
	{
		ch->PointChange(POINT_MAX_HP, 0);
	}

	ch->PointChange(POINT_STAT, -dwAddCount);
}

ACMD(do_pvp)
{
	if (ch->GetArena() != NULL || CArenaManager::instance().IsArenaMap(ch->GetMapIndex()) == true)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·ÃÀå¿¡¼­ »ç¿ëÇÏ½Ç ¼ö ¾ø½À´Ï´Ù."));
		return;
	}

	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	DWORD vid = 0;
	str_to_number(vid, arg1);
	LPCHARACTER pkVictim = CHARACTER_MANAGER::instance().Find(vid);

	if (!pkVictim)
		return;

	if (pkVictim->IsNPC())
		return;

	if (pkVictim->GetArena() != NULL)
	{
		pkVictim->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»ó´ë¹æÀÌ ´ë·ÃÁßÀÔ´Ï´Ù."));
		return;
	}

	CPVPManager::instance().Insert(ch, pkVictim);
}

ACMD(do_guildskillup)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
		return;

	if (!ch->GetGuild())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> ±æµå¿¡ ¼ÓÇØÀÖÁö ¾Ê½À´Ï´Ù."));
		return;
	}

	CGuild* g = ch->GetGuild();
	TGuildMember* gm = g->GetMember(ch->GetPlayerID());
	if (gm->grade == GUILD_LEADER_GRADE)
	{
		DWORD vnum = 0;
		str_to_number(vnum, arg1);
		g->SkillLevelUp(vnum);
	}
	else
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> ±æµå ½ºÅ³ ·¹º§À» º¯°æÇÒ ±ÇÇÑÀÌ ¾ø½À´Ï´Ù."));
	}
}


ACMD(do_skillup)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
		return;

	DWORD vnum = 0;
	str_to_number(vnum, arg1);

	if (true == ch->CanUseSkill(vnum))
	{
		ch->SkillLevelUp(vnum);
	}
	else
	{
		switch(vnum)
		{
			case SKILL_HORSE_WILDATTACK:
			case SKILL_HORSE_CHARGE:
			case SKILL_HORSE_ESCAPE:
			case SKILL_HORSE_WILDATTACK_RANGE:
			case SKILL_ADD_HP:
			case SKILL_RESIST_PENETRATE:
				ch->SkillLevelUp(vnum);
				break;
		}
	}
}

//
// @version	05/06/20 Bang2ni - Ä¿¸Çµå Ã³¸® Delegate to CHARACTER class
//
ACMD(do_safebox_close)
{
	ch->CloseSafebox();
}

ACMD(do_safebox_open)
{
	if (ch->IsOpenSafebox()) 
	{
		return; 
	}
		
	ch->SetSafeboxOpenPosition();
	ch->ChatPacket(CHAT_TYPE_COMMAND, "ShowMeSafeboxPassword");
}
//
// @version	05/06/20 Bang2ni - Ä¿¸Çµå Ã³¸® Delegate to CHARACTER class
//
ACMD(do_safebox_password)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));
	ch->ReqSafeboxLoad(arg1);
}

ACMD(do_safebox_change_password)
{
	char arg1[256];
	char arg2[256];

	two_arguments(argument, arg1, sizeof(arg1), arg2, sizeof(arg2));

	if (!*arg1 || strlen(arg1)>6)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<Ã¢°í> Àß¸øµÈ ¾ÏÈ£¸¦ ÀÔ·ÂÇÏ¼Ì½À´Ï´Ù."));
		return;
	}

	if (!*arg2 || strlen(arg2)>6)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<Ã¢°í> Àß¸øµÈ ¾ÏÈ£¸¦ ÀÔ·ÂÇÏ¼Ì½À´Ï´Ù."));
		return;
	}

	if (LC_IsBrazil() == true)
	{
		for (int i = 0; i < 6; ++i)
		{
			if (arg2[i] == '\0')
				break;

			if (isalpha(arg2[i]) == false)
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<Ã¢°í> ºñ¹Ð¹øÈ£´Â ¿µ¹®ÀÚ¸¸ °¡´ÉÇÕ´Ï´Ù."));
				return;
			}
		}
	}

	TSafeboxChangePasswordPacket p;

	p.dwID = ch->GetDesc()->GetAccountTable().id;
	strlcpy(p.szOldPassword, arg1, sizeof(p.szOldPassword));
	strlcpy(p.szNewPassword, arg2, sizeof(p.szNewPassword));

	db_clientdesc->DBPacket(HEADER_GD_SAFEBOX_CHANGE_PASSWORD, ch->GetDesc()->GetHandle(), &p, sizeof(p));
}



ACMD(do_mall_password)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1 || strlen(arg1) > 6)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<Ã¢°í> Àß¸øµÈ ¾ÏÈ£¸¦ ÀÔ·ÂÇÏ¼Ì½À´Ï´Ù."));
		return;
	}

	int iPulse = thecore_pulse();

	if (ch->GetMall())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<Ã¢°í> Ã¢°í°¡ ÀÌ¹Ì ¿­·ÁÀÖ½À´Ï´Ù."));
		return;
	}

	if (iPulse - ch->GetMallLoadTime() < passes_per_sec * 10) // 10ÃÊ¿¡ ÇÑ¹ø¸¸ ¿äÃ» °¡´É
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<Ã¢°í> Ã¢°í¸¦ ´ÝÀºÁö 10ÃÊ ¾È¿¡´Â ¿­ ¼ö ¾ø½À´Ï´Ù."));
		return;
	}

	ch->SetMallLoadTime(iPulse);

	TSafeboxLoadPacket p;
	p.dwID = ch->GetDesc()->GetAccountTable().id;
	strlcpy(p.szLogin, ch->GetDesc()->GetAccountTable().login, sizeof(p.szLogin));
	strlcpy(p.szPassword, arg1, sizeof(p.szPassword));

	db_clientdesc->DBPacket(HEADER_GD_MALL_LOAD, ch->GetDesc()->GetHandle(), &p, sizeof(p));
}

ACMD(do_mall_close)
{
	if (ch->GetMall())
	{
		ch->SetMallLoadTime(thecore_pulse());
		ch->CloseMall();
		ch->Save();
	}
}

ACMD(do_ungroup)
{
	if (!ch->GetParty())
		return;

	if (!CPartyManager::instance().IsEnablePCParty())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<ÆÄÆ¼> ¼­¹ö ¹®Á¦·Î ÆÄÆ¼ °ü·Ã Ã³¸®¸¦ ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return;
	}

	if (ch->GetDungeon())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<ÆÄÆ¼> ´øÀü ¾È¿¡¼­´Â ÆÄÆ¼¿¡¼­ ³ª°¥ ¼ö ¾ø½À´Ï´Ù."));
		return;
	}

	LPPARTY pParty = ch->GetParty();

	if (pParty->GetMemberCount() == 2)
	{
		// party disband
		CPartyManager::instance().DeleteParty(pParty);
	}
	else
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<ÆÄÆ¼> ÆÄÆ¼¿¡¼­ ³ª°¡¼Ì½À´Ï´Ù."));
		//pParty->SendPartyRemoveOneToAll(ch);
		pParty->Quit(ch->GetPlayerID());
		//pParty->SendPartyRemoveAllToOne(ch);
	}
}

ACMD(do_close_shop)
{
	if (ch->GetMyShop())
	{
		ch->CloseMyShop();
		return;
	}
}

ACMD(do_set_walk_mode)
{
	ch->SetNowWalking(true);
	ch->SetWalking(true);
}

ACMD(do_set_run_mode)
{
	ch->SetNowWalking(false);
	ch->SetWalking(false);
}

ACMD(do_channel_switch)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));
	if (!*arg1)
		return;

	int new_ch;
	str_to_number(new_ch, arg1);
	
	if( new_ch <1 || new_ch > 4) // REPLACE 2 WITH YOUR MAX_CHANNEL 
		return;
		
	if (!ch->IsPC())
		return;
	
	if (ch->IsHack())
		return;
	
	if (!ch->CanWarp())
		return;
	
	if (g_bChannel == new_ch)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Vous êtes déjà connecté à ce channel.");
		return;
	}

	if (g_bChannel == 99)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas changer de channel.");
		return;
	}


	if (ch->GetDungeon() || ch->GetMapIndex() >= 10000)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas changer de channel.");
		return;
	}


	if (ch->GetLastAttackedTime() + 10 > get_global_time())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Vous devez attendre 10 secondes pour vous téléporter après avoir été attaqué.");
		return;
	}
	
	ch->ChannelSwitch(new_ch);
}

ACMD(do_war)
{
	//³» ±æµå Á¤º¸¸¦ ¾ò¾î¿À°í
	CGuild * g = ch->GetGuild();

	if (!g)
		return;

	//ÀüÀïÁßÀÎÁö Ã¼Å©ÇÑ¹ø!
	if (g->UnderAnyWar())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> ÀÌ¹Ì ´Ù¸¥ ÀüÀï¿¡ ÂüÀü Áß ÀÔ´Ï´Ù."));
		return;
	}

	//ÆÄ¶ó¸ÞÅÍ¸¦ µÎ¹è·Î ³ª´©°í
	char arg1[256], arg2[256];
	int type = GUILD_WAR_TYPE_FIELD;
	two_arguments(argument, arg1, sizeof(arg1), arg2, sizeof(arg2));

	if (!*arg1)
		return;

	if (*arg2)
	{
		str_to_number(type, arg2);

		if (type >= GUILD_WAR_TYPE_MAX_NUM || type <= 0)
			type = GUILD_WAR_TYPE_FIELD;
	}

	//±æµåÀÇ ¸¶½ºÅÍ ¾ÆÀÌµð¸¦ ¾ò¾î¿ÂµÚ
	DWORD gm_pid = g->GetMasterPID();

	//¸¶½ºÅÍÀÎÁö Ã¼Å©(±æÀüÀº ±æµåÀå¸¸ÀÌ °¡´É)
	if (gm_pid != ch->GetPlayerID())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> ±æµåÀü¿¡ ´ëÇÑ ±ÇÇÑÀÌ ¾ø½À´Ï´Ù."));
		return;
	}

	//»ó´ë ±æµå¸¦ ¾ò¾î¿À°í
	CGuild * opp_g = CGuildManager::instance().FindGuildByName(arg1);

	if (!opp_g)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> ±×·± ±æµå°¡ ¾ø½À´Ï´Ù."));
		return;
	}

	//»ó´ë±æµå¿ÍÀÇ »óÅÂ Ã¼Å©
	switch (g->GetGuildWarState(opp_g->GetID()))
	{
		case GUILD_WAR_NONE:
			{
				if (opp_g->UnderAnyWar())
				{
					ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> »ó´ë¹æ ±æµå°¡ ÀÌ¹Ì ÀüÀï Áß ÀÔ´Ï´Ù."));
					return;
				}

				int iWarPrice = KOR_aGuildWarInfo[type].iWarPrice;

				if (g->GetGuildMoney() < iWarPrice)
				{
					ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> Àüºñ°¡ ºÎÁ·ÇÏ¿© ±æµåÀüÀ» ÇÒ ¼ö ¾ø½À´Ï´Ù."));
					return;
				}

				if (opp_g->GetGuildMoney() < iWarPrice)
				{
					ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> »ó´ë¹æ ±æµåÀÇ Àüºñ°¡ ºÎÁ·ÇÏ¿© ±æµåÀüÀ» ÇÒ ¼ö ¾ø½À´Ï´Ù."));
					return;
				}
			}
			break;

		case GUILD_WAR_SEND_DECLARE:
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ¹Ì ¼±ÀüÆ÷°í ÁßÀÎ ±æµåÀÔ´Ï´Ù."));
				return;
			}
			break;

		case GUILD_WAR_RECV_DECLARE:
			{
				if (opp_g->UnderAnyWar())
				{
					ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> »ó´ë¹æ ±æµå°¡ ÀÌ¹Ì ÀüÀï Áß ÀÔ´Ï´Ù."));
					g->RequestRefuseWar(opp_g->GetID());
					return;
				}
			}
			break;

		case GUILD_WAR_RESERVE:
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> ÀÌ¹Ì ÀüÀïÀÌ ¿¹¾àµÈ ±æµå ÀÔ´Ï´Ù."));
				return;
			}
			break;

		case GUILD_WAR_END:
			return;

		default:
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> ÀÌ¹Ì ÀüÀï ÁßÀÎ ±æµåÀÔ´Ï´Ù."));
			g->RequestRefuseWar(opp_g->GetID());
			return;
	}

	if (!g->CanStartWar(type))
	{
		// ±æµåÀüÀ» ÇÒ ¼ö ÀÖ´Â Á¶°ÇÀ» ¸¸Á·ÇÏÁö¾Ê´Â´Ù.
		if (g->GetLadderPoint() == 0)
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> ·¹´õ Á¡¼ö°¡ ¸ðÀÚ¶ó¼­ ±æµåÀüÀ» ÇÒ ¼ö ¾ø½À´Ï´Ù."));
			sys_log(0, "GuildWar.StartError.NEED_LADDER_POINT");
		}
		else if (g->GetMemberCount() < GUILD_WAR_MIN_MEMBER_COUNT)
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> ±æµåÀüÀ» ÇÏ±â À§ÇØ¼± ÃÖ¼ÒÇÑ %d¸íÀÌ ÀÖ¾î¾ß ÇÕ´Ï´Ù."), GUILD_WAR_MIN_MEMBER_COUNT);
			sys_log(0, "GuildWar.StartError.NEED_MINIMUM_MEMBER[%d]", GUILD_WAR_MIN_MEMBER_COUNT);
		}
		else
		{
			sys_log(0, "GuildWar.StartError.UNKNOWN_ERROR");
		}
		return;
	}

	// ÇÊµåÀü Ã¼Å©¸¸ ÇÏ°í ¼¼¼¼ÇÑ Ã¼Å©´Â »ó´ë¹æÀÌ ½Â³«ÇÒ¶§ ÇÑ´Ù.
	if (!opp_g->CanStartWar(GUILD_WAR_TYPE_FIELD))
	{
		if (opp_g->GetLadderPoint() == 0)
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> »ó´ë¹æ ±æµåÀÇ ·¹´õ Á¡¼ö°¡ ¸ðÀÚ¶ó¼­ ±æµåÀüÀ» ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		else if (opp_g->GetMemberCount() < GUILD_WAR_MIN_MEMBER_COUNT)
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> »ó´ë¹æ ±æµåÀÇ ±æµå¿ø ¼ö°¡ ºÎÁ·ÇÏ¿© ±æµåÀüÀ» ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return;
	}

	do
	{
		if (g->GetMasterCharacter() != NULL)
			break;

		CCI *pCCI = P2P_MANAGER::instance().FindByPID(g->GetMasterPID());

		if (pCCI != NULL)
			break;

		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> »ó´ë¹æ ±æµåÀÇ ±æµåÀåÀÌ Á¢¼ÓÁßÀÌ ¾Æ´Õ´Ï´Ù."));
		g->RequestRefuseWar(opp_g->GetID());
		return;

	} while (false);

	do
	{
		if (opp_g->GetMasterCharacter() != NULL)
			break;
		
		CCI *pCCI = P2P_MANAGER::instance().FindByPID(opp_g->GetMasterPID());
		
		if (pCCI != NULL)
			break;

		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> »ó´ë¹æ ±æµåÀÇ ±æµåÀåÀÌ Á¢¼ÓÁßÀÌ ¾Æ´Õ´Ï´Ù."));
		g->RequestRefuseWar(opp_g->GetID());
		return;

	} while (false);

	g->RequestDeclareWar(opp_g->GetID(), type);
}

ACMD(do_nowar)
{
	CGuild* g = ch->GetGuild();
	if (!g)
		return;

	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
		return;

	DWORD gm_pid = g->GetMasterPID();

	if (gm_pid != ch->GetPlayerID())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> ±æµåÀü¿¡ ´ëÇÑ ±ÇÇÑÀÌ ¾ø½À´Ï´Ù."));
		return;
	}

	CGuild* opp_g = CGuildManager::instance().FindGuildByName(arg1);

	if (!opp_g)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("<±æµå> ±×·± ±æµå°¡ ¾ø½À´Ï´Ù."));
		return;
	}

	g->RequestRefuseWar(opp_g->GetID());
}

ACMD(do_detaillog)
{
	ch->DetailLog();
}

ACMD(do_monsterlog)
{
	ch->ToggleMonsterLog();
}

ACMD(do_pkmode)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
		return;

	BYTE mode = 0;
	str_to_number(mode, arg1);

	if (mode == PK_MODE_PROTECT)
		return;

	if (ch->GetLevel() < PK_PROTECT_LEVEL && mode != 0)
		return;

	ch->SetPKMode(mode);
}

ACMD(do_messenger_auth)
{
	if (ch->GetArena())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·ÃÀå¿¡¼­ »ç¿ëÇÏ½Ç ¼ö ¾ø½À´Ï´Ù."));
		return;
	}

	char arg1[256], arg2[256];
	two_arguments(argument, arg1, sizeof(arg1), arg2, sizeof(arg2));

	if (!*arg1 || !*arg2)
		return;

	char answer = LOWER(*arg1);
	// @fixme130 AuthToAdd void -> bool
	bool bIsDenied = answer != 'y';
	bool bIsAdded = MessengerManager::instance().AuthToAdd(ch->GetName(), arg2, bIsDenied); // DENY
	if (bIsAdded && bIsDenied)
	{
		LPCHARACTER tch = CHARACTER_MANAGER::instance().FindPC(arg2);

		if (tch)
			tch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%s ´ÔÀ¸·Î ºÎÅÍ Ä£±¸ µî·ÏÀ» °ÅºÎ ´çÇß½À´Ï´Ù."), ch->GetName());
	}

}

ACMD(do_setblockmode)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (*arg1)
	{
		BYTE flag = 0;
		str_to_number(flag, arg1);
		ch->SetBlockMode(flag);
	}
}

ACMD(do_hide)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (*arg1)
	{
		BYTE flag = 0;
		str_to_number(flag, arg1);
		ch->SetHide(flag);
	}
}

ACMD(do_unmount)
{
	if (true == ch->UnEquipSpecialRideUniqueItem())
	{
		ch->RemoveAffect(AFFECT_MOUNT);
		ch->RemoveAffect(AFFECT_MOUNT_BONUS);

		if (ch->IsHorseRiding())
		{
			ch->StopRiding(); 
		}
	}
	else
	{
		ch->ChatPacket( CHAT_TYPE_INFO, LC_TEXT("ÀÎº¥Åä¸®°¡ ²Ë Â÷¼­ ³»¸± ¼ö ¾ø½À´Ï´Ù."));
	}
}

ACMD(do_observer_exit)
{
	if (ch->IsObserverMode())
	{
		if (ch->GetWarMap())
			ch->SetWarMap(NULL);

		if (ch->GetArena() != NULL || ch->GetArenaObserverMode() == true)
		{
			ch->SetArenaObserverMode(false);

			if (ch->GetArena() != NULL)
				ch->GetArena()->RemoveObserver(ch->GetPlayerID());

			ch->SetArena(NULL);
			ch->WarpSet(ARENA_RETURN_POINT_X(ch->GetEmpire()), ARENA_RETURN_POINT_Y(ch->GetEmpire()));
		}
		else
		{
			ch->ExitToSavedLocation();
		}
		ch->SetObserverMode(false);
	}
}

ACMD(do_view_equip)
{
	if (ch->GetGMLevel() <= GM_PLAYER)
		return;

	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (*arg1)
	{
		DWORD vid = 0;
		str_to_number(vid, arg1);
		LPCHARACTER tch = CHARACTER_MANAGER::instance().Find(vid);

		if (!tch)
			return;

		if (!tch->IsPC())
			return;
		/*
		   int iSPCost = ch->GetMaxSP() / 3;

		   if (ch->GetSP() < iSPCost)
		   {
		   ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Á¤½Å·ÂÀÌ ºÎÁ·ÇÏ¿© ´Ù¸¥ »ç¶÷ÀÇ Àåºñ¸¦ º¼ ¼ö ¾ø½À´Ï´Ù."));
		   return;
		   }
		   ch->PointChange(POINT_SP, -iSPCost);
		 */
		tch->SendEquipment(ch);
	}
}

ACMD(do_party_request)
{
	if (ch->GetArena())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·ÃÀå¿¡¼­ »ç¿ëÇÏ½Ç ¼ö ¾ø½À´Ï´Ù."));
		return;
	}

	if (ch->GetParty())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ¹Ì ÆÄÆ¼¿¡ ¼ÓÇØ ÀÖÀ¸¹Ç·Î °¡ÀÔ½ÅÃ»À» ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return;
	}

	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
		return;

	DWORD vid = 0;
	str_to_number(vid, arg1);
	LPCHARACTER tch = CHARACTER_MANAGER::instance().Find(vid);

	if (tch)
		if (!ch->RequestToParty(tch))
			ch->ChatPacket(CHAT_TYPE_COMMAND, "PartyRequestDenied");
}

ACMD(do_party_request_accept)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
		return;

	DWORD vid = 0;
	str_to_number(vid, arg1);
	LPCHARACTER tch = CHARACTER_MANAGER::instance().Find(vid);

	if (tch)
		ch->AcceptToParty(tch);
}

ACMD(do_party_request_deny)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
		return;

	DWORD vid = 0;
	str_to_number(vid, arg1);
	LPCHARACTER tch = CHARACTER_MANAGER::instance().Find(vid);

	if (tch)
		ch->DenyToParty(tch);
}

ACMD(do_monarch_warpto)
{
	if (true == LC_IsYMIR() || true == LC_IsKorea())
		return;

	if (!CMonarch::instance().IsMonarch(ch->GetPlayerID(), ch->GetEmpire()))
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("±ºÁÖ¸¸ÀÌ »ç¿ë °¡´ÉÇÑ ±â´ÉÀÔ´Ï´Ù"));
		return;
	}
	
	//±ºÁÖ ÄðÅ¸ÀÓ °Ë»ç
	if (!ch->IsMCOK(CHARACTER::MI_WARP))
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%d ÃÊ°£ ÄðÅ¸ÀÓÀÌ Àû¿ëÁßÀÔ´Ï´Ù."), ch->GetMCLTime(CHARACTER::MI_WARP));
		return;
	}

	//±ºÁÖ ¸÷ ¼ÒÈ¯ ºñ¿ë 
	const int WarpPrice = 10000;
	
	//±ºÁÖ ±¹°í °Ë»ç 
	if (!CMonarch::instance().IsMoneyOk(WarpPrice, ch->GetEmpire()))
	{
		int NationMoney = CMonarch::instance().GetMoney(ch->GetEmpire());
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("±¹°í¿¡ µ·ÀÌ ºÎÁ·ÇÕ´Ï´Ù. ÇöÀç : %u ÇÊ¿ä±Ý¾× : %u"), NationMoney, WarpPrice);
		return;	
	}

	int x = 0, y = 0;
	char arg1[256];

	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»ç¿ë¹ý: warpto <character name>"));
		return;
	}

	LPCHARACTER tch = CHARACTER_MANAGER::instance().FindPC(arg1);

	if (!tch)
	{
		CCI * pkCCI = P2P_MANAGER::instance().Find(arg1);

		if (pkCCI)
		{
			if (pkCCI->bEmpire != ch->GetEmpire())
			{
				ch->ChatPacket (CHAT_TYPE_INFO, LC_TEXT("Å¸Á¦±¹ À¯Àú¿¡°Ô´Â ÀÌµ¿ÇÒ¼ö ¾ø½À´Ï´Ù"));
				return;
			}

			if (pkCCI->bChannel != g_bChannel)
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÇØ´ç À¯Àú´Â %d Ã¤³Î¿¡ ÀÖ½À´Ï´Ù. (ÇöÀç Ã¤³Î %d)"), pkCCI->bChannel, g_bChannel);
				return;
			}
			if (!IsMonarchWarpZone(pkCCI->lMapIndex))
			{
				ch->ChatPacket (CHAT_TYPE_INFO, LC_TEXT("ÇØ´ç Áö¿ªÀ¸·Î ÀÌµ¿ÇÒ ¼ö ¾ø½À´Ï´Ù."));
				return;
			}

			PIXEL_POSITION pos;
	
			if (!SECTREE_MANAGER::instance().GetCenterPositionOfMap(pkCCI->lMapIndex, pos))
				ch->ChatPacket(CHAT_TYPE_INFO, "Cannot find map (index %d)", pkCCI->lMapIndex);
			else
			{
				//ch->ChatPacket(CHAT_TYPE_INFO, "You warp to (%d, %d)", pos.x, pos.y);
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%s ¿¡°Ô·Î ÀÌµ¿ÇÕ´Ï´Ù"), arg1);
				ch->WarpSet(pos.x, pos.y);
				
				//±ºÁÖ µ· »è°¨	
				CMonarch::instance().SendtoDBDecMoney(WarpPrice, ch->GetEmpire(), ch);

				//ÄðÅ¸ÀÓ ÃÊ±âÈ­ 
				ch->SetMC(CHARACTER::MI_WARP);
			}
		}
		else if (NULL == CHARACTER_MANAGER::instance().FindPC(arg1))
		{
			ch->ChatPacket(CHAT_TYPE_INFO, "There is no one by that name");
		}

		return;
	}
	else
	{
		if (tch->GetEmpire() != ch->GetEmpire())
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Å¸Á¦±¹ À¯Àú¿¡°Ô´Â ÀÌµ¿ÇÒ¼ö ¾ø½À´Ï´Ù"));
			return;
		}
		if (!IsMonarchWarpZone(tch->GetMapIndex()))
		{
			ch->ChatPacket (CHAT_TYPE_INFO, LC_TEXT("ÇØ´ç Áö¿ªÀ¸·Î ÀÌµ¿ÇÒ ¼ö ¾ø½À´Ï´Ù."));
			return;
		}
		x = tch->GetX();
		y = tch->GetY();
	}

	ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%s ¿¡°Ô·Î ÀÌµ¿ÇÕ´Ï´Ù"), arg1);
	ch->WarpSet(x, y);
	ch->Stop();

	//±ºÁÖ µ· »è°¨	
	CMonarch::instance().SendtoDBDecMoney(WarpPrice, ch->GetEmpire(), ch);

	//ÄðÅ¸ÀÓ ÃÊ±âÈ­ 
	ch->SetMC(CHARACTER::MI_WARP);
}

ACMD(do_monarch_transfer)
{
	if (true == LC_IsYMIR() || true == LC_IsKorea())
		return;

	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»ç¿ë¹ý: transfer <name>"));
		return;
	}
	
	if (!CMonarch::instance().IsMonarch(ch->GetPlayerID(), ch->GetEmpire()))
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("±ºÁÖ¸¸ÀÌ »ç¿ë °¡´ÉÇÑ ±â´ÉÀÔ´Ï´Ù"));
		return;
	}
	
	//±ºÁÖ ÄðÅ¸ÀÓ °Ë»ç
	if (!ch->IsMCOK(CHARACTER::MI_TRANSFER))
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%d ÃÊ°£ ÄðÅ¸ÀÓÀÌ Àû¿ëÁßÀÔ´Ï´Ù."), ch->GetMCLTime(CHARACTER::MI_TRANSFER));	
		return;
	}

	//±ºÁÖ ¿öÇÁ ºñ¿ë 
	const int WarpPrice = 10000;

	//±ºÁÖ ±¹°í °Ë»ç 
	if (!CMonarch::instance().IsMoneyOk(WarpPrice, ch->GetEmpire()))
	{
		int NationMoney = CMonarch::instance().GetMoney(ch->GetEmpire());
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("±¹°í¿¡ µ·ÀÌ ºÎÁ·ÇÕ´Ï´Ù. ÇöÀç : %u ÇÊ¿ä±Ý¾× : %u"), NationMoney, WarpPrice);
		return;	
	}


	LPCHARACTER tch = CHARACTER_MANAGER::instance().FindPC(arg1);

	if (!tch)
	{
		CCI * pkCCI = P2P_MANAGER::instance().Find(arg1);

		if (pkCCI)
		{
			if (pkCCI->bEmpire != ch->GetEmpire())
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´Ù¸¥ Á¦±¹ À¯Àú´Â ¼ÒÈ¯ÇÒ ¼ö ¾ø½À´Ï´Ù."));
				return;
			}
			if (pkCCI->bChannel != g_bChannel)
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%s ´ÔÀº %d Ã¤³Î¿¡ Á¢¼Ó Áß ÀÔ´Ï´Ù. (ÇöÀç Ã¤³Î: %d)"), arg1, pkCCI->bChannel, g_bChannel);
				return;
			}
			if (!IsMonarchWarpZone(pkCCI->lMapIndex))
			{
				ch->ChatPacket (CHAT_TYPE_INFO, LC_TEXT("ÇØ´ç Áö¿ªÀ¸·Î ÀÌµ¿ÇÒ ¼ö ¾ø½À´Ï´Ù."));
				return;
			}
			if (!IsMonarchWarpZone(ch->GetMapIndex()))
			{
				ch->ChatPacket (CHAT_TYPE_INFO, LC_TEXT("ÇØ´ç Áö¿ªÀ¸·Î ¼ÒÈ¯ÇÒ ¼ö ¾ø½À´Ï´Ù."));
				return;
			}

			TPacketGGTransfer pgg;

			pgg.bHeader = HEADER_GG_TRANSFER;
			strlcpy(pgg.szName, arg1, sizeof(pgg.szName));
			pgg.lX = ch->GetX();
			pgg.lY = ch->GetY();

			P2P_MANAGER::instance().Send(&pgg, sizeof(TPacketGGTransfer));
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%s ´ÔÀ» ¼ÒÈ¯ÇÏ¿´½À´Ï´Ù."), arg1);
			
			//±ºÁÖ µ· »è°¨	
			CMonarch::instance().SendtoDBDecMoney(WarpPrice, ch->GetEmpire(), ch);
			//ÄðÅ¸ÀÓ ÃÊ±âÈ­ 
			ch->SetMC(CHARACTER::MI_TRANSFER);
		}
		else
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÔ·ÂÇÏ½Å ÀÌ¸§À» °¡Áø »ç¿ëÀÚ°¡ ¾ø½À´Ï´Ù."));
		}

		return;
	}


	if (ch == tch)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÚ½ÅÀ» ¼ÒÈ¯ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return;
	}

	if (tch->GetEmpire() != ch->GetEmpire())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´Ù¸¥ Á¦±¹ À¯Àú´Â ¼ÒÈ¯ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return;
	}
	if (!IsMonarchWarpZone(tch->GetMapIndex()))
	{
		ch->ChatPacket (CHAT_TYPE_INFO, LC_TEXT("ÇØ´ç Áö¿ªÀ¸·Î ÀÌµ¿ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return;
	}
	if (!IsMonarchWarpZone(ch->GetMapIndex()))
	{
		ch->ChatPacket (CHAT_TYPE_INFO, LC_TEXT("ÇØ´ç Áö¿ªÀ¸·Î ¼ÒÈ¯ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return;
	}

	//tch->Show(ch->GetMapIndex(), ch->GetX(), ch->GetY(), ch->GetZ());
	tch->WarpSet(ch->GetX(), ch->GetY(), ch->GetMapIndex());
	
	//±ºÁÖ µ· »è°¨	
	CMonarch::instance().SendtoDBDecMoney(WarpPrice, ch->GetEmpire(), ch);
	//ÄðÅ¸ÀÓ ÃÊ±âÈ­ 
	ch->SetMC(CHARACTER::MI_TRANSFER);
}

ACMD(do_monarch_info)
{
	if (CMonarch::instance().IsMonarch(ch->GetPlayerID(), ch->GetEmpire()))	
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("³ªÀÇ ±ºÁÖ Á¤º¸"));
		TMonarchInfo * p = CMonarch::instance().GetMonarch();
		for (int n = 1; n < 4; ++n)
		{
			if (n == ch->GetEmpire())
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("[%s±ºÁÖ] : %s  º¸À¯±Ý¾× %lld "), EMPIRE_NAME(n), p->name[n], p->money[n]);
			else
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("[%s±ºÁÖ] : %s  "), EMPIRE_NAME(n), p->name[n]);
				
		}
	}
	else
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("±ºÁÖ Á¤º¸"));
		TMonarchInfo * p = CMonarch::instance().GetMonarch();
		for (int n = 1; n < 4; ++n)
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("[%s±ºÁÖ] : %s  "), EMPIRE_NAME(n), p->name[n]);
				
		}
	}
	
}	

ACMD(do_elect)
{
	db_clientdesc->DBPacketHeader(HEADER_GD_COME_TO_VOTE, ch->GetDesc()->GetHandle(), 0);
}

// LUA_ADD_GOTO_INFO
struct GotoInfo
{
	std::string 	st_name;

	BYTE 	empire;
	int 	mapIndex;
	DWORD 	x, y;

	GotoInfo()
	{
		st_name 	= "";
		empire 		= 0;
		mapIndex 	= 0;

		x = 0;
		y = 0;
	}

	GotoInfo(const GotoInfo& c_src)
	{
		__copy__(c_src);
	}

	void operator = (const GotoInfo& c_src)
	{
		__copy__(c_src);
	}

	void __copy__(const GotoInfo& c_src)
	{
		st_name 	= c_src.st_name;
		empire 		= c_src.empire;
		mapIndex 	= c_src.mapIndex;

		x = c_src.x;
		y = c_src.y;
	}
};

extern void BroadcastNotice(const char * c_pszBuf);

ACMD(do_monarch_tax)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Usage: monarch_tax <1-50>");
		return;
	}

	// ±ºÁÖ °Ë»ç	
	if (!ch->IsMonarch())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("±ºÁÖ¸¸ÀÌ »ç¿ëÇÒ¼ö ÀÖ´Â ±â´ÉÀÔ´Ï´Ù"));
		return;
	}

	// ¼¼±Ý¼³Á¤ 
	int tax = 0;
	str_to_number(tax,  arg1);

	if (tax < 1 || tax > 50)
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("1-50 »çÀÌÀÇ ¼öÄ¡¸¦ ¼±ÅÃÇØÁÖ¼¼¿ä"));

	quest::CQuestManager::instance().SetEventFlag("trade_tax", tax); 

	// ±ºÁÖ¿¡°Ô ¸Þ¼¼Áö ÇÏ³ª
	ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼¼±ÝÀÌ %d %·Î ¼³Á¤µÇ¾ú½À´Ï´Ù"));

	// °øÁö 
	char szMsg[1024];	

	snprintf(szMsg, sizeof(szMsg), "±ºÁÖÀÇ ¸íÀ¸·Î ¼¼±ÝÀÌ %d %% ·Î º¯°æµÇ¾ú½À´Ï´Ù", tax);
	BroadcastNotice(szMsg);

	snprintf(szMsg, sizeof(szMsg), "¾ÕÀ¸·Î´Â °Å·¡ ±Ý¾×ÀÇ %d %% °¡ ±¹°í·Î µé¾î°¡°ÔµË´Ï´Ù.", tax);
	BroadcastNotice(szMsg);

	// ÄðÅ¸ÀÓ ÃÊ±âÈ­ 
	ch->SetMC(CHARACTER::MI_TAX); 
}

static const DWORD cs_dwMonarchMobVnums[] =
{
	191, //	»ê°ß½Å
	192, //	Àú½Å
	193, //	¿õ½Å
	194, //	È£½Å
	391, //	¹ÌÁ¤
	392, //	ÀºÁ¤
	393, //	¼¼¶û
	394, //	ÁøÈñ
	491, //	¸ÍÈ¯
	492, //	º¸¿ì
	493, //	±¸ÆÐ
	494, //	ÃßÈç
	591, //	ºñ·ù´Ü´ëÀå
	691, //	¿õ±Í Á·Àå
	791, //	¹Ð±³±³ÁÖ
	1304, // ´©··¹ü±Í
	1901, // ±¸¹ÌÈ£
	2091, // ¿©¿Õ°Å¹Ì
	2191, // °Å´ë»ç¸·°ÅºÏ
	2206, // È­¿°¿Õi
	0,
};

ACMD(do_monarch_mob)
{
	char arg1[256];
	LPCHARACTER	tch;

	one_argument(argument, arg1, sizeof(arg1));

	if (!ch->IsMonarch())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("±ºÁÖ¸¸ÀÌ »ç¿ëÇÒ¼ö ÀÖ´Â ±â´ÉÀÔ´Ï´Ù"));
		return;
	}
	
	if (!*arg1)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Usage: mmob <mob name>");
		return;
	}

	BYTE pcEmpire = ch->GetEmpire();
	BYTE mapEmpire = SECTREE_MANAGER::instance().GetEmpireFromMapIndex(ch->GetMapIndex());

	if (LC_IsYMIR() == true || LC_IsKorea() == true)
	{
		if (mapEmpire != pcEmpire && mapEmpire != 0)
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÚ±¹ ¿µÅä¿¡¼­¸¸ »ç¿ëÇÒ ¼ö ÀÖ´Â ±â´ÉÀÔ´Ï´Ù"));
			return;
		}
	}

	// ±ºÁÖ ¸÷ ¼ÒÈ¯ ºñ¿ë 
	const int SummonPrice = 5000000;

	// ±ºÁÖ ÄðÅ¸ÀÓ °Ë»ç
	if (!ch->IsMCOK(CHARACTER::MI_SUMMON))
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%d ÃÊ°£ ÄðÅ¸ÀÓÀÌ Àû¿ëÁßÀÔ´Ï´Ù."), ch->GetMCLTime(CHARACTER::MI_SUMMON));	
		return;
	}
	
	// ±ºÁÖ ±¹°í °Ë»ç 
	if (!CMonarch::instance().IsMoneyOk(SummonPrice, ch->GetEmpire()))
	{
		int NationMoney = CMonarch::instance().GetMoney(ch->GetEmpire());
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("±¹°í¿¡ µ·ÀÌ ºÎÁ·ÇÕ´Ï´Ù. ÇöÀç : %u ÇÊ¿ä±Ý¾× : %u"), NationMoney, SummonPrice);
		return;	
	}

	const CMob * pkMob;
	DWORD vnum = 0;

	if (isdigit(*arg1))
	{
		str_to_number(vnum, arg1);

		if ((pkMob = CMobManager::instance().Get(vnum)) == NULL)
			vnum = 0;
	}
	else
	{
		pkMob = CMobManager::Instance().Get(arg1, true);

		if (pkMob)
			vnum = pkMob->m_table.dwVnum;
	}

	DWORD count;

	// ¼ÒÈ¯ °¡´É ¸÷ °Ë»ç
	for (count = 0; cs_dwMonarchMobVnums[count] != 0; ++count)
		if (cs_dwMonarchMobVnums[count] == vnum)
			break;

	if (0 == cs_dwMonarchMobVnums[count])
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÈ¯ÇÒ¼ö ¾ø´Â ¸ó½ºÅÍ ÀÔ´Ï´Ù. ¼ÒÈ¯°¡´ÉÇÑ ¸ó½ºÅÍ´Â È¨ÆäÀÌÁö¸¦ ÂüÁ¶ÇÏ¼¼¿ä"));
		return;
	}

	tch = CHARACTER_MANAGER::instance().SpawnMobRange(vnum, 
			ch->GetMapIndex(),
			ch->GetX() - number(200, 750), 
			ch->GetY() - number(200, 750), 
			ch->GetX() + number(200, 750), 
			ch->GetY() + number(200, 750), 
			true,
			pkMob->m_table.bType == CHAR_TYPE_STONE,
			true);

	if (tch)
	{
		// ±ºÁÖ µ· »è°¨	
		CMonarch::instance().SendtoDBDecMoney(SummonPrice, ch->GetEmpire(), ch);

		// ÄðÅ¸ÀÓ ÃÊ±âÈ­ 
		ch->SetMC(CHARACTER::MI_SUMMON); 
	}
}

static const char* FN_point_string(int apply_number)
{
	switch (apply_number)
	{
		case POINT_MAX_HP:	return LC_TEXT("ÃÖ´ë »ý¸í·Â +%d");
		case POINT_MAX_SP:	return LC_TEXT("ÃÖ´ë Á¤½Å·Â +%d");
		case POINT_HT:		return LC_TEXT("Ã¼·Â +%d");
		case POINT_IQ:		return LC_TEXT("Áö´É +%d");
		case POINT_ST:		return LC_TEXT("±Ù·Â +%d");
		case POINT_DX:		return LC_TEXT("¹ÎÃ¸ +%d");
		case POINT_ATT_SPEED:	return LC_TEXT("°ø°Ý¼Óµµ +%d");
		case POINT_MOV_SPEED:	return LC_TEXT("ÀÌµ¿¼Óµµ %d");
		case POINT_CASTING_SPEED:	return LC_TEXT("ÄðÅ¸ÀÓ -%d");
		case POINT_HP_REGEN:	return LC_TEXT("»ý¸í·Â È¸º¹ +%d");
		case POINT_SP_REGEN:	return LC_TEXT("Á¤½Å·Â È¸º¹ +%d");
		case POINT_POISON_PCT:	return LC_TEXT("µ¶°ø°Ý %d");
		case POINT_STUN_PCT:	return LC_TEXT("½ºÅÏ +%d");
		case POINT_SLOW_PCT:	return LC_TEXT("½½·Î¿ì +%d");
		case POINT_CRITICAL_PCT:	return LC_TEXT("%d%% È®·ü·Î Ä¡¸íÅ¸ °ø°Ý");
		case POINT_RESIST_CRITICAL:	return LC_TEXT("»ó´ëÀÇ Ä¡¸íÅ¸ È®·ü %d%% °¨¼Ò");
		case POINT_PENETRATE_PCT:	return LC_TEXT("%d%% È®·ü·Î °üÅë °ø°Ý");
		case POINT_RESIST_PENETRATE: return LC_TEXT("»ó´ëÀÇ °üÅë °ø°Ý È®·ü %d%% °¨¼Ò");
		case POINT_ATTBONUS_HUMAN:	return LC_TEXT("ÀÎ°£·ù ¸ó½ºÅÍ Å¸°ÝÄ¡ +%d%%");
		case POINT_ATTBONUS_ANIMAL:	return LC_TEXT("µ¿¹°·ù ¸ó½ºÅÍ Å¸°ÝÄ¡ +%d%%");
		case POINT_ATTBONUS_ORC:	return LC_TEXT("¿õ±ÍÁ· Å¸°ÝÄ¡ +%d%%");
		case POINT_ATTBONUS_MILGYO:	return LC_TEXT("¹Ð±³·ù Å¸°ÝÄ¡ +%d%%");
		case POINT_ATTBONUS_UNDEAD:	return LC_TEXT("½ÃÃ¼·ù Å¸°ÝÄ¡ +%d%%");
		case POINT_ATTBONUS_DEVIL:	return LC_TEXT("¾Ç¸¶·ù Å¸°ÝÄ¡ +%d%%");
		case POINT_STEAL_HP:		return LC_TEXT("Å¸°ÝÄ¡ %d%% ¸¦ »ý¸í·ÂÀ¸·Î Èí¼ö");
		case POINT_STEAL_SP:		return LC_TEXT("Å¸·ÂÄ¡ %d%% ¸¦ Á¤½Å·ÂÀ¸·Î Èí¼ö");
		case POINT_MANA_BURN_PCT:	return LC_TEXT("%d%% È®·ü·Î Å¸°Ý½Ã »ó´ë Àü½Å·Â ¼Ò¸ð");
		case POINT_DAMAGE_SP_RECOVER:	return LC_TEXT("%d%% È®·ü·Î ÇÇÇØ½Ã Á¤½Å·Â È¸º¹");
		case POINT_BLOCK:			return LC_TEXT("¹°¸®Å¸°Ý½Ã ºí·° È®·ü %d%%");
		case POINT_DODGE:			return LC_TEXT("È° °ø°Ý È¸ÇÇ È®·ü %d%%");
		case POINT_RESIST_SWORD:	return LC_TEXT("ÇÑ¼Õ°Ë ¹æ¾î %d%%");
		case POINT_RESIST_TWOHAND:	return LC_TEXT("¾ç¼Õ°Ë ¹æ¾î %d%%");
		case POINT_RESIST_DAGGER:	return LC_TEXT("µÎ¼Õ°Ë ¹æ¾î %d%%");
		case POINT_RESIST_BELL:		return LC_TEXT("¹æ¿ï ¹æ¾î %d%%");
		case POINT_RESIST_FAN:		return LC_TEXT("ºÎÃ¤ ¹æ¾î %d%%");
		case POINT_RESIST_BOW:		return LC_TEXT("È°°ø°Ý ÀúÇ× %d%%");
		case POINT_RESIST_FIRE:		return LC_TEXT("È­¿° ÀúÇ× %d%%");
		case POINT_RESIST_ELEC:		return LC_TEXT("Àü±â ÀúÇ× %d%%");
		case POINT_RESIST_MAGIC:	return LC_TEXT("¸¶¹ý ÀúÇ× %d%%");
		case POINT_RESIST_WIND:		return LC_TEXT("¹Ù¶÷ ÀúÇ× %d%%");
		case POINT_RESIST_ICE:		return LC_TEXT("³Ã±â ÀúÇ× %d%%");
		case POINT_RESIST_EARTH:	return LC_TEXT("´ëÁö ÀúÇ× %d%%");
		case POINT_RESIST_DARK:		return LC_TEXT("¾îµÒ ÀúÇ× %d%%");
		case POINT_REFLECT_MELEE:	return LC_TEXT("Á÷Á¢ Å¸°ÝÄ¡ ¹Ý»ç È®·ü : %d%%");
		case POINT_REFLECT_CURSE:	return LC_TEXT("ÀúÁÖ µÇµ¹¸®±â È®·ü %d%%");
		case POINT_POISON_REDUCE:	return LC_TEXT("µ¶ ÀúÇ× %d%%");
		case POINT_KILL_SP_RECOVER:	return LC_TEXT("%d%% È®·ü·Î ÀûÅðÄ¡½Ã Á¤½Å·Â È¸º¹");
		case POINT_EXP_DOUBLE_BONUS:	return LC_TEXT("%d%% È®·ü·Î ÀûÅðÄ¡½Ã °æÇèÄ¡ Ãß°¡ »ó½Â");
		case POINT_GOLD_DOUBLE_BONUS:	return LC_TEXT("%d%% È®·ü·Î ÀûÅðÄ¡½Ã µ· 2¹è µå·Ó");
		case POINT_ITEM_DROP_BONUS:	return LC_TEXT("%d%% È®·ü·Î ÀûÅðÄ¡½Ã ¾ÆÀÌÅÛ 2¹è µå·Ó");
		case POINT_POTION_BONUS:	return LC_TEXT("¹°¾à »ç¿ë½Ã %d%% ¼º´É Áõ°¡");
		case POINT_KILL_HP_RECOVERY:	return LC_TEXT("%d%% È®·ü·Î ÀûÅðÄ¡½Ã »ý¸í·Â È¸º¹");
//		case POINT_IMMUNE_STUN:	return LC_TEXT("±âÀýÇÏÁö ¾ÊÀ½ %d%%");
//		case POINT_IMMUNE_SLOW:	return LC_TEXT("´À·ÁÁöÁö ¾ÊÀ½ %d%%");
//		case POINT_IMMUNE_FALL:	return LC_TEXT("³Ñ¾îÁöÁö ¾ÊÀ½ %d%%");
//		case POINT_SKILL:	return LC_TEXT("");
//		case POINT_BOW_DISTANCE:	return LC_TEXT("");
		case POINT_ATT_GRADE_BONUS:	return LC_TEXT("°ø°Ý·Â +%d");
		case POINT_DEF_GRADE_BONUS:	return LC_TEXT("¹æ¾î·Â +%d");
		case POINT_MAGIC_ATT_GRADE:	return LC_TEXT("¸¶¹ý °ø°Ý·Â +%d");
		case POINT_MAGIC_DEF_GRADE:	return LC_TEXT("¸¶¹ý ¹æ¾î·Â +%d");
//		case POINT_CURSE_PCT:	return LC_TEXT("");
		case POINT_MAX_STAMINA:	return LC_TEXT("ÃÖ´ë Áö±¸·Â +%d");
		case POINT_ATTBONUS_WARRIOR:	return LC_TEXT("¹«»ç¿¡°Ô °­ÇÔ +%d%%");
		case POINT_ATTBONUS_ASSASSIN:	return LC_TEXT("ÀÚ°´¿¡°Ô °­ÇÔ +%d%%");
		case POINT_ATTBONUS_SURA:		return LC_TEXT("¼ö¶ó¿¡°Ô °­ÇÔ +%d%%");
		case POINT_ATTBONUS_SHAMAN:		return LC_TEXT("¹«´ç¿¡°Ô °­ÇÔ +%d%%");
		case POINT_ATTBONUS_MONSTER:	return LC_TEXT("¸ó½ºÅÍ¿¡°Ô °­ÇÔ +%d%%");
		case POINT_MALL_ATTBONUS:		return LC_TEXT("°ø°Ý·Â +%d%%");
		case POINT_MALL_DEFBONUS:		return LC_TEXT("¹æ¾î·Â +%d%%");
		case POINT_MALL_EXPBONUS:		return LC_TEXT("°æÇèÄ¡ %d%%");
		case POINT_MALL_ITEMBONUS:		return LC_TEXT("¾ÆÀÌÅÛ µå·ÓÀ² %.1f¹è");
		case POINT_MALL_GOLDBONUS:		return LC_TEXT("µ· µå·ÓÀ² %.1f¹è");
		case POINT_MAX_HP_PCT:			return LC_TEXT("ÃÖ´ë »ý¸í·Â +%d%%");
		case POINT_MAX_SP_PCT:			return LC_TEXT("ÃÖ´ë Á¤½Å·Â +%d%%");
		case POINT_SKILL_DAMAGE_BONUS:	return LC_TEXT("½ºÅ³ µ¥¹ÌÁö %d%%");
		case POINT_NORMAL_HIT_DAMAGE_BONUS:	return LC_TEXT("ÆòÅ¸ µ¥¹ÌÁö %d%%");
		case POINT_SKILL_DEFEND_BONUS:		return LC_TEXT("½ºÅ³ µ¥¹ÌÁö ÀúÇ× %d%%");
		case POINT_NORMAL_HIT_DEFEND_BONUS:	return LC_TEXT("ÆòÅ¸ µ¥¹ÌÁö ÀúÇ× %d%%");
//		case POINT_PC_BANG_EXP_BONUS:	return LC_TEXT("");
//		case POINT_PC_BANG_DROP_BONUS:	return LC_TEXT("");
//		case POINT_EXTRACT_HP_PCT:	return LC_TEXT("");
		case POINT_RESIST_WARRIOR:	return LC_TEXT("¹«»ç°ø°Ý¿¡ %d%% ÀúÇ×");
		case POINT_RESIST_ASSASSIN:	return LC_TEXT("ÀÚ°´°ø°Ý¿¡ %d%% ÀúÇ×");
		case POINT_RESIST_SURA:		return LC_TEXT("¼ö¶ó°ø°Ý¿¡ %d%% ÀúÇ×");
		case POINT_RESIST_SHAMAN:	return LC_TEXT("¹«´ç°ø°Ý¿¡ %d%% ÀúÇ×");
		case POINT_ATTBONUS_METIN:	return LC_TEXT("Metin bonus %d%%");
		case POINT_ATTBONUS_BOSS:	return LC_TEXT("Boss bonus %d%%");
		case POINT_RESIST_MONSTER : return LC_TEXT("R?istance contre les monstres + %d%%");
		case POINT_RESIST_BOSS : return LC_TEXT("R?istance contre les boss + %d%%");
		default:					return NULL;
	}
}

static bool FN_hair_affect_string(LPCHARACTER ch, char *buf, size_t bufsiz)
{
	if (NULL == ch || NULL == buf)
		return false;

	CAffect* aff = NULL;
	time_t expire = 0;
	struct tm ltm;
	int	year, mon, day;
	int	offset = 0;

	aff = ch->FindAffect(AFFECT_HAIR);

	if (NULL == aff)
		return false;

	expire = ch->GetQuestFlag("hair.limit_time");

	if (expire < get_global_time())
		return false;

	// set apply string
	offset = snprintf(buf, bufsiz, FN_point_string(aff->bApplyOn), aff->lApplyValue);

	if (offset < 0 || offset >= (int) bufsiz)
		offset = bufsiz - 1;

	localtime_r(&expire, &ltm);

	year	= ltm.tm_year + 1900;
	mon		= ltm.tm_mon + 1;
	day		= ltm.tm_mday;

	snprintf(buf + offset, bufsiz - offset, LC_TEXT(" (¸¸·áÀÏ : %d³â %d¿ù %dÀÏ)"), year, mon, day);

	return true;
}

ACMD(do_costume)
{
	char buf[512];
	const size_t bufferSize = sizeof(buf);

	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	CItem* pBody = ch->GetWear(WEAR_COSTUME_BODY);
	CItem* pHair = ch->GetWear(WEAR_COSTUME_HAIR);

	ch->ChatPacket(CHAT_TYPE_INFO, "COSTUME status:");

	if (pHair)
	{
		const char* itemName = pHair->GetName();
		ch->ChatPacket(CHAT_TYPE_INFO, "  HAIR : %s", itemName);

		for (int i = 0; i < pHair->GetAttributeCount(); ++i)
		{
			const TPlayerItemAttribute& attr = pHair->GetAttribute(i);
			if (0 < attr.bType)
			{
				snprintf(buf, bufferSize, FN_point_string(attr.bType), attr.sValue);
				ch->ChatPacket(CHAT_TYPE_INFO, "     %s", buf);
			}
		}

		if (pHair->IsEquipped() && arg1[0] == 'h')
			ch->UnequipItem(pHair);
	}

	if (pBody)
	{
		const char* itemName = pBody->GetName();
		ch->ChatPacket(CHAT_TYPE_INFO, "  BODY : %s", itemName);

		if (pBody->IsEquipped() && arg1[0] == 'b')
			ch->UnequipItem(pBody);
	}
}

ACMD(do_hair)
{
	char buf[256];

	if (false == FN_hair_affect_string(ch, buf, sizeof(buf)))
		return;

	ch->ChatPacket(CHAT_TYPE_INFO, buf);
}

ACMD(do_inventory)
{
	int	index = 0;
	int	count		= 1;

	char arg1[256];
	char arg2[256];

	LPITEM	item;

	two_arguments(argument, arg1, sizeof(arg1), arg2, sizeof(arg2));

	if (!*arg1)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Usage: inventory <start_index> <count>");
		return;
	}

	if (!*arg2)
	{
		index = 0;
		str_to_number(count, arg1);
	}
	else
	{
		str_to_number(index, arg1); index = MIN(index, INVENTORY_MAX_NUM);
		str_to_number(count, arg2); count = MIN(count, INVENTORY_MAX_NUM);
	}

	for (int i = 0; i < count; ++i)
	{
		if (index >= INVENTORY_MAX_NUM)
			break;

		item = ch->GetInventoryItem(index);

		ch->ChatPacket(CHAT_TYPE_INFO, "inventory [%d] = %s",
						index, item ? item->GetName() : "<NONE>");
		++index;
	}
}

//gift notify quest command
ACMD(do_gift)
{
	ch->ChatPacket(CHAT_TYPE_COMMAND, "gift");
}

#ifdef ENABLE_CUBE_RENEWAL_WORLDARD
ACMD(do_cube)
{

	const char *line;
	char arg1[256], arg2[256], arg3[256];
	line = two_arguments(argument, arg1, sizeof(arg1), arg2, sizeof(arg2));
	one_argument(line, arg3, sizeof(arg3));

	if (0 == arg1[0])
	{
		return;
	}

	switch (LOWER(arg1[0]))
	{
		case 'o':	// open
			Cube_open(ch);
			break;

		default:
			return;
	}
}
#else
ACMD(do_cube)
{
	if (!ch->CanDoCube())
		return;

	dev_log(LOG_DEB0, "CUBE COMMAND <%s>: %s", ch->GetName(), argument);
	int cube_index = 0, inven_index = 0;
	const char *line;

	int inven_type = 0;
	
	char arg1[256], arg2[256], arg3[256];
	line = two_arguments(argument, arg1, sizeof(arg1), arg2, sizeof(arg2));
	one_argument(line, arg3, sizeof(arg3));

	if (0 == arg1[0])
	{
		// print usage
		ch->ChatPacket(CHAT_TYPE_INFO, "Usage: cube open");
		ch->ChatPacket(CHAT_TYPE_INFO, "       cube close");
		ch->ChatPacket(CHAT_TYPE_INFO, "       cube add <inveltory_index>");
		ch->ChatPacket(CHAT_TYPE_INFO, "       cube delete <cube_index>");
		ch->ChatPacket(CHAT_TYPE_INFO, "       cube list");
		ch->ChatPacket(CHAT_TYPE_INFO, "       cube cancel");
		ch->ChatPacket(CHAT_TYPE_INFO, "       cube make [all]");
		return;
	}

	const std::string& strArg1 = std::string(arg1);

	// r_info (request information)
	// /cube r_info     ==> (Client -> Server) ÇöÀç NPC°¡ ¸¸µé ¼ö ÀÖ´Â ·¹½ÃÇÇ ¿äÃ»
	//					    (Server -> Client) /cube r_list npcVNUM resultCOUNT 123,1/125,1/128,1/130,5
	//
	// /cube r_info 3   ==> (Client -> Server) ÇöÀç NPC°¡ ¸¸µé¼ö ÀÖ´Â ·¹½ÃÇÇ Áß 3¹øÂ° ¾ÆÀÌÅÛÀ» ¸¸µå´Â µ¥ ÇÊ¿äÇÑ Á¤º¸¸¦ ¿äÃ»
	// /cube r_info 3 5 ==> (Client -> Server) ÇöÀç NPC°¡ ¸¸µé¼ö ÀÖ´Â ·¹½ÃÇÇ Áß 3¹øÂ° ¾ÆÀÌÅÛºÎÅÍ ÀÌÈÄ 5°³ÀÇ ¾ÆÀÌÅÛÀ» ¸¸µå´Â µ¥ ÇÊ¿äÇÑ Àç·á Á¤º¸¸¦ ¿äÃ»
	//					   (Server -> Client) /cube m_info startIndex count 125,1|126,2|127,2|123,5&555,5&555,4/120000@125,1|126,2|127,2|123,5&555,5&555,4/120000
	//
	if (strArg1 == "r_info")
	{
		if (0 == arg2[0])
			Cube_request_result_list(ch);
		else
		{
			if (isdigit(*arg2))
			{
				int listIndex = 0, requestCount = 1;
				str_to_number(listIndex, arg2);

				if (0 != arg3[0] && isdigit(*arg3))
					str_to_number(requestCount, arg3);

				Cube_request_material_info(ch, listIndex, requestCount);
			}
		}

		return;
	}

	switch (LOWER(arg1[0]))
	{
		case 'o':	// open
			Cube_open(ch);
			break;

		case 'c':	// close
			Cube_close(ch);
			break;

		case 'l':	// list
			Cube_show_list(ch);
			break;

		case 'a':	// add cue_index inven_index
			{
				if (0 == arg2[0] || !isdigit(*arg2) || 0 == arg3[0] || !isdigit(*arg3))
					return;

				str_to_number(cube_index, arg2);
				str_to_number(inven_index, arg3);
				Cube_add_item (ch, cube_index, inven_index);
			}
			break;

		case 'd':	// delete
			{
				if (0 == arg2[0] || !isdigit(*arg2))
					return;

				str_to_number(cube_index, arg2);
				Cube_delete_item (ch, cube_index);
			}
			break;

		case 'm':	// make
			if (0 != arg2[0])
			{
				while (true == Cube_make(ch))
					dev_log (LOG_DEB0, "cube make success");
			}
			else
				Cube_make(ch);
			break;

		default:
			return;
	}
}
#endif

#if defined(__GEM_MARKET_SYSTEM__)
ACMD(do_gem)
{
	char arg1[255];
	char arg2[255];
	two_arguments(argument, arg1, sizeof(arg1), arg2, sizeof(arg2));

	if (0 == arg1[0])
		return;

	const std::string& strArg1 = std::string(arg1);

	if (strArg1 == "craft")
	{
		if (0 == arg2[0])
			return;

		int slot = atoi(arg2);
		ch->CraftGemItems(slot);

	}
	else if (strArg1 == "market")
	{

		if (0 == arg2[0])
			return;

		int slot = atoi(arg2);
		ch->MarketGemItems(slot);

	}
	else if (strArg1 == "refresh")
	{
		ch->RefreshGemItems();
	}
}
#endif

ACMD(do_in_game_mall)
{
	if (LC_IsYMIR() == true || LC_IsKorea() == true)
	{
		ch->ChatPacket(CHAT_TYPE_COMMAND, "mall http://metin2.co.kr/04_mall/mall/login.htm");
		return;
	}

	if (true == LC_IsTaiwan())
	{
		ch->ChatPacket(CHAT_TYPE_COMMAND, "mall http://203.69.141.203/mall/mall/item_main.htm");
		return;
	}

	// ¤Ð_¤Ð Äèµµ¼­¹ö ¾ÆÀÌÅÛ¸ô URL ÇÏµåÄÚµù Ãß°¡
	if (true == LC_IsWE_Korea())
	{
		ch->ChatPacket(CHAT_TYPE_COMMAND, "mall http://metin2.co.kr/50_we_mall/mall/login.htm");
		return;
	}

	if (LC_IsJapan() == true)
	{
		ch->ChatPacket(CHAT_TYPE_COMMAND, "mall http://mt2.oge.jp/itemmall/itemList.php");
		return;
	}
	
	if (LC_IsNewCIBN() == true && test_server)
	{
		ch->ChatPacket(CHAT_TYPE_COMMAND, "mall http://218.99.6.51/04_mall/mall/login.htm");
		return;
	}
	if (LC_IsSingapore() == true)
	{
		ch->ChatPacket(CHAT_TYPE_COMMAND, "mall http://www.metin2.sg/ishop.php");
		return;
	}
	/*
	if (LC_IsCanada() == true)
	{
		ch->ChatPacket(CHAT_TYPE_COMMAND, "mall http://mall.z8games.com/mall_entry.aspx?tb=m2");
		return;
	}*/

	if (LC_IsEurope() == true)
	{
		char country_code[3];

		switch (LC_GetLocalType())
		{
			case LC_GERMANY:	country_code[0] = 'd'; country_code[1] = 'e'; country_code[2] = '\0'; break;
			case LC_FRANCE:		country_code[0] = 'f'; country_code[1] = 'r'; country_code[2] = '\0'; break;
			case LC_ITALY:		country_code[0] = 'i'; country_code[1] = 't'; country_code[2] = '\0'; break;
			case LC_SPAIN:		country_code[0] = 'e'; country_code[1] = 's'; country_code[2] = '\0'; break;
			case LC_UK:			country_code[0] = 'e'; country_code[1] = 'n'; country_code[2] = '\0'; break;
			case LC_TURKEY:		country_code[0] = 't'; country_code[1] = 'r'; country_code[2] = '\0'; break;
			case LC_POLAND:		country_code[0] = 'p'; country_code[1] = 'l'; country_code[2] = '\0'; break;
			case LC_PORTUGAL:	country_code[0] = 'p'; country_code[1] = 't'; country_code[2] = '\0'; break;
			case LC_GREEK:		country_code[0] = 'g'; country_code[1] = 'r'; country_code[2] = '\0'; break;
			case LC_RUSSIA:		country_code[0] = 'r'; country_code[1] = 'u'; country_code[2] = '\0'; break;
			case LC_DENMARK:	country_code[0] = 'd'; country_code[1] = 'k'; country_code[2] = '\0'; break;
			case LC_BULGARIA:	country_code[0] = 'b'; country_code[1] = 'g'; country_code[2] = '\0'; break;
			case LC_CROATIA:	country_code[0] = 'h'; country_code[1] = 'r'; country_code[2] = '\0'; break;
			case LC_MEXICO:		country_code[0] = 'm'; country_code[1] = 'x'; country_code[2] = '\0'; break;
			case LC_ARABIA:		country_code[0] = 'a'; country_code[1] = 'e'; country_code[2] = '\0'; break;
			case LC_CZECH:		country_code[0] = 'c'; country_code[1] = 'z'; country_code[2] = '\0'; break;
			case LC_ROMANIA:	country_code[0] = 'r'; country_code[1] = 'o'; country_code[2] = '\0'; break;
			case LC_HUNGARY:	country_code[0] = 'h'; country_code[1] = 'u'; country_code[2] = '\0'; break;
			case LC_NETHERLANDS: country_code[0] = 'n'; country_code[1] = 'l'; country_code[2] = '\0'; break;
			case LC_USA:		country_code[0] = 'u'; country_code[1] = 's'; country_code[2] = '\0'; break;
			case LC_CANADA:	country_code[0] = 'c'; country_code[1] = 'a'; country_code[2] = '\0'; break;
			default:
				if (test_server == true)
				{
					country_code[0] = 'd'; country_code[1] = 'e'; country_code[2] = '\0';
				}
				break;
		}

		char buf[512+1];
		char sas[33];
		MD5_CTX ctx;
		const char sas_key[] = "GF9001";

		snprintf(buf, sizeof(buf), "%u%u%s", ch->GetPlayerID(), ch->GetAID(), sas_key);

		MD5Init(&ctx);
		MD5Update(&ctx, (const unsigned char *) buf, strlen(buf));
#ifdef __FreeBSD__
		MD5End(&ctx, sas);
#else
		static const char hex[] = "0123456789abcdef";
		unsigned char digest[16];
		MD5Final(digest, &ctx);
		int i;
		for (i = 0; i < 16; ++i) {
			sas[i+i] = hex[digest[i] >> 4];
			sas[i+i+1] = hex[digest[i] & 0x0f];
		}
		sas[i+i] = '\0';
#endif

		snprintf(buf, sizeof(buf), "mall http://%s/ishop?pid=%u&c=%s&sid=%d&sas=%s",
				g_strWebMallURL.c_str(), ch->GetPlayerID(), country_code, g_server_id, sas);

		ch->ChatPacket(CHAT_TYPE_COMMAND, buf);
	}
}

// ÁÖ»çÀ§
ACMD(do_dice) 
{
	char arg1[256], arg2[256];
	int start = 1, end = 100;

	two_arguments(argument, arg1, sizeof(arg1), arg2, sizeof(arg2));

	if (*arg1 && *arg2)
	{
		start = atoi(arg1);
		end = atoi(arg2);
	}
	else if (*arg1 && !*arg2)
	{
		start = 1;
		end = atoi(arg1);
	}

	end = MAX(start, end);
	start = MIN(start, end);

	int n = number(start, end);
	
	if (ch->GetParty())
		ch->GetParty()->ChatPacketToAllMember(CHAT_TYPE_INFO, LC_TEXT("%s´ÔÀÌ ÁÖ»çÀ§¸¦ ±¼·Á %d°¡ ³ª¿Ô½À´Ï´Ù. (%d-%d)"), ch->GetName(), n, start, end);
	else
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ç½ÅÀÌ ÁÖ»çÀ§¸¦ ±¼·Á %d°¡ ³ª¿Ô½À´Ï´Ù. (%d-%d)"), n, start, end);
}

ACMD(do_click_mall)
{
	ch->ChatPacket(CHAT_TYPE_COMMAND, "ShowMeMallPassword");
}

ACMD(do_ride)
{
	if (ch->IsDead() || ch->IsStun())
		return;

	// ³»¸®±â
	if (ch->IsHorseRiding())
	{
		ch->StopRiding(); 
		return;
	}

	if (ch->GetMountVnum())
	{
		do_unmount(ch, NULL, 0, 0);
		return;
	}

	// Å¸±â
	if (ch->GetHorse() != NULL)
	{
		ch->StartRiding();
		return;
	}

	for (BYTE i=0; i<INVENTORY_MAX_NUM; ++i)
	{
		LPITEM item = ch->GetInventoryItem(i);
		if (NULL == item)
			continue;

		if (item->GetType() == ITEM_MOUNT)
		{
			ch->UseItem(TItemPos (INVENTORY, i));
			return;
		}
	}

	// Å¸°Å³ª ³»¸± ¼ö ¾øÀ»¶§
	ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸»À» ¸ÕÀú ¼ÒÈ¯ÇØÁÖ¼¼¿ä."));
}

ACMD(do_remove_skill)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
		return;
	
	int skillIndex;
	
	if (!str_to_number(skillIndex, arg1))
		return;	
	
	if (!ch->IsGoodAffect(skillIndex))
		return;
	
	CAffect* aff = ch->FindAffect(skillIndex);
	
	if (!aff)
		return;

	CSkillProto* pSkill = CSkillManager::instance().Get(skillIndex);
	
	if (!pSkill)
		return;
	
	ch->RemoveAffect(skillIndex);
}	

#ifdef __HIDE_COSTUME_SYSTEM__
ACMD(do_hide_costume)
{
	char arg1[256], arg2[256];
	two_arguments(argument, arg1, sizeof(arg1), arg2, sizeof(arg2));

	if (!*arg1)
		return;

// DWORD dwCurTime = get_dword_time();
// if (dwCurTime - ch->GetLastAttackTime() <= 1500 || dwCurTime - ch->GetLastSkillTime() <= 4500)
// {
    // ch->ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas cacher vos costumes en combat.");
    // return;
// }

	bool hidden = true;
	BYTE bPartPos = 0;
	BYTE bHidden = 0;

	str_to_number(bPartPos, arg1);

	if (*arg2)
	{
		str_to_number(bHidden, arg2);

		if (bHidden == 0)
			hidden = false;
	}

	if (bPartPos == 1)
		ch->SetBodyCostumeHidden(hidden);
	else if (bPartPos == 2)
		ch->SetHairCostumeHidden(hidden);
	else if (bPartPos == 3)
		ch->SetAcceCostumeHidden(hidden);
	else if (bPartPos == 4)
		ch->SetWeaponCostumeHidden(hidden);
	else
		return;

	// ch->SetLastEquipItemTime(get_dword_time());
	ch->UpdatePacket();
}
#endif

#ifdef ENABLE_ITEMSHOP
ACMD(do_ishop)
{
	std::vector<std::string> vecArgs;
	split_argument(argument, vecArgs);
	if (vecArgs.size() < 2) { return; }
	else if (vecArgs[1] == "data")
	{
		if (ch->GetProtectTime("itemshop.load") == 1)
			return;
		ch->SetProtectTime("itemshop.load", 1);
		if (vecArgs.size() < 3) { return; }
		int updateTime;
		str_to_number(updateTime, vecArgs[2].c_str());
		CHARACTER_MANAGER::Instance().LoadItemShopData(ch, CHARACTER_MANAGER::Instance().GetItemShopUpdateTime() != updateTime);
	}
	else if (vecArgs[1] == "log")
	{
		if (ch->GetProtectTime("itemshop.log") == 1)
			return;
		ch->SetProtectTime("itemshop.log", 1);

		CHARACTER_MANAGER::Instance().LoadItemShopLog(ch);
	}
	else if (vecArgs[1] == "buy")
	{
		if (vecArgs.size() < 4) { return; }
		int itemID, itemCount;
		if(!str_to_number(itemID, vecArgs[2].c_str()) || !str_to_number(itemCount, vecArgs[3].c_str()))
			return;
		if(itemCount <= 0 || itemCount > 20)
			return;
		CHARACTER_MANAGER::Instance().LoadItemShopBuy(ch, itemID, itemCount);
	}
}
#endif

#ifdef ENABLE_BIYOLOG
#include "shop_manager.h"
ACMD(do_open_shop)
{
	std::vector<std::string> vecArgs;
	split_argument(argument, vecArgs);
	if (vecArgs.size() < 2) { return; }

	DWORD shopVnum = 0;
	if(str_to_number(shopVnum, vecArgs[1].c_str()))
		CShopManager::Instance().StartShopping(ch, NULL, shopVnum);
}
ACMD(do_bio)
{
	if (ch->GetLevel() < 30)
		return;

	std::vector<std::string> vecArgs;
	split_argument(argument, vecArgs);
	if (vecArgs.size() < 2) { return; }

	int level = ch->GetQuestFlag("bio.level");

	if (level >= bio_max)
		return;
	else if (level < 1)
		return;
	else if (ch->GetLevel() < bio_data[level][0])
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("710"), bio_data[level][0]);
		return;
	}

	int count = ch->GetQuestFlag("bio.count");
	int time = ch->GetQuestFlag("bio.time");

	if (vecArgs[1] == "mission")
	{
		if (vecArgs.size() < 4) { return; }
		BYTE isOzut = 0;
		BYTE isUnutkanlik = 0;

		str_to_number(isOzut, vecArgs[2].c_str());
		str_to_number(isUnutkanlik, vecArgs[3].c_str());

		if (count < bio_data[level][2])
		{
			if (ch->CountSpecifyItem(bio_data[level][1]) < 1)
			{
				TItemTable* p = ITEM_MANAGER::instance().GetTable(bio_data[level][1]);
				if(p)
					ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("711"), p->szLocaleName);
				return;
			}

			//bool isUnutkanlikDrink = false;

			if (isUnutkanlik)
			{
				if (ch->CountSpecifyItem(bio_data[level][16]) > 0 && time > get_global_time())
				{
					ch->RemoveSpecifyItem(bio_data[level][16], 1);
					//isUnutkanlikDrink = true;
				}
				else
				{
					if (time > get_global_time())
					{
						TItemTable* p = ITEM_MANAGER::instance().GetTable(bio_data[level][16]);
						if(p)
							ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("712"), p->szLocaleName);
						return;
					}
				}
			}
			else
			{
				if (time > get_global_time())
				{
					TItemTable* p = ITEM_MANAGER::instance().GetTable(bio_data[level][16]);
					if(p)
						ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("712"), p->szLocaleName);
					return;
				}
			}


			bool isOzutDrink = false;
			if (isOzut)
			{
				if (ch->CountSpecifyItem(bio_data[level][15]) > 0)
				{
					ch->RemoveSpecifyItem(bio_data[level][15], 1);
					isOzutDrink = true;
				}
			}
			
			int prob = isOzutDrink ? bio_data[level][4] + 50 : bio_data[level][4];
			ch->RemoveSpecifyItem(bio_data[level][1], 1);
			if (prob >= number(1, 100))
			{
				count += 1;
				time = get_global_time() + bio_data[level][3];
				ch->SetQuestFlag("bio.count", count);
				ch->SetQuestFlag("bio.time", time);
				ch->ChatPacket(CHAT_TYPE_COMMAND, "biodata %d %d %d", level, count, time);

				TItemTable* p = ITEM_MANAGER::instance().GetTable(bio_data[level][1]);
				if(p)
					ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("713"), p->szLocaleName);
			}
			else
			{
				// time = get_global_time() + bio_data[level][3];
				// ch->SetQuestFlag("bio.time", time);
				ch->ChatPacket(CHAT_TYPE_COMMAND, "biodata %d %d %d", level, count, time);
				
				TItemTable* p = ITEM_MANAGER::instance().GetTable(bio_data[level][1]);
				if(p)
					ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("714"), p->szLocaleName);
			}

			if (bio_data[level][5] != 0)
			{
				if (count == bio_data[level][2])
					ch->ChatPacket(CHAT_TYPE_COMMAND, "biostone %d", level);
				return;
			}
			
		}

		if (bio_data[level][5] != 0)
		{
			if (count == bio_data[level][2])
			{
				if (ch->CountSpecifyItem(bio_data[level][5]) < 1)
				{
					TItemTable* p = ITEM_MANAGER::instance().GetTable(bio_data[level][5]);
					if(p)
						ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("715"), p->szLocaleName);
					return;
				}
				else
				{
					ch->RemoveSpecifyItem(bio_data[level][5], 1);
					ch->SetQuestFlag("bio.count", count+1);

					if (bio_data[level][14] == 0)
					{
						ch->SetQuestFlag("bio.count", 0);
						ch->SetQuestFlag("bio.level", level + 1);
						ch->SetQuestFlag("bio.time", 0);

						if (bio_data[level][6] != 0)
						{
							long value = bio_data[level][7];
							CAffect* affect = ch->FindAffect(AFFECT_COLLECT, bio_data[level][6]);
							if (affect) {
								value += affect->lApplyValue;
								ch->RemoveAffect(affect);
							}
							ch->AddAffect(AFFECT_COLLECT, bio_data[level][6], value, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);

							//ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717 E%d:%d"), pointToApply(bio_data[level][6]), bio_data[level][7]);
							ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717"));
						}

						if (bio_data[level][8] != 0)
						{
							long value = bio_data[level][9];
							CAffect* affect = ch->FindAffect(AFFECT_COLLECT, bio_data[level][8]);
							if (affect) {
								value += affect->lApplyValue;
								ch->RemoveAffect(affect);
							}
							ch->AddAffect(AFFECT_COLLECT, bio_data[level][8], value, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);

							//ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717 E%d:%d"), pointToApply(bio_data[level][8]), bio_data[level][9]);
							ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717"));
						}

						if (bio_data[level][10] != 0)
						{
							long value = bio_data[level][11];
							CAffect* affect = ch->FindAffect(AFFECT_COLLECT, bio_data[level][10]);
							if (affect) {
								value += affect->lApplyValue;
								ch->RemoveAffect(affect);
							}
							ch->AddAffect(AFFECT_COLLECT, bio_data[level][10], value, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);

							//ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717 E%d:%d"), pointToApply(bio_data[level][10]), bio_data[level][11]);
							ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717"));
						}

						if (bio_data[level][12] != 0)
						{
							long value = bio_data[level][13];
							CAffect* affect = ch->FindAffect(AFFECT_COLLECT, bio_data[level][12]);
							if (affect) {
								value += affect->lApplyValue;
								ch->RemoveAffect(affect);
							}
								
							ch->AddAffect(AFFECT_COLLECT, bio_data[level][12], value, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);
							//ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717 E%d:%d"), pointToApply(bio_data[level][12]), bio_data[level][13]);
							ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717"));
						}

						int newLevel = level + 1;
						if (newLevel >= bio_max)
						{
							ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("716"));
							ch->ChatPacket(CHAT_TYPE_COMMAND, "bioempty");
							return;
						}
						ch->ChatPacket(CHAT_TYPE_COMMAND, "biodata %d %d %d", newLevel,0,0);
					}
					else
					{
						ch->ChatPacket(CHAT_TYPE_COMMAND, "bioodul %d", level);
						return;
					}
				}
			}
			else if (count == bio_data[level][2]+1)
				return;
		}
		else
		{
			if (count == bio_data[level][2])
			{
				if (bio_data[level][14] == 0)
				{
					ch->SetQuestFlag("bio.count", 0);
					ch->SetQuestFlag("bio.level", level + 1);
					ch->SetQuestFlag("bio.time", 0);

					if (bio_data[level][6] != 0)
					{
						long value = bio_data[level][7];
						CAffect* affect = ch->FindAffect(AFFECT_COLLECT, bio_data[level][6]);
						if (affect) {
							value += affect->lApplyValue;
							ch->RemoveAffect(affect);
						}
						ch->AddAffect(AFFECT_COLLECT, bio_data[level][6], value, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);

						//ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717 E%d:%d"), pointToApply(bio_data[level][6]), bio_data[level][7]);
						ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717"));
					}

					if (bio_data[level][8] != 0)
					{
						long value = bio_data[level][9];
						CAffect* affect = ch->FindAffect(AFFECT_COLLECT, bio_data[level][8]);
						if (affect) {
							value += affect->lApplyValue;
							ch->RemoveAffect(affect);
						}
						ch->AddAffect(AFFECT_COLLECT, bio_data[level][8], value, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);

						//ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717 E%d:%d"), pointToApply(bio_data[level][8]), bio_data[level][9]);
						ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717"));
					}

					if (bio_data[level][10] != 0)
					{
						long value = bio_data[level][11];
						CAffect* affect = ch->FindAffect(AFFECT_COLLECT, bio_data[level][10]);
						if (affect) {
							value += affect->lApplyValue;
							ch->RemoveAffect(affect);
						}
						ch->AddAffect(AFFECT_COLLECT, bio_data[level][10], value, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);

						//ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717 E%d:%d"), pointToApply(bio_data[level][10]), bio_data[level][11]);
						ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717"));
					}

					if (bio_data[level][12] != 0)
					{
						long value = bio_data[level][13];
						CAffect* affect = ch->FindAffect(AFFECT_COLLECT, bio_data[level][12]);
						if (affect) {
							value += affect->lApplyValue;
							ch->RemoveAffect(affect);
						}
						ch->AddAffect(AFFECT_COLLECT, bio_data[level][12], value, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);
						//ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717 E%d:%d"), pointToApply(bio_data[level][12]), bio_data[level][13]);
						ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717"));
					}

					int newLevel = level + 1;
					if (newLevel >= bio_max)
					{
						ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("716"));
						ch->ChatPacket(CHAT_TYPE_COMMAND, "bioempty");
						return;
					}
					ch->ChatPacket(CHAT_TYPE_COMMAND, "biodata %d %d %d", newLevel, 0, 0);
				}
				else
				{
					ch->ChatPacket(CHAT_TYPE_COMMAND, "bioodul %d", level);
					return;
				}
			}
		}
	}
	else if (vecArgs[1] == "gift")
	{
		if (vecArgs.size() < 3) { return; }
		BYTE index = 0;
		str_to_number(index, vecArgs[2].c_str());

		if (index > 2)
			return;

		if (bio_data[level][5] != 0)
		{
			if (count != bio_data[level][2] + 1)
				return;
		}
		else
		{
			if (count != bio_data[level][2])
				return;
		}

		ch->SetQuestFlag("bio.count", 0);
		ch->SetQuestFlag("bio.level", level + 1);
		ch->SetQuestFlag("bio.time", 0);

		if (bio_data[level][6] != 0 && index == 0)
		{
			long value = bio_data[level][7];
			CAffect* affect = ch->FindAffect(AFFECT_COLLECT, bio_data[level][6]);
			if (affect) {
				value += affect->lApplyValue;
				ch->RemoveAffect(affect);
			}
			ch->AddAffect(AFFECT_COLLECT, bio_data[level][6], value, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);

			//ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717 E%d:%d"), pointToApply(bio_data[level][6]), bio_data[level][7]);
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717"));
		}

		if (bio_data[level][8] != 0 && index == 1)
		{
			long value = bio_data[level][9];
			CAffect* affect = ch->FindAffect(AFFECT_COLLECT, bio_data[level][8]);
			if (affect) {
				value += affect->lApplyValue;
				ch->RemoveAffect(affect);
			}
			ch->AddAffect(AFFECT_COLLECT, bio_data[level][8], value, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);

			//ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717 E%d:%d"), pointToApply(bio_data[level][8]), bio_data[level][9]);
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717"));
		}

		if (bio_data[level][10] != 0 && index == 2)
		{
			long value = bio_data[level][11];
			CAffect* affect = ch->FindAffect(AFFECT_COLLECT, bio_data[level][10]);
			if (affect) {
				value += affect->lApplyValue;
				ch->RemoveAffect(affect);
			}
			ch->AddAffect(AFFECT_COLLECT, bio_data[level][10], value, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);

			//ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717 E%d:%d"), pointToApply(bio_data[level][10]), bio_data[level][11]);
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("717"));
		}

		char flag[100];
		sprintf(flag, "bio.bonus%d", level);
		ch->SetQuestFlag(flag, index + 1);

		int newLevel = level + 1;
		if (newLevel >= bio_max)
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("716"));
			ch->ChatPacket(CHAT_TYPE_COMMAND, "bioempty");
			CHARACTER_MANAGER::Instance().SetRewardData(REWARD_BIOLO, ch->GetName(), true);
			return;
		}

		ch->ChatPacket(CHAT_TYPE_COMMAND, "biodata %d %d %d", newLevel, 0, 0);
	}
}
#endif

#ifdef __RANKING_SYSTEM__
ACMD(do_rank_update)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));
	int rankIndex = atoi(arg1);
	ch->SendRanks(RANK_LOAD, rankIndex);
}
#endif

#ifdef ENABLE_SHOW_CHEST_DROP
ACMD(do_chestdrop)
{
	std::vector<std::string> vecArgs;
	split_argument(argument, vecArgs);
	if (vecArgs.size() < 2) { return; }
	else if (vecArgs[1] == "open")
	{
		if (vecArgs.size() < 3) { return; }
		DWORD itemVnum;
		str_to_number(itemVnum, vecArgs[2].c_str());
		
		if (ch->GetProtectTime("ChestDropInfo") > get_global_time())
		{
			ch->ChatPacket(CHAT_TYPE_INFO, "Your need be slow");
			return;
		}
		ch->SetProtectTime("ChestDropInfo", get_global_time() + 3);

		std::vector<TChestDropInfoTable> vec_ItemList;
		ITEM_MANAGER::instance().GetChestItemList(itemVnum, vec_ItemList);
		if (vec_ItemList.size() == 0)
			return;
		TPacketGCChestDropInfo packet;
		packet.bHeader = HEADER_GC_CHEST_DROP_INFO;
		packet.wSize = sizeof(packet) + sizeof(TChestDropInfoTable) * vec_ItemList.size();
		packet.dwChestVnum = itemVnum;
		ch->GetDesc()->BufferedPacket(&packet, sizeof(packet));
		ch->GetDesc()->Packet(&vec_ItemList[0], sizeof(TChestDropInfoTable) * vec_ItemList.size());
	}
	else if (vecArgs[1] == "click")
	{
		if (vecArgs.size() < 5) { return; }
		BYTE invType;
		str_to_number(invType, vecArgs[2].c_str());
		WORD invPos;
		str_to_number(invPos, vecArgs[3].c_str());
		WORD clickCount;
		str_to_number(clickCount, vecArgs[4].c_str());
		LPITEM item = ch->GetItem(TItemPos(invType, invPos));
		if (!item)
			return;
		ch->OpenChest(item, clickCount);
	}
}
#endif

#ifdef __BUFFI_SUPPORT__
ACMD(do_buffi_costume_page)
{
	char arg[256];
	one_argument(argument, arg, sizeof(arg));
	if (!*arg)
		return;
	int iPageIdx;
	if (!str_to_number(iPageIdx, arg))
		return;
	ch->SetLookingBuffiPage(iPageIdx == 1 ? true : false);
}
#endif

#ifdef RENEWAL_PICKUP_AFFECT
ACMD(do_pickup_affect)
{
	
	CAffect* affect = ch->FindAffect(AFFECT_PICKUP_ENABLE);
	if (!affect)
	{
		affect = ch->FindAffect(AFFECT_PICKUP_DEACTIVE);
		if (!affect)
			return;
	}
	const int64_t duration = affect->lDuration - time(0);
	const bool isActive = affect->dwType == AFFECT_PICKUP_ENABLE;
	ch->RemoveAffect(affect);
	if (duration <= 0)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Affect is removed.");
		return;
	}
	ch->AddAffect(isActive ? AFFECT_PICKUP_DEACTIVE : AFFECT_PICKUP_ENABLE, POINT_NONE, 0, AFF_NONE, duration, 0, 0, false);
}
#endif

ACMD(do_autoaffect)
{
	CAffect* affectDestroy = ch->FindAffect(AFFECT_AUTO_DESTROY);
	CAffect* affectSell = ch->FindAffect(AFFECT_AUTO_SELL);
	CAffect* affectDestroyDeactive = ch->FindAffect(AFFECT_AUTO_DESTROY_DEACTIVE);
	CAffect* affectSellDeactive = ch->FindAffect(AFFECT_AUTO_SELL_DEACTIVE);

	if (argument == nullptr || *argument == '\0')
	{
		if (affectSell)
		{
			const int64_t duration = affectSell->lDuration - time(0);
			ch->RemoveAffect(affectSell);
			ch->AddAffect(AFFECT_AUTO_SELL_DEACTIVE, POINT_NONE, 0, AFF_NONE, duration, 0, 0, false);
			ch->ChatPacket(CHAT_TYPE_INFO, "Auto vente désactivée.");
		}
		else if (affectSellDeactive)
		{
			const int64_t duration = affectSellDeactive->lDuration - time(0);
			ch->RemoveAffect(affectSellDeactive);
			ch->AddAffect(AFFECT_AUTO_SELL, POINT_NONE, 0, AFF_NONE, duration, 0, 0, false);
			ch->ChatPacket(CHAT_TYPE_INFO, "Auto vente activée.");
		}

		if (affectDestroy)
		{
			const int64_t duration = affectDestroy->lDuration - time(0);
			ch->RemoveAffect(affectDestroy);
			ch->AddAffect(AFFECT_AUTO_DESTROY_DEACTIVE, POINT_NONE, 0, AFF_NONE, duration, 0, 0, false);
			ch->ChatPacket(CHAT_TYPE_INFO, "Auto destruction désactivée.");
		}
		else if (affectDestroyDeactive)
		{
			const int64_t duration = affectDestroyDeactive->lDuration - time(0);
			ch->RemoveAffect(affectDestroyDeactive);
			ch->AddAffect(AFFECT_AUTO_DESTROY, POINT_NONE, 0, AFF_NONE, duration, 0, 0, false);
			ch->ChatPacket(CHAT_TYPE_INFO, "Auto destruction activée.");
		}
	}
	else
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "autoaffect");
	}
}

#ifdef ENABLE_EVENT_MANAGER
ACMD(do_event_manager)
{
	std::vector<std::string> vecArgs;
	split_argument(argument, vecArgs);
	if (vecArgs.size() < 2) { return; }
	else if (vecArgs[1] == "info")
	{
		CHARACTER_MANAGER::Instance().SendDataPlayer(ch);
	}
	else if (vecArgs[1] == "remove")
	{
		if (!ch->IsGM())
			return;

		if (vecArgs.size() < 3) { 
			
			ch->ChatPacket(CHAT_TYPE_INFO, "put the event index!!");
			return; 
		}

		BYTE removeIndex;
		str_to_number(removeIndex, vecArgs[2].c_str());

		if(CHARACTER_MANAGER::Instance().CloseEventManuel(removeIndex))
			ch->ChatPacket(CHAT_TYPE_INFO, "successfuly remove!");
		else
			ch->ChatPacket(CHAT_TYPE_INFO, "dont has any event!");
	}
	else if (vecArgs[1] == "update")
	{
		if (!ch->IsGM())
			return;
		const BYTE subHeader = EVENT_MANAGER_UPDATE;
		//db_clientdesc->DBPacketHeader(HEADER_GD_EVENT_MANAGER, 0, sizeof(BYTE));
		//db_clientdesc->Packet(&subHeader, sizeof(BYTE));
		db_clientdesc->DBPacket(HEADER_GD_EVENT_MANAGER, 0, &subHeader, sizeof(BYTE));

		ch->ChatPacket(CHAT_TYPE_INFO, "successfully update!");
	}
	else if (vecArgs[1] == "reload_metin_ev")
	{
		if (!ch->IsGM())
			return;

		char szEvMetinstonesFileName[256];
		snprintf(szEvMetinstonesFileName, sizeof(szEvMetinstonesFileName),
				 "%s/ev_metinstones.txt", LocaleService_GetBasePath().c_str());

		if (CMobManager::instance().LoadEVMetinStones(szEvMetinstonesFileName))
			ch->ChatPacket(CHAT_TYPE_INFO, "Fichier ev_metinstones.txt rechargé !");
		else
			ch->ChatPacket(CHAT_TYPE_INFO, "Erreur lors du chargement du fichier !");

	}
}
#endif

#ifdef ENABLE_SKILL_SELECT_FEATURE
ACMD(do_selectskill_open)
{
	if (!ch)
		return;
	
	if (ch->GetSkillGroup())
		return;
	
	ch->ChatPacket(CHAT_TYPE_COMMAND, "selectskill_open");
}
ACMD(do_selectskill_select)
{
	if (!ch)
		return;
	
	if (ch->GetSkillGroup())
		return;
	
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));
	if (!*arg1)
		return;
	
	BYTE skill_group = 0;
	str_to_number(skill_group, arg1);
	if (skill_group)
	{
		ch->SetSkillGroup(skill_group);
		ch->ClearSkill();
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("skill_path_selected"));
		ch->UpdatePacket();
	}
}
#endif

#ifdef __AUTO_SKILL_READER__
ACMD(do_auto_skill_reader)
{
	std::vector<std::string> vecArgs;
	split_argument(argument, vecArgs);
	if (vecArgs.size() < 2)
	{
		return;
	}
	else if (vecArgs[1] == "status")
	{
		if (vecArgs.size() < 4)
		{
			return;
		}
		BYTE skillIdx, status;
		if (!str_to_number(skillIdx, vecArgs[2].c_str()) || !str_to_number(status, vecArgs[3].c_str()))
		{
			return;
		}
		ch->GetAutoSkill(skillIdx, status ? true : false);
	}
}
#endif

#if defined(__GAME_OPTION_ESCAPE__)
ACMD(do_escape)
{
	if (ch->IsDead() || ch->IsPolymorphed())
		return;

	if (ch->GetEscapeCooltime() > thecore_pulse() && !ch->IsGM())
		return;

	const BYTE bEmpire = ch->GetEmpire();
	const long lMapIndex = ch->GetMapIndex();
	const PIXEL_POSITION& rkPos = ch->GetXYZ();

	const LPSECTREE_MAP pSectreeMap = SECTREE_MANAGER::instance().GetMap(lMapIndex);
	if (pSectreeMap == nullptr)
	{
		ch->WarpSet(g_start_position[bEmpire][0], g_start_position[bEmpire][1]);
		return;
	}

	const LPSECTREE pSectree = pSectreeMap->Find(rkPos.x, rkPos.y);
	const DWORD dwAttr = pSectree->GetAttribute(rkPos.x, rkPos.y);

	int iEscapeDistance = quest::CQuestManager::instance().GetEventFlag("escape_distance");
	iEscapeDistance = (iEscapeDistance > 0) ? iEscapeDistance : 300;

	int iEscapeCooltime = quest::CQuestManager::instance().GetEventFlag("escape_cooltime");
	iEscapeCooltime = (iEscapeCooltime > 0) ? iEscapeCooltime : 10;

	if (IS_SET(dwAttr, ATTR_BLOCK /*| ATTR_OBJECT*/))
	{
		/*
		* NOTE : If an object doesn't have a blocked area, players can still be blocked if they get inside it.
		* The problem is that bridges are treated as objects too, and we don't want players to use the escape feature through them.
		* The tricky part is figuring out whether a specific object is a bridge or not.
		* In the current state, we are only checking blocked areas.
		*
		* 2021.01.17.Owsap
		*/

		PIXEL_POSITION kNewPos;
		if (SECTREE_MANAGER::instance().GetRandomLocation(lMapIndex, kNewPos, rkPos.x, rkPos.y, iEscapeDistance))
		{
			char szBuf[255 + 1];
			snprintf(szBuf, sizeof(szBuf), "%ld, (%d, %d) -> (%d, %d)",
				lMapIndex, rkPos.x, rkPos.y, kNewPos.x, kNewPos.y);
			LogManager::instance().CharLog(ch, lMapIndex, "ESCAPE", szBuf);

			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You have successfully freed yourself."));
			ch->Show(lMapIndex, kNewPos.x, kNewPos.y, rkPos.z);
		}
		else
		{
			char szBuf[255 + 1];
			snprintf(szBuf, sizeof(szBuf), "%ld, (%d, %d) -> EMPIRE START POSITION",
				lMapIndex, rkPos.x, rkPos.y);
			LogManager::instance().CharLog(ch, lMapIndex, "ESCAPE", szBuf);

			ch->WarpSet(g_start_position[bEmpire][0], g_start_position[bEmpire][1]);
		}
	}

	ch->SetEscapeCooltime(thecore_pulse() + PASSES_PER_SEC(10));
}
#endif

ACMD (do_sort_items)
{
	// if (ch->IsDead() || ch->GetExchange() || ch->IsShopping() || ch->IsOpenSafebox() || ch->IsCubeOpen())
	if (ch->IsDead() || ch->GetExchange() || ch->IsOpenSafebox() || ch->IsCubeOpen())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("CANT_SORT_NOW"));
		return;
	}
   
	int lastSortInventoryPulse = ch->GetSortInventoryPulse();
	int currentPulse = thecore_pulse();
   
	if (lastSortInventoryPulse > currentPulse) {
		int deltaInSeconds = ((lastSortInventoryPulse / PASSES_PER_SEC(1)) - (currentPulse / PASSES_PER_SEC(1)));
		int minutes = deltaInSeconds / 60;
		int seconds = (deltaInSeconds - (minutes * 60));
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("WAIT_BEFORE_SORT %d"),seconds);
		return;
	}
   
	for (int i = 0; i < INVENTORY_MAX_NUM; ++i)
	{
		LPITEM item = ch->GetInventoryItem(i);
	   
		if(!item)
			continue;
	   
		if(item->isLocked())
			continue;
	   
		if(item->GetCount() == ITEM_MAX_COUNT)
			continue;
	   
		if (item->IsStackable() && !IS_SET(item->GetAntiFlag(), ITEM_ANTIFLAG_STACK))
		{
			for (int j = i + 1; j < INVENTORY_MAX_NUM; ++j)
			{
				LPITEM item2 = ch->GetInventoryItem(j);
			   
				if(!item2)
					continue;
			   
				if(item2->isLocked())
					continue;
   
				if (item2->GetVnum() == item->GetVnum())
				{
					bool bStopSockets = false;
				   
					for (int k = 0; k < ITEM_SOCKET_MAX_NUM; ++k)
					{
						if (item2->GetSocket(k) != item->GetSocket(k))
						{
							bStopSockets = true;
							break;
						}
					}
				   
					if(bStopSockets)
						continue;
   
					int bAddCount = MIN(ITEM_MAX_COUNT - item->GetCount(), item2->GetCount());
   
					item2->SetCount(item2->GetCount() - bAddCount);
					item->SetCount(item->GetCount() + bAddCount);
				   
					continue;
				}
			}
		}
	}
   
	ch->SetNextSortInventoryPulse(thecore_pulse() + PASSES_PER_SEC(3));
}


ACMD (do_sort_special_storage)
{
	// if (ch->IsDead() || ch->GetExchange() || ch->IsShopping() || ch->IsOpenSafebox() || ch->IsCubeOpen())
	if (ch->IsDead() || ch->GetExchange() || ch->IsOpenSafebox() || ch->IsCubeOpen())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("CANT_SORT_NOW"));
		return;
	}

	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
		return;
	
	BYTE inventory = 0;
	str_to_number(inventory, arg1);

	int lastSortSpecialStoragePulse = ch->GetSortSpecialStoragePulse();
	int currentPulse = thecore_pulse();
   
	if (lastSortSpecialStoragePulse > currentPulse)
	{
		int deltaInSeconds = ((lastSortSpecialStoragePulse / PASSES_PER_SEC(1)) - (currentPulse / PASSES_PER_SEC(1)));
		int minutes = deltaInSeconds / 60;
		int seconds = (deltaInSeconds - (minutes * 60));
 
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("WAIT_BEFORE_SORT %d"),seconds);
		return;
	}
	
	WORD wSpecialInventoryStart = SKILL_BOOK_INVENTORY_SLOT_START;
	WORD wSpecialInventorySize = SKILL_BOOK_INVENTORY_MAX_NUM;
	
	WORD wSortStart = wSpecialInventoryStart + (wSpecialInventorySize * inventory);
	WORD wSortEnd = wSortStart + wSpecialInventorySize;
	std::vector<LPITEM> items;
	
	LPITEM item;
	for (int i = wSortStart; i < wSortEnd; i++)
	{
		if (!(item = ch->GetInventoryItem(i)))
			continue;
		
		if (item->isLocked())
			continue;
		
		item->RemoveFromCharacter();
		WORD wCount = item->GetCount();
		
		for (LPITEM item2 : items)
		{
			if (item2->GetVnum() == item->GetVnum())
			{
				int j;
	
				for (j = 0; j < ITEM_SOCKET_MAX_NUM; ++j)
					if (item2->GetSocket(j) != item->GetSocket(j))
						break;
	
				if (j != ITEM_SOCKET_MAX_NUM)
					continue;
			
				WORD wCount2 = MIN(ITEM_MAX_COUNT - item2->GetCount(), wCount);
				wCount -= wCount2;
			
				item2->SetCount(item2->GetCount() + wCount2);
				
				if (wCount == 0)
					M2_DESTROY_ITEM(item);
			}
		}
		
		if (wCount != 0)
		{
			item->SetCount(wCount);
			items.push_back(item);
		}
	}
	
	std::sort(items.begin(), items.end(), [](const auto& a, const auto& b) {
		return a->GetVnum() < b->GetVnum();
	});
	
	int index = wSortStart;
	for (int i = 0; i < items.size(); i++)
	{
		LPITEM item = items[i];
		while (ch->GetInventoryItem(index))
			index++;
		
		item->AddToCharacter(ch, TItemPos(INVENTORY, index));
	}
 
	ch->SetNextSortSpecialStoragePulse(thecore_pulse() + PASSES_PER_SEC(3));
}

#ifdef __SPIN_WHEEL__
ACMD(do_spin_wheel)
{
	std::vector<std::string> vecArgs;
	split_argument(argument, vecArgs);
	if (vecArgs.size() < 2) { return; }
	else if (vecArgs[1] == "spin")
	{
		if (ch->IsHack() || !ch->CanHandleItem() || ch->GetQuestFlag("spin_wheel.count") < 50 || quest::CQuestManager::instance().GetEventFlag("spin_wheel") != 1)
			return;
		ch->SetQuestFlag("spin_wheel.count", 0);
		ch->ChatPacket(CHAT_TYPE_COMMAND, "SetSpinWheel 0 1");

		struct spinItem
		{
			BYTE rareType;
			DWORD itemIdx;
			WORD itemCount;
			spinItem(const BYTE _rareType, const DWORD _itemIdx, const WORD _itemCount) : rareType(_rareType), itemIdx(_itemIdx), itemCount(_itemCount) {}
			spinItem() {}
		};
		struct spinStruct
		{
			WORD wStartLevel, wEndLevel;
			std::vector<spinItem> vecItems;
			spinItem jackPotItem;
			spinStruct(const WORD _wStartLevel, const WORD _wEndLevel, const std::vector<spinItem>& _vecItems, const spinItem& _jackPotItem) : wStartLevel(_wStartLevel), wEndLevel(_wEndLevel), vecItems(_vecItems), jackPotItem(){
				thecore_memcpy(&jackPotItem, &_jackPotItem, sizeof(jackPotItem));
			}
		};

		const static std::vector<spinStruct> vecSpinData = {
			spinStruct(
				1, 
				75, 
				{
					spinItem(0, 50255, 2), // Cor Draconis
					spinItem(1, 50255, 3), // Cor Draconis
					spinItem(2, 50255, 4), // Cor Draconis
					spinItem(3, 85000, 1), // Tissu Fin
					spinItem(0, 91115, 5), // Parchemin de création
					spinItem(1, 91115, 10), // Parchemin de création
					spinItem(2, 91115, 20), // Parchemin de création
					spinItem(0, 25040, 1), // Parchemin de bénédiction
					spinItem(1, 25040, 2), // Parchemin de bénédiction
					spinItem(2, 25040, 3), // Parchemin de bénédiction
					spinItem(1, 90080, 5), // Pierre de raffinement
					spinItem(2, 90080, 10), // Pierre de raffinement
					spinItem(0, 71084, 50), // Objet enchanté
					spinItem(1, 71084, 100), // Objet enchanté
					spinItem(2, 71084, 150), // Objet enchanté
					spinItem(3, 80012, 1), // Bon de DC
					spinItem(3, 91105, 1), // Enchantement rare
					spinItem(3, 49324, 1) // Chasseur auto
				},
				spinItem(4, 90117, 1)
			),
			spinStruct(
				76,
				105,
				{
					spinItem(0, 91116, 5), // Parchemin de création
					spinItem(1, 91116, 10), // Parchemin de création
					spinItem(2, 91116, 20), // Parchemin de création
					spinItem(0, 50255, 2), // Cor Draconis
					spinItem(1, 50255, 4), // Cor Draconis
					spinItem(2, 50255, 6), // Cor Draconis
					spinItem(0, 25040, 1), // Parchemin de bénédiction
					spinItem(1, 25040, 2), // Parchemin de bénédiction
					spinItem(2, 25040, 3), // Parchemin de bénédiction
					spinItem(0, 71084, 50), // Objet enchanté
					spinItem(1, 71084, 100), // Objet enchanté
					spinItem(2, 71084, 150), // Objet enchanté
					spinItem(0, 90428, 1), // Fragment d'énergie rouge
					spinItem(1, 90428, 2), // Fragment d'énergie rouge
					spinItem(2, 90428, 3), // Fragment d'énergie rouge
					spinItem(1, 90081, 3), // Pierre de raffinement avancée
					spinItem(2, 90081, 6), // Pierre de raffinement avancée
					spinItem(2, 90102, 1), // Coffre de l'obscurité
					spinItem(3, 85000, 1), // Tissu Fin
					spinItem(3, 80012, 1), // Bon de DC
					spinItem(3, 91105, 1), // Enchantement rare
					spinItem(3, 49324, 1) // Chasseur auto
				},
				spinItem(4, 100701, 1)
			),
			// spinStruct(
				// 106,
				// 120,
				// {
					// spinItem(0, 51501, 1), spinItem(1, 51501, 2), spinItem(1, 51501, 4), spinItem(1, 51501, 6), spinItem(1, 51501, 8), spinItem(2, 51501, 10), spinItem(2, 51501, 12), spinItem(2, 51501, 14)
				// },
				// spinItem(3, 71072, 1)
			// ),
			// spinStruct(
				// 105,
				// 120,
				// {
					// spinItem(0, 51501, 1), spinItem(1, 51501, 2), spinItem(1, 51501, 4), spinItem(1, 51501, 6), spinItem(1, 51501, 8), spinItem(2, 51501, 10), spinItem(2, 51501, 12), spinItem(2, 51501, 14)
				// },
				// spinItem(3, 71073, 1)
			// ),
		};

		for (auto it = vecSpinData.begin(); it != vecSpinData.end(); ++it)
		{
			const spinStruct& spinData = *it;
			if (ch->GetLevel() >= spinData.wStartLevel && ch->GetLevel() <= spinData.wEndLevel)
			{
				DWORD selectedItemIdx = 0, selectedItemCount = 0;

				if (number(1, 500) == 1)
				{
					selectedItemIdx = spinData.jackPotItem.itemIdx;
					selectedItemCount = spinData.jackPotItem.itemCount;
				}
				else
				{
					std::vector<const spinItem*> weightedItems;

					for (const auto& item : spinData.vecItems)
					{
						int weight = 1;

						switch (item.rareType)
						{
							case 0: weight = 50; break; // commun
							case 1: weight = 30; break; // rare
							case 2: weight = 17; break; // épique
							case 3: weight = 3;  break; // légendaire
							default: weight = 1; break;
						}

						for (int i = 0; i < weight; ++i)
							weightedItems.push_back(&item);
					}

					if (!weightedItems.empty())
					{
						const spinItem* selected = weightedItems[number(0, weightedItems.size() - 1)];
						selectedItemIdx = selected->itemIdx;
						selectedItemCount = selected->itemCount;
					}
				}
				// else
				// {
					// const WORD idx = spinData.vecItems.size() <= 1 ? 0 : number(0, spinData.vecItems.size() - 1);
					// selectedItemIdx = spinData.vecItems[idx].itemIdx;
					// selectedItemCount = spinData.vecItems[idx].itemCount;
				// }

				std::string cmd("");
				for (BYTE j = 0; j < spinData.vecItems.size(); ++j)
				{
					cmd += std::to_string(spinData.vecItems[j].rareType);
					cmd += "|";
					cmd += std::to_string(spinData.vecItems[j].itemIdx);
					cmd += "|";
					cmd += std::to_string(spinData.vecItems[j].itemCount);
					cmd += "?";
				}

				cmd += std::to_string(spinData.jackPotItem.rareType);
				cmd += "|";
				cmd += std::to_string(spinData.jackPotItem.itemIdx);
				cmd += "|";
				cmd += std::to_string(spinData.jackPotItem.itemCount);

				if (cmd == "")
					cmd = "-";
				ch->ChatPacket(CHAT_TYPE_COMMAND, "SetSpinReward %u %u %s", selectedItemIdx, selectedItemCount, cmd.c_str());
				ch->SetProtectTime("spint_itemidx", selectedItemIdx);
				ch->SetProtectTime("spint_itemcount", selectedItemCount);
				return;
			}
		}
	}
	else if (vecArgs[1] == "ani_done")
	{
		if (!ch->GetProtectTime("spint_itemidx") || !ch->GetProtectTime("spint_itemcount"))
			return;
		ch->AutoGiveItem(ch->GetProtectTime("spint_itemidx"), ch->GetProtectTime("spint_itemcount"));
		ch->SetProtectTime("spint_itemidx", 0);
		ch->SetProtectTime("spint_itemcount", 0);
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Successfuly gived spin reward."));
	}
}
#endif

ACMD(do_remove_affect)
{
	std::vector<std::string> vecArgs;
	split_argument(argument, vecArgs);
	if (vecArgs.size() < 2) { return; }
	DWORD affect = 0;
	str_to_number(affect, vecArgs[1].c_str());
	if (AFFECT_POLYMORPH == affect)
	{
		if (!ch->IsPolymorphed())
			return;
		ch->SetPolymorph(0);
	}

	if (AFFECT_CRYSTAL == affect
		|| AFFECT_PICKUP_ENABLE == affect
		|| AFFECT_PICKUP_DEACTIVE == affect
		|| AFFECT_AUTO_DESTROY == affect
		|| AFFECT_AUTO_DESTROY_DEACTIVE == affect
		|| AFFECT_AUTO_SELL == affect
		|| AFFECT_AUTO_SELL_DEACTIVE == affect
		|| AFFECT_AUTO_METIN_FARM == affect
		|| AFFECT_BLESSING_ENABLE == affect
		|| AFFECT_DS_SET == affect
		|| AFFECT_POISON == affect
		|| AFFECT_STUN == affect
		|| AFFECT_SLOW == affect
		|| AFFECT_FIRE == affect
		|| 66 == affect
	)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("This affect can't be removed."));
		return;
	}

	if(ch->FindAffect(affect))
		ch->RemoveAffect(affect);
}

#ifdef __SKILL_TREE__
ACMD(do_skill_tree)
{
	std::vector<std::string> vecArgs;
	split_argument(argument, vecArgs);
	if (vecArgs.size() < 2) { return; }
	else if (vecArgs[1] == "status")
	{
		if (vecArgs.size() < 3) { return; }
		BYTE bStatus;
		if (!str_to_number(bStatus, vecArgs[2].c_str()))
			return;
		ch->SkillTreeSetStatus(bStatus ? true : false);
	}
	else if (vecArgs[1] == "refine")
	{
		if (vecArgs.size() < 4) { return; }
		BYTE bSkillIdx, bRefineType;
		if (!str_to_number(bSkillIdx, vecArgs[2].c_str()) || !str_to_number(bRefineType, vecArgs[3].c_str()))
			return;
		ch->SkillTreeRefine(bSkillIdx, bRefineType ? true : false);
	}
	else if (vecArgs[1] == "refill")
	{
		ch->SkillTreeRefill();
	}
}
#endif

#ifdef __LEADERSHIP__BONUS__
#include "party.h"
ACMD(do_leadership_bonus)
{
	char arg1[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
		return;

	BYTE bRole = 0;
	str_to_number(bRole, arg1);

	if (!ch->GetDesc() || !ch->CanWarp() || !ch->IsLoadedAffect())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "You need to wait 10 seconds before using this command.");
		return;
	}
	
	if (ch->GetParty())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "You cant make this while party.");
		return;
	}
	
	if (ch->GetLeadershipSkillLevel() == 0)
		return;
	
	if (ch->GetQuestFlag("wait_leadership") > get_global_time())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Wait few seconds to using again this command.");
		return;
	}
	
	ch->SetQuestFlag("wait_leadership", get_global_time() + 2);

	int iBonus = 0;
	float k = (float) ch->GetSkillPowerByLevel( MIN(SKILL_MAX_LEVEL, ch->GetLeadershipSkillLevel() ) )/ 100.0f;
	
	int iPointActived = 0;
	
	CAffect* aff = ch->FindAffect(AFF_LEADERSHIP);
	if (aff)
	{
		iPointActived = aff->bApplyOn;
	}

	ch->PointChange(POINT_PARTY_ATTACKER_BONUS, -ch->GetPoint(POINT_PARTY_ATTACKER_BONUS));
	ch->PointChange(POINT_PARTY_TANKER_BONUS, -ch->GetPoint(POINT_PARTY_TANKER_BONUS));
	ch->PointChange(POINT_PARTY_BUFFER_BONUS, -ch->GetPoint(POINT_PARTY_BUFFER_BONUS));
	ch->PointChange(POINT_PARTY_SKILL_MASTER_BONUS, -ch->GetPoint(POINT_PARTY_SKILL_MASTER_BONUS));
	ch->PointChange(POINT_PARTY_DEFENDER_BONUS, -ch->GetPoint(POINT_PARTY_DEFENDER_BONUS));
	ch->PointChange(POINT_PARTY_HASTE_BONUS, -ch->GetPoint(POINT_PARTY_HASTE_BONUS));
	ch->ComputeBattlePoints();

	ch->SetPoint(POINT_PARTY_ATTACKER_BONUS, 0);
	ch->SetPoint(POINT_PARTY_TANKER_BONUS, 0);
	ch->SetPoint(POINT_PARTY_BUFFER_BONUS, 0);
	ch->SetPoint(POINT_PARTY_SKILL_MASTER_BONUS, 0);
	ch->SetPoint(POINT_PARTY_DEFENDER_BONUS, 0);
	ch->SetPoint(POINT_PARTY_HASTE_BONUS, 0);

	ch->RemoveAffect(AFF_LEADERSHIP);
	ch->ComputePoints();
	
	switch(bRole)
	{
		case 1:
			{
				if (iPointActived == POINT_PARTY_ATTACKER_BONUS)
					break;
				
				iBonus = (int)(10 + 60 * k);
				ch->AddAffect(AFF_LEADERSHIP, POINT_PARTY_ATTACKER_BONUS, iBonus, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);
			}
			break;

		case 2:
			{
				if (iPointActived == POINT_PARTY_TANKER_BONUS)
					break;
				
				iBonus = (int)(50 + 1450 * k);

				ch->AddAffect(AFF_LEADERSHIP, POINT_PARTY_TANKER_BONUS, iBonus, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);
			}
			break;
		
		case 3:
			{
				if (iPointActived == POINT_PARTY_BUFFER_BONUS)
					break;
				
				iBonus = (int)(5 + 45 * k);

				ch->AddAffect(AFF_LEADERSHIP, POINT_PARTY_BUFFER_BONUS, iBonus, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);
			}
			break;
			
		case 4:
			{
				if (iPointActived == POINT_PARTY_SKILL_MASTER_BONUS)
					break;
				
				iBonus = (int)(25 + 600 * k);

				ch->AddAffect(AFF_LEADERSHIP, POINT_PARTY_SKILL_MASTER_BONUS, iBonus, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);
			}
			break;
			
		case 5:
			{
				if (iPointActived == POINT_PARTY_HASTE_BONUS)
					break;
				
				iBonus = (int)(1 + 5 * k);

				ch->AddAffect(AFF_LEADERSHIP, POINT_PARTY_HASTE_BONUS, iBonus, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);
			}
			break;
			
		case 6:
			{
				if (iPointActived == POINT_PARTY_DEFENDER_BONUS)
					break;
				
				iBonus = (int)(5 + 30 * k);

				ch->AddAffect(AFF_LEADERSHIP, POINT_PARTY_DEFENDER_BONUS, iBonus, AFF_NONE, INFINITE_AFFECT_DURATION, 0, false);
			}
			break;
			
		default:
		{
			break;
		}
	}
	
	ch->ComputePoints();
	ch->PointsPacket();
}
#endif

#ifdef __BATTLE_PASS__
ACMD(do_battle_pass_renewal)
{
	char arg1[256], arg2[256];
	one_argument(argument, arg1, sizeof(arg1));

	if (!*arg1)
		return;

	if (!strcmp(arg1, "request"))
	{
		ch->RequestPacketBattlePass();
	}
	else if (!strcmp(arg1, "skip"))
	{
		two_arguments(argument, arg1, sizeof(arg1), arg2, sizeof(arg2));
		// if (!*arg2)
			// return;
		if (!*arg2) {
			ch->ChatPacket(CHAT_TYPE_INFO, "Usage: /battle_pass_renewal skip <mission_id>");
			sys_log(0, "BP_SKIP_CMD: missing mission_id");
			return;
		}

		int iUniqueMissionID = 0;
		str_to_number(iUniqueMissionID, arg2);
		
		int have = ch->CountSpecifyItem(ITEM_VNUM_BATTLE_PASS_SKIP_MISSION);
		sys_log(0, "BP_SKIP_CMD: pid=%d uid=%d have_skip_items=%d", ch->GetPlayerID(), iUniqueMissionID, have);

		if (have < 1) {
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous n'avez pas l'item nécessaire."));
			sys_log(0, "BP_SKIP_CMD: fail -> no skip item");
			return;
		}

		bool ret = ch->SkipMissionBattlePass(iUniqueMissionID);
		sys_log(0, "BP_SKIP_CMD: result uid=%d ret=%d", iUniqueMissionID, (int)ret);

		if (ret) {
			ch->RemoveSpecifyItem(ITEM_VNUM_BATTLE_PASS_SKIP_MISSION, 1);
			ch->ChatPacket(CHAT_TYPE_INFO, "Mission %d passée.", iUniqueMissionID);
		} else {
			ch->ChatPacket(CHAT_TYPE_INFO, "Impossible de passer la mission %d. (voir logs)", iUniqueMissionID);
    }
	}
	else if (!strcmp(arg1, "collect"))
	{
		// @fixme150 BEGIN
		if (quest::CQuestManager::instance().GetPCForce(ch->GetPlayerID())->IsRunning() == true)
		{
			ch->ChatPacket(CHAT_TYPE_INFO, "[LS;1462]");
			return;
		}
		// @fixme150 END

		if (ch->IsWarping())
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous ne pouvez pas récupérer la récompense pendant une téléportation."));
			return;
		}

		if (ch->IsDead())
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous ne pouvez pas récupérer la récompense quand vous êtes mort."));
			return;
		}
		
		if (!ch->IsLoadedAffect() || !ch->IsItemLoaded())
			return;

		ch->CollectBattlePassRewards();
	}
	else if (!strcmp(arg1, "cooldown_5min"))
	{
		const int delta = 5 * 60;
		time_t now = get_global_time();

		// 1) MAJ EN MEMOIRE (sans accéder aux membres protégés)
		const auto& missions = CHARACTER_MANAGER::Instance().GetBattlePassVecMInfo();
		for (const auto& m : missions)
		{
			if (auto p = ch->GetMissionBattlePass(m.iUniqueMissionID))
				if (p->status > 0) // mission validée en attente de reset
					p->iCooldownTimeRepeat = now + delta;
		}

		// 2) RÉÉCRITURE DU FICHIER (on reproduit toutes les lignes)
		char file_name[256+1], tmp_name[256+1];
		snprintf(file_name, sizeof(file_name), "share/battle_pass/pid_%d.txt", ch->GetPlayerID());
		snprintf(tmp_name,  sizeof(tmp_name),  "share/battle_pass/pid_%d.tmp", ch->GetPlayerID());

		FILE* fr = fopen(file_name, "r");
		if (!fr) {
			ch->ChatPacket(CHAT_TYPE_INFO, "BP: fichier introuvable.");
			return;
		}
		FILE* fw = fopen(tmp_name, "w");
		if (!fw) {
			fclose(fr);
			ch->ChatPacket(CHAT_TYPE_INFO, "BP: impossible d'écrire le fichier.");
			return;
		}

		char line[256];
		const char* delim = " \t\r\n";
		while (fgets(line, sizeof(line), fr))
		{
			if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') {
				fputs(line, fw);
				continue;
			}

			// On tokenize la ligne
			char *saveptr = nullptr;
			char *tok = strtok_r(line, delim, &saveptr);
			if (!tok) { fputs("\n", fw); continue; }

			// Re-émet les lignes dans un format canonique
			if (!strcmp(tok, "MISSION")) {
				int id=0, count=0, status=0, cd=0;
				if (char* v = strtok_r(nullptr, delim, &saveptr)) str_to_number(id, v);
				if (char* v = strtok_r(nullptr, delim, &saveptr)) str_to_number(count, v);
				if (char* v = strtok_r(nullptr, delim, &saveptr)) str_to_number(status, v);
				if (char* v = strtok_r(nullptr, delim, &saveptr)) str_to_number(cd, v);

				// si validée, force le cooldown à now+delta
				if (status > 0) cd = (int)(now + delta);

				fprintf(fw, "MISSION\t%d\t%d\t%d\t%d\n", id, count, status, cd);
			}
			else if (!strcmp(tok, "ITEM_REWARD")) {
				int v=0; if (char* p = strtok_r(nullptr, delim, &saveptr)) str_to_number(v, p);
				fprintf(fw, "ITEM_REWARD\t%d\n", v);
			}
			else if (!strcmp(tok, "PREMIUM")) {
				int v=0; if (char* p = strtok_r(nullptr, delim, &saveptr)) str_to_number(v, p);
				fprintf(fw, "PREMIUM\t%d\n", v);
			}
			else if (!strcmp(tok, "LEVEL")) {
				int v=0; if (char* p = strtok_r(nullptr, delim, &saveptr)) str_to_number(v, p);
				fprintf(fw, "LEVEL\t%d\n", v);
			}
			else if (!strcmp(tok, "EXPERIENCE")) {
				int v=0; if (char* p = strtok_r(nullptr, delim, &saveptr)) str_to_number(v, p);
				fprintf(fw, "EXPERIENCE\t%d\n", v);
			}
			else if (!strcmp(tok, "MONTH_ACTIVATED")) {
				int v=0; if (char* p = strtok_r(nullptr, delim, &saveptr)) str_to_number(v, p);
				fprintf(fw, "MONTH_ACTIVATED\t%d\n", v);
			}
			else if (!strcmp(tok, "COINS")) {
				int v=0; if (char* p = strtok_r(nullptr, delim, &saveptr)) str_to_number(v, p);
				fprintf(fw, "COINS\t%d\n", v);
			}
			else {
				// token inconnu : on ignore proprement
			}
		}
		fclose(fr);
		fclose(fw);

		// Remplace l'ancien fichier
		remove(file_name);
		rename(tmp_name, file_name);

		ch->ChatPacket(CHAT_TYPE_INFO, "Tous les cooldowns BP ont été mis à 5 minutes.");
		ch->RequestPacketBattlePass();
	}

}
#endif

#include <cstdio>   // snprintf
#include <algorithm>

namespace {
     static inline void SecToHM(int sec, char* out, size_t outsz)
     {
         if (sec < 0) sec = 0;
         int h = sec / 3600;
         int m = (sec % 3600) / 60;
         std::snprintf(out, outsz, "%dh%02d", h, m);
     }
}

#if defined(__AUTOMATIC_HUNTING_SYSTEM__)
ACMD(do_auto_onoff)
{
	char arg1[256], arg2[256], arg3[256], arg4[256], arg5[256], arg6[256], arg7[256];
	one_argument(one_argument(one_argument(one_argument(one_argument(one_argument(one_argument(argument,
		arg1, sizeof(arg1)), arg2, sizeof(arg2)), arg3, sizeof(arg3)), arg4, sizeof(arg4)),
		arg5, sizeof(arg5)), arg6, sizeof(arg6)), arg7, sizeof(arg7));

	if (!*arg1 || !*arg2 || !*arg3 || !*arg4 || !*arg5 || !*arg6 || !*arg7)
		return;

	uint8_t uiStart, uiAttack, uiRange, uiPotion, uiSkill, uiRestart, uiAttackStone;
	str_to_number(uiStart, arg1);
	str_to_number(uiAttack, arg2);
	str_to_number(uiRange, arg3);
	str_to_number(uiPotion, arg4);
	str_to_number(uiSkill, arg5);
	str_to_number(uiRestart, arg6);
	str_to_number(uiAttackStone, arg7);

#ifdef USE_DAY_CHANGE_MGR
	const int today = CDayChangeMgr::Instance().GetTodayNum();
#else
	const int today = GetTodayNum();
#endif
	const int lastDay = ch->GetAutoHuntLastDay();

	bool bAutoUse = false;

	if (static_cast<bool>(uiStart) && ch->IsDead())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Auto-chasse indisponible en etat mort.");
		ch->ChatPacket(CHAT_TYPE_COMMAND, "auto_onoff 0");
		return;
	}

#ifdef USE_AUTOMATIC_HUNTING_RENEWED
	bAutoUse = static_cast<bool>(uiStart);

	if (bAutoUse)
	{
		if (today != lastDay)
		{
			ch->SetAutoHuntLastDay(today);
			ch->SetAutoHuntUsedTime(0);
		}

		const int limitRecalc = ch->GetDailyAutoHuntLimit();
		const int usedRecalc  = ch->GetAutoHuntUsedTime();
		const int leftRecalc  = std::max(0, limitRecalc - usedRecalc);

#ifdef USE_PREMIUM_AFFECT
// const bool isPrem = ch->FindAffect(AFFECT_PREMIUM_USER) != nullptr;
#else
const bool isPrem = false;
#endif
		if (leftRecalc <= 0)
		{
			bAutoUse = false;
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("1575"));
		}
	}

	if (bAutoUse)
	{
		ch->SetAutoUseType(AUTO_ONOFF_START,   static_cast<bool>(uiStart));
		ch->SetAutoUseType(AUTO_ONOFF_ATTACK,  static_cast<bool>(uiAttack));
		ch->SetAutoUseType(AUTO_ONOFF_RANGE,   static_cast<bool>(uiRange));
		ch->SetAutoUseType(AUTO_ONOFF_POTION,  static_cast<bool>(uiPotion));
		ch->SetAutoUseType(AUTO_ONOFF_SKILL,   static_cast<bool>(uiSkill));
		ch->SetAutoUseType(AUTO_ONOFF_RESTART, static_cast<bool>(uiRestart));
		ch->SetAutoUseType(AUTO_ONOFF_ATTACK_STONE, static_cast<bool>(uiAttackStone));
	}
	else
	{
		for (uint8_t i = AUTO_ONOFF_START; i < AUTO_ONOFF_MAX; ++i)
			ch->SetAutoUseType(i, false);
	}
#else
	bAutoUse = static_cast<bool>(uiStart);
	ch->SetAutoUseType(AUTO_ONOFF_START,   static_cast<bool>(uiStart));
	ch->SetAutoUseType(AUTO_ONOFF_ATTACK,  static_cast<bool>(uiAttack));
	ch->SetAutoUseType(AUTO_ONOFF_RANGE,   static_cast<bool>(uiRange));
	ch->SetAutoUseType(AUTO_ONOFF_POTION,  static_cast<bool>(uiPotion));
	ch->SetAutoUseType(AUTO_ONOFF_SKILL,   static_cast<bool>(uiSkill));
	ch->SetAutoUseType(AUTO_ONOFF_RESTART, static_cast<bool>(uiRestart));
	ch->SetAutoUseType(AUTO_ONOFF_ATTACK_STONE, static_cast<bool>(uiAttackStone));
#endif

	if (bAutoUse)
	{
#ifdef USE_AUTOMATIC_HUNTING_RENEWED
		const int limit = ch->GetDailyAutoHuntLimit();
		const int left  = std::max(0, limit - ch->GetAutoHuntUsedTime());

		ch->RemoveAffect(AFFECT_AUTO_USE);

		if (left <= 0)
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("1575"));
			ch->ChatPacket(CHAT_TYPE_COMMAND, "auto_onoff 0");
		}
		else
		{
			ch->AddAffect(AFFECT_AUTO_USE, POINT_NONE, 0, AFFECT_AUTO, left, 0, true);

#ifdef USE_PREMIUM_AFFECT
        const bool isPremiumNow = ch->FindAffect(AFFECT_PREMIUM_USER);
#else
        const bool isPremiumNow = false;
#endif
        const int base     = isPremiumNow ? AUTO_HUNT_PREMIUM_LIMIT_SEC : AUTO_HUNT_FREE_LIMIT_SEC;
        const int itemPool = std::max(0, ch->GetAutoHuntExtraTime());
        const int total    = base + itemPool;
        const int used     = std::min(ch->GetAutoHuntUsedTime(), total);
        const int left2    = std::max(0, total - used);

        const int usedBase = std::min(used, base);
        const int usedPool = std::max(0, used - base);
        const int remBase  = std::max(0, base - usedBase);
        const int remPool  = std::max(0, itemPool - usedPool);

        char baseHM[16], poolHM[16], totalHM[16], usedHM[16], leftHM[16], remBaseHM[16], remPoolHM[16];
        SecToHM(base,     baseHM,     sizeof(baseHM));
        SecToHM(itemPool, poolHM,     sizeof(poolHM));
        SecToHM(total,    totalHM,    sizeof(totalHM));
        SecToHM(used,     usedHM,     sizeof(usedHM));
        SecToHM(left2,    leftHM,     sizeof(leftHM));
        SecToHM(remBase,  remBaseHM,  sizeof(remBaseHM));
        SecToHM(remPool,  remPoolHM,  sizeof(remPoolHM));

		}
#else
		ch->RemoveAffect(AFFECT_AUTO_USE);

		ch->AddAffect(AFFECT_AUTO_USE, POINT_NONE, 0, AFFECT_AUTO, INFINITE_AFFECT_DURATION, 0, true);
#endif
	}
	else
	{
		ch->RemoveAffect(AFFECT_AUTO_USE);
#ifdef USE_AUTOMATIC_HUNTING_RENEWED
		ch->SetQuestFlag("autohunt.used_sec", ch->GetAutoHuntUsedTime());
#endif
	}

#ifdef USE_AUTOMATIC_HUNTING_RENEWED
	ch->ChatPacket(CHAT_TYPE_COMMAND, "auto_onoff %u", bAutoUse ? 1 : 0);
	ch->ChatPacket(CHAT_TYPE_COMMAND, "autohunt_stat %d", ch->GetAutoHuntUsedTime());
	ch->ChatPacket(CHAT_TYPE_COMMAND, "autohunt_limit %d", ch->GetDailyAutoHuntLimit());
#else
	ch->ChatPacket(CHAT_TYPE_COMMAND, "auto_onoff %d", uiStart);
#endif
}
#endif

ACMD(do_worldboss_teleport)
{
	if (!ch)
		return;

	if (ch->IsDead() || ch->GetExchange() || ch->IsOpenSafebox() || ch->IsCubeOpen())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Impossible maintenant.");
		return;
	}

	std::string denyMsg;
	if (!CWorldBossManager::Instance().CanTeleportToWorldBoss(ch, &denyMsg))
	{
		if (!denyMsg.empty())
			ch->ChatPacket(CHAT_TYPE_INFO, "%s", denyMsg.c_str());
		return;
	}

	const int mapIndex = 99;
	const int x = 1177725;
	const int y = 409800;

	CWorldBossManager::Instance().RegisterTeleporter(ch);
	ch->WarpSet(x, y, mapIndex);
	ch->Stop();
}

ACMD(do_guild_mission_start)
{
	if (!ch)
		return;

	CGuild* g = ch->GetGuild();
	if (!g)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Pas de guilde.");
		return;
	}

	if (ch->GetPlayerID() != g->GetMasterPID())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Chef uniquement.");
		return;
	}

	char arg1[32], arg2[32], arg3[32];
	argument = one_argument(argument, arg1, sizeof(arg1));
	argument = one_argument(argument, arg2, sizeof(arg2));
	argument = one_argument(argument, arg3, sizeof(arg3));

	if (!*arg1 || !*arg2 || !*arg3)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Usage: guild_mission_start <type 0-5> <diff 0-2> <tier 0-3>");
		return;
	}

	uint32_t type = (uint32_t)strtoul(arg1, NULL, 10);
	uint32_t diff = (uint32_t)strtoul(arg2, NULL, 10);
	uint32_t tier = (uint32_t)strtoul(arg3, NULL, 10);

	if (type > 5 || diff > 2 || tier > 3)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Parametres invalides. (type 0-5 / diff 0-2 / tier 0-3)");
		return;
	}

	long long llCost = 0;
	if (diff == 0)
		llCost = 25000000LL;
	else if (diff == 1)
		llCost = 35000000LL;
	else
		llCost = 50000000LL;

	long long llGold = 0;
	try
	{
		llGold = (long long)ch->GetGold();
	}
	catch (...)
	{
		llGold = 0;
	}

	if (llGold < llCost)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Yang insuffisant. Cout: %lld.", llCost);
		return;
	}

	const CGuild::EGuildMissionStartResult r = g->MissionStartEx((uint8_t)type, (uint8_t)diff, (uint8_t)tier, ch);

	switch (r)
	{
		case CGuild::GMSR_OK:
		{
			ch->PointChange(POINT_GOLD, -llCost, true);
			break;
		}

		case CGuild::GMSR_ERR_ALREADY_ACTIVE:
			break;

		case CGuild::GMSR_ERR_ALREADY_COMPLETED_NOT_CLAIMED:
			break;

		case CGuild::GMSR_ERR_ALREADY_COMPLETED_CLAIMED:
			break;

		case CGuild::GMSR_ERR_NOT_MASTER:
			break;

		case CGuild::GMSR_ERR_INVALID_PARAMS:
			break;

		case CGuild::GMSR_ERR_BAD_TIER_DATA:
			break;

		case CGuild::GMSR_ERR_BAD_TYPE:
			break;

		default:
			break;
	}
}

ACMD(do_guild_mission_cancel)
{
	if (!ch)
		return;

	CGuild* g = ch->GetGuild();
	if (!g)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Pas de guilde.");
		return;
	}

	const CGuild::EGuildMissionCancelResult r = g->MissionCancelEx(ch);

	switch (r)
	{
		case CGuild::GMCR_OK:
			break;

		case CGuild::GMCR_ERR_NOT_MASTER:
			break;

		case CGuild::GMCR_ERR_NOTHING_TO_CANCEL:
			break;

		default:
			break;
	}
}

ACMD(do_guild_mission_claim)
{
	if (!ch)
		return;

	CGuild* g = ch->GetGuild();
	if (!g)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Pas de guilde.");
		return;
	}

	const CGuild::EGuildMissionClaimResult r = g->MissionClaimEx(ch);

	switch (r)
	{
		case CGuild::GMCLR_OK:
			break;

		case CGuild::GMCLR_ERR_NOT_MASTER:
			break;

		case CGuild::GMCLR_ERR_NOT_COMPLETED:
			break;

		case CGuild::GMCLR_ERR_ALREADY_CLAIMED:
			break;

		case CGuild::GMCLR_ERR_NO_REWARD:
			break;

		case CGuild::GMCLR_ERR_GIVE_FAILED:
			break;

		default:
			break;
	}
}

ACMD(do_giftcode)
{
	if (!ch)
		return;

	const char* arg = argument;
	while (arg && *arg == ' ')
		++arg;

	if (!arg || !*arg)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Usage: /giftcode CODE");
		return;
	}

	char code[65] = {0};
	{
		int j = 0;
		for (int i = 0; arg[i] && j < 64; ++i)
		{
			char c = arg[i];
			if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
				continue;
			code[j++] = c;
		}
		code[64] = '\0';
	}

	if ((int)strlen(code) < 4)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Code invalide.");
		return;
	}

	// anti spam 2s
	{
		static std::unordered_map<DWORD, DWORD> s_lastTry;
		DWORD now = get_dword_time();
		DWORD pid = ch->GetPlayerID();

		std::unordered_map<DWORD, DWORD>::iterator it = s_lastTry.find(pid);
		if (it != s_lastTry.end())
		{
			if (now - it->second < 2000)
			{
				ch->ChatPacket(CHAT_TYPE_INFO, "Attends un peu avant de reessayer.");
				return;
			}
			it->second = now;
		}
		else
			s_lastTry.insert(std::make_pair(pid, now));
	}

	LPDESC d = ch->GetDesc();
	if (!d)
		return;

	const char* login = d->GetAccountTable().login;
	DWORD aid = d->GetAccountTable().id;

	if (!login || !*login || aid == 0)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, "Impossible (login).");
		return;
	}

	TPacketGDRedeemGiftCode p;
	memset(&p, 0, sizeof(p));
	p.dwPID = ch->GetPlayerID();
	p.dwAID = aid;
	strlcpy(p.szLogin, login, sizeof(p.szLogin));
	strlcpy(p.szCode, code, sizeof(p.szCode));

	sys_log(0, "*** GIFTCODE REQ pid=%u aid=%u login=%s code=%s", p.dwPID, p.dwAID, p.szLogin, p.szCode);

	db_clientdesc->DBPacket(HEADER_GD_REDEEM_GIFTCODE, ch->GetPlayerID(), &p, sizeof(p));

	ch->ChatPacket(CHAT_TYPE_INFO, "Verification du giftcode...");
}

#ifdef __STAGE_EVENT__
ACMD(do_stage_event)
{
	std::vector<std::string> vecArgs;
	split_argument(argument, vecArgs);
	if (vecArgs.size() < 2) { return; }
	else if (vecArgs[1] == "load")
	{
		CHARACTER_MANAGER::Instance().SendStageEventData(ch);
	}
	else if (vecArgs[1] == "give")
	{
		if (vecArgs.size() < 4) { return; }
		DWORD itemIdx;
		long long itemCount;
		if (!str_to_number(itemIdx, vecArgs[2].c_str()) || !str_to_number(itemCount, vecArgs[3].c_str()))
			return;
		CHARACTER_MANAGER::Instance().SetStaveEvent(ch, STAGE_MISSION_GIVING, itemIdx, itemCount);
	}
}
#endif

#include "stdafx.h"
#include "../../common/VnumHelper.h"

#include "char.h"

#include "config.h"
#include "utils.h"
#include "crc32.h"
#include "char_manager.h"
#include "desc_client.h"
#include "desc_manager.h"
#include "vector.h"
#include "locale_service.h"

#ifdef __BATTLE_PASS__
SInfoBattlePassMission* CHARACTER::GetMissionBattlePass(int iUniqueMissionID)
{
	for (auto& mission : m_vBattlePass)
	{
		if (mission.iUniqueMissionID == iUniqueMissionID)
		{
			return &mission;
		}
	}

	return nullptr;
}

void CHARACTER::GiveProgressMissionBattlePass(int type, int vnum, int count)
{
	if (m_bMonthBattlePass == 0)
		return;
	
	std::vector<SInfoBattlePassConfig> missions_bp = CHARACTER_MANAGER::Instance().GetBattlePassVecMInfo();
	if (missions_bp.empty())
		return;

	for (auto i = 0; i < missions_bp.size(); ++i)
	{
		if (missions_bp[i].type == type && (missions_bp[i].vnum == 0 || missions_bp[i].vnum == vnum))
			DoBattlePassMission(missions_bp[i].iUniqueMissionID, i, count);
	}
}

void CHARACTER::DoBattlePassMission(int iUniqueMissionID, int index, int count)
{
	if (m_bMonthBattlePass == 0)
		return;
	
	std::vector<SInfoBattlePassConfig> missions_bp = CHARACTER_MANAGER::Instance().GetBattlePassVecMInfo();
	if (missions_bp.empty())
		return;

	if (missions_bp[index].is_premium && !m_bBattlePassPremium)
		return;
	
	auto pMission = GetMissionBattlePass(iUniqueMissionID);
	if (!pMission)
	{
		// Append The Mission
		SInfoBattlePassMission vInfo;
		vInfo.iUniqueMissionID = iUniqueMissionID;
		vInfo.count = 0;
		vInfo.status = 0;
		vInfo.iCooldownTimeRepeat = 0;

		m_vBattlePass.push_back(vInfo);
		
		pMission = GetMissionBattlePass(iUniqueMissionID);
	}
	
	if (!pMission)
		return;
	
	// RESET_MISSION_TIME
	if (pMission->iCooldownTimeRepeat > 0 && pMission->status > 0 && pMission->iCooldownTimeRepeat < get_global_time())
	{
		if (missions_bp[index].bIndexCategory <= 1)
		{
			LPDESC d = GetDesc();
			if (d)
			{
				char buf[256];
				int len = snprintf(buf, sizeof(buf),
				"Vos missions %s est de nouveau disponible.",missions_bp[index].bIndexCategory == 0 ? "journalière" : "hebdomadaire");
				TPacketGCWhisper p;
				p.bHeader = HEADER_GC_WHISPER;
				p.bType   = WHISPER_TYPE_GM;
				p.wSize   = sizeof(TPacketGCWhisper) + len;
				strlcpy(p.szNameFrom, "[Passe de combat]", sizeof(p.szNameFrom));
				d->BufferedPacket(&p, sizeof(p));
				d->Packet(buf, len);
			}
		}
		pMission->count = 0;
		pMission->status = 0;
		pMission->iCooldownTimeRepeat = 0;
	}
	// END_OF_RESET_MISSION_TIME
	
	if (pMission->status > 0)
		return;
	
	time_t cur_Time = get_global_time();
	struct tm vKey = *localtime(&cur_Time);
	BYTE month = vKey.tm_mon;
	
	if (!(month == m_bMonthBattlePass - 1))
		return;

	FILE 	*fileID;
	char file_name[256+1];

	snprintf(file_name, sizeof(file_name), "share/battle_pass/pid_%d.txt", GetPlayerID());
	fileID = fopen(file_name, "w");
	
	if (NULL == fileID)
		return;
	
	pMission->count = pMission->count + count;
	
	if (pMission->count > missions_bp[index].count)
		pMission->count = missions_bp[index].count;
	
	if (missions_bp[index].count == pMission->count)
	{
		pMission->status = pMission->status + 1;

		if (missions_bp[index].bIndexCategory == 0)
		{
			// Daily reset at next midnight
			time_t now = get_global_time();
			struct tm* tm_now = localtime(&now);
			struct tm tm_midnight = *tm_now;
			tm_midnight.tm_hour = 0;
			tm_midnight.tm_min = 0;
			tm_midnight.tm_sec = 0;
			tm_midnight.tm_mday += 1;
			pMission->iCooldownTimeRepeat = mktime(&tm_midnight);
		}
		else if (missions_bp[index].bIndexCategory == 1)
		{
			// Weekly reset at next Monday midnight
			time_t now = get_global_time();
			struct tm* tm_now = localtime(&now);
			struct tm tm_monday = *tm_now;
			tm_monday.tm_hour = 0;
			tm_monday.tm_min = 0;
			tm_monday.tm_sec = 0;
			int days;
			if (tm_monday.tm_wday <= 1)
				days = 1 - tm_monday.tm_wday;
			else
				days = 1 - tm_monday.tm_wday + 7;
			if (days == 0) days = 7;
			tm_monday.tm_mday += days;
			pMission->iCooldownTimeRepeat = mktime(&tm_monday);
		}
		else if (missions_bp[index].bIndexCategory == 2)
		{
			// Monthly: reset at end of month
			time_t now = get_global_time();
			struct tm* tm_now = localtime(&now);
			struct tm tm_end_month = *tm_now;
			tm_end_month.tm_mday = 1;
			tm_end_month.tm_mon += 1;
			tm_end_month.tm_hour = 23;
			tm_end_month.tm_min = 59;
			tm_end_month.tm_sec = 59;
			pMission->iCooldownTimeRepeat = mktime(&tm_end_month);
		}

		// EXP RECEIVE
		m_wBattlePassEXP += missions_bp[index].iEXP;
		
		WORD wMaxEXP = CHARACTER_MANAGER::Instance().GetBattlePassTotalEXP(m_wBattlePassLevel);
		if (m_wBattlePassEXP >= wMaxEXP)
		{
			m_wBattlePassLevel += 1;
			m_wBattlePassEXP -= wMaxEXP;
			if (m_wBattlePassEXP < 0)
				m_wBattlePassEXP = 0;
			
			// Has more exp..for next levels? | devil while
			wMaxEXP = CHARACTER_MANAGER::Instance().GetBattlePassTotalEXP(m_wBattlePassLevel);
			while ((wMaxEXP > 0 && m_wBattlePassEXP >= wMaxEXP))
			{
				wMaxEXP = CHARACTER_MANAGER::Instance().GetBattlePassTotalEXP(m_wBattlePassLevel);
				if (wMaxEXP > 0 && m_wBattlePassEXP >= wMaxEXP)
				{
					m_wBattlePassLevel += 1;
					m_wBattlePassEXP -= wMaxEXP;
					if (m_wBattlePassEXP < 0)
						m_wBattlePassEXP = 0;
				}
				else
					break;
			}
			// End
		}
		
		// PREVENT SMTH?
		SetExchangeTime();
	}

	for (int i=0; i < missions_bp.size(); ++i)
	{
		auto pInfoMission = GetMissionBattlePass(missions_bp[i].iUniqueMissionID);
		if (pInfoMission)
			fprintf(fileID,"MISSION	%d	%d	%d	%d\n", missions_bp[i].iUniqueMissionID, pInfoMission->count, pInfoMission->status, pInfoMission->iCooldownTimeRepeat);
		else
			fprintf(fileID,"MISSION	%d	%d	%d	%d\n", missions_bp[i].iUniqueMissionID, 0, 0, 0);
	}

	for (auto i = 0; i < m_vBattlePassItemReward.size(); ++i)
	{
		fprintf(fileID,"ITEM_REWARD	%d\n", m_vBattlePassItemReward[i]);
	}
	
	fprintf(fileID,"PREMIUM	%d\n", m_bBattlePassPremium);
	fprintf(fileID,"LEVEL	%d\n", m_wBattlePassLevel);
	fprintf(fileID,"EXPERIENCE	%d\n", m_wBattlePassEXP);
	fprintf(fileID,"MONTH_ACTIVATED	%d\n", m_bMonthBattlePass);
	fprintf(fileID,"COINS	%d\n", m_dwCoinsBattlePass);

	fclose(fileID);
	
	ChatPacket(CHAT_TYPE_COMMAND, "BP_UPDATE %d %d %d %d %d %d", iUniqueMissionID, pMission->count, m_wBattlePassEXP, CHARACTER_MANAGER::Instance().GetBattlePassTotalEXP(m_wBattlePassLevel), m_wBattlePassLevel, pMission->iCooldownTimeRepeat);
}

void CHARACTER::Load_BattlePass()
{
	m_bMonthBattlePass = 0;
	m_vBattlePass.clear();
	m_vBattlePassItemReward.clear();

	std::vector<SInfoBattlePassConfig> missions_bp = CHARACTER_MANAGER::Instance().GetBattlePassVecMInfo();
	if (missions_bp.empty())
		return;

	char	one_line[256];
	int		value1, value2, value3, value4;
	const char	*delim = " \t\r\n";
	char	*v, *token_string;
	char file_name[256+1];

	snprintf(file_name, sizeof(file_name), "share/battle_pass/pid_%d.txt", GetPlayerID());
	
	FILE 	*fp;
	fp = fopen(file_name, "r");

	if (NULL == fp)
	{
		ActivateBattlePass();
		
		fp = fopen(file_name, "r");
		if (NULL == fp)
			return;
	}

	while (fgets(one_line, 256, fp))
	{
		value1 = value2 = value3 = value4 = 0;

		if (one_line[0] == '#')
			continue;
		
		token_string = strtok(one_line, delim);
		if (NULL == token_string)
			continue;
		
		if ((v = strtok(NULL, delim)))
			str_to_number(value1, v);
		if ((v = strtok(NULL, delim)))
			str_to_number(value2, v);
		if ((v = strtok(NULL, delim)))
			str_to_number(value3, v);
		if ((v = strtok(NULL, delim)))
			str_to_number(value4, v);

		TOKEN("MISSION")
		{
			SInfoBattlePassMission vInfo;
			
			vInfo.iUniqueMissionID = value1;
			vInfo.count = value2;
			vInfo.status = value3;
			vInfo.iCooldownTimeRepeat = value4;

			// Reset Mission if necessary
			if (vInfo.iCooldownTimeRepeat > 0 && vInfo.status > 0 && vInfo.iCooldownTimeRepeat < get_global_time())
			{
				// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Misison id %d reseted."), value1);
				
				vInfo.count = 0;
				vInfo.status = 0;
				vInfo.iCooldownTimeRepeat = 0;
			}
			// End

			m_vBattlePass.push_back(vInfo);
		}
		else TOKEN("ITEM_REWARD")
		{
			m_vBattlePassItemReward.push_back(value1);
		}
		else TOKEN("MONTH_ACTIVATED")
		{
			m_bMonthBattlePass = value1;
		}
		else TOKEN("EXPERIENCE")
		{
			m_wBattlePassEXP = value1;
		}
		else TOKEN("LEVEL")
		{
			m_wBattlePassLevel = value1;
		}
		else TOKEN("PREMIUM")
		{
			m_bBattlePassPremium = value1;
		}
		else TOKEN("COINS")
		{
			m_dwCoinsBattlePass = value1;
		}
	}
	{
	const std::vector<SInfoRewardBattlePass>& vRewards =
		CHARACTER_MANAGER::Instance().GetBattlePassVecRInfo();
	if (m_vBattlePassItemReward.size() != vRewards.size())
		m_vBattlePassItemReward.resize(vRewards.size(), 0);
	}

	fclose(fp);

	// Check if month has changed and reset battle pass if necessary
	time_t cur_Time = get_global_time();
	struct tm vKey = *localtime(&cur_Time);
	BYTE current_month = vKey.tm_mon;

	if (current_month + 1 != m_bMonthBattlePass)
	{
		// Month has changed, reset battle pass
		m_bMonthBattlePass = current_month + 1;
		m_vBattlePass.clear();
		m_vBattlePassItemReward.clear();
		m_wBattlePassLevel = 0;
		m_wBattlePassEXP = 0;
		m_dwCoinsBattlePass = 0;
		m_bBattlePassPremium = 0;

		// Resize item rewards vector
		const std::vector<SInfoRewardBattlePass>& vRewards =
			CHARACTER_MANAGER::Instance().GetBattlePassVecRInfo();
		m_vBattlePassItemReward.resize(vRewards.size(), 0);

		// Save the reset data
		std::vector<SInfoBattlePassConfig> missions_bp = CHARACTER_MANAGER::Instance().GetBattlePassVecMInfo();

		FILE *fileID;
		char file_name[256+1];
		snprintf(file_name, sizeof(file_name), "share/battle_pass/pid_%d.txt", GetPlayerID());
		fileID = fopen(file_name, "w");

		if (fileID != NULL)
		{
			for (int i = 0; i < missions_bp.size(); ++i)
			{
				fprintf(fileID, "MISSION\t%d\t%d\t%d\t%d\n", missions_bp[i].iUniqueMissionID, 0, 0, 0);
			}

			for (auto i = 0; i < m_vBattlePassItemReward.size(); ++i)
			{
				fprintf(fileID, "ITEM_REWARD\t%d\n", 0);
			}

			fprintf(fileID, "PREMIUM\t%d\n", 0);
			fprintf(fileID, "LEVEL\t%d\n", 0);
			fprintf(fileID, "EXPERIENCE\t%d\n", 0);
			fprintf(fileID, "MONTH_ACTIVATED\t%d\n", m_bMonthBattlePass);
			fprintf(fileID, "COINS\t%d\n", 0);

			fclose(fileID);
		}
	}

	ChatPacket(CHAT_TYPE_COMMAND, "BP_ACTIVATED %d", m_bBattlePassPremium);
}

void CHARACTER::CollectBattlePassRewards()
{
	if (m_vBattlePass.empty())
		return;
	
	std::vector<SInfoBattlePassConfig> missions_bp = CHARACTER_MANAGER::Instance().GetBattlePassVecMInfo();
	if (missions_bp.empty())
		return;
	
	std::vector<SInfoRewardBattlePass> vRewards = CHARACTER_MANAGER::Instance().GetBattlePassVecRInfo();
	if (vRewards.empty())
		return;

	if (m_vBattlePassItemReward.size() != vRewards.size())
		m_vBattlePassItemReward.resize(vRewards.size(), 0);

	time_t cur_Time = get_global_time();
	struct tm vKey = *localtime(&cur_Time);
	BYTE month = vKey.tm_mon;
	if (!(month == m_bMonthBattlePass - 1))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Tu ne peux pas récupérer les récompenses d'un mois différent."));
		return;
	}

	for (auto i = 0; i < vRewards.size(); ++i)
	{
		if (vRewards[i].bIsForPremium && m_bBattlePassPremium == false)
			continue;

		if (m_vBattlePassItemReward[i] == 0 && m_wBattlePassLevel >= vRewards[i].iNecessaryLevel)
		{
			// Toujours marquer comme récupéré si le palier est atteignable
			// (même si la reward est vide) pour éviter spam/clic inutile
			m_vBattlePassItemReward[i] = 1;

			// Palier vide => rien à donner
			if (vRewards[i].vnum == 0 || vRewards[i].count <= 0)
				continue;

			// Give Reward
			if (vRewards[i].vnum == 79514)
				m_dwCoinsBattlePass += vRewards[i].count;
			else
				AutoGiveItem(vRewards[i].vnum, vRewards[i].count);
		}
	}

	FILE 	*fileID;
	char file_name[256+1];

	snprintf(file_name, sizeof(file_name), "share/battle_pass/pid_%d.txt", GetPlayerID());
	fileID = fopen(file_name, "w");
	
	if (NULL == fileID)
		return;

	for (int i=0; i < missions_bp.size(); ++i)
	{
		auto pInfoMission = GetMissionBattlePass(missions_bp[i].iUniqueMissionID);
		if (pInfoMission)
			fprintf(fileID,"MISSION	%d	%d	%d	%d\n", missions_bp[i].iUniqueMissionID, pInfoMission->count, pInfoMission->status, pInfoMission->iCooldownTimeRepeat);
		else
			fprintf(fileID,"MISSION	%d	%d	%d	%d\n", missions_bp[i].iUniqueMissionID, 0, 0, 0);
	}

	for (auto i = 0; i < m_vBattlePassItemReward.size(); ++i)
	{
		fprintf(fileID,"ITEM_REWARD	%d\n", m_vBattlePassItemReward[i]);
	}
	
	fprintf(fileID,"PREMIUM	%d\n", m_bBattlePassPremium);
	fprintf(fileID,"LEVEL	%d\n", m_wBattlePassLevel);
	fprintf(fileID,"EXPERIENCE	%d\n", m_wBattlePassEXP);
	fprintf(fileID,"MONTH_ACTIVATED	%d\n", m_bMonthBattlePass);
	fprintf(fileID,"COINS	%d\n", m_dwCoinsBattlePass);
	
	fclose(fileID);

	SetExchangeTime();
	
	ChatPacket(CHAT_TYPE_COMMAND, "BP_CLEAR");
	RequestPacketBattlePass();
}

bool CHARACTER::ActivateBattlePassPremium()
{
	if (IsWarping() || !CanWarp())
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous ne pouvez pas activer le passe de combat pendant une téléportation."));
		return false;
	}
	
	if (m_bBattlePassPremium)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez déjà activé le passe de combat premium."));
		return false;
	}
	
	time_t cur_Time = get_global_time();
	struct tm vKey = *localtime(&cur_Time);
	BYTE month = vKey.tm_mon;
	
	if (m_bMonthBattlePass > 0)
	{
		if (!(month == m_bMonthBattlePass - 1))
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous ne pouvez pas activer le passe de combat d'un autre mois."));
			return false;
		}
	}
	
	std::vector<SInfoBattlePassConfig> missions_bp = CHARACTER_MANAGER::Instance().GetBattlePassVecMInfo();
	if (missions_bp.empty())
		return false;
	
	// Activate Free Battle Pass first
	if (m_vBattlePass.empty())
	{
		bool ret = ActivateBattlePass();
		if (!ret)
			return false; // unexpected error
	}
	// End
		
	FILE 	*fileID;
	char file_name[256+1];

	snprintf(file_name, sizeof(file_name), "share/battle_pass/pid_%d.txt", GetPlayerID());
	fileID = fopen(file_name, "w");
	
	if (NULL == fileID)
		return false;

	for (int i=0; i < missions_bp.size(); ++i)
	{
		auto pInfoMission = GetMissionBattlePass(missions_bp[i].iUniqueMissionID);
		if (pInfoMission)
			fprintf(fileID,"MISSION	%d	%d	%d	%d\n", missions_bp[i].iUniqueMissionID, pInfoMission->count, pInfoMission->status, pInfoMission->iCooldownTimeRepeat);
		else
			fprintf(fileID,"MISSION	%d	%d	%d	%d\n", missions_bp[i].iUniqueMissionID, 0, 0, 0);
	}

	for (auto i = 0; i < m_vBattlePassItemReward.size(); ++i)
	{
		fprintf(fileID,"ITEM_REWARD	%d\n", m_vBattlePassItemReward[i]);
	}
	
	fprintf(fileID,"PREMIUM	%d\n", true);
	fprintf(fileID,"LEVEL	%d\n", m_wBattlePassLevel);
	fprintf(fileID,"EXPERIENCE	%d\n", m_wBattlePassEXP);
	fprintf(fileID,"MONTH_ACTIVATED	%d\n", month+1);
	fprintf(fileID,"COINS	%d\n", m_dwCoinsBattlePass);
	
	fclose(fileID);
	Load_BattlePass();
	return true;
}

bool CHARACTER::ActivateBattlePass()
{
	if (!m_vBattlePass.empty())
		return false;
	
	time_t cur_Time = get_global_time();
	struct tm vKey = *localtime(&cur_Time);
	BYTE month = vKey.tm_mon + 1;
	
	std::vector<SInfoBattlePassConfig> missions_bp = CHARACTER_MANAGER::Instance().GetBattlePassVecMInfo();
	if (missions_bp.empty())
		return false;
	
	std::vector<SInfoRewardBattlePass> vRewards = CHARACTER_MANAGER::Instance().GetBattlePassVecRInfo();
	
	FILE 	*fileID;
	char file_name[256+1];

	snprintf(file_name, sizeof(file_name), "share/battle_pass/pid_%d.txt", GetPlayerID());
	fileID = fopen(file_name, "w");
	
	if (NULL == fileID)
		return false;

	for (int i=0; i < missions_bp.size(); ++i)
	{
		auto pInfoMission = GetMissionBattlePass(missions_bp[i].iUniqueMissionID);
		if (pInfoMission)
			fprintf(fileID,"MISSION	%d	%d	%d	%d\n", missions_bp[i].iUniqueMissionID, pInfoMission->count, pInfoMission->status, pInfoMission->iCooldownTimeRepeat);
		else
			fprintf(fileID,"MISSION	%d	%d	%d	%d\n", missions_bp[i].iUniqueMissionID, 0, 0, 0);
	}

	for (auto i = 0; i < vRewards.size(); ++i)
	{
		fprintf(fileID,"ITEM_REWARD	%d\n", 0);
	}
	
	fprintf(fileID,"PREMIUM	%d\n", 0);
	fprintf(fileID,"LEVEL	%d\n", 0);
	fprintf(fileID,"EXPERIENCE	%d\n", 0);
	fprintf(fileID,"MONTH_ACTIVATED	%d\n", month);
	fprintf(fileID,"COINS	%d\n", 0);
	
	fclose(fileID);	
	Load_BattlePass();
	return true;
}

bool CHARACTER::ChangeBattlePassCoins(DWORD dwCoins)
{
	if (m_vBattlePass.empty())
		return false;
	
	FILE 	*fileID;
	char file_name[256+1];

	snprintf(file_name, sizeof(file_name), "share/battle_pass/pid_%d.txt", GetPlayerID());
	fileID = fopen(file_name, "w");
	
	if (NULL == fileID)
		return false;
	
	// Change Coins
	m_dwCoinsBattlePass = dwCoins;

	std::vector<SInfoBattlePassConfig> missions_bp = CHARACTER_MANAGER::Instance().GetBattlePassVecMInfo();
	for (int i=0; i < missions_bp.size(); ++i)
	{
		auto pInfoMission = GetMissionBattlePass(missions_bp[i].iUniqueMissionID);
		if (pInfoMission)
			fprintf(fileID,"MISSION	%d	%d	%d	%d\n", missions_bp[i].iUniqueMissionID, pInfoMission->count, pInfoMission->status, pInfoMission->iCooldownTimeRepeat);
		else
			fprintf(fileID,"MISSION	%d	%d	%d	%d\n", missions_bp[i].iUniqueMissionID, 0, 0, 0);
	}

	for (auto i = 0; i < m_vBattlePassItemReward.size(); ++i)
	{
		fprintf(fileID,"ITEM_REWARD	%d\n", m_vBattlePassItemReward[i]);
	}
	
	fprintf(fileID,"PREMIUM	%d\n", m_bBattlePassPremium);
	fprintf(fileID,"LEVEL	%d\n", m_wBattlePassLevel);
	fprintf(fileID,"EXPERIENCE	%d\n", m_wBattlePassEXP);
	fprintf(fileID,"MONTH_ACTIVATED	%d\n", m_bMonthBattlePass);
	fprintf(fileID,"COINS	%d\n", m_dwCoinsBattlePass);
	
	fclose(fileID);	

	// Send General Info
	ChatPacket(CHAT_TYPE_COMMAND, "BP_INFOG %d %d %d %d %d %d", m_bBattlePassPremium, m_bMonthBattlePass, m_wBattlePassEXP, CHARACTER_MANAGER::Instance().GetBattlePassTotalEXP(m_wBattlePassLevel), m_wBattlePassLevel, m_dwCoinsBattlePass);
	return true;
}

bool CHARACTER::SkipMissionBattlePass(int iUniqueMissionID)
{
	if (m_vBattlePass.empty()) {
		sys_log(0, "BP_SKIP: fail -> no BP data (pid=%d)", GetPlayerID());
		return false;
	}

	sys_log(0, "BP_SKIP: enter pid=%d uid=%d", GetPlayerID(), iUniqueMissionID);

	int index = -1;
	int iMaxCount = 0;
	
	std::vector<SInfoBattlePassConfig> missions_bp = CHARACTER_MANAGER::Instance().GetBattlePassVecMInfo();

	if (!missions_bp.empty())
	{
		for (size_t i = 0; i < missions_bp.size(); ++i)
		{
			if (missions_bp[i].iUniqueMissionID == iUniqueMissionID)
			{
				if (missions_bp[i].is_premium && !m_bBattlePassPremium)
				{
					sys_log(0, "BP_SKIP: fail -> premium required (uid=%d)", iUniqueMissionID);
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Cette mission est premium."));
					return false;
				}

				index = (int)i;
				iMaxCount = missions_bp[index].count;
				break;
			}
		}
	}
	
	if (index < 0 || iMaxCount == 0) {
		sys_log(0, "BP_SKIP: fail -> mission uid=%d not found in config", iUniqueMissionID);
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Mission inconnue."));
		return false;
	}

	auto pInfoMissionUnique = GetMissionBattlePass(iUniqueMissionID);
	if (!pInfoMissionUnique) {
		sys_log(0, "BP_SKIP: fail -> mission state not found (uid=%d)", iUniqueMissionID);
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Mission non initialisée."));
		return false;
	}

	sys_log(0, "BP_SKIP: before uid=%d count=%d/%d status=%d cooldown=%d now=%d cat=%d",
			iUniqueMissionID, pInfoMissionUnique->count, iMaxCount, pInfoMissionUnique->status,
			pInfoMissionUnique->iCooldownTimeRepeat, (int)get_global_time(),
			missions_bp[index].bIndexCategory);

	if (pInfoMissionUnique->count == iMaxCount) {
		sys_log(0, "BP_SKIP: fail -> already complete (uid=%d)", iUniqueMissionID);
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Mission déjà complète."));
		return false;
	}
	if (pInfoMissionUnique->status > 0) {
		sys_log(0, "BP_SKIP: fail -> already validated (uid=%d) cooldown_until=%d",
				iUniqueMissionID, pInfoMissionUnique->iCooldownTimeRepeat);
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Mission déjà validée."));
		return false;
	}

	int oldCount = pInfoMissionUnique->count;
	int oldStatus = pInfoMissionUnique->status;

	// appliquer le skip
	pInfoMissionUnique->count = iMaxCount;
	pInfoMissionUnique->status = 1;


   if (missions_bp[index].bIndexCategory == 0)
	{
		// Daily reset at next midnight
		time_t now = get_global_time();
		struct tm* tm_now = localtime(&now);
		struct tm tm_midnight = *tm_now;
		tm_midnight.tm_hour = 0;
		tm_midnight.tm_min = 0;
		tm_midnight.tm_sec = 0;
		tm_midnight.tm_mday += 1;
		pInfoMissionUnique->iCooldownTimeRepeat = mktime(&tm_midnight);
	}
	else if (missions_bp[index].bIndexCategory == 1)
	{
		// Weekly reset at next Monday midnight
		time_t now = get_global_time();
		struct tm* tm_now = localtime(&now);
		struct tm tm_monday = *tm_now;
		tm_monday.tm_hour = 0;
		tm_monday.tm_min = 0;
		tm_monday.tm_sec = 0;
		int days;
		if (tm_monday.tm_wday <= 1)
			days = 1 - tm_monday.tm_wday;
		else
			days = 1 - tm_monday.tm_wday + 7;
		if (days == 0) days = 7;
		tm_monday.tm_mday += days;
		pInfoMissionUnique->iCooldownTimeRepeat = mktime(&tm_monday);
	}
	else if (missions_bp[index].bIndexCategory == 2)
    {
        // Monthly: reset at end of month
        time_t now = get_global_time();
        struct tm* tm_now = localtime(&now);
        struct tm tm_end_month = *tm_now;
        tm_end_month.tm_mday = 1;
        tm_end_month.tm_mon += 1;
        tm_end_month.tm_hour = 23;
        tm_end_month.tm_min = 59;
        tm_end_month.tm_sec = 59;
        pInfoMissionUnique->iCooldownTimeRepeat = mktime(&tm_end_month);
    }

	// EXP
	m_wBattlePassEXP += missions_bp[index].iEXP;
	WORD wMaxEXP = CHARACTER_MANAGER::Instance().GetBattlePassTotalEXP(m_wBattlePassLevel);
	while (wMaxEXP > 0 && m_wBattlePassEXP >= wMaxEXP) {
		m_wBattlePassLevel += 1;
		m_wBattlePassEXP -= wMaxEXP;
		if (m_wBattlePassEXP < 0) m_wBattlePassEXP = 0;
		wMaxEXP = CHARACTER_MANAGER::Instance().GetBattlePassTotalEXP(m_wBattlePassLevel);
	}
	
	FILE* fileID;
	char file_name[256+1];
	snprintf(file_name, sizeof(file_name), "share/battle_pass/pid_%d.txt", GetPlayerID());
	fileID = fopen(file_name, "w");
	if (NULL == fileID) {
		sys_log(0, "BP_SKIP: fail -> cannot open file %s", file_name);
		return false;
	}

	// sauvegarde
	for (size_t i = 0; i < missions_bp.size(); ++i)
	{
		auto pInfoMission = GetMissionBattlePass(missions_bp[i].iUniqueMissionID);
		if (pInfoMission)
			fprintf(fileID, "MISSION\t%d\t%d\t%d\t%d\n",
					missions_bp[i].iUniqueMissionID, pInfoMission->count,
					pInfoMission->status, pInfoMission->iCooldownTimeRepeat);
		else
			fprintf(fileID, "MISSION\t%d\t%d\t%d\t%d\n",
					missions_bp[i].iUniqueMissionID, 0, 0, 0);
	}

	for (size_t i = 0; i < m_vBattlePassItemReward.size(); ++i)
		fprintf(fileID, "ITEM_REWARD\t%d\n", m_vBattlePassItemReward[i]);

	fprintf(fileID, "PREMIUM\t%d\n", m_bBattlePassPremium);
	fprintf(fileID, "LEVEL\t%d\n", m_wBattlePassLevel);
	fprintf(fileID, "EXPERIENCE\t%d\n", m_wBattlePassEXP);
	fprintf(fileID, "MONTH_ACTIVATED\t%d\n", m_bMonthBattlePass);
	fprintf(fileID, "COINS\t%d\n", m_dwCoinsBattlePass);
	fclose(fileID);

	sys_log(0, "BP_SKIP: success uid=%d count %d->%d status %d->%d cooldown=%d level=%u exp=%u",
			iUniqueMissionID, oldCount, pInfoMissionUnique->count, oldStatus, pInfoMissionUnique->status,
			pInfoMissionUnique->iCooldownTimeRepeat, m_wBattlePassLevel, m_wBattlePassEXP);

	ChatPacket(CHAT_TYPE_COMMAND, "BP_UPDATE %d %d %d %d %d %d",
			   iUniqueMissionID, pInfoMissionUnique->count, m_wBattlePassEXP,
			   CHARACTER_MANAGER::Instance().GetBattlePassTotalEXP(m_wBattlePassLevel),
			   m_wBattlePassLevel, pInfoMissionUnique->iCooldownTimeRepeat);
	return true;
}

void CHARACTER::RequestPacketBattlePass()
{
	std::vector<SInfoBattlePassConfig> missions_bp = CHARACTER_MANAGER::Instance().GetBattlePassVecMInfo();
	std::vector<SInfoRewardBattlePass> vRewards = CHARACTER_MANAGER::Instance().GetBattlePassVecRInfo();
	
	sys_log(0,"resume: missions=%zu rewards=%zu  level=%u  exp=%u/%u  premium=%d  month=%d  coins=%u",missions_bp.size(), vRewards.size(),m_wBattlePassLevel, m_wBattlePassEXP,CHARACTER_MANAGER::Instance().GetBattlePassTotalEXP(m_wBattlePassLevel),(int)m_bBattlePassPremium, (int)m_bMonthBattlePass, m_dwCoinsBattlePass);
	// Send Mission Task Info
	for (int i = 0; i < missions_bp.size(); ++i)
	{
		int iActualProgress = 0;
		int iCooldownTime = 0;
		
		auto pInfoMission = GetMissionBattlePass(missions_bp[i].iUniqueMissionID);
		if (pInfoMission)
		{
			// RESET_MISSION_TIME
			if (pInfoMission->iCooldownTimeRepeat > 0 && pInfoMission->status > 0 && pInfoMission->iCooldownTimeRepeat < get_global_time())
			{
				if (missions_bp[i].bIndexCategory <= 1)
				{
					LPDESC d = GetDesc();
					if (d)
					{
						char buf[256];
						int len = snprintf(buf, sizeof(buf),
						"Votre mission %s (ID %d) est de nouveau disponible.",missions_bp[i].bIndexCategory == 0 ? "journalière" : "hebdomadaire",missions_bp[i].iUniqueMissionID);

						TPacketGCWhisper p;
						p.bHeader = HEADER_GC_WHISPER;
						p.bType   = WHISPER_TYPE_GM;
						p.wSize   = sizeof(TPacketGCWhisper) + len;
						strlcpy(p.szNameFrom, "[Passe de combat]", sizeof(p.szNameFrom));
						d->BufferedPacket(&p, sizeof(p));
						d->Packet(buf, len);
					}
				}
				sys_log(0,"mission reset: uid=%d  count=%d  status=%d  cooldown=%d < now",missions_bp[i].iUniqueMissionID, pInfoMission->count,pInfoMission->status, pInfoMission->iCooldownTimeRepeat);

				pInfoMission->count = 0;
				pInfoMission->status = 0;
				pInfoMission->iCooldownTimeRepeat = 0;
			}
			// END_OF_RESET_MISSION_TIME
			
			iActualProgress = pInfoMission->count;
			iCooldownTime = pInfoMission->iCooldownTimeRepeat;	
		}
			sys_log(0,"BP MISSION idx=%zu cat=%d uid=%d type=%d vnum=%d progress=%d/%d exp=%d premium=%d cooldown=%d",i,missions_bp[i].bIndexCategory,missions_bp[i].iUniqueMissionID,missions_bp[i].type,missions_bp[i].vnum,iActualProgress,missions_bp[i].count,missions_bp[i].iEXP,missions_bp[i].is_premium,iCooldownTime);	
			ChatPacket(CHAT_TYPE_COMMAND, "BP_INFO %d %d 1 %d %d %d %d %d %d %d", missions_bp[i].bIndexCategory, missions_bp[i].iUniqueMissionID, missions_bp[i].type, missions_bp[i].vnum, iActualProgress, missions_bp[i].count, missions_bp[i].iEXP, missions_bp[i].is_premium, iCooldownTime);
	}
	
	sys_log(0, "BP rewards: envoi %zu elements (etat_joueur=%zu)",vRewards.size(), m_vBattlePassItemReward.size());
	// Send Rewards Info
	for (auto i = 0; i < vRewards.size(); ++i)
	{
		// int is_finished = 0;
		// if (m_vBattlePassItemReward.size() == vRewards.size())
			// is_finished = m_vBattlePassItemReward[i];
		int is_finished = (i < (int)m_vBattlePassItemReward.size())? m_vBattlePassItemReward[i] : 0;
		
		int raw_state = is_finished;
			
		if (is_finished == 1)
			is_finished = 2;
		
		sys_log(0,"BP reward idx=%zu vnum=%d count=%d needLv=%d premium=%d state_raw=%d state_send=%d",i, vRewards[i].vnum, vRewards[i].count, vRewards[i].iNecessaryLevel,vRewards[i].bIsForPremium, raw_state, is_finished);
		ChatPacket(CHAT_TYPE_COMMAND, "BP_INFOR %d %d %d %d %d %d", i, vRewards[i].vnum, vRewards[i].count, vRewards[i].iNecessaryLevel, is_finished, vRewards[i].bIsForPremium);
	}
	sys_log(0,"BP general: premium=%d month=%d level=%u exp=%u/%u coins=%u",(int)m_bBattlePassPremium,(int)m_bMonthBattlePass,m_wBattlePassLevel,m_wBattlePassEXP,CHARACTER_MANAGER::Instance().GetBattlePassTotalEXP(m_wBattlePassLevel),m_dwCoinsBattlePass);
	// Send General Info
	ChatPacket(CHAT_TYPE_COMMAND, "BP_INFOG %d %d %d %d %d %d", m_bBattlePassPremium, m_bMonthBattlePass, m_wBattlePassEXP, CHARACTER_MANAGER::Instance().GetBattlePassTotalEXP(m_wBattlePassLevel), m_wBattlePassLevel, m_dwCoinsBattlePass);
}

#endif

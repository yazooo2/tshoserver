#include "stdafx.h"

#ifdef __ATTR_SWITCH_SYSTEM__
#include "switchbot.h"
#include "desc.h"
#include "item.h"
#include "item_manager.h"
#include "char_manager.h"
#include "buffer_manager.h"
#include "char.h"
#include "config.h"
#include "p2p.h"

bool ValidPosition(DWORD wCell)
{
	return wCell < SWITCHBOT_SLOT_COUNT;
}

bool SwitchbotHelper::IsValidItem(LPITEM pkItem)
{
	if (!pkItem)
		return false;

	switch (pkItem->GetType())
	{
	case ITEM_WEAPON:
		return true;

	case ITEM_ARMOR:
		switch (pkItem->GetSubType())
		{
		case ARMOR_BODY:
		case ARMOR_HEAD:
		case ARMOR_SHIELD:
		case ARMOR_WRIST:
		case ARMOR_FOOTS:
		case ARMOR_NECK:
		case ARMOR_EAR:
			return true;
		}

	default:
		return false;
	}
}


CSwitchbot::CSwitchbot()
{
	m_table = {};
}

CSwitchbot::~CSwitchbot()
{
	m_table = {};
}

void CSwitchbot::SetTable(TSwitchbotTable table)
{
	m_table = table;
}

TSwitchbotTable CSwitchbot::GetTable()
{
	return m_table;
}

void CSwitchbot::SetPlayerId(DWORD player_id)
{
	m_table.player_id = player_id;
}

DWORD CSwitchbot::GetPlayerId(DWORD player_id)
{
	return m_table.player_id;
}

void CSwitchbot::RegisterItem(WORD wCell, DWORD item_id)
{
	if (!ValidPosition(wCell))
		return;

	m_table.items[wCell] = item_id;
}

void CSwitchbot::UnregisterItem(WORD wCell)
{
	if (!ValidPosition(wCell))
		return;

	m_table.items[wCell] = 0;
	m_table.active[wCell] = false;
	m_table.finished[wCell] = false;
	memset(&m_table.alternatives[wCell], 0, sizeof(m_table.alternatives[wCell]));
}

void CSwitchbot::SetAttributes(BYTE slot, std::vector<TSwitchbotAttributeAlternativeTable> vec_alternatives)
{
	if (!ValidPosition(slot))
		return;

	for (BYTE alternative = 0; alternative < SWITCHBOT_ALTERNATIVE_COUNT; ++alternative)
	{
		for (BYTE attrIdx = 0; attrIdx < MAX_NORM_ATTR_NUM; ++attrIdx)
		{
			m_table.alternatives[slot][alternative].attributes[attrIdx].bType = vec_alternatives[alternative].attributes[attrIdx].bType;
			m_table.alternatives[slot][alternative].attributes[attrIdx].sValue = vec_alternatives[alternative].attributes[attrIdx].sValue;
		}
	}
}

void CSwitchbot::SetActive(BYTE slot, bool active)
{
	if (!ValidPosition(slot))
		return;

	m_table.active[slot] = active;
	// m_table.finished[slot] = false;
}

void CSwitchbot::Start()
{
	SwitchItems();

	CSwitchbotManager::Instance().SendSwitchbotUpdate(m_table.player_id);
}

void CSwitchbot::Stop()
{
	memset(&m_table.active, 0, sizeof(m_table.active));

	// CSwitchbotManager::Instance().SendSwitchbotUpdate(m_table.player_id);
}

bool CSwitchbot::IsActive(BYTE slot)
{
	if (!ValidPosition(slot))
		return false;

	return m_table.active[slot];
}

bool CSwitchbot::HasActiveSlots()
{
	for (const auto& it : m_table.active)
		if (it)
			return true;

	return false;
}

std::vector<DWORD> CSwitchbot::GetChangeAttrSlots(LPITEM item, LPCHARACTER ch)
{
	std::vector<DWORD> changeAttrFreeVnum = {71151, 76023};
	std::vector<DWORD> changeAttrVnum = {71084};
	
	std::vector<DWORD> changeAttrSlots;

	auto CanUseItem = [&](LPITEM item2) -> bool 
	{
		bool bCanUse = false;

		if (std::find(changeAttrFreeVnum.begin(), changeAttrFreeVnum.end(), item2->GetVnum()) != changeAttrFreeVnum.end())
		{

			for (int i = 0; i < ITEM_LIMIT_MAX_NUM; i++)
			{
				if (item->GetLimitType(i) == LIMIT_LEVEL && item->GetLimitValue(i) > 40)
				{
					return false;
				}
			}

			bCanUse = true;
		}

		if (std::find(changeAttrVnum.begin(), changeAttrVnum.end(), item2->GetVnum()) != changeAttrVnum.end())
		{
			bCanUse = true;
		}

		return bCanUse;
	};

	for (int slot = 0; slot < INVENTORY_MAX_NUM; ++slot)
	{
		LPITEM item2 = ch->GetInventoryItem(slot);
		
		if (!item2)
			continue;

		bool bCanUse = CanUseItem(item2);
		
		if (bCanUse)
		{
			changeAttrSlots.push_back(slot);
		}
	}
	for (int slot = SKILL_BOOK_INVENTORY_SLOT_START; slot < COSTUME_INVENTORY_SLOT_END; ++slot)
	{
		LPITEM item2 = ch->GetInventoryItem(slot);
		
		if (!item2)
			continue;

		bool bCanUse = CanUseItem(item2);
		
		if (bCanUse)
		{
			changeAttrSlots.push_back(slot);
		}
	}

	return changeAttrSlots;
}


void CSwitchbot::SwitchItems()
{
	const BYTE bSlot = 0;

	if (!m_table.active[bSlot])
		return;

	m_table.finished[bSlot] = false;

	const DWORD item_id = m_table.items[bSlot];

	LPITEM pkItem = ITEM_MANAGER::Instance().Find(item_id);
	if (!pkItem)
		return;

	LPCHARACTER pkOwner = pkItem->GetOwner();
	if (!pkOwner)
		return;

	std::vector<DWORD> changeAttrSlots = GetChangeAttrSlots(pkItem, pkOwner);

	bool bShouldSwitch = true;

	if (CheckItem(pkItem, bSlot))
	{
		if (!CanReswitch(bSlot))
		{
			pkOwner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%s possède déjà les bonus sélectionnés"), pkItem->GetName());
			m_table.finished[bSlot] = true;
			bShouldSwitch = false;
		}
		else
		{
			// pkOwner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%s possède les bonus, mais le reswitch est activé."), pkItem->GetName());
		}
	}

	if (!bShouldSwitch)
	{
		m_table.active[bSlot] = false;
		SendItemUpdate(pkOwner, bSlot, pkItem);
		CSwitchbotManager::Instance().SendSwitchbotUpdate(pkOwner->GetPlayerID());
		return;
	}

	if (changeAttrSlots.empty())
	{
		pkOwner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous n'avez plus aucun changement de bonus disponible"));
	}
	else
	{
		std::map<DWORD, DWORD> changeAttrUseCount;

		for (DWORD slot : changeAttrSlots)
		{
			LPITEM item = pkOwner->GetInventoryItem(slot);
			if (item)
				changeAttrUseCount[slot] = item->GetCount();
		}

		int tryCount = 0;

		for (DWORD k = 0; k < m_tryCount; k++, tryCount++)
		{
			if (changeAttrSlots.empty())
				break;

			DWORD changeAttrSlot = changeAttrSlots.front();
			changeAttrUseCount[changeAttrSlot]--;

			if (changeAttrUseCount[changeAttrSlot] == 0)
				changeAttrSlots.erase(changeAttrSlots.begin());

			pkItem->ChangeAttribute();

			pkOwner->GiveProgressMissionBattlePass(4, 1);

			if (CheckItem(pkItem, bSlot))
			{
				pkOwner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez trouvé les bonus de %s en %d tentatives"), pkItem->GetName(), (k + 1));
				m_table.finished[bSlot] = true;
				m_allowReSwitch[bSlot] = false;
				break;
			}
		}

		for (const auto& [cell, count] : changeAttrUseCount)
		{
			LPITEM item = pkOwner->GetInventoryItem(cell);
			if (item && count != item->GetCount())
				item->SetCount(count);
		}

		if (!m_table.finished[bSlot])
		{
			pkOwner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous n'avez pas réussi à trouver les bonus de %s en %d tentatives"), pkItem->GetName(), tryCount);
		}
	}

	m_table.active[bSlot] = false;
	SendItemUpdate(pkOwner, bSlot, pkItem);
	CSwitchbotManager::Instance().SendSwitchbotUpdate(pkOwner->GetPlayerID());
}

bool CSwitchbot::CheckItem(LPITEM pkItem, BYTE slot)
{
    if (!ValidPosition(slot))
        return false;

    if (!pkItem)
        return false;

    bool checked = 0;

    for (const auto& alternative : m_table.alternatives[slot])
    {
        if (!alternative.IsConfigured())
            continue;

        BYTE configuredAttrCount = 0;
        BYTE correctAttrCount = 0;

        for (const auto& destAttr : alternative.attributes)
        {
            if (!destAttr.bType || !destAttr.sValue)
                continue;

            ++configuredAttrCount;

            for (BYTE attrIdx = 0; attrIdx < MAX_NORM_ATTR_NUM; ++attrIdx)
            {
                const TPlayerItemAttribute& curAttr = pkItem->GetAttribute(attrIdx);

                if (curAttr.bType != destAttr.bType || curAttr.sValue < destAttr.sValue)
                    continue;

                ++correctAttrCount;
                break;
            }
        }

        checked = true;

        if (configuredAttrCount == correctAttrCount)
            return true;
    }

    if (!checked)
        return true;

    return false;
}

void CSwitchbot::SendItemUpdate(LPCHARACTER ch, BYTE slot, LPITEM item)
{
    LPDESC desc = ch->GetDesc();
    if (!desc)
        return;

    TPacketGCSwitchbot pack;
    pack.header = HEADER_GC_SWITCHBOT;
    pack.subheader = SUBHEADER_GC_SWITCHBOT_UPDATE_ITEM;
    pack.size = sizeof(TPacketGCSwitchbot) + sizeof(TSwitchbotUpdateItem);

    TSwitchbotUpdateItem update = {};
    update.slot = slot;
    update.vnum = item->GetVnum();
    update.count = item->GetCount();

    thecore_memcpy(update.alSockets, item->GetSockets(), sizeof(update.alSockets));
    thecore_memcpy(update.aAttr, item->GetAttributes(), sizeof(update.aAttr));

    desc->BufferedPacket(&pack, sizeof(pack));

    desc->Packet(&update, sizeof(TSwitchbotUpdateItem));
}

CSwitchbotManager::CSwitchbotManager()
{
	Initialize();
}

CSwitchbotManager::~CSwitchbotManager()
{
	Initialize();
}

void CSwitchbotManager::Initialize()
{
	m_map_Switchbots.clear();
}

void CSwitchbotManager::RegisterItem(DWORD player_id, DWORD item_id, WORD wCell)
{
	CSwitchbot* pkSwitchbot = FindSwitchbot(player_id);

	if (!pkSwitchbot)
	{
		pkSwitchbot = new CSwitchbot();
		pkSwitchbot->SetPlayerId(player_id);
		m_map_Switchbots.insert(std::make_pair(player_id, pkSwitchbot));
	}

	pkSwitchbot->RegisterItem(wCell, item_id);
	SendSwitchbotUpdate(player_id);
	
	LPCHARACTER ch = CHARACTER_MANAGER::Instance().FindByPID(player_id);
	if (ch)
	{
		SendItemAttributeInformations(ch);
	}
}

void CSwitchbotManager::UnregisterItem(DWORD player_id, WORD wCell)
{
	CSwitchbot* pkSwitchbot = FindSwitchbot(player_id);
	if (!pkSwitchbot)
		return;

	pkSwitchbot->UnregisterItem(wCell);
	SendSwitchbotUpdate(player_id);
}

void CSwitchbotManager::Start(DWORD player_id, BYTE slot, std::vector<TSwitchbotAttributeAlternativeTable> vec_alternatives, DWORD tryCount, bool bAllowReSwitch)
{
	if (!ValidPosition(slot))
		return;

	CSwitchbot* pkSwitchbot = FindSwitchbot(player_id);
	if (!pkSwitchbot)
	{
		sys_err("No Switchbot found for player_id %d slot %d", player_id, slot);
		return;
	}

	if (pkSwitchbot->IsActive(slot))
	{
		sys_err("Switchbot slot %d already running for player_id %d", slot, player_id);
		return;
	}

	pkSwitchbot->SetActive(slot, true);
	pkSwitchbot->SetAttributes(slot, vec_alternatives);
	pkSwitchbot->SetTryCount(tryCount);
	pkSwitchbot->SetAllowReSwitch(slot, bAllowReSwitch);
	
	pkSwitchbot->Start();
}

void CSwitchbotManager::Stop(DWORD player_id, BYTE slot)
{
	if (!ValidPosition(slot))
		return;

	CSwitchbot* pkSwitchbot = FindSwitchbot(player_id);
	if (!pkSwitchbot)
	{
		sys_err("No Switchbot found for player_id %d slot %d", player_id, slot);
		return;
	}

	if (!pkSwitchbot->IsActive(slot))
	{
		sys_err("Switchbot slot %d is not running for player_id %d", slot, player_id);
		return;
	}

	pkSwitchbot->SetActive(slot, false);

	pkSwitchbot->Stop();
}

void CSwitchbot::SetAllowReSwitch(BYTE slot, bool bAllow)
{
	if (!ValidPosition(slot))
		return;

	m_allowReSwitch[slot] = bAllow;
}

bool CSwitchbot::CanReswitch(BYTE slot) const
{
	if (!ValidPosition(slot))
	{
		// sys_log(0, "Switchbot::CanReswitch - Invalid slot=%d", slot);
		return false;
	}
	return m_allowReSwitch[slot];
}
bool CSwitchbotManager::IsActive(DWORD player_id, BYTE slot)
{
	if (!ValidPosition(slot))
		return false;

	CSwitchbot* pkSwitchbot = FindSwitchbot(player_id);
	if (!pkSwitchbot)
		return false;

	return pkSwitchbot->IsActive(slot);
}

CSwitchbot* CSwitchbotManager::FindSwitchbot(DWORD player_id)
{
	const auto& it = m_map_Switchbots.find(player_id);
	if (it == m_map_Switchbots.end())
	{
		return nullptr;
	}

	return it->second;
}

void CSwitchbotManager::P2PSendSwitchbot(DWORD player_id, WORD wTargetPort)
{
	CSwitchbot* pkSwitchbot = FindSwitchbot(player_id);
	if (!pkSwitchbot)
	{
		sys_err("No switchbot found to transfer. (pid %d source_port %d target_port %d)", player_id, mother_port, wTargetPort);
		return;
	}

	m_map_Switchbots.erase(player_id);

	TPacketGGSwitchbot pack;
	pack.wPort = wTargetPort;
	pack.table = pkSwitchbot->GetTable();

	P2P_MANAGER::Instance().Send(&pack, sizeof(pack));
}

void CSwitchbotManager::P2PReceiveSwitchbot(TSwitchbotTable table)
{
	CSwitchbot* pkSwitchbot = FindSwitchbot(table.player_id);
	if (!pkSwitchbot)
	{
		pkSwitchbot = new CSwitchbot();
		m_map_Switchbots.insert(std::make_pair(table.player_id, pkSwitchbot));
	}

	pkSwitchbot->SetTable(table);
}
#include <regex>
#include <algorithm>

int GetMaxValueFromAttributeSet(const TItemAttrTable& r, BYTE bAttributeSet)
{

    int maxValue = 0;

    if (bAttributeSet >= 0 && bAttributeSet < ATTRIBUTE_SET_MAX_NUM)
    {
        for (int i = 0; i < 5; ++i)
        {
            if (r.szValues[i][0] != '\0')
            {
                try
                {
                    std::string valueStr = r.szValues[i];
                    int value = 0;

                    std::regex numberPattern(R"(^number\((\d+),(\d+)\)$)");
                    std::smatch match;

                    if (std::regex_match(valueStr, match, numberPattern))
                    {
                        value = std::max(std::stoi(match[1]), std::stoi(match[2]));
                    }
                    else
                    {
                        value = std::stoi(valueStr);
                    }

                    maxValue = std::max(maxValue, value);
                }
                catch (const std::invalid_argument& e)
                {
                    continue;
                }
            }
        }
    }

    return maxValue;
}

void CSwitchbotManager::SendItemAttributeInformations(LPCHARACTER ch)
{
    if (!ch)
        return;

    LPDESC desc = ch->GetDesc();
    if (!desc)
        return;

    TPacketGCSwitchbot pack;
    pack.header = HEADER_GC_SWITCHBOT;
    pack.subheader = SUBHEADER_GC_SWITCHBOT_SEND_ATTRIBUTE_INFORMATION;
    pack.size = sizeof(TPacketGCSwitchbot);

    TEMP_BUFFER buf;
    for (BYTE bAttributeSet = 0; bAttributeSet < ATTRIBUTE_SET_MAX_NUM; ++bAttributeSet)
    {
        for (int iApplyNum = 0; iApplyNum < MAX_APPLY_NUM; ++iApplyNum)
        {
            const TItemAttrTable& r = g_map_itemAttr[iApplyNum];

            BYTE max = r.bMaxLevelBySet[bAttributeSet];
            if (max > 0)
            {
                CSwitchbot* pkSwitchbot = FindSwitchbot(ch->GetPlayerID());
                if (pkSwitchbot)
                {
                    const DWORD item_id = pkSwitchbot->GetTable().items[0];
                    LPITEM item = ITEM_MANAGER::Instance().Find(item_id);
                    
                    if (item)
                    {
                        bool isInProto = false;
                        for (int i = 0; i < ITEM_APPLY_MAX_NUM; ++i)
                        {
                            if (item->GetProto()->aApplies[i].bType == r.dwApplyIndex)
                            {
                                isInProto = true;
                                break;
                            }
                        }

                        if (!isInProto)
                        {
                            TSwitchbottAttributeTable table = {};
                            table.attribute_set = bAttributeSet;
                            table.apply_num = iApplyNum;
                            table.max_value = GetMaxValueFromAttributeSet(r, bAttributeSet);
                            buf.write(&table, sizeof(table));
                        }
                    }
                }
            }
        }
    }

    if (buf.size())
    {
        pack.size += buf.size();
        desc->BufferedPacket(&pack, sizeof(pack));
        desc->Packet(buf.read_peek(), buf.size());
    }
    else
        desc->Packet(&pack, sizeof(pack));
}

void CSwitchbotManager::SendSwitchbotUpdate(DWORD player_id)
{
	
	CSwitchbot* pkSwitchbot = FindSwitchbot(player_id);
	if (!pkSwitchbot)
		return;

	LPCHARACTER ch = CHARACTER_MANAGER::Instance().FindByPID(player_id);
	if (!ch)
		return;

	LPDESC desc = ch->GetDesc();
	if (!desc)
		return;

	TSwitchbotTable table = pkSwitchbot->GetTable();
	
	TPacketGCSwitchbot pack;
	pack.header = HEADER_GC_SWITCHBOT;
	pack.subheader = SUBHEADER_GC_SWITCHBOT_UPDATE;
	pack.size = sizeof(TPacketGCSwitchbot) + sizeof(TSwitchbotTable);

	desc->BufferedPacket(&pack, sizeof(pack));
	desc->Packet(&table, sizeof(table));
}

void CSwitchbotManager::EnterGame(LPCHARACTER ch)
{
	SendItemAttributeInformations(ch);
	SendSwitchbotUpdate(ch->GetPlayerID());
}

#endif
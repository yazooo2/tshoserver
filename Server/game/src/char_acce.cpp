#include "stdafx.h"
#include "char.h"
#include "item.h"
#include "desc.h"
#include "packet.h"
#include "refine.h"
#include "item_manager.h"
#include "log.h"
#include "char_manager.h"

void CHARACTER::SetAcceItem(TItemPos srcPos, BYTE dstPos)
{
	m_acceItems[dstPos] = new TItemPos(srcPos);

	if (m_acceWindowType == ACCE_SLOT_TYPE_COMBINE)
	{
		UpdateAcceCombineResult();
	}
	else
	{
		UpdateAcceAbsorbResult();
	}
}

void CHARACTER::UpdateAcceCombineResult()
{
	TItemPos* left = m_acceItems[ACCE_SLOT_LEFT];
	TItemPos* right = m_acceItems[ACCE_SLOT_RIGHT];
	
	LPITEM item = NULL;
	
	if (left)
	{
		item = GetItem(*left);
	}
	else if (right)
	{
		item = GetItem(*right);
	}
	
	if (!item)
	{
		ClearAcceResult();
	}
	else
	{
		DWORD resultVnum = item->GetRefinedVnum();
		
		if (resultVnum == 0)
		{
			resultVnum = item->GetVnum();
		}
		
		m_acceResultItem.vnum = resultVnum;
		
		if (left)
		{
			thecore_memcpy(m_acceResultItem.alSockets, item->GetSockets(), sizeof(m_acceResultItem.alSockets));
			thecore_memcpy(m_acceResultItem.aAttr, item->GetAttributes(), sizeof(m_acceResultItem.aAttr));
		}
	}
	
	SendAcceResultItem();
}

void CHARACTER::UpdateAcceAbsorbResult()
{
	TItemPos* left = m_acceItems[ACCE_SLOT_LEFT];
	TItemPos* right = m_acceItems[ACCE_SLOT_RIGHT];
	LPITEM iLeft, iRight;
	
	if (!left || !right)
	{
		ClearAcceResult();
	}
	else if (!(iLeft = GetItem(*left)) || !(iRight = GetItem(*right)))
	{
		ClearAcceResult();
	}
	else
	{
		m_acceResultItem.vnum = iLeft->GetVnum();
		thecore_memcpy(m_acceResultItem.alSockets, iLeft->GetSockets(), sizeof(m_acceResultItem.alSockets));
		m_acceResultItem.alSockets[0] = iRight->GetVnum();
		thecore_memcpy(m_acceResultItem.aAttr, iRight->GetAttributes(), sizeof(m_acceResultItem.aAttr));
	}
	
	SendAcceResultItem();
}

void CHARACTER::SendAcceResultItem()
{
	TPacketGCAcce pack;
	pack.header = HEADER_GC_ACCE;
	pack.subheader = ACCE_SUBHEADER_GC_RESULT;
	
	TPacketGCAcceResult pack2;
	pack2.result = m_acceResultItem;
	
	if (GetDesc())
	{
		GetDesc()->BufferedPacket(&pack, sizeof(pack));
		GetDesc()->Packet(&pack2, sizeof(pack2));
	}
}

void CHARACTER::RemoveAcceItem(BYTE pos)
{
	delete [] m_acceItems[pos];
	m_acceItems[pos] = NULL;

	if (m_acceWindowType == ACCE_SLOT_TYPE_COMBINE)
	{
		UpdateAcceCombineResult();
	}
	else
	{
		UpdateAcceAbsorbResult();
	}
}

void CHARACTER::ClearAcceItems()
{
	for (int i = 0; i < ACCE_SLOT_MAX - 1; i++)
	{
		if (m_acceItems[i])
			delete [] m_acceItems[i];
		
		m_acceItems[i] = NULL;
	}
}

void CHARACTER::ClearAcceResult()
{
	memset(&m_acceResultItem, 0, sizeof(m_acceResultItem));
}

void CHARACTER::AcceAccept(BYTE type)
{
	if (type != m_acceWindowType)
	{
		sys_err("accept type(%d) is not opened type(%d)", type, m_acceWindowType);
		return;
	}
	
	TItemPos* left = m_acceItems[ACCE_SLOT_LEFT];
	TItemPos* right = m_acceItems[ACCE_SLOT_RIGHT];
	LPITEM iLeft, iRight;
	
	if (!left || !right || m_acceResultItem.vnum == 0)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ACCE_1121"));
		return;
	}
	
	if (!(iLeft = GetItem(*left)) || !(iRight = GetItem(*right)))
	{
		return;
	}
	
	if (type == ACCE_SLOT_TYPE_COMBINE)
	{
		if (iLeft->GetType() != ITEM_ARMOR || iLeft->GetSubType() != ARMOR_ACCE ||
			iRight->GetType() != ITEM_ARMOR || iRight->GetSubType() != ARMOR_ACCE)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ACCE_1124"));
			return;
		}
		
		if (iLeft->GetRefinedVnum() != iRight->GetRefinedVnum())
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ACCE_1125"));
			return;
		}
		
		if (iLeft->GetRefinedVnum() == 0 && iLeft->GetSocket(1) >= ITEM_ACCE_MAX_ABS)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ACCE_1122"));
			return;
		}
		
		long long refineCost = iLeft->GetGold();
		
		if (GetGold() < refineCost)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ACCE_1128"));
			return;
		}
		
		DWORD refineProb = 40;
		
		if (iLeft->GetRefinedVnum() != 0)
		{
			const TRefineTable* prt = CRefineManager::instance().GetRefineRecipe(iLeft->GetRefineSet());
			
			if (!prt)
			{
				sys_err("refine set not found %d", iLeft->GetRefineSet());
				return;
			}
			
			refineProb = prt->prob;
		}
		
		LPITEM resultItem = ITEM_MANAGER::instance().CreateItem(m_acceResultItem.vnum);
		int pos = GetEmptyInventory(resultItem->GetSize());
		
		if (pos == -1)
		{
			M2_DESTROY_ITEM(resultItem);
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ACCE_1130"));
			return;
		}
		
		PointChange(POINT_GOLD, -refineCost);
		ITEM_MANAGER::instance().RemoveItem(iRight, "ACCE COMBINE");
		
		if (number(1, 100) <= refineProb)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ACCE_1127"));
			EffectPacket(SE_ACCE_SUCESS_ABSORB);
			
			DWORD drainRate = 0;
			
			if (resultItem->GetRefinedVnum() == 0)
			{
				drainRate = MAX(10, iLeft->GetSocket(1));
				drainRate = number(drainRate + 1, ITEM_ACCE_MAX_ABS);
				m_acceResultItem.alSockets[1] = drainRate;
			}
			
			DWORD dwOldId = iLeft->GetID();
			
			ITEM_MANAGER::instance().RemoveItem(iLeft, "ACCE COMBINE SUCCESS");
			resultItem->SetAttributes(m_acceResultItem.aAttr);
			resultItem->SetSockets(m_acceResultItem.alSockets);
			
			resultItem->AddToCharacter(this, TItemPos(INVENTORY, pos));
			LogManager::instance().AcceLog(this, resultItem->GetVnum(), "REFINE SUCCESS", dwOldId, resultItem->GetID(), drainRate);
			if (drainRate == ITEM_ACCE_MAX_ABS)
				CHARACTER_MANAGER::Instance().SetRewardData(REWARD_ACCE,GetName(), true);

		}
		else
		{
			M2_DESTROY_ITEM(resultItem);
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ACCE_1126"));
			LogManager::instance().AcceLog(this, iLeft->GetVnum(), "REFINE FAIL", iLeft->GetID(), 0, iLeft->GetRefinedVnum() == 0 ? iLeft->GetSocket(1) : 10);
		}
	}
	else
	{
		if (iLeft->GetType() != ITEM_ARMOR || iLeft->GetSubType() != ARMOR_ACCE ||
			((iRight->GetType() != ITEM_ARMOR || iRight->GetSubType() != ARMOR_BODY) &&
			(iRight->GetType() != ITEM_WEAPON || iRight->GetSubType() == WEAPON_ARROW)))
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ACCE_1120"));
			return;
		}
		
		if (iLeft->GetSocket(0) > 0)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ACCE_1123"));
			return;
		}
		
		LPITEM resultItem = ITEM_MANAGER::instance().CreateItem(m_acceResultItem.vnum);
		int pos = GetEmptyInventory(resultItem->GetSize());
		
		if (pos == -1)
		{
			M2_DESTROY_ITEM(resultItem);
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ACCE_1130"));
			return;
		}
		
		DWORD dwOldId = iLeft->GetID();
		ITEM_MANAGER::instance().RemoveItem(iRight, "ACCE ABSORB LEFT");
		ITEM_MANAGER::instance().RemoveItem(iLeft, "ACCE ABSORB RIGHT");
		EffectPacket(SE_ACCE_SUCESS_ABSORB);
		resultItem->SetAttributes(m_acceResultItem.aAttr);
		resultItem->SetSockets(m_acceResultItem.alSockets);
		
		resultItem->AddToCharacter(this, TItemPos(INVENTORY, pos));
		LogManager::instance().AcceLog(this, iLeft->GetVnum(), "ABSORB", dwOldId, resultItem->GetID(), resultItem->GetRefinedVnum() == 0 ? resultItem->GetSocket(1) : 10);
	}
	
	ClearAcceItems();
	ClearAcceResult();
	
	TPacketGCAcce packet;
	packet.header = HEADER_GC_ACCE;
	packet.subheader = ACCE_SUBHEADER_GC_DONE;
	
	if (GetDesc())
		GetDesc()->Packet(&packet, sizeof(packet));
}

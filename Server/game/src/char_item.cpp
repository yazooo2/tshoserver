#include "stdafx.h"

#include <stack>

#include "utils.h"
#include "config.h"
#include "char.h"
#include "char_manager.h"
#include "item_manager.h"
#include "desc.h"
#include "desc_client.h"
#include "desc_manager.h"
#include "packet.h"
#include "affect.h"
#include "skill.h"
#include "start_position.h"
#include "mob_manager.h"
#include "db.h"
#include "log.h"
#include "vector.h"
#include "buffer_manager.h"
#include "questmanager.h"
#include "fishing.h"
#include "party.h"
#include "dungeon.h"
#include "refine.h"
#include "unique_item.h"
#include "war_map.h"
#include "xmas_event.h"
#include "marriage.h"
#include "monarch.h"
#include "item.h"

#include "polymorph.h"
#include "castle.h"
#include "BattleArena.h"
#include "arena.h"
#include "dev_log.h"
#include "threeway_war.h"

#include "safebox.h"
#include "shop.h"

#include "../../common/VnumHelper.h"
#include "DragonSoul.h"
#include "buff_on_attributes.h"
#include "belt_inventory_helper.h"
#ifdef __ATTR_SWITCH_SYSTEM__
#include "switchbot.h"
#endif

#ifdef __BUFFI_SUPPORT__
#include "buffi.h"
#endif

#include "PetSystem.h"
#include "New_PetSystem.h"

#if defined(__BL_OFFICIAL_LOOT_FILTER__)
#include "loot_filter.h"
#endif

#ifdef ENABLE_IKASHOP_RENEWAL
#ifdef EXTEND_IKASHOP_ULTIMATE
#include "ikarus_shop_manager.h"
#endif
#endif

#ifdef USE_DAY_CHANGE_MGR
#include "day_change_mgr.hpp"
#endif

const int ITEM_BROKEN_METIN_VNUM = 28960;

const BYTE g_aBuffOnAttrPoints[] = { POINT_ENERGY, POINT_COSTUME_ATTR_BONUS };

#ifdef USE_PREMIUM_AFFECT
static inline bool IsPremiumUserItem(uint32_t vnum)
{
	switch (vnum)
	{
		case 64052:
		case 64053:
		case 64054:
			return true;
		default:
			return false;
	}
}
#endif
#ifdef USE_PREMIUM_AFFECT
enum EPremiumUserValueSlot {
	PREMIUM_USER_AFFECT_VALUE_SLOT = 0,
	PREMIUM_USER_TIME_VALUE_SLOT = 1
};
#endif
struct FFindStone
{
	std::map<DWORD, LPCHARACTER> m_mapStone;

	void operator()(LPENTITY pEnt)
	{
		if (pEnt->IsType(ENTITY_CHARACTER) == true)
		{
			LPCHARACTER pChar = (LPCHARACTER)pEnt;

			if (pChar->IsStone() == true)
			{
				m_mapStone[(DWORD)pChar->GetVID()] = pChar;
			}
		}
	}
};

struct FFindStoneElite
{
    std::map<DWORD, LPCHARACTER> m_mapStone;

    void operator()(LPENTITY pEnt)
    {
        if (pEnt->IsType(ENTITY_CHARACTER) == true)
        {
            LPCHARACTER pChar = (LPCHARACTER)pEnt;

            if (pChar->IsStone() == true) 
            {
                DWORD metinVnum = pChar->GetMobTable().dwVnum;
                
                if (CMobManager::instance().IsEVStone(metinVnum))
                {
                    m_mapStone[(DWORD)pChar->GetVID()] = pChar;
                }
            }
        }
    }
};

struct FFindVeinOfOre
{
    std::map<DWORD, LPCHARACTER> m_mapVein;

    void operator()(LPENTITY pEnt)
    {
		if (pEnt)
		{
			if (pEnt->IsType(ENTITY_CHARACTER) == true)
			{
				LPCHARACTER pChar = (LPCHARACTER)pEnt;
				
				DWORD raceNum = pChar->GetRaceNum();
				if (mining::IsVeinOfOre(raceNum))
				{
					m_mapVein[(DWORD)pChar->GetVID()] = pChar;
				}
			}
		}
    }
};

//±ÍÈ¯ºÎ, ±ÍÈ¯±â¾ïºÎ, °áÈ¥¹ÝÁö
static bool IS_SUMMON_ITEM(int vnum)
{
	switch (vnum)
	{
		case 22000:
		case 22010:
		case 22011:
		case 22020:
		case ITEM_MARRIAGE_RING:
			return true;
	}

	return false;
}

static bool IS_MONKEY_DUNGEON(int map_index)
{
	switch (map_index)
	{
		// case 5:
		case 25:
		case 45:
		case 108:
		case 109:
			return true;;
	}

	return false;
}

bool IS_SUMMONABLE_ZONE(int map_index)
{
	// ¸ùÅ°´øÀü
	if (IS_MONKEY_DUNGEON(map_index))
		return false;
	// ¼º
	if (IS_CASTLE_MAP(map_index))
		return false;

	switch (map_index)
	{
		// case 66 : // »ç±ÍÅ¸¿ö
		// case 71 : // °Å¹Ì ´øÀü 2Ãþ
		// case 72 : // ÃµÀÇ µ¿±¼
		// case 73 : // ÃµÀÇ µ¿±¼ 2Ãþ
		// case 193 : // °Å¹Ì ´øÀü 2-1Ãþ
#if 0
		case 184 : // ÃµÀÇ µ¿±¼(½Å¼ö)
		case 185 : // ÃµÀÇ µ¿±¼ 2Ãþ(½Å¼ö)
		case 186 : // ÃµÀÇ µ¿±¼(ÃµÁ¶)
		case 187 : // ÃµÀÇ µ¿±¼ 2Ãþ(ÃµÁ¶)
		case 188 : // ÃµÀÇ µ¿±¼(Áø³ë)
		case 189 : // ÃµÀÇ µ¿±¼ 2Ãþ(Áø³ë)
#endif
//		case 206 : // ¾Æ±Íµ¿±¼
		// case 216 : // ¾Æ±Íµ¿±¼
		// case 217 : // °Å¹Ì ´øÀü 3Ãþ
		// case 208 : // ÃµÀÇ µ¿±¼ (¿ë¹æ)
			return false;
	}

	if (CBattleArena::IsBattleArenaMap(map_index)) return false;

	// ¸ðµç private ¸ÊÀ¸·Ð ¿öÇÁ ºÒ°¡´É
	if (map_index > 10000) return false;

	return true;
}

bool IS_BOTARYABLE_ZONE(int nMapIndex)
{
	if (LC_IsYMIR() == false && LC_IsKorea() == false) return true;

	switch (nMapIndex)
	{
		case 1 :
		case 3 :
		case 21 :
		case 23 :
		case 41 :
		case 43 :
			return true;
	}
	
	return false;
}

// item socket ÀÌ ÇÁ·ÎÅäÅ¸ÀÔ°ú °°ÀºÁö Ã¼Å© -- by mhh
static bool FN_check_item_socket(LPITEM item)
{
	for (int i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
	{
		if (item->GetSocket(i) != item->GetProto()->alSockets[i])
			return false;
	}

	return true;
}

// item socket º¹»ç -- by mhh
static void FN_copy_item_socket(LPITEM dest, LPITEM src)
{
	for (int i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
	{
		dest->SetSocket(i, src->GetSocket(i));
	}
}
static bool FN_check_item_sex(LPCHARACTER ch, LPITEM item)
{
	// ³²ÀÚ ±ÝÁö
	if (IS_SET(item->GetAntiFlag(), ITEM_ANTIFLAG_MALE))
	{
		if (SEX_MALE==GET_SEX(ch))
			return false;
	}
	// ¿©ÀÚ±ÝÁö
	if (IS_SET(item->GetAntiFlag(), ITEM_ANTIFLAG_FEMALE)) 
	{
		if (SEX_FEMALE==GET_SEX(ch))
			return false;
	}
	
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
	DWORD clVnum = item->GetChangeLookVnum();
	
	if (clVnum != 0)
	{
		TItemTable * p = ITEM_MANAGER::instance().GetTable(clVnum);
		
		if (IS_SET(p->dwAntiFlags, ITEM_ANTIFLAG_MALE))
		{
			if (SEX_MALE==GET_SEX(ch))
				return false;
		}
		// ¿©ÀÚ±ÝÁö
		if (IS_SET(p->dwAntiFlags, ITEM_ANTIFLAG_FEMALE)) 
		{
			if (SEX_FEMALE==GET_SEX(ch))
				return false;
		}
	}
#endif

	return true;
}


/////////////////////////////////////////////////////////////////////////////
// ITEM HANDLING
/////////////////////////////////////////////////////////////////////////////
bool CHARACTER::CanHandleItem(bool bSkipCheckRefine, bool bSkipObserver)
{
	if (!bSkipObserver)
		if (m_bIsObserver)
			return false;

	if (GetMyShop())
		return false;

	if (!bSkipCheckRefine)
		if (m_bUnderRefine)
			return false;

	if (IsCubeOpen() || NULL != DragonSoul_RefineWindow_GetOpener())
		return false;
	
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
	if (IsChangeLookOpen())
		return false;
#endif

	if (IsWarping())
		return false;

	if (IsAcceOpen())
		return false;

	return true;
}

LPITEM CHARACTER::GetInventoryItem(WORD wCell) const
{
	return GetItem(TItemPos(INVENTORY, wCell));
}

// LPITEM CHARACTER::GetInventoryItem(const WORD& wCell) const
// {
	// return GetItem(TItemPos(INVENTORY, wCell));
// }


#if defined(__SPECIAL_INVENTORY_SYSTEM__)
LPITEM CHARACTER::GetSkillBookInventoryItem(WORD wCell) const
{
	return GetItem(TItemPos(INVENTORY, wCell));
}

LPITEM CHARACTER::GetUpgradeItemsInventoryItem(WORD wCell) const
{
	return GetItem(TItemPos(INVENTORY, wCell));
}

LPITEM CHARACTER::GetStoneInventoryItem(WORD wCell) const
{
	return GetItem(TItemPos(INVENTORY, wCell));
}

LPITEM CHARACTER::GetGiftBoxInventoryItem(WORD wCell) const
{
	return GetItem(TItemPos(INVENTORY, wCell));
}

LPITEM CHARACTER::GetEnchantInventoryItem(WORD wCell) const
{
	return GetItem(TItemPos(INVENTORY, wCell));
}

LPITEM CHARACTER::GetCostumeInventoryItem(WORD wCell) const
{
	return GetItem(TItemPos(INVENTORY, wCell));
}
#endif

LPITEM CHARACTER::GetDragonSoulItem(WORD wCell) const
{
	return GetItem(TItemPos(DRAGON_SOUL_INVENTORY, wCell));
}

LPITEM CHARACTER::GetItem(TItemPos Cell) const
{
	if (!IsValidItemPosition(Cell))
		return NULL;
	WORD wCell = Cell.cell;
	BYTE window_type = Cell.window_type;
	switch (window_type)
	{
	case INVENTORY:
	case EQUIPMENT:
		if (wCell >= INVENTORY_AND_EQUIP_SLOT_MAX)
		{
			sys_err("CHARACTER::GetInventoryItem: invalid item cell %d", wCell);
			return NULL;
		}
		return m_pointsInstant.pItems[wCell];
	case DRAGON_SOUL_INVENTORY:
		if (wCell >= DRAGON_SOUL_INVENTORY_MAX_NUM)
		{
			sys_err("CHARACTER::GetInventoryItem: invalid DS item cell %d", wCell);
			return NULL;
		}
		return m_pointsInstant.pDSItems[wCell];
#ifdef __ATTR_SWITCH_SYSTEM__
	case SWITCHBOT:
		if (wCell >= SWITCHBOT_SLOT_COUNT)
		{
			sys_err("CHARACTER::GetInventoryItem: invalid switchbot item cell %d", wCell);
			return NULL;
		}

		return m_pointsInstant.pSwitchbotItems[wCell];
#endif

	case BUFFI_INVENTORY:
		if (wCell >= BUFFI_INVENTORY_SLOT_COUNT)
		{
			sys_err("CHARACTER::GetInventoryItem: invalid switchbot item cell %d", wCell);
			return NULL;
		}

		return m_pointsInstant.pBuffiItems[wCell];

	// case RECOVERY_INVENTORY:
		// if (wCell >= RECOVERY_INVENTORY_MAX_NUM)
		// {
			// sys_err("CHARACTER::SetItem: invalid recovery_inventory item cell %d", wCell);
			// return NULL;
		// }

		// return m_pointsInstant.pRecoveryItems[wCell];
	
	default:
		return NULL;
	}
	return NULL;
}

void CHARACTER::SetItem(TItemPos Cell, LPITEM pItem)
{
	long long wCell = Cell.cell;
	BYTE window_type = Cell.window_type;
	if ((unsigned long)((CItem*)pItem) == 0xff || (unsigned long)((CItem*)pItem) == 0xffffffff)
	{
		sys_err("!!! FATAL ERROR !!! item == 0xff (char: %s cell: %u)", GetName(), wCell);
		core_dump();
		return;
	}

	if (pItem && pItem->GetOwner())
	{
		assert(!"GetOwner exist");
		return;
	}
	// ±âº» ÀÎº¥Åä¸®
	switch(window_type)
	{
	case INVENTORY:
	case EQUIPMENT:
		{
			if (wCell >= INVENTORY_AND_EQUIP_SLOT_MAX)
			{
				sys_err("CHARACTER::SetItem: invalid item cell %d", wCell);
				return;
			}

			LPITEM pOld = m_pointsInstant.pItems[wCell];

			if (pOld)
			{
				if (wCell < INVENTORY_MAX_NUM || (wCell >= SKILL_BOOK_INVENTORY_SLOT_START && wCell < COSTUME_INVENTORY_SLOT_END))
				{
					for (int i = 0; i < pOld->GetSize(); ++i)
					{
						int p = wCell + (i * 5);

						if (p >= INVENTORY_MAX_NUM && (p < SKILL_BOOK_INVENTORY_SLOT_START || p >= COSTUME_INVENTORY_SLOT_END))
							continue;

						if (m_pointsInstant.pItems[p] && m_pointsInstant.pItems[p] != pOld)
							continue;

						m_pointsInstant.bItemGrid[p] = 0;
					}
				}
				else
					m_pointsInstant.bItemGrid[wCell] = 0;
			}

			if (pItem)
			{
				if (wCell < INVENTORY_MAX_NUM || (wCell >= SKILL_BOOK_INVENTORY_SLOT_START && wCell < COSTUME_INVENTORY_SLOT_END))
				{
					for (int i = 0; i < pItem->GetSize(); ++i)
					{
						int p = wCell + (i * 5);

						if (p >= INVENTORY_MAX_NUM && (p < SKILL_BOOK_INVENTORY_SLOT_START || p >= COSTUME_INVENTORY_SLOT_END))
							continue;

						// wCell + 1 ·Î ÇÏ´Â °ÍÀº ºó°÷À» Ã¼Å©ÇÒ ¶§ °°Àº
						// ¾ÆÀÌÅÛÀº ¿¹¿ÜÃ³¸®ÇÏ±â À§ÇÔ
						m_pointsInstant.bItemGrid[p] = wCell + 1;
					}
				}
				else
					m_pointsInstant.bItemGrid[wCell] = wCell + 1;
			}

			m_pointsInstant.pItems[wCell] = pItem;
		}
		break;
	// ¿ëÈ¥¼® ÀÎº¥Åä¸®
	case DRAGON_SOUL_INVENTORY:
		{
			LPITEM pOld = m_pointsInstant.pDSItems[wCell];

			if (pOld)
			{
				if (wCell < DRAGON_SOUL_INVENTORY_MAX_NUM)
				{
					for (int i = 0; i < pOld->GetSize(); ++i)
					{
						int p = wCell + (i * DRAGON_SOUL_BOX_COLUMN_NUM);

						if (p >= DRAGON_SOUL_INVENTORY_MAX_NUM)
							continue;

						if (m_pointsInstant.pDSItems[p] && m_pointsInstant.pDSItems[p] != pOld)
							continue;

						m_pointsInstant.wDSItemGrid[p] = 0;
					}
				}
				else
					m_pointsInstant.wDSItemGrid[wCell] = 0;
			}

			if (pItem)
			{
				if (wCell >= DRAGON_SOUL_INVENTORY_MAX_NUM)
				{
					sys_err("CHARACTER::SetItem: invalid DS item cell %d", wCell);
					return;
				}

				if (wCell < DRAGON_SOUL_INVENTORY_MAX_NUM)
				{
					for (int i = 0; i < pItem->GetSize(); ++i)
					{
						int p = wCell + (i * DRAGON_SOUL_BOX_COLUMN_NUM);

						if (p >= DRAGON_SOUL_INVENTORY_MAX_NUM)
							continue;

						// wCell + 1 ·Î ÇÏ´Â °ÍÀº ºó°÷À» Ã¼Å©ÇÒ ¶§ °°Àº
						// ¾ÆÀÌÅÛÀº ¿¹¿ÜÃ³¸®ÇÏ±â À§ÇÔ
						m_pointsInstant.wDSItemGrid[p] = wCell + 1;
					}
				}
				else
					m_pointsInstant.wDSItemGrid[wCell] = wCell + 1;
			}

			m_pointsInstant.pDSItems[wCell] = pItem;
		}
		break;
#ifdef __ATTR_SWITCH_SYSTEM__
	case SWITCHBOT:
	{
		LPITEM pOld = m_pointsInstant.pSwitchbotItems[wCell];
		if (pItem && pOld)
			return;

		if (wCell >= SWITCHBOT_SLOT_COUNT)
		{
			sys_err("CHARACTER::SetItem: invalid switchbot item cell %d", wCell);
			return;
		}

		if (pItem)
			CSwitchbotManager::Instance().RegisterItem(GetPlayerID(), pItem->GetID(), wCell);
		else
			CSwitchbotManager::Instance().UnregisterItem(GetPlayerID(), wCell);

		m_pointsInstant.pSwitchbotItems[wCell] = pItem;
	}
	break;
#endif

	case BUFFI_INVENTORY:
	{
		LPITEM pOld = m_pointsInstant.pBuffiItems[wCell];
		if (pItem && pOld)
			return;

		if (wCell >= BUFFI_INVENTORY_SLOT_COUNT)
		{
			sys_err("CHARACTER::SetItem: invalid switchbot item cell %d", wCell);
			return;
		}

		// if (pItem)
			// CSwitchbotManager::Instance().RegisterItem(GetPlayerID(), pItem->GetID(), wCell);
		// else
			// CSwitchbotManager::Instance().UnregisterItem(GetPlayerID(), wCell);

		m_pointsInstant.pBuffiItems[wCell] = pItem;
	}
	break;

	// case RECOVERY_INVENTORY:
	// {
		// LPITEM pOld = m_pointsInstant.pRecoveryItems[wCell];
		// if (pItem && pOld)
			// return;

		// if (wCell >= RECOVERY_INVENTORY_MAX_NUM)
		// {
			// sys_err("CHARACTER::SetItem: invalid recovery item cell %d", wCell);
			// return;
		// }

		// m_pointsInstant.pRecoveryItems[wCell] = pItem;
	// }
	// break;

	default:
		sys_err ("Invalid Inventory type %d", window_type);
		return;
	}

	if (GetDesc())
	{
		// È®Àå ¾ÆÀÌÅÛ: ¼­¹ö¿¡¼­ ¾ÆÀÌÅÛ ÇÃ·¡±× Á¤º¸¸¦ º¸³½´Ù
		if (pItem)
		{
			TPacketGCItemSet pack;
			pack.header = HEADER_GC_ITEM_SET;
			pack.Cell = Cell;

			pack.count = pItem->GetCount();
			pack.vnum = pItem->GetVnum();
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
			pack.changeLookVnum = pItem->GetChangeLookVnum();
#endif
			pack.flags = pItem->GetFlag();
			pack.anti_flags	= pItem->GetAntiFlag();
			pack.highlight = pItem->IsHighlighted();


			thecore_memcpy(pack.alSockets, pItem->GetSockets(), sizeof(pack.alSockets));
			thecore_memcpy(pack.aAttr, pItem->GetAttributes(), sizeof(pack.aAttr));

			pack.color = pItem->GetColor();

			GetDesc()->Packet(&pack, sizeof(TPacketGCItemSet));
		}
		else
		{
			TPacketGCItemDelDeprecated pack;
			pack.header = HEADER_GC_ITEM_DEL;
			pack.Cell = Cell;
			pack.count = 0;
			pack.vnum = 0;
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
			pack.changeLookVnum = 0;
#endif
			memset(pack.alSockets, 0, sizeof(pack.alSockets));
			memset(pack.aAttr, 0, sizeof(pack.aAttr));

			pack.color = COLOR_NONE;

			GetDesc()->Packet(&pack, sizeof(TPacketGCItemDelDeprecated));
		}
	}

	if (pItem)
	{
		pItem->SetCell(this, wCell);
		switch (window_type)
		{
		case INVENTORY:
		case EQUIPMENT:
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
			if ((wCell < INVENTORY_MAX_NUM) || (BELT_INVENTORY_SLOT_START <= wCell && BELT_INVENTORY_SLOT_END > wCell) || (SKILL_BOOK_INVENTORY_SLOT_START <= wCell && SKILL_BOOK_INVENTORY_SLOT_END > wCell) || (UPGRADE_ITEMS_INVENTORY_SLOT_START <= wCell && UPGRADE_ITEMS_INVENTORY_SLOT_END > wCell) || (STONE_INVENTORY_SLOT_START <= wCell && STONE_INVENTORY_SLOT_END > wCell) || (GIFT_BOX_INVENTORY_SLOT_START <= wCell && GIFT_BOX_INVENTORY_SLOT_END > wCell) || (ENCHANT_INVENTORY_SLOT_START <= wCell && ENCHANT_INVENTORY_SLOT_END > wCell) || (COSTUME_INVENTORY_SLOT_START <= wCell && COSTUME_INVENTORY_SLOT_END > wCell))
#else
			if ((wCell < INVENTORY_MAX_NUM) || (BELT_INVENTORY_SLOT_START <= wCell && BELT_INVENTORY_SLOT_END > wCell))
#endif
				pItem->SetWindow(INVENTORY);
			else
				pItem->SetWindow(EQUIPMENT);
			break;
			
		case DRAGON_SOUL_INVENTORY:
			pItem->SetWindow(DRAGON_SOUL_INVENTORY);
			break;
#ifdef __ATTR_SWITCH_SYSTEM__
		case SWITCHBOT:
			pItem->SetWindow(SWITCHBOT);
			break;
#endif
		case BUFFI_INVENTORY:
			pItem->SetWindow(BUFFI_INVENTORY);
			break;
			
		// case RECOVERY_INVENTORY:
			// pItem->SetWindow(RECOVERY_INVENTORY);
			// break;
		}
		
		pItem->Highlight(false);
	}
	

	if (Cell.IsBuffiPosition())
	{
		BUFFI* buffi = BUFFI_MANAGER::Instance().GetBuffi(GetPlayerID(), 0);
		if (buffi)
		{
			buffi->UpdateEquip(Cell, pItem);
		}
	}
}

LPITEM CHARACTER::GetWear(BYTE bCell) const
{
	// > WEAR_MAX_NUM : ¿ëÈ¥¼® ½½·Ôµé.
	if (bCell >= WEAR_MAX_NUM + DRAGON_SOUL_DECK_MAX_NUM * DS_SLOT_MAX)
	{
		sys_err("CHARACTER::GetWear: invalid wear cell %d", bCell);
		return NULL;
	}

	return m_pointsInstant.pItems[INVENTORY_MAX_NUM + bCell];
}

void CHARACTER::SetWear(BYTE bCell, LPITEM item)
{
	// > WEAR_MAX_NUM : ¿ëÈ¥¼® ½½·Ôµé.
	if (bCell >= WEAR_MAX_NUM + DRAGON_SOUL_DECK_MAX_NUM * DS_SLOT_MAX)
	{
		sys_err("CHARACTER::SetItem: invalid item cell %d", bCell);
		return;
	}

	SetItem(TItemPos (INVENTORY, INVENTORY_MAX_NUM + bCell), item);

	// if (!item && bCell == WEAR_WEAPON)
	// {
		// if (IsAffectFlag(AFF_GWIGUM))
			// RemoveAffect(SKILL_GWIGEOM);

		// if (IsAffectFlag(AFF_GEOMGYEONG))
			// RemoveAffect(SKILL_GEOMKYUNG);
	// }
}

void CHARACTER::ClearItem()
{
	int		i;
	LPITEM	item;
	
	for (i = 0; i < INVENTORY_AND_EQUIP_SLOT_MAX; ++i)
	{
		if ((item = GetInventoryItem(i)))
		{
			item->SetSkipSave(true);
			ITEM_MANAGER::instance().FlushDelayedSave(item);

			item->RemoveFromCharacter();
			M2_DESTROY_ITEM(item);

			SyncQuickslot(QUICKSLOT_TYPE_ITEM, i, 255);
		}
	}
	for (i = 0; i < DRAGON_SOUL_INVENTORY_MAX_NUM; ++i)
	{
		if ((item = GetItem(TItemPos(DRAGON_SOUL_INVENTORY, i))))
		{
			item->SetSkipSave(true);
			ITEM_MANAGER::instance().FlushDelayedSave(item);

			item->RemoveFromCharacter();
			M2_DESTROY_ITEM(item);
		}
	}
#ifdef __ATTR_SWITCH_SYSTEM__
	for (i = 0; i < SWITCHBOT_SLOT_COUNT; ++i)
	{
		if ((item = GetItem(TItemPos(SWITCHBOT, i))))
		{
			item->SetSkipSave(true);
			ITEM_MANAGER::instance().FlushDelayedSave(item);

			item->RemoveFromCharacter();
			M2_DESTROY_ITEM(item);
		}
	}
#endif

	for (i = 0; i < BUFFI_INVENTORY_SLOT_COUNT; ++i)
	{
		if ((item = GetItem(TItemPos(BUFFI_INVENTORY, i))))
		{
			item->SetSkipSave(true);
			ITEM_MANAGER::instance().FlushDelayedSave(item);

			item->RemoveFromCharacter();
			M2_DESTROY_ITEM(item);
		}
	}
	
	// for (i = 0; i < RECOVERY_INVENTORY_MAX_NUM; ++i)
	// {
		// if ((item = GetItem(TItemPos(RECOVERY_INVENTORY, i))))
		// {
			// item->SetSkipSave(true);
			// ITEM_MANAGER::instance().FlushDelayedSave(item);

			// item->RemoveFromCharacter();
			// M2_DESTROY_ITEM(item);
		// }
	// }
}

bool CHARACTER::IsEmptyItemGrid(TItemPos Cell, BYTE bSize, int iExceptionCell) const
{
	switch (Cell.window_type)
	{
	case INVENTORY:
		{
			long long bCell = Cell.cell;

			// bItemCellÀº 0ÀÌ falseÀÓÀ» ³ªÅ¸³»±â À§ÇØ + 1 ÇØ¼­ Ã³¸®ÇÑ´Ù.
			// µû¶ó¼­ iExceptionCell¿¡ 1À» ´õÇØ ºñ±³ÇÑ´Ù.
			++iExceptionCell;

			if (Cell.IsBeltInventoryPosition())
			{
				LPITEM beltItem = GetWear(WEAR_BELT);

				if (NULL == beltItem)
					return false;

				if (false == CBeltInventoryHelper::IsAvailableCell(bCell - BELT_INVENTORY_SLOT_START, beltItem->GetValue(0)))
					return false;

				if (m_pointsInstant.bItemGrid[bCell])
				{
					if (m_pointsInstant.bItemGrid[bCell] == iExceptionCell)
						return true;

					return false;
				}

				if (bSize == 1)
					return true;

			}
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
		else if (Cell.IsSkillBookInventoryPosition())
		{
			if (bCell < SKILL_BOOK_INVENTORY_SLOT_START)
				return false;

			if (bCell > SKILL_BOOK_INVENTORY_SLOT_END)
				return false;

			if (m_pointsInstant.bItemGrid[bCell] == iExceptionCell)
			{
				if (bSize == 1)
					return true;

				int j = 1;
				BYTE bPage = bCell / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT);

				do
				{
					UINT p = bCell + (5 * j);

					if (p >= SPECIAL_INVENTORY_MAX_NUM)
						return false;

					if (p / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT) != bPage)
						return false;

					if (m_pointsInstant.bItemGrid[p])
						if (m_pointsInstant.bItemGrid[p] != iExceptionCell)
							return false;
				} while (++j < bSize);

				return true;
			}
		}
		else if (Cell.IsUpgradeItemsInventoryPosition())
		{
			if (bCell < UPGRADE_ITEMS_INVENTORY_SLOT_START)
				return false;

			if (bCell > UPGRADE_ITEMS_INVENTORY_SLOT_END)
				return false;

			if (m_pointsInstant.bItemGrid[bCell] == iExceptionCell)
			{
				if (bSize == 1)
					return true;

				int j = 1;
				BYTE bPage = bCell / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT);

				do
				{
					UINT p = bCell + (5 * j);

					if (p >= SPECIAL_INVENTORY_MAX_NUM)
						return false;

					if (p / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT) != bPage)
						return false;

					if (m_pointsInstant.bItemGrid[p])
						if (m_pointsInstant.bItemGrid[p] != iExceptionCell)
							return false;
				} while (++j < bSize);

				return true;
			}
		}
		else if (Cell.IsStoneInventoryPosition())
		{
			if (bCell < STONE_INVENTORY_SLOT_START)
				return false;

			if (bCell > STONE_INVENTORY_SLOT_END)
				return false;

			if (m_pointsInstant.bItemGrid[bCell] == iExceptionCell)
			{
				if (bSize == 1)
					return true;

				int j = 1;
				BYTE bPage = bCell / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT);

				do
				{
					UINT p = bCell + (5 * j);

					if (p >= SPECIAL_INVENTORY_MAX_NUM)
						return false;

					if (p / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT) != bPage)
						return false;

					if (m_pointsInstant.bItemGrid[p])
						if (m_pointsInstant.bItemGrid[p] != iExceptionCell)
							return false;
				} while (++j < bSize);

				return true;
			}
		}
		else if (Cell.IsGiftBoxInventoryPosition())
		{
			if (bCell < GIFT_BOX_INVENTORY_SLOT_START)
				return false;

			if (bCell > GIFT_BOX_INVENTORY_SLOT_END)
				return false;

			if (m_pointsInstant.bItemGrid[bCell] == iExceptionCell)
			{
				if (bSize == 1)
					return true;

				int j = 1;
				BYTE bPage = bCell / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT);

				do
				{
					UINT p = bCell + (5 * j);

					if (p >= SPECIAL_INVENTORY_MAX_NUM)
						return false;

					if (p / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT) != bPage)
						return false;

					if (m_pointsInstant.bItemGrid[p])
						if (m_pointsInstant.bItemGrid[p] != iExceptionCell)
							return false;
				} while (++j < bSize);

				return true;
			}
		}
		else if (Cell.IsEnchantInventoryPosition())
		{
			if (bCell < ENCHANT_INVENTORY_SLOT_START)
				return false;

			if (bCell > ENCHANT_INVENTORY_SLOT_END)
				return false;

			if (m_pointsInstant.bItemGrid[bCell] == iExceptionCell)
			{
				if (bSize == 1)
					return true;

				int j = 1;
				BYTE bPage = bCell / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT);

				do
				{
					UINT p = bCell + (5 * j);

					if (p >= SPECIAL_INVENTORY_MAX_NUM)
						return false;

					if (p / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT) != bPage)
						return false;

					if (m_pointsInstant.bItemGrid[p])
						if (m_pointsInstant.bItemGrid[p] != iExceptionCell)
							return false;
				} while (++j < bSize);

				return true;
			}
		}
		else if (Cell.IsCostumeInventoryPosition())
		{
			if (bCell < COSTUME_INVENTORY_SLOT_START)
				return false;

			if (bCell >= COSTUME_INVENTORY_SLOT_END)
				return false;
			
			if (m_pointsInstant.bItemGrid[bCell])
			{
				if (m_pointsInstant.bItemGrid[bCell] == iExceptionCell)
				{
					if (bSize == 1)
						return true;

					int j = 1;
					BYTE bPage = (bCell - COSTUME_INVENTORY_SLOT_START) / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT);

					do
					{
						UINT p = bCell + (5 * j);

						if (p >= COSTUME_INVENTORY_SLOT_END)
							return false;

						if ((p - COSTUME_INVENTORY_SLOT_START) / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT) != bPage)
							return false;

						if (m_pointsInstant.bItemGrid[p])
							if (m_pointsInstant.bItemGrid[p] != iExceptionCell)
								return false;
					}
					while (++j < bSize);

					return true;
				}
				else
					return false;
			}

			// Å©±â°¡ 1ÀÌ¸é ÇÑÄ­À» Â÷ÁöÇÏ´Â °ÍÀÌ¹Ç·Î ±×³É ¸®ÅÏ
			if (1 == bSize)
				return true;
			else
			{
				int j = 1;
				BYTE bPage = (bCell - COSTUME_INVENTORY_SLOT_START) / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT);
				do
				{
					UINT p = bCell + (5 * j);

					if (p >= COSTUME_INVENTORY_SLOT_END)
						return false;
					if ((p - COSTUME_INVENTORY_SLOT_START) / (SPECIAL_INVENTORY_MAX_NUM / SPECIAL_INVENTORY_PAGE_COUNT) != bPage)
						return false;

					if (m_pointsInstant.bItemGrid[p])
						if (m_pointsInstant.bItemGrid[p] != iExceptionCell)
							return false;
				}
				while (++j < bSize);

				return true;
			}
		}
#endif
			else if (bCell >= INVENTORY_MAX_NUM)
				return false;

			if (m_pointsInstant.bItemGrid[bCell])
			{
				if (m_pointsInstant.bItemGrid[bCell] == iExceptionCell)
				{
					if (bSize == 1)
						return true;

					int j = 1;
					BYTE bPage = bCell / (INVENTORY_MAX_NUM / 4);

					do
					{
						BYTE p = bCell + (5 * j);

						if (p >= INVENTORY_MAX_NUM)
							return false;

						if (p / (INVENTORY_MAX_NUM / 4) != bPage)
							return false;

						if (m_pointsInstant.bItemGrid[p])
							if (m_pointsInstant.bItemGrid[p] != iExceptionCell)
								return false;
					}
					while (++j < bSize);

					return true;
				}
				else
					return false;
			}

			// Å©±â°¡ 1ÀÌ¸é ÇÑÄ­À» Â÷ÁöÇÏ´Â °ÍÀÌ¹Ç·Î ±×³É ¸®ÅÏ
			if (1 == bSize)
				return true;
			else
			{
				int j = 1;
				BYTE bPage = bCell / (INVENTORY_MAX_NUM / 4);

				do
				{
					BYTE p = bCell + (5 * j);

					if (p >= INVENTORY_MAX_NUM)
						return false;

					if (p / (INVENTORY_MAX_NUM / 4) != bPage)
						return false;

					if (m_pointsInstant.bItemGrid[p])
						if (m_pointsInstant.bItemGrid[p] != iExceptionCell)
							return false;
				}
				while (++j < bSize);

				return true;
			}
		}
		break;
	case DRAGON_SOUL_INVENTORY:
		{
			WORD wCell = Cell.cell;
			if (wCell >= DRAGON_SOUL_INVENTORY_MAX_NUM)
				return false;

			// bItemCellÀº 0ÀÌ falseÀÓÀ» ³ªÅ¸³»±â À§ÇØ + 1 ÇØ¼­ Ã³¸®ÇÑ´Ù.
			// µû¶ó¼­ iExceptionCell¿¡ 1À» ´õÇØ ºñ±³ÇÑ´Ù.
			iExceptionCell++;

			if (m_pointsInstant.wDSItemGrid[wCell])
			{
				if (m_pointsInstant.wDSItemGrid[wCell] == iExceptionCell)
				{
					if (bSize == 1)
						return true;

					int j = 1;

					do
					{
						short p = wCell + (DRAGON_SOUL_BOX_COLUMN_NUM * j);

						if (p >= DRAGON_SOUL_INVENTORY_MAX_NUM)
							return false;

						if (m_pointsInstant.wDSItemGrid[p])
							if (m_pointsInstant.wDSItemGrid[p] != iExceptionCell)
								return false;
					}
					while (++j < bSize);

					return true;
				}
				else
					return false;
			}

			// Å©±â°¡ 1ÀÌ¸é ÇÑÄ­À» Â÷ÁöÇÏ´Â °ÍÀÌ¹Ç·Î ±×³É ¸®ÅÏ
			if (1 == bSize)
				return true;
			else
			{
				int j = 1;

				do
				{
					short p = wCell + (DRAGON_SOUL_BOX_COLUMN_NUM * j);

					if (p >= DRAGON_SOUL_INVENTORY_MAX_NUM)
						return false;

					if (m_pointsInstant.bItemGrid[p])
						if (m_pointsInstant.wDSItemGrid[p] != iExceptionCell)
							return false;
				}
				while (++j < bSize);

				return true;
			}
		}
#ifdef __ATTR_SWITCH_SYSTEM__
	case SWITCHBOT:
	{
		WORD wCell = Cell.cell;
		if (wCell >= SWITCHBOT_SLOT_COUNT)
			return false;

		if (m_pointsInstant.pSwitchbotItems[wCell])
			return false;

		return true;
	}
	break;
#endif

	case BUFFI_INVENTORY:
	{
		WORD wCell = Cell.cell;
		if (wCell >= BUFFI_INVENTORY_SLOT_COUNT)
			return false;

		if (m_pointsInstant.pBuffiItems[wCell])
			return false;

		return true;
	}
	break;

	}
	
	return false;
}

int CHARACTER::GetEmptyInventory(BYTE size) const
{
	// NOTE: ÇöÀç ÀÌ ÇÔ¼ö´Â ¾ÆÀÌÅÛ Áö±Þ, È¹µæ µîÀÇ ÇàÀ§¸¦ ÇÒ ¶§ ÀÎº¥Åä¸®ÀÇ ºó Ä­À» Ã£±â À§ÇØ »ç¿ëµÇ°í ÀÖ´Âµ¥,
	//		º§Æ® ÀÎº¥Åä¸®´Â Æ¯¼ö ÀÎº¥Åä¸®ÀÌ¹Ç·Î °Ë»çÇÏÁö ¾Êµµ·Ï ÇÑ´Ù. (±âº» ÀÎº¥Åä¸®: INVENTORY_MAX_NUM ±îÁö¸¸ °Ë»ç)
	for ( int i = 0; i < INVENTORY_MAX_NUM; ++i)
		if (IsEmptyItemGrid(TItemPos (INVENTORY, i), size))
			return i;
	return -1;
}

int CHARACTER::GetEmptyInventoryCount(BYTE size) const
{
	// NOTE : ÇöÀç ÀÌ ÇÔ¼ö´Â ¾ÆÀÌÅÛ Áö±Þ, È¹µæ µîÀÇ ÇàÀ§¸¦ ÇÒ ¶§ ÀÎº¥Åä¸®ÀÇ ºó Ä­À» Ã£±â À§ÇØ »ç¿ëµÇ°í ÀÖ´Âµ¥,
	// º§Æ® ÀÎº¥Åä¸®´Â Æ¯¼ö ÀÎº¥Åä¸®ÀÌ¹Ç·Î °Ë»çÇÏÁö ¾Êµµ·Ï ÇÑ´Ù. (±âº» ÀÎº¥Åä¸®: INVENTORY_MAX_NUM ±îÁö¸¸ °Ë»ç)
	int emptyCount = 0;
	for (int i = 0; i < INVENTORY_MAX_NUM; ++i)
	{
		if (IsEmptyItemGrid(TItemPos(INVENTORY, i), size))
			++emptyCount;
	}

	return emptyCount;
}

int CHARACTER::GetEmptyDragonSoulInventory(LPITEM pItem) const
{
	if (NULL == pItem || !pItem->IsDragonSoul())
		return -1;

	if (!DragonSoul_IsQualified())
	{
		return -1;
	}
	BYTE bSize = pItem->GetSize();
	WORD wBaseCell = DSManager::instance().GetBasePosition(pItem);

	if (WORD_MAX == wBaseCell)
		return -1;

	for (int i = 0; i < DRAGON_SOUL_BOX_SIZE; ++i)
		if (IsEmptyItemGrid(TItemPos(DRAGON_SOUL_INVENTORY, i + wBaseCell), bSize))
			return i + wBaseCell;

	return -1;
}

#if defined(__SPECIAL_INVENTORY_SYSTEM__)
int CHARACTER::GetEmptySkillBookInventory(BYTE size) const
{
	for (int i = SKILL_BOOK_INVENTORY_SLOT_START; i < SKILL_BOOK_INVENTORY_SLOT_END; ++i)
		if (IsEmptyItemGrid(TItemPos(INVENTORY, i), size))
			return i;

	return -1;
}

int CHARACTER::GetEmptyUpgradeItemsInventory(BYTE size) const
{
	for (int i = UPGRADE_ITEMS_INVENTORY_SLOT_START; i < UPGRADE_ITEMS_INVENTORY_SLOT_END; ++i)
		if (IsEmptyItemGrid(TItemPos(INVENTORY, i), size))
			return i;

	return -1;
}

int CHARACTER::GetEmptyStoneInventory(BYTE size) const
{
	for (int i = STONE_INVENTORY_SLOT_START; i < STONE_INVENTORY_SLOT_END; ++i)
		if (IsEmptyItemGrid(TItemPos(INVENTORY, i), size))
			return i;

	return -1;
}

int CHARACTER::GetEmptyGiftBoxInventory(BYTE size) const
{
	for (int i = GIFT_BOX_INVENTORY_SLOT_START; i < GIFT_BOX_INVENTORY_SLOT_END; ++i)
		if (IsEmptyItemGrid(TItemPos(INVENTORY, i), size))
			return i;

	return -1;
}

int CHARACTER::GetEmptyEnchantInventory(BYTE size) const
{
	for (int i = ENCHANT_INVENTORY_SLOT_START; i < ENCHANT_INVENTORY_SLOT_END; ++i)
		if (IsEmptyItemGrid(TItemPos(INVENTORY, i), size))
			return i;

	return -1;
}

int CHARACTER::GetEmptyCostumeInventory(BYTE size) const
{
	for (int i = COSTUME_INVENTORY_SLOT_START; i < COSTUME_INVENTORY_SLOT_END; ++i)
		if (IsEmptyItemGrid(TItemPos(INVENTORY, i), size))
			return i;

	return -1;
}
#endif

void CHARACTER::CopyDragonSoulItemGrid(std::vector<WORD>& vDragonSoulItemGrid) const
{
	vDragonSoulItemGrid.resize(DRAGON_SOUL_INVENTORY_MAX_NUM);

	std::copy(m_pointsInstant.wDSItemGrid, m_pointsInstant.wDSItemGrid + DRAGON_SOUL_INVENTORY_MAX_NUM, vDragonSoulItemGrid.begin());
}

int CHARACTER::CountEmptyInventory() const
{
	int	count = 0;

	for (int i = 0; i < INVENTORY_MAX_NUM; ++i)
		if (GetInventoryItem(i))
			count += GetInventoryItem(i)->GetSize();

	return (INVENTORY_MAX_NUM - count);
}

void TransformRefineItem(LPITEM pkOldItem, LPITEM pkNewItem)
{
	// ACCESSORY_REFINE
	if (pkOldItem->IsAccessoryForSocket())
	{
		for (int i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
		{
			pkNewItem->SetSocket(i, pkOldItem->GetSocket(i));
		}
		//pkNewItem->StartAccessorySocketExpireEvent();
	}
	// END_OF_ACCESSORY_REFINE
	else
	{
		// ¿©±â¼­ ±úÁø¼®ÀÌ ÀÚµ¿ÀûÀ¸·Î Ã»¼Ò µÊ
		for (int i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
		{
			if (!pkOldItem->GetSocket(i))
				break;
			else
				pkNewItem->SetSocket(i, 1);
		}

		// ¼ÒÄÏ ¼³Á¤
		int slot = 0;

		for (int i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
		{
			long socket = pkOldItem->GetSocket(i);

			if (socket > 2 && socket != ITEM_BROKEN_METIN_VNUM)
				pkNewItem->SetSocket(slot++, socket);
		}

	}

	// ¸ÅÁ÷ ¾ÆÀÌÅÛ ¼³Á¤
	pkOldItem->CopyAttributeTo(pkNewItem);
}

void NotifyRefineSuccess(LPCHARACTER ch, LPITEM item, const char* way)
{
	if (NULL != ch && item != NULL)
	{
		ch->ChatPacket(CHAT_TYPE_COMMAND, "RefineSuceeded");

		LogManager::instance().RefineLog(ch->GetPlayerID(), item->GetName(), item->GetID(), item->GetRefineLevel(), 1, way);
	}
}

void NotifyRefineFail(LPCHARACTER ch, LPITEM item, const char* way, int success = 0)
{
	if (NULL != ch && NULL != item)
	{
		ch->ChatPacket(CHAT_TYPE_COMMAND, "RefineFailed");

		LogManager::instance().RefineLog(ch->GetPlayerID(), item->GetName(), item->GetID(), item->GetRefineLevel(), success, way);
	}
}

void CHARACTER::SetRefineNPC(LPCHARACTER ch)
{
	if ( ch != NULL )
	{
		m_dwRefineNPCVID = ch->GetVID();
	}
	else
	{
		m_dwRefineNPCVID = 0;
	}
}

bool CHARACTER::DoRefine(LPITEM item, bool bMoneyOnly)
{
	if (!CanHandleItem(true))
	{
		ClearRefineMode();
		return false;
	}
	
	//°³·® ½Ã°£Á¦ÇÑ : upgrade_refine_scroll.quest ¿¡¼­ °³·®ÈÄ 5ºÐÀÌ³»¿¡ ÀÏ¹Ý °³·®À» 
	//ÁøÇàÇÒ¼ö ¾øÀ½
	if (quest::CQuestManager::instance().GetEventFlag("update_refine_time") != 0)
	{
		if (get_global_time() < quest::CQuestManager::instance().GetEventFlag("update_refine_time") + (60 * 5))
		{
			sys_log(0, "can't refine %d %s", GetPlayerID(), GetName());
			return false;
		}
	}

	const TRefineTable * prt = CRefineManager::instance().GetRefineRecipe(item->GetRefineSet());

	if (!prt)
		return false;

	DWORD result_vnum = item->GetRefinedVnum();
	DWORD result_fail_vnum = item->GetRefineFromVnum();

	// REFINE_COST
	int cost = ComputeRefineFee(prt->cost);

	int RefineChance = GetQuestFlag("main_quest_lv7.refine_chance");

	if (RefineChance > 0)
	{
		if (!item->CheckItemUseLevel(20) || item->GetType() != ITEM_WEAPON)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¹«·á °³·® ±âÈ¸´Â 20 ÀÌÇÏÀÇ ¹«±â¸¸ °¡´ÉÇÕ´Ï´Ù"));
			return false;
		}

		cost = 0;
		SetQuestFlag("main_quest_lv7.refine_chance", RefineChance - 1);
	}
	// END_OF_REFINE_COST

	if (result_vnum == 0)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´õ ÀÌ»ó °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return false;
	}

	if (item->GetType() == ITEM_USE && item->GetSubType() == USE_TUNING)
		return false;

	TItemTable * pProto = ITEM_MANAGER::instance().GetTable(item->GetRefinedVnum());

	if (!pProto)
	{
		sys_err("DoRefine NOT GET ITEM PROTO %d", item->GetRefinedVnum());
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ ¾ÆÀÌÅÛÀº °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return false;
	}

	// Check level limit in korea only
	if (!g_iUseLocale)
	{
		for (int i = 0; i < ITEM_LIMIT_MAX_NUM; ++i)
		{
			long limit = pProto->aLimits[i].lValue;

			switch (pProto->aLimits[i].bType)
			{
				case LIMIT_LEVEL:
					if (GetLevel() < limit)
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°³·®µÈ ÈÄ ¾ÆÀÌÅÛÀÇ ·¹º§ Á¦ÇÑº¸´Ù ·¹º§ÀÌ ³·½À´Ï´Ù."));
						return false;
					}
					break;
			}
		}
	}

	// REFINE_COST
	if (GetGold() < cost)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°³·®À» ÇÏ±â À§ÇÑ µ·ÀÌ ºÎÁ·ÇÕ´Ï´Ù."));
		return false;
	}

#ifdef __BATTLE_PASS__
	GiveProgressMissionBattlePass(8);
#endif

	if (!bMoneyOnly && !RefineChance)
	{
		for (int i = 0; i < prt->material_count; ++i)
		{
			if (CountSpecifyItem(prt->materials[i].vnum) < prt->materials[i].count)
			{
				if (test_server)
				{
					ChatPacket(CHAT_TYPE_INFO, "Find %d, count %d, require %d", prt->materials[i].vnum, CountSpecifyItem(prt->materials[i].vnum), prt->materials[i].count);
				}
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°³·®À» ÇÏ±â À§ÇÑ Àç·á°¡ ºÎÁ·ÇÕ´Ï´Ù."));
				return false;
			}
		}

		for (int i = 0; i < prt->material_count; ++i)
			RemoveSpecifyItem(prt->materials[i].vnum, prt->materials[i].count);
	}

	int prob = number(1, 100);

	if (IsRefineThroughGuild() || bMoneyOnly)
		prob -= 10;
	// END_OF_REFINE_COST

	if (prob <= prt->prob)
	{
		// ¼º°ø! ¸ðµç ¾ÆÀÌÅÛÀÌ »ç¶óÁö°í, °°Àº ¼Ó¼ºÀÇ ´Ù¸¥ ¾ÆÀÌÅÛ È¹µæ
		LPITEM pkNewItem = ITEM_MANAGER::instance().CreateItem(result_vnum, 1, 0, false);

		if (pkNewItem)
		{
			ITEM_MANAGER::CopyAllAttrTo(item, pkNewItem);
			LogManager::instance().ItemLog(this, pkNewItem, "REFINE SUCCESS", pkNewItem->GetName());

			// BYTE bCell = item->GetCell();

			// DETAIL_REFINE_LOG
			NotifyRefineSuccess(this, item, IsRefineThroughGuild() ? "GUILD" : "POWER");
			DBManager::instance().SendMoneyLog(MONEY_LOG_REFINE, item->GetVnum(), -cost);
			// item->SetCount(item->GetCount() - 1);
			// END_OF_DETAIL_REFINE_LOG

			if (item->GetCount() == 1)
			{
				if (item->IsStone())
				{
					ITEM_MANAGER::instance().RemoveItem(item, "REMOVE (REFINE SUCCESS)");
					AutoGiveItem(pkNewItem);
				}
				else
				{
					BYTE bCell = item->GetCell();
					
					ITEM_MANAGER::instance().RemoveItem(item, "REMOVE (REFINE SUCCESS)");
					pkNewItem->AddToCharacter(this, TItemPos(INVENTORY, bCell));
				}
			}
			else
			{
				item->SetCount(item->GetCount() - 1);
				
				AutoGiveItem(pkNewItem);
			}

			if (pkNewItem->GetVnum() == 13149)
				CHARACTER_MANAGER::Instance().SetRewardData(REWARD_TITAN,GetName(), true);

			if (pkNewItem->GetVnum() == 14229 || pkNewItem->GetVnum() == 16229 || pkNewItem->GetVnum() == 17229)
				CHARACTER_MANAGER::Instance().SetRewardData(REWARD_SOUL_CRYSTAL,GetName(), true);

			if (pkNewItem->GetVnum() == 18009)
				CHARACTER_MANAGER::Instance().SetRewardData(REWARD_BELT_30,GetName(), true);

			if (pkNewItem->GetVnum() == 18019)
				CHARACTER_MANAGER::Instance().SetRewardData(REWARD_BELT_50,GetName(), true);

			if (pkNewItem->GetVnum() == 9625 || pkNewItem->GetVnum() == 9855 || pkNewItem->GetVnum() == 10085 || pkNewItem->GetVnum() == 10315 || pkNewItem->GetVnum() == 10545 || pkNewItem->GetVnum() == 10775)
				CHARACTER_MANAGER::Instance().SetRewardData(REWARD_PENDANT,GetName(), true);

			// AutoGiveItem(pkNewItem);
			ITEM_MANAGER::instance().FlushDelayedSave(pkNewItem);

			sys_log(0, "Refine Success %d", cost);
			pkNewItem->AttrLog();
			//PointChange(POINT_GOLD, -cost);
			sys_log(0, "PayPee %d", cost);
			PayRefineFee(cost);
			sys_log(0, "PayPee End %d", cost);
		}
		else
		{
			// DETAIL_REFINE_LOG
			// ¾ÆÀÌÅÛ »ý¼º¿¡ ½ÇÆÐ -> °³·® ½ÇÆÐ·Î °£ÁÖ
			sys_err("cannot create item %u", result_vnum);
			NotifyRefineFail(this, item, IsRefineThroughGuild() ? "GUILD" : "POWER");
			// END_OF_DETAIL_REFINE_LOG
		}
	}
	else
	{
		if (bMoneyOnly)
		{
			LPITEM pkNewItem = ITEM_MANAGER::instance().CreateItem(result_fail_vnum, 1, 0, false);
	
			if (pkNewItem)
			{
				ITEM_MANAGER::CopyAllAttrTo(item, pkNewItem);
				LogManager::instance().ItemLog(this, pkNewItem, "REFINE FAIL", pkNewItem->GetName());
	
				// BYTE bCell = item->GetCell();
	
				DBManager::instance().SendMoneyLog(MONEY_LOG_REFINE, item->GetVnum(), -prt->cost);
				NotifyRefineFail(this, item, IsRefineThroughGuild() ? "GUILD" : "POWER");
				// item->SetCount(item->GetCount() - 1);
				// AutoGiveItem(pkNewItem);

				if (item->GetCount() == 1)
				{
					if (item->IsStone())
					{
						ITEM_MANAGER::instance().RemoveItem(item, "REMOVE (REFINE SUCCESS)");
						AutoGiveItem(pkNewItem);
					}
					else
					{
						BYTE bCell = item->GetCell();
						
						ITEM_MANAGER::instance().RemoveItem(item, "REMOVE (REFINE SUCCESS)");
						pkNewItem->AddToCharacter(this, TItemPos(INVENTORY, bCell));
					}
				}
				else
				{
					item->SetCount(item->GetCount() - 1);
					
					AutoGiveItem(pkNewItem);
				}

				ITEM_MANAGER::instance().FlushDelayedSave(pkNewItem);
	
				pkNewItem->AttrLog();
	
				//PointChange(POINT_GOLD, -prt->cost);
				PayRefineFee(prt->cost);
			}
			else
			{
				// ¾ÆÀÌÅÛ »ý¼º¿¡ ½ÇÆÐ -> °³·® ½ÇÆÐ·Î °£ÁÖ
				sys_err("cannot create item %u", result_fail_vnum);
				NotifyRefineFail(this, item, IsRefineThroughGuild() ? "GUILD" : "POWER");
			}
		}
		else
		{
			// ??! ?? ???? ???.
			DBManager::instance().SendMoneyLog(MONEY_LOG_REFINE, item->GetVnum(), -cost);
			NotifyRefineFail(this, item, IsRefineThroughGuild() ? "GUILD" : "POWER");
			item->AttrLog();
			// ITEM_MANAGER::instance().RemoveItem(item, "REMOVE (REFINE FAIL)");
			item->SetCount(item->GetCount() - 1);

			//PointChange(POINT_GOLD, -cost);
			PayRefineFee(cost);
		}
	}

	return true;
}

enum enum_RefineScrolls
{
	CHUKBOK_SCROLL = 0, //Parchemin de B??iction
	HYUNIRON_CHN   = 1, // Pierre magique
	YONGSIN_SCROLL = 2, //Parchemin du Dieu Dragon
	MUSIN_SCROLL   = 3, // Parchemin de guerre
	YAGONG_SCROLL  = 4, //Manuel du forgeron
	MEMO_SCROLL	   = 5, //Notes du forgeron
	BDRAGON_SCROLL	= 6,
	FIRST_CRYSTAL_SCROLL = 7, // Parchemin de cristal
	SECOND_CRYSTAL_SCROLL = 8, // Parchemin de cristal
};

bool CHARACTER::DoRefineWithScroll(LPITEM item)
{
	if (!CanHandleItem(true))
	{
		ClearRefineMode();
		return false;
	}

	ClearRefineMode();

	//°³·® ½Ã°£Á¦ÇÑ : upgrade_refine_scroll.quest ¿¡¼­ °³·®ÈÄ 5ºÐÀÌ³»¿¡ ÀÏ¹Ý °³·®À» 
	//ÁøÇàÇÒ¼ö ¾øÀ½
	if (quest::CQuestManager::instance().GetEventFlag("update_refine_time") != 0)
	{
		if (get_global_time() < quest::CQuestManager::instance().GetEventFlag("update_refine_time") + (60 * 5))
		{
			sys_log(0, "can't refine %d %s", GetPlayerID(), GetName());
			return false;
		}
	}

	const TRefineTable * prt = CRefineManager::instance().GetRefineRecipe(item->GetRefineSet());

	if (!prt)
		return false;

	LPITEM pkItemScroll;

	// °³·®¼­ Ã¼Å©
	if (m_iRefineAdditionalCell < 0)
		return false;

	pkItemScroll = GetInventoryItem(m_iRefineAdditionalCell);

	if (!pkItemScroll)
		return false;

	if (!(pkItemScroll->GetType() == ITEM_USE && pkItemScroll->GetSubType() == USE_TUNING))
		return false;

	if (pkItemScroll->GetVnum() == item->GetVnum())
		return false;

	DWORD result_vnum = item->GetRefinedVnum();
	DWORD result_fail_vnum = item->GetRefineFromVnum();

	if (result_vnum == 0)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´õ ÀÌ»ó °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return false;
	}

	// MUSIN_SCROLL
	if (pkItemScroll->GetValue(0) == MUSIN_SCROLL)
	{
		if (item->GetRefineLevel() >= 4)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ °³·®¼­·Î ´õ ÀÌ»ó °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù."));
			return false;
		}
	}
	// END_OF_MUSIC_SCROLL

	else if (pkItemScroll->GetValue(0) == MEMO_SCROLL)
	{
		if (item->GetRefineLevel() != pkItemScroll->GetValue(1))
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ °³·®¼­·Î °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù."));
			return false;
		}
	}
	else if (pkItemScroll->GetVnum() == 25051)
	{
		if (item->GetType() != ITEM_METIN || item->GetRefineLevel() != 4)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ ¾ÆÀÌÅÛÀ¸·Î °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù."));
			return false;
		}
	}

	TItemTable * pProto = ITEM_MANAGER::instance().GetTable(item->GetRefinedVnum());

	if (!pProto)
	{
		sys_err("DoRefineWithScroll NOT GET ITEM PROTO %d", item->GetRefinedVnum());
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ ¾ÆÀÌÅÛÀº °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return false;
	}

	// Check level limit in korea only
	if (!g_iUseLocale)
	{
		for (int i = 0; i < ITEM_LIMIT_MAX_NUM; ++i)
		{
			long limit = pProto->aLimits[i].lValue;

			switch (pProto->aLimits[i].bType)
			{
				case LIMIT_LEVEL:
					if (GetLevel() < limit)
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°³·®µÈ ÈÄ ¾ÆÀÌÅÛÀÇ ·¹º§ Á¦ÇÑº¸´Ù ·¹º§ÀÌ ³·½À´Ï´Ù."));
						return false;
					}
					break;
			}
		}
	}

	if (GetGold() < prt->cost)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°³·®À» ÇÏ±â À§ÇÑ µ·ÀÌ ºÎÁ·ÇÕ´Ï´Ù."));
		return false;
	}

	for (int i = 0; i < prt->material_count; ++i)
	{
		if (CountSpecifyItem(prt->materials[i].vnum) < prt->materials[i].count)
		{
			if (test_server)
			{
				ChatPacket(CHAT_TYPE_INFO, "Find %d, count %d, require %d", prt->materials[i].vnum, CountSpecifyItem(prt->materials[i].vnum), prt->materials[i].count);
			}
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°³·®À» ÇÏ±â À§ÇÑ Àç·á°¡ ºÎÁ·ÇÕ´Ï´Ù."));
			return false;
		}
	}

	for (int i = 0; i < prt->material_count; ++i)
		RemoveSpecifyItem(prt->materials[i].vnum, prt->materials[i].count);

	int prob = number(1, 100);
	int success_prob = prt->prob;
	bool bDestroyWhenFail = false;

	const char* szRefineType = "SCROLL";

	if (pkItemScroll->GetValue(0) == FIRST_CRYSTAL_SCROLL || pkItemScroll->GetValue(0) == SECOND_CRYSTAL_SCROLL )
	{
		szRefineType = "CRYSTAL_SCROLL";
		bDestroyWhenFail = true;
	}

	// DETAIL_REFINE_LOG
	if (pkItemScroll->GetValue(0) == HYUNIRON_CHN || 
		pkItemScroll->GetValue(0) == YONGSIN_SCROLL || 
		pkItemScroll->GetValue(0) == YAGONG_SCROLL) // ÇöÃ¶, ¿ë½ÅÀÇ Ãàº¹¼­, ¾ß°øÀÇ ºñÀü¼­  Ã³¸®
	{
		if (pkItemScroll->GetValue(0) == YONGSIN_SCROLL || pkItemScroll->GetValue(0) == YAGONG_SCROLL)
		{
			success_prob = MIN(100, success_prob + pkItemScroll->GetValue(1));
			// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Test: %d"),success_prob);
		}
		else if (pkItemScroll->GetValue(0) == HYUNIRON_CHN)
		{
			success_prob = MIN(100, success_prob + pkItemScroll->GetValue(1));
			// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Test: %d"),success_prob);
			bDestroyWhenFail = true;
		}
		else
		{
			sys_err("REFINE : Unknown refine scroll item. Value0: %d", pkItemScroll->GetValue(0));
		}

		if (test_server) 
		{
			ChatPacket(CHAT_TYPE_INFO, "[Only Test] Success_Prob %d, RefineLevel %d ", success_prob, item->GetRefineLevel());
		}

		// DETAIL_REFINE_LOG
		if (pkItemScroll->GetValue(0) == HYUNIRON_CHN)
		{
			szRefineType = "HYUNIRON";
		}
		else if (pkItemScroll->GetValue(0) == YONGSIN_SCROLL)
		{
			szRefineType = "GOD_SCROLL";
		}
		else if (pkItemScroll->GetValue(0) == YAGONG_SCROLL)
		{
			szRefineType = "YAGONG_SCROLL";
		}
		// END_OF_DETAIL_REFINE_LOG
	}

	// DETAIL_REFINE_LOG
	if (pkItemScroll->GetValue(0) == MUSIN_SCROLL) // ¹«½ÅÀÇ Ãàº¹¼­´Â 100% ¼º°ø (+4±îÁö¸¸)
	{
		success_prob = MIN(100, success_prob + pkItemScroll->GetValue(1));
		szRefineType = "MUSIN_SCROLL";
	}

	else if (pkItemScroll->GetValue(0) == MEMO_SCROLL)
	{
		success_prob = MIN(100, success_prob + pkItemScroll->GetValue(1));
		szRefineType = "MEMO_SCROLL";
	}
	else if (pkItemScroll->GetValue(0) == BDRAGON_SCROLL)
	{
		success_prob = MIN(100, success_prob + pkItemScroll->GetValue(1));
		// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Test: %d"),success_prob);
		bDestroyWhenFail = true;
		szRefineType = "BDRAGON_SCROLL";
	}
	// END_OF_DETAIL_REFINE_LOG

#ifdef __BATTLE_PASS__
	GiveProgressMissionBattlePass(14);
#endif

	if (pkItemScroll->GetVnum() != UNIQUE_METAL_MAGIQUE)
		pkItemScroll->SetCount(pkItemScroll->GetCount() - 1);
	if (prob <= success_prob)
	{
		// ¼º°ø! ¸ðµç ¾ÆÀÌÅÛÀÌ »ç¶óÁö°í, °°Àº ¼Ó¼ºÀÇ ´Ù¸¥ ¾ÆÀÌÅÛ È¹µæ
		LPITEM pkNewItem = ITEM_MANAGER::instance().CreateItem(result_vnum, 1, 0, false);

		if (pkNewItem)
		{
			ITEM_MANAGER::CopyAllAttrTo(item, pkNewItem);
			LogManager::instance().ItemLog(this, pkNewItem, "REFINE SUCCESS", pkNewItem->GetName());

			// BYTE bCell = item->GetCell();

			NotifyRefineSuccess(this, item, szRefineType);
			DBManager::instance().SendMoneyLog(MONEY_LOG_REFINE, item->GetVnum(), -prt->cost);
			// item->SetCount(item->GetCount() - 1);

			if (item->GetCount() == 1)
			{
				if (item->IsStone())
				{
					ITEM_MANAGER::instance().RemoveItem(item, "REMOVE (REFINE SUCCESS)");
					AutoGiveItem(pkNewItem);
				}
				else
				{
					BYTE bCell = item->GetCell();
					
					ITEM_MANAGER::instance().RemoveItem(item, "REMOVE (REFINE SUCCESS)");
					pkNewItem->AddToCharacter(this, TItemPos(INVENTORY, bCell));
				}
			}
			else
			{
				item->SetCount(item->GetCount() - 1);
				
				AutoGiveItem(pkNewItem);
			}

			if (pkNewItem->GetVnum() == 13149)
				CHARACTER_MANAGER::Instance().SetRewardData(REWARD_TITAN,GetName(), true);

			if (pkNewItem->GetVnum() == 14229 || pkNewItem->GetVnum() == 16229 || pkNewItem->GetVnum() == 17229)
				CHARACTER_MANAGER::Instance().SetRewardData(REWARD_SOUL_CRYSTAL,GetName(), true);

			if (pkNewItem->GetVnum() == 18009)
				CHARACTER_MANAGER::Instance().SetRewardData(REWARD_BELT_30,GetName(), true);

			if (pkNewItem->GetVnum() == 18019)
				CHARACTER_MANAGER::Instance().SetRewardData(REWARD_BELT_50,GetName(), true);

			if (pkNewItem->GetVnum() == 9625 || pkNewItem->GetVnum() == 9855 || pkNewItem->GetVnum() == 10085 || pkNewItem->GetVnum() == 10315 || pkNewItem->GetVnum() == 10545 || pkNewItem->GetVnum() == 10775)
				CHARACTER_MANAGER::Instance().SetRewardData(REWARD_PENDANT,GetName(), true);

			// AutoGiveItem(pkNewItem);
			ITEM_MANAGER::instance().FlushDelayedSave(pkNewItem);
			pkNewItem->AttrLog();
			//PointChange(POINT_GOLD, -prt->cost);
			PayRefineFee(prt->cost);
		}
		else
		{
			// ¾ÆÀÌÅÛ »ý¼º¿¡ ½ÇÆÐ -> °³·® ½ÇÆÐ·Î °£ÁÖ
			sys_err("cannot create item %u", result_vnum);
			NotifyRefineFail(this, item, szRefineType);
		}
	}
	else if (!bDestroyWhenFail && result_fail_vnum)
	{
		// ½ÇÆÐ! ¸ðµç ¾ÆÀÌÅÛÀÌ »ç¶óÁö°í, °°Àº ¼Ó¼ºÀÇ ³·Àº µî±ÞÀÇ ¾ÆÀÌÅÛ È¹µæ
		LPITEM pkNewItem = ITEM_MANAGER::instance().CreateItem(result_fail_vnum, 1, 0, false);

		if (pkNewItem)
		{
			ITEM_MANAGER::CopyAllAttrTo(item, pkNewItem);
			LogManager::instance().ItemLog(this, pkNewItem, "REFINE FAIL", pkNewItem->GetName());

			// BYTE bCell = item->GetCell();

			DBManager::instance().SendMoneyLog(MONEY_LOG_REFINE, item->GetVnum(), -prt->cost);
			NotifyRefineFail(this, item, szRefineType, -1);
			// ITEM_MANAGER::instance().RemoveItem(item, "REMOVE (REFINE FAIL)");
			// item->SetCount(item->GetCount() - 1);

			if (item->GetCount() == 1)
			{
				if (item->IsStone())
				{
					ITEM_MANAGER::instance().RemoveItem(item, "REMOVE (REFINE SUCCESS)");
					AutoGiveItem(pkNewItem);
				}
				else
				{
					BYTE bCell = item->GetCell();
					
					ITEM_MANAGER::instance().RemoveItem(item, "REMOVE (REFINE SUCCESS)");
					pkNewItem->AddToCharacter(this, TItemPos(INVENTORY, bCell));
				}
			}
			else
			{
				item->SetCount(item->GetCount() - 1);
				
				AutoGiveItem(pkNewItem);
			}

			// pkNewItem->AddToCharacter(this, TItemPos(INVENTORY, bCell)); 
			// AutoGiveItem(pkNewItem);
			ITEM_MANAGER::instance().FlushDelayedSave(pkNewItem);

			pkNewItem->AttrLog();

			//PointChange(POINT_GOLD, -prt->cost);
			PayRefineFee(prt->cost);
		}
		else
		{
			// ¾ÆÀÌÅÛ »ý¼º¿¡ ½ÇÆÐ -> °³·® ½ÇÆÐ·Î °£ÁÖ
			sys_err("cannot create item %u", result_fail_vnum);
			NotifyRefineFail(this, item, szRefineType);
		}
	}
	else
	{
		NotifyRefineFail(this, item, szRefineType); // °³·®½Ã ¾ÆÀÌÅÛ »ç¶óÁöÁö ¾ÊÀ½
		
		PayRefineFee(prt->cost);
	}

	return true;
}

bool CHARACTER::RefineInformation(DWORD bCell, BYTE bType, int iAdditionalCell)
{
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
	if (bCell > INVENTORY_MAX_NUM + SPECIAL_INVENTORY_MAX_PAGE_NUM)
		return false;
#else
	if (bCell > INVENTORY_MAX_NUM)
		return false;
#endif

	LPITEM item = GetInventoryItem(bCell);

	if (!item)
		return false;

	if (item->GetType() == ITEM_ARMOR && item->GetSubType() == ARMOR_ACCE)
	{
		return false;
	}

	// REFINE_COST
	if (bType == REFINE_TYPE_MONEY_ONLY && !GetQuestFlag("deviltower_zone.can_refine"))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»ç±Í Å¸¿ö ¿Ï·á º¸»óÀº ÇÑ¹ø±îÁö »ç¿ë°¡´ÉÇÕ´Ï´Ù."));
		return false;
	}
	// END_OF_REFINE_COST

	TPacketGCRefineInformation p;

	p.header = HEADER_GC_REFINE_INFORMATION;
	p.pos = bCell;
	p.src_vnum = item->GetVnum();
	p.result_vnum = item->GetRefinedVnum();
	p.type = bType;

	if (p.result_vnum == 0)
	{
		sys_err("RefineInformation p.result_vnum == 0");
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ ¾ÆÀÌÅÛÀº °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return false;
	}

	if (item->GetType() == ITEM_USE && item->GetSubType() == USE_TUNING)
	{
		if (bType == 0)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ ¾ÆÀÌÅÛÀº ÀÌ ¹æ½ÄÀ¸·Î´Â °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù."));
			return false;
		}
		else
		{
			LPITEM itemScroll = GetInventoryItem(iAdditionalCell);
			if (!itemScroll || item->GetVnum() == itemScroll->GetVnum())
			{
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°°Àº °³·®¼­¸¦ ÇÕÄ¥ ¼ö´Â ¾ø½À´Ï´Ù."));
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Ãàº¹ÀÇ ¼­¿Í ÇöÃ¶À» ÇÕÄ¥ ¼ö ÀÖ½À´Ï´Ù."));
				return false;
			}
		}
	}

	CRefineManager & rm = CRefineManager::instance();

	const TRefineTable* prt = rm.GetRefineRecipe(item->GetRefineSet());

	if (!prt)
	{
		sys_err("RefineInformation NOT GET REFINE SET %d", item->GetRefineSet());
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ ¾ÆÀÌÅÛÀº °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return false;
	}

	// REFINE_COST
	
	//MAIN_QUEST_LV7
	if (GetQuestFlag("main_quest_lv7.refine_chance") > 0)
	{
		// ÀÏº»Àº Á¦¿Ü
		if (!item->CheckItemUseLevel(20) || item->GetType() != ITEM_WEAPON)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¹«·á °³·® ±âÈ¸´Â 20 ÀÌÇÏÀÇ ¹«±â¸¸ °¡´ÉÇÕ´Ï´Ù"));
			return false;
		}
		p.cost = 0;
	}
	else
		p.cost = ComputeRefineFee(prt->cost);
	
	//END_MAIN_QUEST_LV7

	p.prob = prt->prob;

	LPITEM itemScroll = GetInventoryItem(iAdditionalCell);
	if (itemScroll)
		p.prob += itemScroll->GetValue(1);

	if (bType == REFINE_TYPE_MONEY_ONLY)
	{
		p.material_count = 0;
		memset(p.materials, 0, sizeof(p.materials));
	}
	else
	{
		p.material_count = prt->material_count;
		thecore_memcpy(&p.materials, prt->materials, sizeof(prt->materials));
	}
	// END_OF_REFINE_COST

	GetDesc()->Packet(&p, sizeof(TPacketGCRefineInformation));

	SetRefineMode(iAdditionalCell);
	return true;
}

bool CHARACTER::RefineItem(LPITEM pkItem, LPITEM pkTarget)
{
	if (!CanHandleItem())
		return false;

	if (pkItem->GetSubType() == USE_TUNING)
	{
		// XXX ¼º´É, ¼ÒÄÏ °³·®¼­´Â »ç¶óÁ³½À´Ï´Ù...
		// XXX ¼º´É°³·®¼­´Â Ãàº¹ÀÇ ¼­°¡ µÇ¾ú´Ù!
		// MUSIN_SCROLL
		if (pkItem->GetValue(0) == MUSIN_SCROLL)
			RefineInformation(pkTarget->GetCell(), REFINE_TYPE_MUSIN, pkItem->GetCell());
		// END_OF_MUSIN_SCROLL
		else if (pkItem->GetValue(0) == HYUNIRON_CHN)
			RefineInformation(pkTarget->GetCell(), REFINE_TYPE_HYUNIRON, pkItem->GetCell());
		else if (pkItem->GetValue(0) == BDRAGON_SCROLL)
		{
			if (pkTarget->GetRefineSet() != 702) return false;
			RefineInformation(pkTarget->GetCell(), REFINE_TYPE_BDRAGON, pkItem->GetCell());
		}
		else
		{
			if (pkTarget->GetRefineSet() == 501) return false;
			RefineInformation(pkTarget->GetCell(), REFINE_TYPE_SCROLL, pkItem->GetCell());
		}
	}
	else if (pkItem->GetSubType() == USE_DETACHMENT && IS_SET(pkTarget->GetFlag(), ITEM_FLAG_REFINEABLE))
	{
		LogManager::instance().ItemLog(this, pkTarget, "USE_DETACHMENT", pkTarget->GetName());

		bool bHasMetinStone = false;

		for (int i = 0; i < ITEM_SOCKET_MAX_NUM; i++)
		{
			long socket = pkTarget->GetSocket(i);
			if (socket > 2 && socket != ITEM_BROKEN_METIN_VNUM)
			{
				bHasMetinStone = true;
				break;
			}
		}

		if (bHasMetinStone)
		{
			for (int i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
			{
				long socket = pkTarget->GetSocket(i);
				if (socket > 2 && socket != ITEM_BROKEN_METIN_VNUM)
				{
					AutoGiveItem(socket);
					pkTarget->SetSocket(i, 1);
				}
			}
			pkItem->SetCount(pkItem->GetCount() - 1);
			return true;
		}
		else
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»©³¾ ¼ö ÀÖ´Â ¸ÞÆ¾¼®ÀÌ ¾ø½À´Ï´Ù."));
			return false;
		}
	}

	return false;
}

EVENTFUNC(kill_campfire_event)
{
	char_event_info* info = dynamic_cast<char_event_info*>( event->info );

	if ( info == NULL )
	{
		sys_err( "kill_campfire_event> <Factor> Null pointer" );
		return 0;
	}

	LPCHARACTER	ch = info->ch;

	if (ch == NULL) { // <Factor>
		return 0;
	}
	ch->m_pkMiningEvent = NULL;
	M2_DESTROY_CHARACTER(ch);
	return 0;
}

bool CHARACTER::GiveRecallItem(LPITEM item)
{
	// int idx = GetMapIndex();
	// int iEmpireByMapIndex = -1;

	// if (idx < 20)
		// iEmpireByMapIndex = 1;
	// else if (idx < 40)
		// iEmpireByMapIndex = 2;
	// else if (idx < 60)
		// iEmpireByMapIndex = 3;
	// else if (idx < 10000)
		// iEmpireByMapIndex = 0;

	// switch (idx)
	// {
		// case 66:
		// case 216:
			// iEmpireByMapIndex = -1;
			// break;
	// }

	// if (iEmpireByMapIndex && GetEmpire() != iEmpireByMapIndex)
	// {
		// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("±â¾ïÇØ µÑ ¼ö ¾ø´Â À§Ä¡ ÀÔ´Ï´Ù."));
		// return false;
	// }

	int pos;

	if (item->GetCount() == 1)	// ¾ÆÀÌÅÛÀÌ ÇÏ³ª¶ó¸é ±×³É ¼ÂÆÃ.
	{
		item->SetSocket(0, GetX());
		item->SetSocket(1, GetY());
	}
	else if ((pos = GetEmptyInventory(item->GetSize())) != -1) // ±×·¸Áö ¾Ê´Ù¸é ´Ù¸¥ ÀÎº¥Åä¸® ½½·ÔÀ» Ã£´Â´Ù.
	{
		LPITEM item2 = ITEM_MANAGER::instance().CreateItem(item->GetVnum(), 1);

		if (NULL != item2)
		{
			item2->SetSocket(0, GetX());
			item2->SetSocket(1, GetY());
			item2->AddToCharacter(this, TItemPos(INVENTORY, pos));

			// item->SetCount(item->GetCount() - 1);
		}
	}
	else
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇ°¿¡ ºó °ø°£ÀÌ ¾ø½À´Ï´Ù."));
		return false;
	}

	return true;
}

void CHARACTER::ProcessRecallItem(LPITEM item)
{
	int idx;

	if ((idx = SECTREE_MANAGER::instance().GetMapIndex(item->GetSocket(0), item->GetSocket(1))) == 0)
		return;

	// int iEmpireByMapIndex = -1;

	// if (idx < 20)
		// iEmpireByMapIndex = 1;
	// else if (idx < 40)
		// iEmpireByMapIndex = 2;
	// else if (idx < 60)
		// iEmpireByMapIndex = 3;
	// else if (idx < 10000)
		// iEmpireByMapIndex = 0;

	switch (idx)
	{
		case 66:
			// iEmpireByMapIndex = -1;
			break;
		// ¾Ç·æ±ºµµ ÀÏ¶§
		case 55: //instance
		case 56: //instance
		case 301:
		case 302:
		case 303:
		case 304:
			if( GetLevel() < 90 )
			{
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛÀÇ ·¹º§ Á¦ÇÑº¸´Ù ·¹º§ÀÌ ³·½À´Ï´Ù."));
				return;
			}
			else
				break;
	}

	sys_log(1, "Recall: %s %d %d -> %d %d", GetName(), GetX(), GetY(), item->GetSocket(0), item->GetSocket(1));
	WarpSet(item->GetSocket(0), item->GetSocket(1));
}

void CHARACTER::__OpenPrivateShop()
{
	unsigned bodyPart = GetPart(PART_MAIN);
	switch (bodyPart)
	{
		case 0:
		case 1:
		case 2:
			ChatPacket(CHAT_TYPE_COMMAND, "OpenPrivateShop");
			break;
		default:
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°©¿ÊÀ» ¹þ¾î¾ß °³ÀÎ »óÁ¡À» ¿­ ¼ö ÀÖ½À´Ï´Ù."));
			break;
	}
}

// MYSHOP_PRICE_LIST
void CHARACTER::SendMyShopPriceListCmd(DWORD dwItemVnum, long long dwItemPrice)
{
	char szLine[256];
	snprintf(szLine, sizeof(szLine), "MyShopPriceList %u %lld", dwItemVnum, dwItemPrice);
	ChatPacket(CHAT_TYPE_COMMAND, szLine);
	sys_log(0, szLine);
}

//
// DB Ä³½Ã·Î ºÎÅÍ ¹ÞÀº ¸®½ºÆ®¸¦ User ¿¡°Ô Àü¼ÛÇÏ°í »óÁ¡À» ¿­¶ó´Â Ä¿¸Çµå¸¦ º¸³½´Ù.
//
void CHARACTER::UseSilkBotaryReal(const TPacketMyshopPricelistHeader* p)
{
	const TItemPriceInfo* pInfo = (const TItemPriceInfo*)(p + 1);

	if (!p->byCount)
		// °¡°Ý ¸®½ºÆ®°¡ ¾ø´Ù. dummy µ¥ÀÌÅÍ¸¦ ³ÖÀº Ä¿¸Çµå¸¦ º¸³»ÁØ´Ù.
		SendMyShopPriceListCmd(1, 0);
	else {
		for (int idx = 0; idx < p->byCount; idx++)
			SendMyShopPriceListCmd(pInfo[ idx ].dwVnum, pInfo[ idx ].dwPrice);
	}

	__OpenPrivateShop();
}

//
// ÀÌ¹ø Á¢¼Ó ÈÄ Ã³À½ »óÁ¡À» Open ÇÏ´Â °æ¿ì ¸®½ºÆ®¸¦ Load ÇÏ±â À§ÇØ DB Ä³½Ã¿¡ °¡°ÝÁ¤º¸ ¸®½ºÆ® ¿äÃ» ÆÐÅ¶À» º¸³½´Ù.
// ÀÌÈÄºÎÅÍ´Â ¹Ù·Î »óÁ¡À» ¿­¶ó´Â ÀÀ´äÀ» º¸³½´Ù.
//
void CHARACTER::UseSilkBotary(void)
{
	if (m_bNoOpenedShop) {
		DWORD dwPlayerID = GetPlayerID();
		db_clientdesc->DBPacket(HEADER_GD_MYSHOP_PRICELIST_REQ, GetDesc()->GetHandle(), &dwPlayerID, sizeof(DWORD));
		m_bNoOpenedShop = false;
	} else {
		__OpenPrivateShop();
	}
}
// END_OF_MYSHOP_PRICE_LIST


int CalculateConsume(LPCHARACTER ch)
{
	static const int WARP_NEED_LIFE_PERCENT	= 30;
	static const int WARP_MIN_LIFE_PERCENT	= 10;
	// CONSUME_LIFE_WHEN_USE_WARP_ITEM
	int consumeLife = 0;
	{
		// CheckNeedLifeForWarp
		const int curLife		= ch->GetHP();
		const int needPercent	= WARP_NEED_LIFE_PERCENT;
		const int needLife = ch->GetMaxHP() * needPercent / 100;
		if (curLife < needLife)
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("³²Àº »ý¸í·Â ¾çÀÌ ¸ðÀÚ¶ó »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
			return -1;
		}

		consumeLife = needLife;


		// CheckMinLifeForWarp: µ¶¿¡ ÀÇÇØ¼­ Á×À¸¸é ¾ÈµÇ¹Ç·Î »ý¸í·Â ÃÖ¼Ò·®´Â ³²°ÜÁØ´Ù
		const int minPercent	= WARP_MIN_LIFE_PERCENT;
		const int minLife	= ch->GetMaxHP() * minPercent / 100;
		if (curLife - needLife < minLife)
			consumeLife = curLife - minLife;

		if (consumeLife < 0)
			consumeLife = 0;
	}
	// END_OF_CONSUME_LIFE_WHEN_USE_WARP_ITEM
	return consumeLife;
}

int CalculateConsumeSP(LPCHARACTER lpChar)
{
	static const int NEED_WARP_SP_PERCENT = 30;

	const int curSP = lpChar->GetSP();
	const int needSP = lpChar->GetMaxSP() * NEED_WARP_SP_PERCENT / 100;

	if (curSP < needSP)
	{
		lpChar->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("³²Àº Á¤½Å·Â ¾çÀÌ ¸ðÀÚ¶ó »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return -1;
	}

	return needSP;
}

bool CHARACTER::UseItemEx(LPITEM item, TItemPos DestCell)
{
	int iLimitRealtimeStartFirstUseFlagIndex = -1;
	// int iLimitTimerBasedOnWearFlagIndex = -1;

	WORD wDestCell = DestCell.cell;
	BYTE bDestInven = DestCell.window_type;
	for (int i = 0; i < ITEM_LIMIT_MAX_NUM; ++i)
	{
		long limitValue = item->GetProto()->aLimits[i].lValue;

		switch (item->GetProto()->aLimits[i].bType)
		{
			case LIMIT_LEVEL:
				if (GetLevel() < limitValue)
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛÀÇ ·¹º§ Á¦ÇÑº¸´Ù ·¹º§ÀÌ ³·½À´Ï´Ù."));
					return false;
				}
				break;

			case LIMIT_REAL_TIME_START_FIRST_USE:
				iLimitRealtimeStartFirstUseFlagIndex = i;
				break;

			case LIMIT_TIMER_BASED_ON_WEAR:
				// iLimitTimerBasedOnWearFlagIndex = i;
				break;
		}
	}

	if (test_server)
	{
		sys_log(0, "USE_ITEM %s, Inven %d, Cell %d, ItemType %d, SubType %d", item->GetName(), bDestInven, wDestCell, item->GetType(), item->GetSubType());
	}

	if ( CArenaManager::instance().IsLimitedItem( GetMapIndex(), item->GetVnum() ) == true )
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·Ã Áß¿¡´Â ÀÌ¿ëÇÒ ¼ö ¾ø´Â ¹°Ç°ÀÔ´Ï´Ù."));
		return false;
	}

	// ¾ÆÀÌÅÛ ÃÖÃÊ »ç¿ë ÀÌÈÄºÎÅÍ´Â »ç¿ëÇÏÁö ¾Ê¾Æµµ ½Ã°£ÀÌ Â÷°¨µÇ´Â ¹æ½Ä Ã³¸®. 
	if (-1 != iLimitRealtimeStartFirstUseFlagIndex)
	{
		if (!item->IsCostume() || item->GetSocket(2) == 0)
		{
			// ÇÑ ¹øÀÌ¶óµµ »ç¿ëÇÑ ¾ÆÀÌÅÛÀÎÁö ¿©ºÎ´Â Socket1À» º¸°í ÆÇ´ÜÇÑ´Ù. (Socket1¿¡ »ç¿ëÈ½¼ö ±â·Ï)
			if (0 == item->GetSocket(1))
			{
				// »ç¿ë°¡´É½Ã°£Àº Default °ªÀ¸·Î Limit Value °ªÀ» »ç¿ëÇÏµÇ, Socket0¿¡ °ªÀÌ ÀÖÀ¸¸é ±× °ªÀ» »ç¿ëÇÏµµ·Ï ÇÑ´Ù. (´ÜÀ§´Â ÃÊ)
				long duration = (0 != item->GetSocket(0)) ? item->GetSocket(0) : item->GetProto()->aLimits[iLimitRealtimeStartFirstUseFlagIndex].lValue;

				if (0 == duration)
					duration = 60 * 60 * 24 * 7;

				item->SetSocket(0, time(0) + duration);
				item->StartRealTimeExpireEvent();
			}	

			if (false == item->IsEquipped())
				item->SetSocket(1, item->GetSocket(1) + 1);		
		}
	}

	switch (item->GetType())
	{
		case ITEM_HAIR:
			return ItemProcess_Hair(item, wDestCell);

		case ITEM_POLYMORPH:
			return ItemProcess_Polymorph(item);

#ifdef __BUFFI_SUPPORT__
		case ITEM_BUFFI:
			switch (item->GetSubType())
			{
				case BUFFI_NAME_SCROLL:
				{
					if (item->GetSIGVnum() == 0)
						quest::CQuestManager::instance().UseItem(GetPlayerID(), item, false);
					else
						quest::CQuestManager::instance().SIGUse(GetPlayerID(), item->GetSIGVnum(), item, false);
				}
				break;
			}
			break;
#endif

		case ITEM_QUEST:
			if (GetArena() != NULL || IsObserverMode() == true)
			{
				if (item->GetVnum() == 50051 || item->GetVnum() == 50052 || item->GetVnum() == 50053)
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·Ã Áß¿¡´Â ÀÌ¿ëÇÒ ¼ö ¾ø´Â ¹°Ç°ÀÔ´Ï´Ù."));
					return false;
				}
			}

#ifdef METINSTONES_QUEUE
			switch(item->GetVnum())
			{
				case QUEUE_0:
				case QUEUE_1:
				case QUEUE_2:
				case QUEUE_3:
				case QUEUE_4:
				case QUEUE_BEGINNER:
				{
					if (item->isLocked() || item->IsExchanging())
						return false;

					if (FindAffect(AFFECT_AUTO_METIN_FARM)) {
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You already have this affect!"));
						return false;
					}

					// if (!item->GetSocket(0) && item->GetVnum() != QUEUE_2)
					// {
						// ChatPacket(CHAT_TYPE_INFO, "[SYSTEM] Contact game master. This item not has time data!");
						// return false;
					// }

					if (item->GetVnum() == QUEUE_1 || item->GetVnum() == QUEUE_BEGINNER)
						AddAffect(AFFECT_AUTO_METIN_FARM, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 7, 0, false);
					else if(item->GetVnum() == QUEUE_2)
						AddAffect(AFFECT_AUTO_METIN_FARM, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 14, 0, false);
					else if(item->GetVnum() == QUEUE_3)
						AddAffect(AFFECT_AUTO_METIN_FARM, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 30, 0, false);
					else if(item->GetVnum() == QUEUE_4)
						AddAffect(AFFECT_AUTO_METIN_FARM, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 3, 0, false);
					else if(item->GetVnum() == QUEUE_0)
						AddAffect(AFFECT_AUTO_METIN_FARM, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 1, 0, false);

					item->SetCount(item->GetCount() - 1);
					return true;
				}
				break;
			}
#endif

#ifdef RENEWAL_PICKUP_AFFECT
			if (item->GetVnum() == ITEM_AUTO_PICK_UP0 || item->GetVnum() == ITEM_AUTO_PICK_UP1 || item->GetVnum() == ITEM_AUTO_PICK_UP2 || 
				item->GetVnum() == ITEM_AUTO_PICK_UP3 || item->GetVnum() == ITEM_AUTO_PICK_BEGINNER || item->GetVnum() == ITEM_AUTO_PICK_UP4)
			{
				if (item->isLocked() || item->IsExchanging())
					return false;

				CAffect* affect = FindAffect(AFFECT_PICKUP_ENABLE);
				if (!affect)
				{
					affect = FindAffect(AFFECT_PICKUP_DEACTIVE);
					if (affect)
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You already have the Auto Loot affect."));
						return false;
					}
				}
				else
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You already have the Auto Loot affect."));
					return false;
				}

				// if (!item->GetSocket(0) && item->GetVnum() != ITEM_AUTO_PICK_UP1)
				// {
					// ChatPacket(CHAT_TYPE_INFO, "[SYSTEM] Contact game master. This item not has time data!");
					// return false;
				// }

				if (item->GetVnum() == ITEM_AUTO_PICK_UP0 || item->GetVnum() == ITEM_AUTO_PICK_BEGINNER )
					AddAffect(AFFECT_PICKUP_ENABLE, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 7, 0, false);
				else if(item->GetVnum() == ITEM_AUTO_PICK_UP1)
					AddAffect(AFFECT_PICKUP_ENABLE, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 14, 0, false);
				else if(item->GetVnum() == ITEM_AUTO_PICK_UP2)
					AddAffect(AFFECT_PICKUP_ENABLE, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 30, 0, false);
				else if(item->GetVnum() == ITEM_AUTO_PICK_UP3)
					AddAffect(AFFECT_PICKUP_ENABLE, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 3, 0, false);
				else if(item->GetVnum() == ITEM_AUTO_PICK_UP4)
					AddAffect(AFFECT_PICKUP_ENABLE, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 1, 0, false);

				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Succesfully added affect."));
				item->SetCount(item->GetCount()-1);
				return true;
			}
#endif
			if (item->GetVnum() == ITEM_AUTO_DESTROY || item->GetVnum() == ITEM_AUTO_DESTROY_01 || item->GetVnum() == ITEM_AUTO_DESTROY_02 || item->GetVnum() == ITEM_AUTO_DESTROY_03 || item->GetVnum() == ITEM_AUTO_DESTROY_04 || 
				item->GetVnum() == ITEM_AUTO_SELL || item->GetVnum() == ITEM_AUTO_SELL_01 || item->GetVnum() == ITEM_AUTO_SELL_02 || item->GetVnum() == ITEM_AUTO_SELL_03 || item->GetVnum() == ITEM_AUTO_SELL_04)
			{
				if (item->isLocked() || item->IsExchanging())
					return false;

				CAffect* affectDestroy = FindAffect(AFFECT_AUTO_DESTROY);
				CAffect* affectSell = FindAffect(AFFECT_AUTO_SELL);

				if (item->GetVnum() == ITEM_AUTO_DESTROY || item->GetVnum() == ITEM_AUTO_DESTROY_01 || item->GetVnum() == ITEM_AUTO_DESTROY_02 || item->GetVnum() == ITEM_AUTO_DESTROY_03 || item->GetVnum() == ITEM_AUTO_DESTROY_04)
				{
					if (affectDestroy)
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez déjà l'effet auto fragmentation."));
						return false;
					}

					if (affectSell)
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Impossible d'activer auto fragmentation si auto vente est actif."));
						return false;
					}

					if (item->GetVnum() == ITEM_AUTO_DESTROY_01)
						AddAffect(AFFECT_AUTO_DESTROY, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 1, 0, false);
					else if (item->GetVnum() == ITEM_AUTO_DESTROY_02)
						AddAffect(AFFECT_AUTO_DESTROY, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 3, 0, false);
					else if (item->GetVnum() == ITEM_AUTO_DESTROY_03)
						AddAffect(AFFECT_AUTO_DESTROY, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 7, 0, false);
					else if (item->GetVnum() == ITEM_AUTO_DESTROY_04)
						AddAffect(AFFECT_AUTO_DESTROY, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 14, 0, false);
					else if (item->GetVnum() == ITEM_AUTO_DESTROY)
						AddAffect(AFFECT_AUTO_DESTROY, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 30, 0, false);
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Auto fragmentation est activée."));
				}
				else if (item->GetVnum() == ITEM_AUTO_SELL || item->GetVnum() == ITEM_AUTO_SELL_01 || item->GetVnum() == ITEM_AUTO_SELL_02 || item->GetVnum() == ITEM_AUTO_SELL_03 || item->GetVnum() == ITEM_AUTO_SELL_04)
				{
					if (affectSell)
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez déjà l'affect auto vente."));
						return false;
					}

					if (affectDestroy)
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Impossible d'activer auto vente si auto fragmentation est actif."));
						return false;
					}

					if (item->GetVnum() == ITEM_AUTO_SELL_01)
						AddAffect(AFFECT_AUTO_SELL, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 1, 0, false);
					else if (item->GetVnum() == ITEM_AUTO_SELL_02)
						AddAffect(AFFECT_AUTO_SELL, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 3, 0, false);
					else if (item->GetVnum() == ITEM_AUTO_SELL_03)
						AddAffect(AFFECT_AUTO_SELL, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 7, 0, false);
					else if (item->GetVnum() == ITEM_AUTO_SELL_04)
						AddAffect(AFFECT_AUTO_SELL, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 14, 0, false);
					else if (item->GetVnum() == ITEM_AUTO_SELL)
						AddAffect(AFFECT_AUTO_SELL, POINT_NONE, 0, AFF_NONE, 60 * 60 * 24 * 30, 0, false);
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Auto vente est activée."));
				}

				item->SetCount(item->GetCount() - 1);
				return true;
			}

			if (!IS_SET(item->GetFlag(), ITEM_FLAG_QUEST_USE | ITEM_FLAG_QUEST_USE_MULTIPLE))
			{
				if (item->GetSIGVnum() == 0)
				{
					LPITEM item2;

					if (!GetItem(DestCell) || !(item2 = GetItem(DestCell)))
						quest::CQuestManager::instance().UseItem(GetPlayerID(), item, false);
					else
						quest::CQuestManager::instance().DragItem(GetPlayerID(), item, item2);
				}
				else
				{
					quest::CQuestManager::instance().SIGUse(GetPlayerID(), item->GetSIGVnum(), item, false);
				}
			}
			break;

		case ITEM_CAMPFIRE:
			{
				float fx, fy;
				GetDeltaByDegree(GetRotation(), 100.0f, &fx, &fy);

				LPSECTREE tree = SECTREE_MANAGER::instance().Get(GetMapIndex(), (long)(GetX()+fx), (long)(GetY()+fy));

				if (!tree)
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸ð´ÚºÒÀ» ÇÇ¿ï ¼ö ¾ø´Â ÁöÁ¡ÀÔ´Ï´Ù."));
					return false;
				}

				if (tree->IsAttr((long)(GetX()+fx), (long)(GetY()+fy), ATTR_WATER))
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¹° ¼Ó¿¡ ¸ð´ÚºÒÀ» ÇÇ¿ï ¼ö ¾ø½À´Ï´Ù."));
					return false;
				}

				LPCHARACTER campfire = CHARACTER_MANAGER::instance().SpawnMob(fishing::CAMPFIRE_MOB, GetMapIndex(), (long)(GetX()+fx), (long)(GetY()+fy), 0, false, number(0, 359));

				char_event_info* info = AllocEventInfo<char_event_info>();

				info->ch = campfire;

				campfire->m_pkMiningEvent = event_create(kill_campfire_event, info, PASSES_PER_SEC(40));

				item->SetCount(item->GetCount() - 1);
			}
			break;

		case ITEM_UNIQUE:
			{
				switch (item->GetSubType())
				{
					case USE_ABILITY_UP:
						{
							switch (item->GetValue(0))
							{
								case APPLY_MOV_SPEED:
									AddAffect(AFFECT_UNIQUE_ABILITY, POINT_MOV_SPEED, item->GetValue(2), AFF_MOV_SPEED_POTION, item->GetValue(1), 0, true, true);
									EffectPacket(SE_DXUP_PURPLE);
									break;

								case APPLY_ATT_SPEED:
									AddAffect(AFFECT_UNIQUE_ABILITY, POINT_ATT_SPEED, item->GetValue(2), AFF_ATT_SPEED_POTION, item->GetValue(1), 0, true, true);
									EffectPacket(SE_SPEEDUP_GREEN);
									break;

								case APPLY_STR:
									AddAffect(AFFECT_UNIQUE_ABILITY, POINT_ST, item->GetValue(2), 0, item->GetValue(1), 0, true, true);
									break;

								case APPLY_DEX:
									AddAffect(AFFECT_UNIQUE_ABILITY, POINT_DX, item->GetValue(2), 0, item->GetValue(1), 0, true, true);
									break;

								case APPLY_CON:
									AddAffect(AFFECT_UNIQUE_ABILITY, POINT_HT, item->GetValue(2), 0, item->GetValue(1), 0, true, true);
									break;

								case APPLY_INT:
									AddAffect(AFFECT_UNIQUE_ABILITY, POINT_IQ, item->GetValue(2), 0, item->GetValue(1), 0, true, true);
									break;

								case APPLY_CAST_SPEED:
									AddAffect(AFFECT_UNIQUE_ABILITY, POINT_CASTING_SPEED, item->GetValue(2), 0, item->GetValue(1), 0, true, true);
									break;

								case APPLY_RESIST_MAGIC:
									AddAffect(AFFECT_UNIQUE_ABILITY, POINT_RESIST_MAGIC, item->GetValue(2), 0, item->GetValue(1), 0, true, true);
									break;

								case APPLY_ATT_GRADE_BONUS:
									AddAffect(AFFECT_UNIQUE_ABILITY, POINT_ATT_GRADE_BONUS, 
											item->GetValue(2), 0, item->GetValue(1), 0, true, true);
									break;

								case APPLY_DEF_GRADE_BONUS:
									AddAffect(AFFECT_UNIQUE_ABILITY, POINT_DEF_GRADE_BONUS,
											item->GetValue(2), 0, item->GetValue(1), 0, true, true);
									break;
							}
						}

						if (GetDungeon())
							GetDungeon()->UsePotion(this);

						if (GetWarMap())
							GetWarMap()->UsePotion(this, item);

						item->SetCount(item->GetCount() - 1);
						break;

					default:
						{
							if (item->GetSubType() == USE_SPECIAL)
							{
								sys_log(0, "ITEM_UNIQUE: USE_SPECIAL %u", item->GetVnum());

								switch (item->GetVnum())
								{
									case 71049: // ºñ´Üº¸µû¸®
										if (LC_IsYMIR() == true || LC_IsKorea() == true)
										{
											if (IS_BOTARYABLE_ZONE(GetMapIndex()) == true)
											{
												UseSilkBotary();
											}
											else
											{
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°³ÀÎ »óÁ¡À» ¿­ ¼ö ¾ø´Â Áö¿ªÀÔ´Ï´Ù"));
											}
										}
										else
										{
											UseSilkBotary();
										}
										break;
								}
							}
							else
							{
								if (!item->IsEquipped())
								{
									std::vector<int> rings = { 200008, 200009, 200010};
									std::vector<int> vnums = { 200005, 200006, 200007, 200008, 200009, 200010};

									std::vector<int> rings2 = { 200005, 200006, 200007, 200008, 200009, 200010};
									std::vector<int> vnums2 = { 200008, 200009, 200010};

									int ring = item->GetVnum();

									if (std::find(rings.begin(), rings.end(), ring) != rings.end())
									{

										LPITEM u1 = GetWear(WEAR_UNIQUE1);
										LPITEM u2 = GetWear(WEAR_UNIQUE2);

										int count = 0;

										for (auto v : vnums)
										{
											if (u1)
												if (u1->GetVnum() == v)
													count++;
											
											if (u2)
												if (u2->GetVnum() == v)
													count++;
										}

										if (count > 0)
										{
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous ne pouvez pas equiper 2 bagues de meme type."));
											return false;
										}
										else
										{
											EquipItem(item);
										}
									}
									else if (std::find(rings2.begin(), rings2.end(), ring) != rings2.end())
									{

										LPITEM u1 = GetWear(WEAR_UNIQUE1);
										LPITEM u2 = GetWear(WEAR_UNIQUE2);

										int count = 0;

										for (auto v : vnums2)
										{
											if (u1)
												if (u1->GetVnum() == v)
													count++;
											
											if (u2)
												if (u2->GetVnum() == v)
													count++;
										}

										if (count > 0)
										{
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous ne pouvez pas equiper 2 bagues de meme type."));
											return false;
										}
										else
										{
											EquipItem(item);
										}
									}
									else
									{
										EquipItem(item);
									}
								}
								else
								{
									UnequipItem(item);
								}
							}
						}
						break;
				}
			}
			break;

#ifdef __ITEM_SHINING__
		case ITEM_SHINING:
#endif
		case ITEM_BOOSTER:
		case ITEM_COSTUME:
		case ITEM_WEAPON:
		case ITEM_ARMOR:
		case ITEM_ROD:
		case ITEM_RING:		// ½Å±Ô ¹ÝÁö ¾ÆÀÌÅÛ
		case ITEM_BELT:		// ½Å±Ô º§Æ® ¾ÆÀÌÅÛ
			// MINING
		case ITEM_PICK:
			// END_OF_MINING
			if (!item->IsEquipped())
				EquipItem(item);
			else
				UnequipItem(item);
			break;
			// Âø¿ëÇÏÁö ¾ÊÀº ¿ëÈ¥¼®Àº »ç¿ëÇÒ ¼ö ¾ø´Ù.
			// Á¤»óÀûÀÎ Å¬¶ó¶ó¸é, ¿ëÈ¥¼®¿¡ °üÇÏ¿© item use ÆÐÅ¶À» º¸³¾ ¼ö ¾ø´Ù.
			// ¿ëÈ¥¼® Âø¿ëÀº item move ÆÐÅ¶À¸·Î ÇÑ´Ù.
			// Âø¿ëÇÑ ¿ëÈ¥¼®Àº ÃßÃâÇÑ´Ù.
		case ITEM_DS:
			{
				if (!item->IsEquipped())
					return false;
				return DSManager::instance().PullOut(this, NPOS, item);
			break;
			}
		case ITEM_SPECIAL_DS:
			if (!item->IsEquipped())
				EquipItem(item);
			else
				UnequipItem(item);
			break;
		
		case ITEM_FISH:
			{
				if (CArenaManager::instance().IsArenaMap(GetMapIndex()) == true)
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·Ã Áß¿¡´Â ÀÌ¿ëÇÒ ¼ö ¾ø´Â ¹°Ç°ÀÔ´Ï´Ù."));
					return false;
				}

				if (item->GetSubType() == FISH_ALIVE)
					fishing::UseFish(this, item);
			}
			break;

		case ITEM_TREASURE_BOX:
			{
				return false;
				//ChatPacket(CHAT_TYPE_TALKING, LC_TEXT("¿­¼è·Î Àá°Ü ÀÖ¾î¼­ ¿­¸®Áö ¾Ê´Â°Í °°´Ù. ¿­¼è¸¦ ±¸ÇØº¸ÀÚ."));
			}
			break;

		case ITEM_TREASURE_KEY:
			{
				LPITEM item2;

				if (!GetItem(DestCell) || !(item2 = GetItem(DestCell)))
					return false;

				if (item2->IsExchanging())
					return false;

				if (item2->GetType() != ITEM_TREASURE_BOX)
				{
					ChatPacket(CHAT_TYPE_TALKING, LC_TEXT("¿­¼è·Î ¿©´Â ¹°°ÇÀÌ ¾Æ´Ñ°Í °°´Ù."));
					return false;
				}

				if (item->GetValue(0) == item2->GetValue(0))
				{
					//ChatPacket(CHAT_TYPE_TALKING, LC_TEXT("¿­¼è´Â ¸ÂÀ¸³ª ¾ÆÀÌÅÛ ÁÖ´Â ºÎºÐ ±¸ÇöÀÌ ¾ÈµÇ¾ú½À´Ï´Ù."));
					DWORD dwBoxVnum = item2->GetVnum();
					std::vector <DWORD> dwVnums;
					std::vector <DWORD> dbCounts;
					std::vector <LPITEM> item_gets(0);
					int count = 0;

					if (GiveItemFromSpecialItemGroup(dwBoxVnum, dwVnums, dbCounts, item_gets, count))
					{
						// ITEM_MANAGER::instance().RemoveItem(item);
						// ITEM_MANAGER::instance().RemoveItem(item2);
						item->SetCount(item->GetCount()-1);
						item2->SetCount(item2->GetCount()-1);
						
						for (int i = 0; i < count; i++){
							switch (dwVnums[i])
							{
								case CSpecialItemGroup::GOLD:
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("µ· %d ³ÉÀ» È¹µæÇß½À´Ï´Ù."), dbCounts[i]);
									break;
								case CSpecialItemGroup::GEM:
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez reçu %d gayas."), dbCounts[i]);
									break;
								case CSpecialItemGroup::EXP:
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ºÎÅÍ ½ÅºñÇÑ ºûÀÌ ³ª¿É´Ï´Ù."));
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%dÀÇ °æÇèÄ¡¸¦ È¹µæÇß½À´Ï´Ù."), dbCounts[i]);
									break;
								case CSpecialItemGroup::MOB:
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ¸ó½ºÅÍ°¡ ³ªÅ¸³µ½À´Ï´Ù!"));
									break;
								case CSpecialItemGroup::SLOW:
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ³ª¿Â »¡°£ ¿¬±â¸¦ µéÀÌ¸¶½ÃÀÚ ¿òÁ÷ÀÌ´Â ¼Óµµ°¡ ´À·ÁÁ³½À´Ï´Ù!"));
									break;
								case CSpecialItemGroup::DRAIN_HP:
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ°¡ °©ÀÚ±â Æø¹ßÇÏ¿´½À´Ï´Ù! »ý¸í·ÂÀÌ °¨¼ÒÇß½À´Ï´Ù."));
									break;
								case CSpecialItemGroup::POISON:
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ³ª¿Â ³ì»ö ¿¬±â¸¦ µéÀÌ¸¶½ÃÀÚ µ¶ÀÌ ¿Â¸öÀ¸·Î ÆÛÁý´Ï´Ù!"));
									break;
								case CSpecialItemGroup::MOB_GROUP:
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ¸ó½ºÅÍ°¡ ³ªÅ¸³µ½À´Ï´Ù!"));
									break;
								default:
									if (item_gets[i])
									{
										if (dbCounts[i] > 1)
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ %s °¡ %d °³ ³ª¿Ô½À´Ï´Ù."), item_gets[i]->GetName(), dbCounts[i]);
										else
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ %s °¡ ³ª¿Ô½À´Ï´Ù."), item_gets[i]->GetName());

									}
							}
						}
					}
					else
					{
						ChatPacket(CHAT_TYPE_TALKING, LC_TEXT("¿­¼è°¡ ¸ÂÁö ¾Ê´Â °Í °°´Ù."));
						return false;
					}
				}
				else
				{
					ChatPacket(CHAT_TYPE_TALKING, LC_TEXT("¿­¼è°¡ ¸ÂÁö ¾Ê´Â °Í °°´Ù."));
					return false;
				}
			}
			break;
			
		case ITEM_HOURGLASS:
			{
				LPITEM item2;

				if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
					return false;
					
				if (item2->IsEquipped())
				{
					ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas augmenter la dur? d'un objet ?uip?");
					return false;
				}
				
				if (item2->IsExchanging())
				{
					ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas augmenter la dur? d'un objet pendant un ?hange.");
					return false;
				}

				if (ITEM_COSTUME != item2->GetType()) {
					ChatPacket(CHAT_TYPE_INFO, "Cet objet ne peut ?re utilis?uniquement sur un costume.");
					return false;
				}
				
				if (item2->GetSocket(0) < get_global_time())
				{
					ChatPacket(CHAT_TYPE_INFO, "Cet objet n'est utilisable que sur les costumes avec bonus.");
					return false;
				}

				int actualTime = item2->GetSocket(0)-get_global_time();
				int maxDuration = item2->GetLimitValue(0);
				int addTime = item->GetValue(0);
				
				if (actualTime >= maxDuration)
				{
					ChatPacket(CHAT_TYPE_INFO, "Votre costume ne peut pas avoir plus de 30 jours de dur?.");
					return false;
				}
				
				bool resetTimer = false;
				
				int currentAdd = item2->GetSocket(0) + addTime;
				int currentMonth = get_global_time() + maxDuration;
				int newTime;
				int diff = 0;
				
				if (currentAdd > currentMonth)
				{
					newTime = 0;
					resetTimer = true;
					diff = currentAdd - currentMonth;
				}
				else
				{
					newTime = currentAdd;
				}
				
				if (resetTimer)
				{
					item2->StopRealTimeExpireEvent();
					item2->SetSocket(1, 0);
				}
				item2->SetSocket(0, newTime);

				ITEM_MANAGER::instance().RemoveItem(item);
				if (resetTimer && diff >= 3600*24*7)
				{
					LPITEM newHourglass = ITEM_MANAGER::instance().CreateItem(90034, 1);
					int iEmptyCell = GetEmptyInventory(newHourglass->GetSize());
					newHourglass->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
				}
			}
			break;


		case ITEM_GIFTBOX:
			{
				DWORD dwBoxVnum = item->GetVnum();
				std::vector <DWORD> dwVnums;
				std::vector <DWORD> dbCounts;
				std::vector <LPITEM> item_gets(0);
				int count = 0;

				if (dwBoxVnum == 50033 && LC_IsYMIR()) // ¾Ë¼ö¾ø´Â »óÀÚ
				{
					if (GetLevel() < 15)
					{
						ChatPacket(CHAT_TYPE_INFO, "15·¹º§ ÀÌÇÏ¿¡¼­´Â »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù.");
						return false;
					}
				}

				if( (dwBoxVnum > 51500 && dwBoxVnum < 52000) || (dwBoxVnum >= 50255 && dwBoxVnum <= 50260) )	// ¿ëÈ¥¿ø¼®µé
				{
					if( !(this->DragonSoul_IsQualified()) )
					{
						ChatPacket(CHAT_TYPE_INFO,LC_TEXT("¸ÕÀú ¿ëÈ¥¼® Äù½ºÆ®¸¦ ¿Ï·áÇÏ¼Å¾ß ÇÕ´Ï´Ù."));
						return false;
					}
				}

				if (GiveItemFromSpecialItemGroup(dwBoxVnum, dwVnums, dbCounts, item_gets, count))
				{
					item->SetCount(item->GetCount()-1);
#ifdef __RANKING_SYSTEM__
					SetRankManuel(RANK_CHEST, 1);
#endif
					for (int i = 0; i < count; i++){
						switch (dwVnums[i])
						{
						case CSpecialItemGroup::GOLD:
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("µ· %d ³ÉÀ» È¹µæÇß½À´Ï´Ù."), dbCounts[i]);
							break;
						case CSpecialItemGroup::GEM:
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez reçu %d gayas."), dbCounts[i]);
							break;
						case CSpecialItemGroup::EXP:
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ºÎÅÍ ½ÅºñÇÑ ºûÀÌ ³ª¿É´Ï´Ù."));
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%dÀÇ °æÇèÄ¡¸¦ È¹µæÇß½À´Ï´Ù."), dbCounts[i]);
							break;
						case CSpecialItemGroup::MOB:
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ¸ó½ºÅÍ°¡ ³ªÅ¸³µ½À´Ï´Ù!"));
							break;
						case CSpecialItemGroup::SLOW:
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ³ª¿Â »¡°£ ¿¬±â¸¦ µéÀÌ¸¶½ÃÀÚ ¿òÁ÷ÀÌ´Â ¼Óµµ°¡ ´À·ÁÁ³½À´Ï´Ù!"));
							break;
						case CSpecialItemGroup::DRAIN_HP:
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ°¡ °©ÀÚ±â Æø¹ßÇÏ¿´½À´Ï´Ù! »ý¸í·ÂÀÌ °¨¼ÒÇß½À´Ï´Ù."));
							break;
						case CSpecialItemGroup::POISON:
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ³ª¿Â ³ì»ö ¿¬±â¸¦ µéÀÌ¸¶½ÃÀÚ µ¶ÀÌ ¿Â¸öÀ¸·Î ÆÛÁý´Ï´Ù!"));
							break;
						case CSpecialItemGroup::MOB_GROUP:
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ¸ó½ºÅÍ°¡ ³ªÅ¸³µ½À´Ï´Ù!"));
							break;
						default:
							if (item_gets[i])
							{
								if (dbCounts[i] > 1)
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ %s °¡ %d °³ ³ª¿Ô½À´Ï´Ù."), item_gets[i]->GetName(), dbCounts[i]);
								else
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ %s °¡ ³ª¿Ô½À´Ï´Ù."), item_gets[i]->GetName());
							}
						}
					}
				}
				else
				{
					ChatPacket(CHAT_TYPE_TALKING, LC_TEXT("¾Æ¹«°Íµµ ¾òÀ» ¼ö ¾ø¾ú½À´Ï´Ù."));
					return false;
				}
			}
			break;

		case ITEM_SKILLFORGET:
			{
				if (!item->GetSocket(0))
				{
					ITEM_MANAGER::instance().RemoveItem(item);
					return false;
				}

				DWORD dwVnum = item->GetSocket(0);

				if (SkillLevelDown(dwVnum))
				{
					ITEM_MANAGER::instance().RemoveItem(item);
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("½ºÅ³ ·¹º§À» ³»¸®´Âµ¥ ¼º°øÇÏ¿´½À´Ï´Ù."));
				}
				else
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("½ºÅ³ ·¹º§À» ³»¸± ¼ö ¾ø½À´Ï´Ù."));
			}
			break;

		case ITEM_SKILLBOOK:
			{
				if (IsPolymorphed())
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("º¯½ÅÁß¿¡´Â Ã¥À» ÀÐÀ»¼ö ¾ø½À´Ï´Ù."));
					return false;
				}
				
				
				DWORD dwVnum = 0;
				if (item->GetVnum() == 50300)
				{
					dwVnum = item->GetSocket(0);
				}
				else
				{
					// »õ·Î¿î ¼ö·Ã¼­´Â value 0 ¿¡ ½ºÅ³ ¹øÈ£°¡ ÀÖÀ¸¹Ç·Î ±×°ÍÀ» »ç¿ë.
					dwVnum = item->GetValue(0);
				}

				if (0 == dwVnum)
				{
					// ITEM_MANAGER::instance().RemoveItem(item);
					item->SetCount(item->GetCount()-1);

					return false;
				}

				if (true == LearnSkillByBook(dwVnum))
				{
					// ITEM_MANAGER::instance().RemoveItem(item);
					item->SetCount(item->GetCount()-1);

					int iReadDelay = number(SKILLBOOK_DELAY_MIN, SKILLBOOK_DELAY_MAX);

					if (distribution_test_server)
						iReadDelay /= 3;

					//ÇÑ±¹ º»¼·ÀÇ °æ¿ì¿¡´Â ½Ã°£À» 24½Ã°£ °íÁ¤
					if (LC_IsKorea())
						iReadDelay = 86400;

					SetSkillNextReadTime(dwVnum, get_global_time() + iReadDelay);
				}
			}
			break;

		case ITEM_USE:
			{
				if (item->GetVnum() > 50800 && item->GetVnum() <= 50820)
				{
					if (test_server)
						sys_log (0, "ADD addtional effect : vnum(%d) subtype(%d)", item->GetOriginalVnum(), item->GetSubType());

					int affect_type = AFFECT_EXP_BONUS_EURO_FREE;
					int apply_type = aApplyInfo[item->GetValue(0)].bPointType;
					int apply_value = item->GetValue(2);
					int apply_duration = item->GetValue(1);

					switch (item->GetSubType())
					{
						case USE_ABILITY_UP:
							if (FindAffect(affect_type, apply_type))
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ¹Ì È¿°ú°¡ °É·Á ÀÖ½À´Ï´Ù."));
								return false;
							}

							{
								switch (item->GetValue(0))
								{
									case APPLY_MOV_SPEED:
										AddAffect(affect_type, apply_type, apply_value, AFF_MOV_SPEED_POTION, apply_duration, 0, true, true);
										EffectPacket(SE_DXUP_PURPLE);
										break;

									case APPLY_ATT_SPEED:
										AddAffect(affect_type, apply_type, apply_value, AFF_ATT_SPEED_POTION, apply_duration, 0, true, true);
										EffectPacket(SE_SPEEDUP_GREEN);
										break;

									case APPLY_STR:
									case APPLY_DEX:
									case APPLY_CON:
									case APPLY_INT:
									case APPLY_CAST_SPEED:
									case APPLY_RESIST_MAGIC:
									case APPLY_ATT_GRADE_BONUS:
									case APPLY_DEF_GRADE_BONUS:
										AddAffect(affect_type, apply_type, apply_value, 0, apply_duration, 0, true, true);
										break;
								}
							}

							if (GetDungeon())
								GetDungeon()->UsePotion(this);

							if (GetWarMap())
								GetWarMap()->UsePotion(this, item);

							//item->SetCount(item->GetCount() - 1);
							break;

					case USE_AFFECT :
						{
							if (FindAffect(AFFECT_EXP_BONUS_EURO_FREE, aApplyInfo[item->GetValue(1)].bPointType))
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ¹Ì È¿°ú°¡ °É·Á ÀÖ½À´Ï´Ù."));
							}
							else
							{
								AddAffect(AFFECT_EXP_BONUS_EURO_FREE, aApplyInfo[item->GetValue(1)].bPointType, item->GetValue(2), 0, item->GetValue(3), 0, false, true);
								item->SetCount(item->GetCount() - 1);
							}
						}
						break;

					case USE_POTION_NODELAY:
						{
							
							if (CArenaManager::instance().IsArenaMap(GetMapIndex()) == true)
							{
								if (quest::CQuestManager::instance().GetEventFlag("arena_potion_limit") > 0)
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·ÃÀå¿¡¼­ »ç¿ëÇÏ½Ç ¼ö ¾ø½À´Ï´Ù."));
									return false;
								}

								switch (item->GetVnum())
								{
									case 70020 :
									case 71018 :
									case 71019 :
									case 71020 :
										if (quest::CQuestManager::instance().GetEventFlag("arena_potion_limit_count") < 10000)
										{
											if (m_nPotionLimit <= 0)
											{
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»ç¿ë Á¦ÇÑ·®À» ÃÊ°úÇÏ¿´½À´Ï´Ù."));
												return false;
											}
										}
										break;

									default :
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·ÃÀå¿¡¼­ »ç¿ëÇÏ½Ç ¼ö ¾ø½À´Ï´Ù."));
										return false;
										break;
								}
							}

							bool used = false;

							if (item->GetValue(0) != 0) // HP Àý´ë°ª È¸º¹
							{
								if (GetHP() < GetMaxHP())
								{
									PointChange(POINT_HP, item->GetValue(0) * (100 + GetPoint(POINT_POTION_BONUS)) / 100);
									EffectPacket(SE_HPUP_RED);
									used = TRUE;
								}
							}

							if (item->GetValue(1) != 0)	// SP Àý´ë°ª È¸º¹
							{
								if (GetSP() < GetMaxSP())
								{
									PointChange(POINT_SP, item->GetValue(1) * (100 + GetPoint(POINT_POTION_BONUS)) / 100);
									EffectPacket(SE_SPUP_BLUE);
									used = TRUE;
								}
							}

							if (item->GetValue(3) != 0) // HP % È¸º¹
							{
								if (GetHP() < GetMaxHP())
								{
									PointChange(POINT_HP, item->GetValue(3) * GetMaxHP() / 100);
									EffectPacket(SE_HPUP_RED);
									used = TRUE;
								}
							}

							if (item->GetValue(4) != 0) // SP % È¸º¹
							{
								if (GetSP() < GetMaxSP())
								{
									PointChange(POINT_SP, item->GetValue(4) * GetMaxSP() / 100);
									EffectPacket(SE_SPUP_BLUE);
									used = TRUE;
								}
							}

							if (used)
							{
								if (item->GetVnum() == 50085 || item->GetVnum() == 50086)
								{
									if (test_server)
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¿ùº´ ¶Ç´Â Á¾ÀÚ ¸¦ »ç¿ëÇÏ¿´½À´Ï´Ù"));
									SetUseSeedOrMoonBottleTime();
								}
								if (GetDungeon())
									GetDungeon()->UsePotion(this);

								if (GetWarMap())
									GetWarMap()->UsePotion(this, item);

								m_nPotionLimit--;

								//RESTRICT_USE_SEED_OR_MOONBOTTLE
								item->SetCount(item->GetCount() - 1);
								//END_RESTRICT_USE_SEED_OR_MOONBOTTLE
							}
						}
						break;
					}

					return true;
				}
				

				if (item->GetVnum() >= 27863 && item->GetVnum() <= 27883)
				{
					if (CArenaManager::instance().IsArenaMap(GetMapIndex()) == true)
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·Ã Áß¿¡´Â ÀÌ¿ëÇÒ ¼ö ¾ø´Â ¹°Ç°ÀÔ´Ï´Ù."));
						return false;
					}
				}

				if (test_server)
				{
					 sys_log (0, "USE_ITEM %s Type %d SubType %d vnum %d", item->GetName(), item->GetType(), item->GetSubType(), item->GetOriginalVnum());
				}

				switch (item->GetSubType())
				{
					case USE_TIME_CHARGE_PER:
						{
							LPITEM pDestItem = GetItem(DestCell);
							if (NULL == pDestItem)
							{
								return false;
							}
							// ¿ì¼± ¿ëÈ¥¼®¿¡ °üÇØ¼­¸¸ ÇÏµµ·Ï ÇÑ´Ù.
							if (pDestItem->IsDragonSoul())
							{
								int ret;
								char buf[128];
								if (item->GetVnum() == DRAGON_HEART_VNUM)
								{
									ret = pDestItem->GiveMoreTime_Per((float)item->GetSocket(ITEM_SOCKET_CHARGING_AMOUNT_IDX));
								}
								else
								{
									ret = pDestItem->GiveMoreTime_Per((float)item->GetValue(ITEM_VALUE_CHARGING_AMOUNT_IDX));
								}
								if (ret > 0)
								{
									if (item->GetVnum() == DRAGON_HEART_VNUM)
									{
										sprintf(buf, "Inc %ds by item{VN:%d SOC%d:%d}", ret, item->GetVnum(), ITEM_SOCKET_CHARGING_AMOUNT_IDX, item->GetSocket(ITEM_SOCKET_CHARGING_AMOUNT_IDX));
									}
									else
									{
										sprintf(buf, "Inc %ds by item{VN:%d VAL%d:%d}", ret, item->GetVnum(), ITEM_VALUE_CHARGING_AMOUNT_IDX, item->GetValue(ITEM_VALUE_CHARGING_AMOUNT_IDX));
									}

									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez ajoute %d secondes à votre pierre-dragons."), ret);
									item->SetCount(item->GetCount() - 1);
									LogManager::instance().ItemLog(this, item, "DS_CHARGING_SUCCESS", buf);
									return true;
								}
								else
								{
									if (item->GetVnum() == DRAGON_HEART_VNUM)
									{
										sprintf(buf, "No change by item{VN:%d SOC%d:%d}", item->GetVnum(), ITEM_SOCKET_CHARGING_AMOUNT_IDX, item->GetSocket(ITEM_SOCKET_CHARGING_AMOUNT_IDX));
									}
									else
									{
										sprintf(buf, "No change by item{VN:%d VAL%d:%d}", item->GetVnum(), ITEM_VALUE_CHARGING_AMOUNT_IDX, item->GetValue(ITEM_VALUE_CHARGING_AMOUNT_IDX));
									}

									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÃæÀüÇÒ ¼ö ¾ø½À´Ï´Ù."));
									LogManager::instance().ItemLog(this, item, "DS_CHARGING_FAILED", buf);
									return false;
								}
							}
							else
								return false;
						}
						break;
					case USE_TIME_CHARGE_FIX:
						{
							LPITEM pDestItem = GetItem(DestCell);
							if (NULL == pDestItem)
							{
								return false;
							}
							// ¿ì¼± ¿ëÈ¥¼®¿¡ °üÇØ¼­¸¸ ÇÏµµ·Ï ÇÑ´Ù.
							if (pDestItem->IsDragonSoul())
							{
								int ret = pDestItem->GiveMoreTime_Fix(item->GetValue(ITEM_VALUE_CHARGING_AMOUNT_IDX));
								char buf[128];
								if (ret)
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%dÃÊ ¸¸Å­ ÃæÀüµÇ¾ú½À´Ï´Ù."), ret);
									sprintf(buf, "Increase %ds by item{VN:%d VAL%d:%d}", ret, item->GetVnum(), ITEM_VALUE_CHARGING_AMOUNT_IDX, item->GetValue(ITEM_VALUE_CHARGING_AMOUNT_IDX));
									LogManager::instance().ItemLog(this, item, "DS_CHARGING_SUCCESS", buf);
									item->SetCount(item->GetCount() - 1);
									return true;
								}
								else
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÃæÀüÇÒ ¼ö ¾ø½À´Ï´Ù."));
									sprintf(buf, "No change by item{VN:%d VAL%d:%d}", item->GetVnum(), ITEM_VALUE_CHARGING_AMOUNT_IDX, item->GetValue(ITEM_VALUE_CHARGING_AMOUNT_IDX));
									LogManager::instance().ItemLog(this, item, "DS_CHARGING_FAILED", buf);
									return false;
								}
							}
							else
								return false;
						}
						break;
						
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
					case USE_CLEAR_CHANGE_LOOK:
						{
							LPITEM item2;
							
							if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
								return false;
								
							if (item2->GetChangeLookVnum() == 0)
							{
								ChatPacket(CHAT_TYPE_INFO, "Cet objet n'a pas de projection.");
								return false;
							}
							
							char buf[128];
							snprintf(buf, sizeof(buf), "%d", item2->GetChangeLookVnum());
							item2->SetChangeLook(0);
							LogManager::instance().ItemLog(this, item2, "REMOVE CHANGE LOOK", buf);
							ChatPacket(CHAT_TYPE_INFO, "Vous avez retiré la projection de %s.", item2->GetName());
							ITEM_MANAGER::instance().RemoveItem(item);
						}
						break;
#endif
					case USE_SPECIAL:
						if (item->GetVnum() == 49324) // +1h auto-chasse, persistant
						{
							const int addedTime = 60 * 60;

							int pool = GetQuestFlag("autohunt.extra_pool_sec");
							if (pool < 0) pool = 0;
							pool += addedTime;

							SetQuestFlag("autohunt.extra_pool_sec", pool);
							SetAutoHuntExtraTime(pool);

							item->SetCount(item->GetCount() - 1);

							const int limitNow = GetDailyAutoHuntLimit();
							const int usedNow  = GetAutoHuntUsedTime();

							ChatPacket(CHAT_TYPE_COMMAND, "autohunt_limit %d", limitNow);
							ChatPacket(CHAT_TYPE_COMMAND, "autohunt_stat %d", usedNow);
							ChatPacket(CHAT_TYPE_COMMAND, "autohunt_update %d", usedNow);

#ifdef USE_AUTOMATIC_HUNTING_RENEWED
							if (GetAutoUseType(AUTO_ONOFF_START))
							{
								const int left = std::max(0, limitNow - usedNow);

								RemoveAffect(AFFECT_AUTO_USE);
								if (left > 0)
									AddAffect(AFFECT_AUTO_USE, POINT_NONE, 0, AFFECT_AUTO, left, 0, true);
								else
									ChatPacket(CHAT_TYPE_COMMAND, "auto_onoff 0");
							}
#endif
							ChatPacket(CHAT_TYPE_INFO, "Vous avez récupéré +1h de chasse automatique.");
							return true;
						}
#ifdef USE_PREMIUM_AFFECT
						if (IsPremiumUserItem(item->GetVnum()))
						{
							if (!IsLoadedAffect())
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("1401"));
								//ChatPacket(CHAT_TYPE_INFO, "Veuillez réessayer dans quelques secondes.");
								return false;
							}

							const auto* proto = item->GetProto();
							if (!proto)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("1567_1"));
								//ChatPacket(CHAT_TYPE_INFO, "Objet invalide : données d’item introuvables (code 1).");
								return false;
							}

							const DWORD affectType = static_cast<DWORD>(item->GetValue(PREMIUM_USER_AFFECT_VALUE_SLOT));
							if (!IS_PREMIUM_USER_AFFECT(affectType))
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("1567_2"));
								//ChatPacket(CHAT_TYPE_INFO, "Objet invalide : type de premium inconnu (code 2).");
								return false;
							}

							const long timeLimit = item->GetValue(PREMIUM_USER_TIME_VALUE_SLOT);
							if (timeLimit < 1)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("1567_3"));
								//ChatPacket(CHAT_TYPE_INFO, "Objet invalide : durée non valide (code 3).");
								return false;
							}

							if (item->GetWindow() != INVENTORY)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("1567_4"));
								//ChatPacket(CHAT_TYPE_INFO, "Objet invalide : l’objet doit être dans l’inventaire (code 4).");
								return false;
							}

							CAffect* affect = FindAffect(affectType, POINT_PREMIUM_USER);
							if (affect && affect->lDuration + timeLimit > 5184000)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("1568"));
								//ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas dépasser 60 jours de Premium restants.");
								return false;
							}

							item->SetCount(item->GetCount() - 1);

							AddAffect(affectType, POINT_PREMIUM_USER, 1, 0, affect ? affect->lDuration + timeLimit : timeLimit, 0, true);
#ifdef USE_PREMIUM_AFFECT
							// int premRemain0 = GetPremiumRemainSeconds(0);
							// int premRemain1 = GetPremiumRemainSeconds(1);
#endif

#if defined(__AUTOMATIC_HUNTING_SYSTEM__) && defined(USE_AUTOMATIC_HUNTING_RENEWED)
#ifdef USE_DAY_CHANGE_MGR
							const int iToday = CDayChangeMgr::Instance().GetTodayNum();
#else
							const int iToday = GetTodayNum();
#endif
							const int iLastDay = GetAutoHuntLastDay();

							if (iLastDay == 0
								 || iToday != iLastDay)
							{
								SetAutoHuntLastDay(iToday);
								SetAutoHuntUsedTime(0);
							}

							ChatPacket(CHAT_TYPE_COMMAND, "autohunt_stat %d", GetAutoHuntUsedTime());
#endif
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("1569"));
							//ChatPacket(CHAT_TYPE_INFO, "Le statut premium a été activé.");
							return true;
						}
#endif
						switch (item->GetVnum())
						{
							//Å©¸®½º¸¶½º ¶õÁÖ
							case ITEM_NOG_POCKET:
								{
									/*
									¶õÁÖ´É·ÂÄ¡ : item_proto value ÀÇ¹Ì
										ÀÌµ¿¼Óµµ  value 1
										°ø°Ý·Â	  value 2
										°æÇèÄ¡    value 3
										Áö¼Ó½Ã°£  value 0 (´ÜÀ§ ÃÊ)

									*/
									if (FindAffect(AFFECT_NOG_ABILITY))
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ¹Ì È¿°ú°¡ °É·Á ÀÖ½À´Ï´Ù."));
										return false;
									}
									long time = item->GetValue(0);
									long moveSpeedPer	= item->GetValue(1);
									long attPer	= item->GetValue(2);
									long expPer			= item->GetValue(3);
									AddAffect(AFFECT_NOG_ABILITY, POINT_MOV_SPEED, moveSpeedPer, AFF_MOV_SPEED_POTION, time, 0, true, true);
									EffectPacket(SE_DXUP_PURPLE);
									AddAffect(AFFECT_NOG_ABILITY, POINT_MALL_ATTBONUS, attPer, AFF_NONE, time, 0, true, true);
									AddAffect(AFFECT_NOG_ABILITY, POINT_MALL_EXPBONUS, expPer, AFF_NONE, time, 0, true, true);
									item->SetCount(item->GetCount() - 1);
								}
								break;
								
							//¶ó¸¶´Ü¿ë »çÅÁ
							case ITEM_RAMADAN_CANDY:
								{
									/*
									»çÅÁ´É·ÂÄ¡ : item_proto value ÀÇ¹Ì
										ÀÌµ¿¼Óµµ  value 1
										°ø°Ý·Â	  value 2
										°æÇèÄ¡    value 3
										Áö¼Ó½Ã°£  value 0 (´ÜÀ§ ÃÊ)

									*/
									long time = item->GetValue(0);
									long moveSpeedPer	= item->GetValue(1);
									long attPer	= item->GetValue(2);
									long expPer			= item->GetValue(3);
									AddAffect(AFFECT_RAMADAN_ABILITY, POINT_MOV_SPEED, moveSpeedPer, AFF_MOV_SPEED_POTION, time, 0, true, true);
									AddAffect(AFFECT_RAMADAN_ABILITY, POINT_MALL_ATTBONUS, attPer, AFF_NONE, time, 0, true, true);
									AddAffect(AFFECT_RAMADAN_ABILITY, POINT_MALL_EXPBONUS, expPer, AFF_NONE, time, 0, true, true);
									item->SetCount(item->GetCount() - 1);
								}
								break;
							case ITEM_MARRIAGE_RING:
								{
									marriage::TMarriage* pMarriage = marriage::CManager::instance().Get(GetPlayerID());
									if (pMarriage)
									{
										if (pMarriage->ch1 != NULL)
										{
											if (CArenaManager::instance().IsArenaMap(pMarriage->ch1->GetMapIndex()) == true)
											{
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·Ã Áß¿¡´Â ÀÌ¿ëÇÒ ¼ö ¾ø´Â ¹°Ç°ÀÔ´Ï´Ù."));
												break;
											}
											
											if (GetLastAttackedTime() + 10 > get_global_time())
											{
												ChatPacket(CHAT_TYPE_INFO, "Vous devez attendre 10 secondes pour vous t??orter apr? avoir ??attaqu?");
												break;
											}
										}

										if (pMarriage->ch2 != NULL)
										{
											if (CArenaManager::instance().IsArenaMap(pMarriage->ch2->GetMapIndex()) == true)
											{
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·Ã Áß¿¡´Â ÀÌ¿ëÇÒ ¼ö ¾ø´Â ¹°Ç°ÀÔ´Ï´Ù."));
												break;
											}
										
											if (GetLastAttackedTime() + 10 > get_global_time())
											{
												ChatPacket(CHAT_TYPE_INFO, "Vous devez attendre 10 secondes pour vous t??orter apr? avoir ??attaqu?");
												break;
											}
										}

										int consumeSP = CalculateConsumeSP(this);

										if (consumeSP < 0)
											return false;

										PointChange(POINT_SP, -consumeSP, false);

										WarpToPID(pMarriage->GetOther(GetPlayerID()));
									}
									else
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°áÈ¥ »óÅÂ°¡ ¾Æ´Ï¸é °áÈ¥¹ÝÁö¸¦ »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
								}
								break;

								//±âÁ¸ ¿ë±âÀÇ ¸ÁÅä
							case UNIQUE_ITEM_CAPE_OF_COURAGE:
								//¶ó¸¶´Ü º¸»ó¿ë ¿ë±âÀÇ ¸ÁÅä
							case 70057:
							case REWARD_BOX_UNIQUE_ITEM_CAPE_OF_COURAGE:
								if (GetMapIndex() == 193)
								{
									ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas utiliser cet objet dans cette map.");
									return false;
								}
								else
								{
									AggregateMonster();
									//item->SetCount(item->GetCount()-1);
								}
								break;

#ifdef ENABLE_IKASHOP_RENEWAL
#ifdef EXTEND_IKASHOP_ULTIMATE
							case 51998:
								if (ikashop::GetManager().UsePrivateShopKey(this, item))
									item->SetCount(item->GetCount() - 1);
								break;

							case 51999:
								if (ikashop::GetManager().UseSearchShopPremium(this, item))
									item->SetCount(item->GetCount() - 1);
								break;
#endif
#endif

							case UNIQUE_ITEM_WHITE_FLAG:
								ForgetMyAttacker();
								item->SetCount(item->GetCount()-1);
								break;

							case UNIQUE_ITEM_TREASURE_BOX:
								break;
							
							
							case 30093:
							case 30094:
							case 30095:
							case 30096:
								// º¹ÁÖ¸Ó´Ï
								{
									const int MAX_BAG_INFO = 26;
									static struct LuckyBagInfo
									{
										DWORD count;
										int prob;
										DWORD vnum;
									} b1[MAX_BAG_INFO] =
									{
										{ 1000,	302,	1 },
										{ 10,	150,	27002 },
										{ 10,	75,	27003 },
										{ 10,	100,	27005 },
										{ 10,	50,	27006 },
										{ 10,	80,	27001 },
										{ 10,	50,	27002 },
										{ 10,	80,	27004 },
										{ 10,	50,	27005 },
										{ 1,	10,	50300 },
										{ 1,	6,	92 },
										{ 1,	2,	132 },
										{ 1,	6,	1052 },
										{ 1,	2,	1092 },
										{ 1,	6,	2082 },
										{ 1,	2,	2122 },
										{ 1,	6,	3082 },
										{ 1,	2,	3122 },
										{ 1,	6,	5052 },
										{ 1,	2,	5082 },
										{ 1,	6,	7082 },
										{ 1,	2,	7122 },
										{ 1,	1,	11282 },
										{ 1,	1,	11482 },
										{ 1,	1,	11682 },
										{ 1,	1,	11882 },
									};

									struct LuckyBagInfo b2[MAX_BAG_INFO] =
									{
										{ 1000,	302,	1 },
										{ 10,	150,	27002 },
										{ 10,	75,	27002 },
										{ 10,	100,	27005 },
										{ 10,	50,	27005 },
										{ 10,	80,	27001 },
										{ 10,	50,	27002 },
										{ 10,	80,	27004 },
										{ 10,	50,	27005 },
										{ 1,	10,	50300 },
										{ 1,	6,	92 },
										{ 1,	2,	132 },
										{ 1,	6,	1052 },
										{ 1,	2,	1092 },
										{ 1,	6,	2082 },
										{ 1,	2,	2122 },
										{ 1,	6,	3082 },
										{ 1,	2,	3122 },
										{ 1,	6,	5052 },
										{ 1,	2,	5082 },
										{ 1,	6,	7082 },
										{ 1,	2,	7122 },
										{ 1,	1,	11282 },
										{ 1,	1,	11482 },
										{ 1,	1,	11682 },
										{ 1,	1,	11882 },
									};
	
									LuckyBagInfo * bi = NULL;
									if (LC_IsHongKong())
										bi = b2;
									else
										bi = b1;

									int pct = number(1, 1000);

									int i;
									for (i=0;i<MAX_BAG_INFO;i++)
									{
										if (pct <= bi[i].prob)
											break;
										pct -= bi[i].prob;
									}
									if (i>=MAX_BAG_INFO)
										return false;

									if (bi[i].vnum == 50300)
									{
										// ½ºÅ³¼ö·Ã¼­´Â Æ¯¼öÇÏ°Ô ÁØ´Ù.
										GiveRandomSkillBook();
									}
									else if (bi[i].vnum == 1)
									{
										PointChange(POINT_GOLD, 1000, true);
									}
									else
									{
										AutoGiveItem(bi[i].vnum, bi[i].count);
									}
									ITEM_MANAGER::instance().RemoveItem(item);
								}
								break;

							case 50004: // ÀÌº¥Æ®¿ë °¨Áö±â
								{
									if (item->GetSocket(0))
									{
										item->SetSocket(0, item->GetSocket(0) + 1);
									}
									else
									{
										// Ã³À½ »ç¿ë½Ã
										int iMapIndex = GetMapIndex();

										PIXEL_POSITION pos;

										if (SECTREE_MANAGER::instance().GetRandomLocation(iMapIndex, pos, 700))
										{
											item->SetSocket(0, 1);
											item->SetSocket(1, pos.x);
											item->SetSocket(2, pos.y);
										}
										else
										{
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ °÷¿¡¼± ÀÌº¥Æ®¿ë °¨Áö±â°¡ µ¿ÀÛÇÏÁö ¾Ê´Â°Í °°½À´Ï´Ù."));
											return false;
										}
									}

									int dist = 0;
									float distance = (DISTANCE_SQRT(GetX()-item->GetSocket(1), GetY()-item->GetSocket(2)));

									if (distance < 1000.0f)
									{
										// ¹ß°ß!
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌº¥Æ®¿ë °¨Áö±â°¡ ½Åºñ·Î¿î ºûÀ» ³»¸ç »ç¶óÁý´Ï´Ù."));

										// »ç¿ëÈ½¼ö¿¡ µû¶ó ÁÖ´Â ¾ÆÀÌÅÛÀ» ´Ù¸£°Ô ÇÑ´Ù.
										struct TEventStoneInfo
										{
											DWORD dwVnum;
											int count;
											int prob;
										};
										const int EVENT_STONE_MAX_INFO = 15;
										TEventStoneInfo info_10[EVENT_STONE_MAX_INFO] =
										{ 
											{ 27001, 10,  8 },
											{ 27004, 10,  6 },
											{ 27002, 10, 12 },
											{ 27005, 10, 12 },
											{ 27100,  1,  9 },
											{ 27103,  1,  9 },
											{ 27101,  1, 10 },
											{ 27104,  1, 10 },
											{ 27999,  1, 12 },

											{ 25040,  1,  4 },

											{ 27410,  1,  0 },
											{ 27600,  1,  0 },
											{ 25100,  1,  0 },

											{ 50001,  1,  0 },
											{ 50003,  1,  1 },
										};
										TEventStoneInfo info_7[EVENT_STONE_MAX_INFO] =
										{ 
											{ 27001, 10,  1 },
											{ 27004, 10,  1 },
											{ 27004, 10,  9 },
											{ 27005, 10,  9 },
											{ 27100,  1,  5 },
											{ 27103,  1,  5 },
											{ 27101,  1, 10 },
											{ 27104,  1, 10 },
											{ 27999,  1, 14 },

											{ 25040,  1,  5 },

											{ 27410,  1,  5 },
											{ 27600,  1,  5 },
											{ 25100,  1,  5 },

											{ 50001,  1,  0 },
											{ 50003,  1,  5 },

										};
										TEventStoneInfo info_4[EVENT_STONE_MAX_INFO] =
										{ 
											{ 27001, 10,  0 },
											{ 27004, 10,  0 },
											{ 27002, 10,  0 },
											{ 27005, 10,  0 },
											{ 27100,  1,  0 },
											{ 27103,  1,  0 },
											{ 27101,  1,  0 },
											{ 27104,  1,  0 },
											{ 27999,  1, 25 },

											{ 25040,  1,  0 },

											{ 27410,  1,  0 },
											{ 27600,  1,  0 },
											{ 25100,  1, 15 },

											{ 50001,  1, 10 },
											{ 50003,  1, 50 },

										};

										{
											TEventStoneInfo* info;
											if (item->GetSocket(0) <= 4)
												info = info_4;
											else if (item->GetSocket(0) <= 7)
												info = info_7;
											else
												info = info_10;

											int prob = number(1, 100);

											for (int i = 0; i < EVENT_STONE_MAX_INFO; ++i)
											{
												if (!info[i].prob)
													continue;

												if (prob <= info[i].prob)
												{
													if (info[i].dwVnum == 50001)
													{
														DWORD * pdw = M2_NEW DWORD[2];

														pdw[0] = info[i].dwVnum;
														pdw[1] = info[i].count;

														// ÃßÃ·¼­´Â ¼ÒÄÏÀ» ¼³Á¤ÇÑ´Ù
														DBManager::instance().ReturnQuery(QID_LOTTO, GetPlayerID(), pdw,
																"INSERT INTO lotto_list VALUES(0, 'server%s', %u, NOW())", 
																get_table_postfix(), GetPlayerID());
													}
													else
														AutoGiveItem(info[i].dwVnum, info[i].count);

													break;
												}
												prob -= info[i].prob;
											}
										}

										char chatbuf[CHAT_MAX_LEN + 1];
										int len = snprintf(chatbuf, sizeof(chatbuf), "StoneDetect %u 0 0", (DWORD)GetVID());

										if (len < 0 || len >= (int) sizeof(chatbuf))
											len = sizeof(chatbuf) - 1;

										++len;  // \0 ¹®ÀÚ±îÁö º¸³»±â

										TPacketGCChat pack_chat;
										pack_chat.header	= HEADER_GC_CHAT;
										pack_chat.size		= sizeof(TPacketGCChat) + len;
										pack_chat.type		= CHAT_TYPE_COMMAND;
										pack_chat.id		= 0;
										pack_chat.bEmpire	= GetDesc()->GetEmpire();
										//pack_chat.id	= vid;

										TEMP_BUFFER buf;
										buf.write(&pack_chat, sizeof(TPacketGCChat));
										buf.write(chatbuf, len);

										PacketAround(buf.read_peek(), buf.size());

										ITEM_MANAGER::instance().RemoveItem(item, "REMOVE (DETECT_EVENT_STONE) 1");
										return true;
									}
									else if (distance < 20000)
										dist = 1;
									else if (distance < 70000)
										dist = 2;
									else
										dist = 3;

									// ¸¹ÀÌ »ç¿ëÇßÀ¸¸é »ç¶óÁø´Ù.
									const int STONE_DETECT_MAX_TRY = 10;
									if (item->GetSocket(0) >= STONE_DETECT_MAX_TRY)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌº¥Æ®¿ë °¨Áö±â°¡ ÈçÀûµµ ¾øÀÌ »ç¶óÁý´Ï´Ù."));
										ITEM_MANAGER::instance().RemoveItem(item, "REMOVE (DETECT_EVENT_STONE) 0");
										AutoGiveItem(27002);
										return true;
									}

									if (dist)
									{
										char chatbuf[CHAT_MAX_LEN + 1];
										int len = snprintf(chatbuf, sizeof(chatbuf),
												"StoneDetect %u %d %d",
											   	(DWORD)GetVID(), dist, (int)GetDegreeFromPositionXY(GetX(), item->GetSocket(2), item->GetSocket(1), GetY()));

										if (len < 0 || len >= (int) sizeof(chatbuf))
											len = sizeof(chatbuf) - 1;

										++len;  // \0 ¹®ÀÚ±îÁö º¸³»±â

										TPacketGCChat pack_chat;
										pack_chat.header	= HEADER_GC_CHAT;
										pack_chat.size		= sizeof(TPacketGCChat) + len;
										pack_chat.type		= CHAT_TYPE_COMMAND;
										pack_chat.id		= 0;
										pack_chat.bEmpire	= GetDesc()->GetEmpire();
										//pack_chat.id		= vid;

										TEMP_BUFFER buf;
										buf.write(&pack_chat, sizeof(TPacketGCChat));
										buf.write(chatbuf, len);

										PacketAround(buf.read_peek(), buf.size());
									}

								}
								break;

							case 27989:
							{
								LPSECTREE_MAP pMap = SECTREE_MANAGER::instance().GetMap(GetMapIndex());
								if (!pMap)
									break;

								FFindVeinOfOre f;
								pMap->for_each(f);

								if (f.m_mapVein.size() == 0)
								{
									ChatPacket(CHAT_TYPE_INFO, "Le compas n'a pas trouvé de veine.");
									break;
								}

								std::map<DWORD, LPCHARACTER>::iterator vein = f.m_mapVein.begin();
								DWORD maxDist = UINT_MAX;
								LPCHARACTER pTarget = vein->second;

								while (vein != f.m_mapVein.end())
								{
									DWORD dist = (DWORD)DISTANCE_SQRT(GetX() - vein->second->GetX(), GetY() - vein->second->GetY());
									if (dist != 0 && maxDist > dist)
									{
										maxDist = dist;
										pTarget = vein->second;
									}
									++vein;
								}

								if (!pTarget)
								{
									ChatPacket(CHAT_TYPE_INFO, "Le compas n'a pas trouvé de veine.");
									break;
								}

								long oreX = pTarget->GetX();
								long oreY = pTarget->GetY();
								long mapIndex = GetMapIndex();
								long z = 0;
								PIXEL_POSITION runPos;

								if (!SECTREE_MANAGER::instance().IsMovablePosition(mapIndex, oreX, oreY))
								{
									if (!SECTREE_MANAGER::instance().GetMovablePosition(mapIndex, oreX, oreY, runPos))
									{
										ChatPacket(CHAT_TYPE_INFO, "Aucune position valide pour se déplacer vers la veine.");
										return false;
									}
								}
								else
								{
									runPos.x = oreX + 100;
									runPos.y = oreY + 100;
								}

								Goto(runPos.x, runPos.y);
								Show(mapIndex, runPos.x, runPos.y, z);

								int val = 3;
								if (maxDist < 10000) val = 2;
								else if (maxDist < 70000) val = 1;

								ChatPacket(CHAT_TYPE_COMMAND, "OreVeinDetect %u %d %d",
									(DWORD)GetVID(), val,
									(int)GetDegreeFromPositionXY(GetX(), pTarget->GetY(), pTarget->GetX(), GetY())
								);

								{
									const int MAX_USE = 6;

									int used_total = (int)item->GetSocket(0) + 1;
									int consume    = used_total / MAX_USE;
									int remain     = used_total % MAX_USE;

									if (consume > 0)
									{
										int newCount = (int)item->GetCount() - consume;

										if (newCount <= 0)
										{
											ChatPacket(CHAT_TYPE_COMMAND, "OreVeinDetect %u 0 0", (DWORD)GetVID());
											ITEM_MANAGER::instance().RemoveItem(item);
											return true;
										}

										item->SetCount(newCount);
									}

									item->SetSocket(0, remain);
									item->Save();
								}

								break;
							}
							case 76006: // compas metin élite
							{
								LPSECTREE_MAP pMap = SECTREE_MANAGER::instance().GetMap(GetMapIndex());
								if (!pMap)
									break;

								FFindStoneElite f;
								pMap->for_each(f);

								if (f.m_mapStone.size() == 0)
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Le compas n'a pas trouvé de metin élite."));
									break;
								}

								std::map<DWORD, LPCHARACTER>::iterator stone = f.m_mapStone.begin();
								DWORD maxDist = UINT_MAX;
								LPCHARACTER pTarget = stone->second;

								while (stone != f.m_mapStone.end())
								{
									DWORD dist = (DWORD)DISTANCE_SQRT(GetX() - stone->second->GetX(), GetY() - stone->second->GetY());
									if (dist != 0 && maxDist > dist)
									{
										maxDist = dist;
										pTarget = stone->second;
									}
									++stone;
								}

								if (!pTarget)
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Le compas n'a pas trouvé de metin élite."));
									break;
								}

								long metinX = pTarget->GetX();
								long metinY = pTarget->GetY();
								long mapIndex = GetMapIndex();
								long z = 0;
								PIXEL_POSITION runPos;

								if (!SECTREE_MANAGER::instance().IsMovablePosition(mapIndex, metinX, metinY))
								{
									if (!SECTREE_MANAGER::instance().GetMovablePosition(mapIndex, metinX, metinY, runPos))
									{
										ChatPacket(CHAT_TYPE_INFO, "Aucune metin élite");
										return false;
									}
								}
								else
								{
									runPos.x = metinX + 100;
									runPos.y = metinY + 100;
								}

								Goto(runPos.x, runPos.y);
								Show(mapIndex, runPos.x, runPos.y, z);

								int val = 3;
								if (maxDist < 10000) val = 2;
								else if (maxDist < 70000) val = 1;

								ChatPacket(CHAT_TYPE_COMMAND, "StoneDetect %u %d %d",
									(DWORD)GetVID(), val,
									(int)GetDegreeFromPositionXY(GetX(), pTarget->GetY(), pTarget->GetX(), GetY())
								);

								{
									const int MAX_USE = 6;

									int used_total = (int)item->GetSocket(0) + 1;
									int consume    = used_total / MAX_USE;
									int remain     = used_total % MAX_USE;

									if (consume > 0)
									{
										int newCount = (int)item->GetCount() - consume;

										if (newCount <= 0)
										{
											ChatPacket(CHAT_TYPE_COMMAND, "StoneDetect %u 0 0", (DWORD)GetVID());
											ITEM_MANAGER::instance().RemoveItem(item);
											return true;
										}

										item->SetCount(newCount);
									}

									item->SetSocket(0, remain);
									item->Save();
								}

								break;
							}
							case 27996: // µ¶º´
								item->SetCount(item->GetCount() - 1);
								AttackedByPoison(NULL); // @warme008
								break;

							case 27987: // Á¶°³
								// 50  µ¹Á¶°¢ 47990
								// 30  ²Î
								// 10  ¹éÁøÁÖ 47992
								// 7   Ã»ÁøÁÖ 47993
								// 3   ÇÇÁøÁÖ 47994
								{
									item->SetCount(item->GetCount() - 1);

									int r = number(1, 100); // La probabilité est entre 1 et 100

									if (r <= 10)
									{
										// 10% de chance pour l'item 27992 PERLE BLANCHE
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Á¶°³¿¡¼­ ¹éÁøÁÖ°¡ ³ª¿Ô½À´Ï´Ù."));
										AutoGiveItem(27992);
									}
									else if (r <= 20)
									{
										// 10% de chance pour l'item 27993 PERLE BLEU
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Á¶°³¿¡¼­ Ã»ÁøÁÖ°¡ ³ª¿Ô½À´Ï´Ù."));
										AutoGiveItem(27993);
									}
									else if (r <= 30)
									{
										// 10% de chance pour l'item 27994 PERLE ROUGE
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Á¶°³¿¡¼­ ÇÇÁøÁÖ°¡ ³ª¿Ô½À´Ï´Ù."));
										AutoGiveItem(27994);
									}
									else
									{
										// 70% de chance pour l'item 27990 (morceau de pierre)
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Á¶°³¿¡¼­ µ¹Á¶°¢ÀÌ ³ª¿Ô½À´Ï´Ù."));
										AutoGiveItem(27990);
									}
								}
								break;

							case 71013: // ÃàÁ¦¿ëÆøÁ×
								CreateFly(number(FLY_FIREWORK1, FLY_FIREWORK6), this);
								item->SetCount(item->GetCount() - 1);
								break;


							case 50100: // ÆøÁ×
							case 50101:
							case 50102:
							case 50103:
							case 50104:
							case 50105:
							case 50106:
								CreateFly(item->GetVnum() - 50100 + FLY_FIREWORK1, this);
								item->SetCount(item->GetCount() - 1);
								break;

							case 50200: // º¸µû¸®
								if (LC_IsYMIR() == true || LC_IsKorea() == true)
								{
									if (IS_BOTARYABLE_ZONE(GetMapIndex()) == true)
									{
										__OpenPrivateShop();
									}
									else
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°³ÀÎ »óÁ¡À» ¿­ ¼ö ¾ø´Â Áö¿ªÀÔ´Ï´Ù"));
									}
								}
								else
								{
									__OpenPrivateShop();
								}
								break;

							case fishing::FISH_MIND_PILL_VNUM:
								AddAffect(AFFECT_FISH_MIND_PILL, POINT_NONE, 0, AFF_FISH_MIND, 60*60, 0, true);
								item->SetCount(item->GetCount() - 1);
								break;

							case 50301: // Åë¼Ö·Â ¼ö·Ã¼­
							case 50302:
							case 50303:
								{
									if (IsPolymorphed() == true)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("µÐ°© Áß¿¡´Â ´É·ÂÀ» ¿Ã¸± ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}

									int lv = GetSkillLevel(SKILL_LEADERSHIP);

									if (lv < item->GetValue(0))
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ Ã¥Àº ³Ê¹« ¾î·Á¿ö ÀÌÇØÇÏ±â°¡ Èûµì´Ï´Ù."));
										return false;
									}

									if (lv >= item->GetValue(1))
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ Ã¥Àº ¾Æ¹«¸® ºÁµµ µµ¿òÀÌ µÉ °Í °°Áö ¾Ê½À´Ï´Ù."));
										return false;
									}

									if (LearnSkillByBook(SKILL_LEADERSHIP))
									{
										item->SetCount(item->GetCount() - 1);

										int iReadDelay = number(SKILLBOOK_DELAY_MIN, SKILLBOOK_DELAY_MAX);
										if (distribution_test_server) iReadDelay /= 3;

										SetSkillNextReadTime(SKILL_LEADERSHIP, get_global_time() + iReadDelay);
									}
								}
								break;

							case 50304: // ¿¬°è±â ¼ö·Ã¼­
							case 50305:
							case 50306:
								{
									if (IsPolymorphed())
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("º¯½ÅÁß¿¡´Â Ã¥À» ÀÐÀ»¼ö ¾ø½À´Ï´Ù."));
										return false;
										
									}
									if (GetSkillLevel(SKILL_COMBO) == 0 && GetLevel() < 30)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("·¹º§ 30ÀÌ µÇ±â Àü¿¡´Â ½ÀµæÇÒ ¼ö ÀÖÀ» °Í °°Áö ¾Ê½À´Ï´Ù."));
										return false;
									}

									if (GetSkillLevel(SKILL_COMBO) == 1 && GetLevel() < 50)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("·¹º§ 50ÀÌ µÇ±â Àü¿¡´Â ½ÀµæÇÒ ¼ö ÀÖÀ» °Í °°Áö ¾Ê½À´Ï´Ù."));
										return false;
									}

									if (GetSkillLevel(SKILL_COMBO) >= 2)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¿¬°è±â´Â ´õÀÌ»ó ¼ö·ÃÇÒ ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}

									int iPct = item->GetValue(0);

									if (LearnSkillByBook(SKILL_COMBO, iPct))
									{
										item->SetCount(item->GetCount() - 1);

										int iReadDelay = number(SKILLBOOK_DELAY_MIN, SKILLBOOK_DELAY_MAX);
										if (distribution_test_server) iReadDelay /= 3;

										SetSkillNextReadTime(SKILL_COMBO, get_global_time() + iReadDelay);
									}
								}
								break;
							case 50311: // ¾ð¾î ¼ö·Ã¼­
							case 50312:
							case 50313:
								{
									if (IsPolymorphed())
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("º¯½ÅÁß¿¡´Â Ã¥À» ÀÐÀ»¼ö ¾ø½À´Ï´Ù."));
										return false;
										
									}
									DWORD dwSkillVnum = item->GetValue(0);
									int iPct = MINMAX(0, item->GetValue(1), 100);
									if (GetSkillLevel(dwSkillVnum)>=20 || dwSkillVnum-SKILL_LANGUAGE1+1 == GetEmpire())
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ¹Ì ¿Ïº®ÇÏ°Ô ¾Ë¾ÆµéÀ» ¼ö ÀÖ´Â ¾ð¾îÀÌ´Ù."));
										return false;
									}

									if (LearnSkillByBook(dwSkillVnum, iPct))
									{
										item->SetCount(item->GetCount() - 1);

										int iReadDelay = number(SKILLBOOK_DELAY_MIN, SKILLBOOK_DELAY_MAX);
										if (distribution_test_server) iReadDelay /= 3;

										SetSkillNextReadTime(dwSkillVnum, get_global_time() + iReadDelay);
									}
								}
								break;

							case 50061 : // ÀÏº» ¸» ¼ÒÈ¯ ½ºÅ³ ¼ö·Ã¼­
								{
									if (IsPolymorphed())
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("º¯½ÅÁß¿¡´Â Ã¥À» ÀÐÀ»¼ö ¾ø½À´Ï´Ù."));
										return false;
										
									}
									DWORD dwSkillVnum = item->GetValue(0);
									int iPct = MINMAX(0, item->GetValue(1), 100);

									if (GetSkillLevel(dwSkillVnum) >= 10)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´õ ÀÌ»ó ¼ö·ÃÇÒ ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}

									if (LearnSkillByBook(dwSkillVnum, iPct))
									{
										item->SetCount(item->GetCount() - 1);

										int iReadDelay = number(SKILLBOOK_DELAY_MIN, SKILLBOOK_DELAY_MAX);
										if (distribution_test_server) iReadDelay /= 3;

										SetSkillNextReadTime(dwSkillVnum, get_global_time() + iReadDelay);
									}
								}
								break;

							case 50314: case 50315: case 50316: // º¯½Å ¼ö·Ã¼­
							case 50323: case 50324: // ÁõÇ÷ ¼ö·Ã¼­
							case 50325: case 50326: // Ã¶Åë ¼ö·Ã¼­
#ifdef ENABLE_NEW_PASSIVE_SKILL
							case 50335: case 50336: case 50341 : //SKILL_MONSTER_BONUS
							case 50337: case 50338: case 50342 : //SKILL_stone_BONUS
							case 50339: case 50340: case 50343 : //SKILL_BOSS_BONUS
#endif
							case 50344: case 50345: case 50346: // pasive skill duration
							case 50347: case 50348: case 50349: // pasive skill dungeon
#if defined(__PARTY_PROFICY__)
							case 50353:	// Charisma of a Rookie
							case 50354:	// Charisma of an Adept
							case 50355:	// Charisma of an Expert
#endif
#if defined(__PARTY_INSIGHT__)
							case 50350:	// Inspiration of a Rookie
							case 50351:	// Inspiration of an Adept
							case 50352:	// Inspiration of an Expert
#endif
								{
									if (IsPolymorphed() == true)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("µÐ°© Áß¿¡´Â ´É·ÂÀ» ¿Ã¸± ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}
									
									int iSkillLevelLowLimit = item->GetValue(0);
									int iSkillLevelHighLimit = item->GetValue(1);
									int iPct = MINMAX(0, item->GetValue(2), 100);
									int iLevelLimit = item->GetValue(3);
									DWORD dwSkillVnum = 0;
									
									switch (item->GetVnum())
									{
										case 50314: case 50315: case 50316:
											dwSkillVnum = SKILL_POLYMORPH;
											break;

										case 50323: case 50324:
											dwSkillVnum = SKILL_ADD_HP;
											break;

										case 50325: case 50326:
											dwSkillVnum = SKILL_RESIST_PENETRATE;
											break;
										
#ifdef ENABLE_NEW_PASSIVE_SKILL
										case 50335: case 50336: case 50341:
											dwSkillVnum = SKILL_MONSTER_BONUS;
											break;
										case 50337: case 50338: case 50342:
											dwSkillVnum = SKILL_STONE_BONUS;
											break;
										case 50339: case 50340: case 50343:
											dwSkillVnum = SKILL_BOSS_BONUS;
											break;
#endif

										case 50344: case 50345: case 50346:
											dwSkillVnum = SKILL_PASSIVE_SKILL_DURATION;
											break;

										case 50347: case 50348: case 50349:
											dwSkillVnum = SKILL_PASSIVE_DUNGEON_BONUS;
											break;
#if defined(__PARTY_PROFICY__)
										case 50353:	// Charisma of a Rookie
										case 50354:	// Charisma of an Adept
										case 50355:	// Charisma of an Expert
											dwSkillVnum = SKILL_ROLE_PROFICIENCY;
											break;
#endif

#if defined(__PARTY_INSIGHT__)
										case 50350:	// Inspiration of a Rookie
										case 50351:	// Inspiration of an Adept
										case 50352:	// Inspiration of an Expert
											dwSkillVnum = SKILL_INSIGHT;
											break;
#endif
										default:
											return false;
									}

									if (0 == dwSkillVnum)
										return false;

									if (GetLevel() < iLevelLimit)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ Ã¥À» ÀÐÀ¸·Á¸é ·¹º§À» ´õ ¿Ã·Á¾ß ÇÕ´Ï´Ù."));
										return false;
									}

									if (GetSkillLevel(dwSkillVnum) >= 40)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´õ ÀÌ»ó ¼ö·ÃÇÒ ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}

									if (GetSkillLevel(dwSkillVnum) < iSkillLevelLowLimit)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ Ã¥Àº ³Ê¹« ¾î·Á¿ö ÀÌÇØÇÏ±â°¡ Èûµì´Ï´Ù."));
										return false;
									}

									if (GetSkillLevel(dwSkillVnum) >= iSkillLevelHighLimit)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ Ã¥À¸·Î´Â ´õ ÀÌ»ó ¼ö·ÃÇÒ ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}

									if (LearnSkillByBook(dwSkillVnum, iPct))
									{
										// ITEM_MANAGER::instance().RemoveItem(item);
										item->SetCount(item->GetCount()-1);

										int iReadDelay = number(SKILLBOOK_DELAY_MIN, SKILLBOOK_DELAY_MAX);
										if (distribution_test_server) iReadDelay /= 3;

										SetSkillNextReadTime(dwSkillVnum, get_global_time() + iReadDelay);
									}
								}
								break;

							case 50902:
							case 50903:
							case 50904:
								{
									if (IsPolymorphed())
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("º¯½ÅÁß¿¡´Â Ã¥À» ÀÐÀ»¼ö ¾ø½À´Ï´Ù."));
										return false;
										
									}
									DWORD dwSkillVnum = SKILL_CREATE;
									int iPct = MINMAX(0, item->GetValue(1), 100);

									if (GetSkillLevel(dwSkillVnum)>=40)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´õ ÀÌ»ó ¼ö·ÃÇÒ ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}

									if (LearnSkillByBook(dwSkillVnum, iPct))
									{
										item->SetCount(item->GetCount() - 1);

										int iReadDelay = number(SKILLBOOK_DELAY_MIN, SKILLBOOK_DELAY_MAX);
										if (distribution_test_server) iReadDelay /= 3;

										SetSkillNextReadTime(dwSkillVnum, get_global_time() + iReadDelay);

										if (test_server) 
										{
											ChatPacket(CHAT_TYPE_INFO, "[TEST_SERVER] Success to learn skill ");
										}
									}
									else
									{
										if (test_server) 
										{
											ChatPacket(CHAT_TYPE_INFO, "[TEST_SERVER] Failed to learn skill ");
										}
									}
								}
								break;

								// MINING
							case ITEM_MINING_SKILL_TRAIN_BOOK:
								{
									if (IsPolymorphed())
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("º¯½ÅÁß¿¡´Â Ã¥À» ÀÐÀ»¼ö ¾ø½À´Ï´Ù."));
										return false;
										
									}
									DWORD dwSkillVnum = SKILL_MINING;
									int iPct = MINMAX(0, item->GetValue(1), 100);

									if (GetSkillLevel(dwSkillVnum)>=40)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´õ ÀÌ»ó ¼ö·ÃÇÒ ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}

									if (LearnSkillByBook(dwSkillVnum, iPct))
									{
										item->SetCount(item->GetCount() - 1);

										int iReadDelay = number(SKILLBOOK_DELAY_MIN, SKILLBOOK_DELAY_MAX);
										if (distribution_test_server) iReadDelay /= 3;

										SetSkillNextReadTime(dwSkillVnum, get_global_time() + iReadDelay);
									}
								}
								break;
								// END_OF_MINING

							case ITEM_HORSE_SKILL_TRAIN_BOOK:
								{
									if (IsPolymorphed())
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("º¯½ÅÁß¿¡´Â Ã¥À» ÀÐÀ»¼ö ¾ø½À´Ï´Ù."));
										return false;
										
									}
									DWORD dwSkillVnum = SKILL_HORSE;
									int iPct = MINMAX(0, item->GetValue(1), 100);

									if (GetLevel() < 50)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÁ÷ ½Â¸¶ ½ºÅ³À» ¼ö·ÃÇÒ ¼ö ÀÖ´Â ·¹º§ÀÌ ¾Æ´Õ´Ï´Ù."));
										return false;
									}

									if (!test_server && get_global_time() < GetSkillNextReadTime(dwSkillVnum))
									{
										if (FindAffect(AFFECT_SKILL_NO_BOOK_DELAY))
										{
											// ÁÖ¾È¼ú¼­ »ç¿ëÁß¿¡´Â ½Ã°£ Á¦ÇÑ ¹«½Ã
											RemoveAffect(AFFECT_SKILL_NO_BOOK_DELAY);
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÁÖ¾È¼ú¼­¸¦ ÅëÇØ ÁÖÈ­ÀÔ¸¶¿¡¼­ ºüÁ®³ª¿Ô½À´Ï´Ù."));
										}
										else
										{
											SkillLearnWaitMoreTimeMessage(GetSkillNextReadTime(dwSkillVnum) - get_global_time());
											return false;
										}
									}

									if (GetPoint(POINT_HORSE_SKILL) >= 20 || 
											GetSkillLevel(SKILL_HORSE_WILDATTACK) + GetSkillLevel(SKILL_HORSE_CHARGE) + GetSkillLevel(SKILL_HORSE_ESCAPE) >= 60 ||
											GetSkillLevel(SKILL_HORSE_WILDATTACK_RANGE) + GetSkillLevel(SKILL_HORSE_CHARGE) + GetSkillLevel(SKILL_HORSE_ESCAPE) >= 60)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´õ ÀÌ»ó ½Â¸¶ ¼ö·Ã¼­¸¦ ÀÐÀ» ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}

									if (number(1, 100) <= iPct)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("½Â¸¶ ¼ö·Ã¼­¸¦ ÀÐ¾î ½Â¸¶ ½ºÅ³ Æ÷ÀÎÆ®¸¦ ¾ò¾ú½À´Ï´Ù."));
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾òÀº Æ÷ÀÎÆ®·Î´Â ½Â¸¶ ½ºÅ³ÀÇ ·¹º§À» ¿Ã¸± ¼ö ÀÖ½À´Ï´Ù."));
										PointChange(POINT_HORSE_SKILL, 1);

										int iReadDelay = number(SKILLBOOK_DELAY_MIN, SKILLBOOK_DELAY_MAX);
										if (distribution_test_server) iReadDelay /= 3;

										if (!test_server)
											SetSkillNextReadTime(dwSkillVnum, get_global_time() + iReadDelay);
									}
									else
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("½Â¸¶ ¼ö·Ã¼­ ÀÌÇØ¿¡ ½ÇÆÐÇÏ¿´½À´Ï´Ù."));
									}

									item->SetCount(item->GetCount() - 1);
								}
								break;

							case 70102: // ¼±µÎ
							case 70103: // ¼±µÎ
								{
									if (GetAlignment() >= 0)
										return false;

									int delta = MIN(-GetAlignment(), item->GetValue(0));

									sys_log(0, "%s ALIGNMENT ITEM %d", GetName(), delta);

									UpdateAlignment(delta);
									item->SetCount(item->GetCount() - 1);

									if (delta / 10 > 0)
									{
										ChatPacket(CHAT_TYPE_TALKING, LC_TEXT("¸¶À½ÀÌ ¸¼¾ÆÁö´Â±º. °¡½¿À» Áþ´©¸£´ø ¹«¾ð°¡°¡ Á» °¡º­¿öÁø ´À³¦ÀÌ¾ß."));
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼±¾ÇÄ¡°¡ %d Áõ°¡ÇÏ¿´½À´Ï´Ù."), delta/10);
									}
								}
								break;

							case 71107: // Ãµµµº¹¼þ¾Æ
								{
									int val = item->GetValue(0);
									int interval = item->GetValue(1);
									quest::PC* pPC = quest::CQuestManager::instance().GetPC(GetPlayerID());
									int last_use_time = pPC->GetFlag("mythical_peach.last_use_time");

									if (get_global_time() - last_use_time < interval * 60 * 60)
									{
										if (test_server == false)
										{
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÁ÷ »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
											return false;
										}
										else
										{
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Å×½ºÆ® ¼­¹ö ½Ã°£Á¦ÇÑ Åë°ú"));
										}
									}
									
									if (GetAlignment() == 200000)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼±¾ÇÄ¡¸¦ ´õ ÀÌ»ó ¿Ã¸± ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}
									
									if (200000 - GetAlignment() < val * 10)
									{
										val = (200000 - GetAlignment()) / 10;
									}
									
									int old_alignment = GetAlignment() / 10;

									UpdateAlignment(val*10);
									
									item->SetCount(item->GetCount()-1);
									pPC->SetFlag("mythical_peach.last_use_time", get_global_time());

									ChatPacket(CHAT_TYPE_TALKING, LC_TEXT("¸¶À½ÀÌ ¸¼¾ÆÁö´Â±º. °¡½¿À» Áþ´©¸£´ø ¹«¾ð°¡°¡ Á» °¡º­¿öÁø ´À³¦ÀÌ¾ß."));
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼±¾ÇÄ¡°¡ %d Áõ°¡ÇÏ¿´½À´Ï´Ù."), val);

									char buf[256 + 1];
									snprintf(buf, sizeof(buf), "%d %d", old_alignment, GetAlignment() / 10);
									LogManager::instance().CharLog(this, val, "MYTHICAL_PEACH", buf);
								}
								break;

							case 71109: // Å»¼®¼­
							case 72719:
								{
									LPITEM item2;

									if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
										return false;

									if (item2->IsExchanging() == true)
										return false;

									if (item2->GetSocketCount() == 0)
										return false;

									switch( item2->GetType() )
									{
										case ITEM_WEAPON:
											break;
										case ITEM_ARMOR:
											switch (item2->GetSubType())
											{
											case ARMOR_EAR:
											case ARMOR_WRIST:
											case ARMOR_NECK:
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»©³¾ ¿µ¼®ÀÌ ¾ø½À´Ï´Ù"));
												return false;
											}
											break;

										default:
											return false;
									}

									std::stack<long> socket;

									for (int i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
										socket.push(item2->GetSocket(i));

									int idx = ITEM_SOCKET_MAX_NUM - 1;

									while (socket.size() > 0)
									{
										if (socket.top() > 2 && socket.top() != ITEM_BROKEN_METIN_VNUM)
											break;

										idx--;
										socket.pop();
									}

									if (socket.size() == 0)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»©³¾ ¿µ¼®ÀÌ ¾ø½À´Ï´Ù"));
										return false;
									}

									LPITEM pItemReward = AutoGiveItem(socket.top());

									if (pItemReward != NULL)
									{
										item2->SetSocket(idx, 1);

										char buf[256+1];
										snprintf(buf, sizeof(buf), "%s(%u) %s(%u)", 
												item2->GetName(), item2->GetID(), pItemReward->GetName(), pItemReward->GetID());
										LogManager::instance().ItemLog(this, item, "USE_DETACHMENT_ONE", buf);

										item->SetCount(item->GetCount() - 1);
									}
								}
								break;

							case 70201:   // Å»»öÁ¦
							case 70202:   // ¿°»ö¾à(Èò»ö)
							case 70203:   // ¿°»ö¾à(±Ý»ö)
							case 70204:   // ¿°»ö¾à(»¡°£»ö)
							case 70205:   // ¿°»ö¾à(°¥»ö)
							case 70206:   // ¿°»ö¾à(°ËÀº»ö)
								{
									// NEW_HAIR_STYLE_ADD
									if (GetPart(PART_HAIR) >= 1001)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÇöÀç Çì¾î½ºÅ¸ÀÏ¿¡¼­´Â ¿°»ö°ú Å»»öÀÌ ºÒ°¡´ÉÇÕ´Ï´Ù."));
									}
									// END_NEW_HAIR_STYLE_ADD
									else
									{
										quest::CQuestManager& q = quest::CQuestManager::instance();
										quest::PC* pPC = q.GetPC(GetPlayerID());

										if (pPC)
										{
											int last_dye_level = pPC->GetFlag("dyeing_hair.last_dye_level");

											if (last_dye_level == 0 ||
													last_dye_level+3 <= GetLevel() ||
													item->GetVnum() == 70201)
											{
												SetPart(PART_HAIR, item->GetVnum() - 70201);

												if (item->GetVnum() == 70201)
													pPC->SetFlag("dyeing_hair.last_dye_level", 0);
												else
													pPC->SetFlag("dyeing_hair.last_dye_level", GetLevel());

												item->SetCount(item->GetCount() - 1);
												UpdatePacket();
											}
											else
											{
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%d ·¹º§ÀÌ µÇ¾î¾ß ´Ù½Ã ¿°»öÇÏ½Ç ¼ö ÀÖ½À´Ï´Ù."), last_dye_level+3);
											}
										}
									}
								}
								break;

							case ITEM_NEW_YEAR_GREETING_VNUM:
								{
									DWORD dwBoxVnum = ITEM_NEW_YEAR_GREETING_VNUM;
									std::vector <DWORD> dwVnums;
									std::vector <DWORD> dbCounts;
									std::vector <LPITEM> item_gets;
									int count = 0;

									if (GiveItemFromSpecialItemGroup(dwBoxVnum, dwVnums, dbCounts, item_gets, count))
									{
										for (int i = 0; i < count; i++)
										{
											if (dwVnums[i] == CSpecialItemGroup::GOLD)
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("µ· %d ³ÉÀ» È¹µæÇß½À´Ï´Ù."), dbCounts[i]);
										}

										item->SetCount(item->GetCount() - 1);
									}
								}
								break;

							case ITEM_VALENTINE_ROSE:
							case ITEM_VALENTINE_CHOCOLATE:
								{
									DWORD dwBoxVnum = item->GetVnum();
									std::vector <DWORD> dwVnums;
									std::vector <DWORD> dbCounts;
									std::vector <LPITEM> item_gets(0);
									int count = 0;

									if ((item->GetVnum() == ITEM_VALENTINE_ROSE && SEX_MALE==GET_SEX(this)) ||
										(item->GetVnum() == ITEM_VALENTINE_CHOCOLATE && SEX_FEMALE==GET_SEX(this)))
									{
										// ¼ºº°ÀÌ ¸ÂÁö¾Ê¾Æ ¾µ ¼ö ¾ø´Ù.
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ºº°ÀÌ ¸ÂÁö¾Ê¾Æ ÀÌ ¾ÆÀÌÅÛÀ» ¿­ ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}


									if (GiveItemFromSpecialItemGroup(dwBoxVnum, dwVnums, dbCounts, item_gets, count))
										item->SetCount(item->GetCount()-1);
								}
								break;

							case ITEM_WHITEDAY_CANDY:
							case ITEM_WHITEDAY_ROSE:
								{
									DWORD dwBoxVnum = item->GetVnum();
									std::vector <DWORD> dwVnums;
									std::vector <DWORD> dbCounts;
									std::vector <LPITEM> item_gets(0);
									int count = 0;


									if ((item->GetVnum() == ITEM_WHITEDAY_CANDY && SEX_MALE==GET_SEX(this)) ||
										(item->GetVnum() == ITEM_WHITEDAY_ROSE && SEX_FEMALE==GET_SEX(this)))
									{
										// ¼ºº°ÀÌ ¸ÂÁö¾Ê¾Æ ¾µ ¼ö ¾ø´Ù.
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ºº°ÀÌ ¸ÂÁö¾Ê¾Æ ÀÌ ¾ÆÀÌÅÛÀ» ¿­ ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}


									if (GiveItemFromSpecialItemGroup(dwBoxVnum, dwVnums, dbCounts, item_gets, count))
										item->SetCount(item->GetCount()-1);
								}
								break;

							case 50011: // ¿ù±¤º¸ÇÕ
								{
									DWORD dwBoxVnum = 50011;
									std::vector <DWORD> dwVnums;
									std::vector <DWORD> dbCounts;
									std::vector <LPITEM> item_gets(0);
									int count = 0;

									if (GiveItemFromSpecialItemGroup(dwBoxVnum, dwVnums, dbCounts, item_gets, count))
									{
										for (int i = 0; i < count; i++)
										{
											char buf[50 + 1];
											snprintf(buf, sizeof(buf), "%u %u", dwVnums[i], dbCounts[i]);
											LogManager::instance().ItemLog(this, item, "MOONLIGHT_GET", buf);

											//ITEM_MANAGER::instance().RemoveItem(item);
											item->SetCount(item->GetCount() - 1);

											switch (dwVnums[i])
											{
											case CSpecialItemGroup::GOLD:
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("µ· %d ³ÉÀ» È¹µæÇß½À´Ï´Ù."), dbCounts[i]);
												break;

											case CSpecialItemGroup::GEM:
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez reçu %d gayas."), dbCounts[i]);
												break;

											case CSpecialItemGroup::EXP:
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ºÎÅÍ ½ÅºñÇÑ ºûÀÌ ³ª¿É´Ï´Ù."));
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%dÀÇ °æÇèÄ¡¸¦ È¹µæÇß½À´Ï´Ù."), dbCounts[i]);
												break;

											case CSpecialItemGroup::MOB:
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ¸ó½ºÅÍ°¡ ³ªÅ¸³µ½À´Ï´Ù!"));
												break;

											case CSpecialItemGroup::SLOW:
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ³ª¿Â »¡°£ ¿¬±â¸¦ µéÀÌ¸¶½ÃÀÚ ¿òÁ÷ÀÌ´Â ¼Óµµ°¡ ´À·ÁÁ³½À´Ï´Ù!"));
												break;

											case CSpecialItemGroup::DRAIN_HP:
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ°¡ °©ÀÚ±â Æø¹ßÇÏ¿´½À´Ï´Ù! »ý¸í·ÂÀÌ °¨¼ÒÇß½À´Ï´Ù."));
												break;

											case CSpecialItemGroup::POISON:
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ³ª¿Â ³ì»ö ¿¬±â¸¦ µéÀÌ¸¶½ÃÀÚ µ¶ÀÌ ¿Â¸öÀ¸·Î ÆÛÁý´Ï´Ù!"));
												break;

											case CSpecialItemGroup::MOB_GROUP:
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ ¸ó½ºÅÍ°¡ ³ªÅ¸³µ½À´Ï´Ù!"));
												break;

											default:
												if (item_gets[i])
												{
													if (dbCounts[i] > 1)
														ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ %s °¡ %d °³ ³ª¿Ô½À´Ï´Ù."), item_gets[i]->GetName(), dbCounts[i]);
													else
														ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»óÀÚ¿¡¼­ %s °¡ ³ª¿Ô½À´Ï´Ù."), item_gets[i]->GetName());
												}
												break;
											}
										}
									}
									else
									{
										ChatPacket(CHAT_TYPE_TALKING, LC_TEXT("¾Æ¹«°Íµµ ¾òÀ» ¼ö ¾ø¾ú½À´Ï´Ù."));
										return false;
									}
								}
								break;

							case ITEM_GIVE_STAT_RESET_COUNT_VNUM:
								{
									//PointChange(POINT_GOLD, -iCost);
									PointChange(POINT_STAT_RESET_COUNT, 1);
									item->SetCount(item->GetCount()-1);
								}
								break;

							case 50107:
								{
									EffectPacket(SE_CHINA_FIREWORK);
									// ½ºÅÏ °ø°ÝÀ» ¿Ã·ÁÁØ´Ù
									AddAffect(AFFECT_CHINA_FIREWORK, POINT_STUN_PCT, 30, AFF_CHINA_FIREWORK, 5*60, 0, true);
									item->SetCount(item->GetCount()-1);
								}
								break;

							case 50108:
								{
									if (CArenaManager::instance().IsArenaMap(GetMapIndex()) == true)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·Ã Áß¿¡´Â ÀÌ¿ëÇÒ ¼ö ¾ø´Â ¹°Ç°ÀÔ´Ï´Ù."));
										return false;
									}

									EffectPacket(SE_SPIN_TOP);
									// ½ºÅÏ °ø°ÝÀ» ¿Ã·ÁÁØ´Ù
									AddAffect(AFFECT_CHINA_FIREWORK, POINT_STUN_PCT, 30, AFF_CHINA_FIREWORK, 5*60, 0, true);
									item->SetCount(item->GetCount()-1);
								}
								break;

							case ITEM_WONSO_BEAN_VNUM:
								PointChange(POINT_HP, GetMaxHP() - GetHP());
								item->SetCount(item->GetCount()-1);
								break;

							case ITEM_WONSO_SUGAR_VNUM:
								PointChange(POINT_SP, GetMaxSP() - GetSP());
								item->SetCount(item->GetCount()-1);
								break;

							case ITEM_WONSO_FRUIT_VNUM:
								PointChange(POINT_STAMINA, GetMaxStamina()-GetStamina());
								item->SetCount(item->GetCount()-1);
								break;

							case ITEM_ELK_VNUM: // µ·²Ù·¯¹Ì
								{
									int iGold = item->GetSocket(0);
									ITEM_MANAGER::instance().RemoveItem(item);
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("µ· %d ³ÉÀ» È¹µæÇß½À´Ï´Ù."), iGold);
									PointChange(POINT_GOLD, iGold);
								}
								break;

#ifdef __BATTLE_PASS__
							case ITEM_VNUM_BATTLE_PASS:
								{
									if (ActivateBattlePassPremium())
										item->SetCount(item->GetCount()-1);
									else
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You cant activate battle pass."));
								}
								break;
#endif

								//±ºÁÖÀÇ ÁõÇ¥ 
							case 70021:
								{
									int HealPrice = quest::CQuestManager::instance().GetEventFlag("MonarchHealGold");
									if (HealPrice == 0)
										HealPrice = 2000000;

									if (CMonarch::instance().HealMyEmpire(this, HealPrice))
									{
										char szNotice[256];
										snprintf(szNotice, sizeof(szNotice), LC_TEXT("±ºÁÖÀÇ Ãàº¹À¸·Î ÀÌÁö¿ª %s À¯Àú´Â HP,SP°¡ ¸ðµÎ Ã¤¿öÁý´Ï´Ù."), EMPIRE_NAME(GetEmpire()));
										SendNoticeMap(szNotice, GetMapIndex(), false);
										
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("±ºÁÖÀÇ Ãàº¹À» »ç¿ëÇÏ¿´½À´Ï´Ù."));
									}
								}
								break;

							case 27995:
								{
								}
								break;

							case 71092 : // º¯½Å ÇØÃ¼ºÎ ÀÓ½Ã
								{
									if (m_pkChrTarget != NULL)
									{
										if (m_pkChrTarget->IsPolymorphed())
										{
											m_pkChrTarget->SetPolymorph(0);
											m_pkChrTarget->RemoveAffect(AFFECT_POLYMORPH);
										}
									}
									else
									{
										if (IsPolymorphed())
										{
											SetPolymorph(0);
											RemoveAffect(AFFECT_POLYMORPH);
										}
									}
								}
								break;

							case 71051 : // ÁøÀç°¡
								{
									LPITEM item2;

									if (!IsValidItemPosition(DestCell) || !(item2 = GetInventoryItem(wDestCell)))
										return false;
									
									if (item2->IsEquipped())
									{
										ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas modifier un objet ?uip?");
										return false;
									}
									
									if (ITEM_COSTUME == item2->GetType())
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
										return false;
									}

									if (item2->IsPendant() || item2->IsPendantSoul())
										return false;

									if (item2->IsExchanging() == true)
										return false;

									if (item2->GetAttributeSetIndex() == -1)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
										return false;
									}

									if (item2->AddRareAttribute(aiRareAttributePctLow) == true)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼º°øÀûÀ¸·Î ¼Ó¼ºÀÌ Ãß°¡ µÇ¾ú½À´Ï´Ù"));

										int iAddedIdx = item2->GetRareAttrCount() + 4;
										char buf[21];
										snprintf(buf, sizeof(buf), "%u", item2->GetID());

										LogManager::instance().ItemLog(
												GetPlayerID(),
												item2->GetAttributeType(iAddedIdx),
												item2->GetAttributeValue(iAddedIdx),
												item->GetID(),
												"ADD_RARE_ATTR",
												buf,
												GetDesc()->GetHostName(),
												item->GetOriginalVnum());

										item->SetCount(item->GetCount() - 1);
									}
									else
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´õ ÀÌ»ó ÀÌ ¾ÆÀÌÅÛÀ¸·Î ¼Ó¼ºÀ» Ãß°¡ÇÒ ¼ö ¾ø½À´Ï´Ù"));
									}
								}
								break;

							case 71052 : // ÁøÀç°æ
								{

									LPITEM item2;

									if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
										return false;
									
									if (item2->IsEquipped())
									{
										ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas modifier un objet d???uip?");
										return false;
									}

									if (item2->IsExchanging() == true)
										return false;

									if (item2->GetAttributeSetIndex() == -1)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
										return false;
									}

									if (item2->ChangeRareAttribute(aiRareAttributePctLow) == true)
									{
										char buf[21];
										snprintf(buf, sizeof(buf), "%u", item2->GetID());
										LogManager::instance().ItemLog(this, item, "CHANGE_RARE_ATTR", buf);

										item->SetCount(item->GetCount() - 1);
									}
									else
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("º¯°æ ½ÃÅ³ ¼Ó¼ºÀÌ ¾ø½À´Ï´Ù"));
									}
								}
								break;

							case 91105 :
								{
									LPITEM item2;

									if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
										return false;
									
									if (item2->IsEquipped())
									{
										ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas modifier un objet ?uip?");
										return false;
									}

									if (ITEM_COSTUME == item2->GetType())
									{
										ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas mettre de bonus rare a un costume.");
										return false;
									}

									if (item2->GetType() == ITEM_ARMOR && item2->GetSubType() >= ARMOR_PENDANT_FIRE && item2->GetSubType() <= ARMOR_PENDANT_SOUL)
									{
										ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas mettre de bonus rare a un pendentif.");
										return false;
									}
									
									if (item2->IsExchanging() == true)
										return false;

									if (item2->GetAttributeSetIndex() == -1)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("??? ??? ? ?? ??????."));
										return false;
									}

									if (item2->GetRareAttrCount() == 0)
									{
										item2->AddRareAttribute(aiRareAttributePctLow);
										item2->AddRareAttribute(aiRareAttributePctLow);
										item->SetCount(item->GetCount() - 1);
									}
									else if (item2->GetRareAttrCount() == 1)
									{
										item2->ChangeRareAttribute(aiRareAttributePctLow);
										item2->AddRareAttribute(aiRareAttributePctLow);
										item->SetCount(item->GetCount() - 1);
									}
									else if (item2->GetRareAttrCount() == 2)
									{
										item2->ChangeRareAttribute(aiRareAttributePctLow);
										item->SetCount(item->GetCount() - 1);
									}
									else
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("?? ?? ??? ????"));
									}
								}
								break;

							// case 91105: // ÁøÀç°æ
							// case 91106: // ÁøÀç°æ
							// case 91107: // ÁøÀç°æ
								// {
									// LPITEM item2;

									// if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
										// return false;
									
									// if (item2->IsEquipped())
									// {
										// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous ne pouvez pas modifier un objet equipe."));
										// return false;
									// }

									// std::vector<BYTE> allowedArmors2 = {ARMOR_PENDANT_FIRE, ARMOR_PENDANT_ICE, ARMOR_PENDANT_EARTH, ARMOR_PENDANT_DARK, ARMOR_PENDANT_WIND, ARMOR_PENDANT_THUNDER, ARMOR_PENDANT_SOUL};
									// if ((ITEM_COSTUME == item2->GetType()) || (item2->GetType() == ITEM_ARMOR && std::find(allowedArmors2.begin(), allowedArmors2.end(), item2->GetSubType()) != allowedArmors2.end()))
									// {
										// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
										// return false;
									// }

									// if (item2->IsExchanging() == true)
										// return false;

									// if (item2->GetAttributeSetIndex() == -1)
									// {
										// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
										// return false;
									// }
									
									// const int* probabilityTable;
									
									// switch (item->GetVnum())
									// {
										// case 91105:
											// probabilityTable = aiRareAttributePctLow;
											// break;
										// case 91106:
											// probabilityTable = aiRareAttributePctMedium;
											// break;
										// case 91107:
											// probabilityTable = aiRareAttributePctHigh;
											// break;
										// default:
											// sys_err("change rare attribute : unknown vnum %d", item->GetVnum());
											// return false;
									// }

									// if (item2->GetRareAttrCount() == 0)
									// {
										// item2->AddRareAttribute(probabilityTable);
										// item2->AddRareAttribute(probabilityTable);
										// item->SetCount(item->GetCount() - 1);
									// }
									// else if (item2->GetRareAttrCount() == 1)
									// {
										// item2->ChangeRareAttribute(probabilityTable);
										// item2->AddRareAttribute(probabilityTable);
										// item->SetCount(item->GetCount() - 1);
									// }
									// else if (item2->GetRareAttrCount() == 2)
									// {
										// item2->ChangeRareAttribute(probabilityTable);
										// item->SetCount(item->GetCount() - 1);
									// }
									// else
									// {
										// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("º¯°æ ½ÃÅ³ ¼Ó¼ºÀÌ ¾ø½À´Ï´Ù"));
									// }
								// }
								// break;

							case 71053:
								{
									
									LPITEM item2;
									
									if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
										return false;

									if (item2->IsExchanging() == true)
										return false;
										
									if (item2->GetAttributeSetIndex() == -1)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
										return false;
									}
									
									if (ITEM_COSTUME != item2->GetType()) {
										ChatPacket(CHAT_TYPE_INFO, "Cet objet ne peut ?re utilis?uniquement sur un costume.");
										return false;
									}
									
									if (item2->ChangeCostumeAttribute()) {
										char buf[21];
										snprintf(buf, sizeof(buf), "%u", item2->GetID());
										LogManager::instance().ItemLog(this, item, "CHANGE_COSTUME_ATTR", buf);
										
										item->SetCount(item->GetCount() - 1);
									}
									else {
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("º¯°æ ½ÃÅ³ ¼Ó¼ºÀÌ ¾ø½À´Ï´Ù"));
									}
								}
								break;
							case 90000:
								{
									LPITEM item2;
									
									if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
										return false;

									if (item2->IsExchanging() == true)
										return false;
									
									if (item2->IsEquipped())
										return false;
										
									if (item2->GetType() != ITEM_ARMOR || item2->GetSubType() != ARMOR_ACCE)
										return false;
									
									if (item2->GetSocket(0) == 0)
										return false;
									
									item2->ClearAllAttribute();
									item2->SetSocket(0, 0);
									item->SetCount(item->GetCount() - 1);
								}
								break;
						}
						break;

					case USE_CLEAR:
						{
							RemoveBadAffect();
							item->SetCount(item->GetCount() - 1);
						}
						break;

					case USE_INVISIBILITY:
						{
							if (item->GetVnum() == 70026)
							{
								quest::CQuestManager& q = quest::CQuestManager::instance();
								quest::PC* pPC = q.GetPC(GetPlayerID());

								if (pPC != NULL)
								{
									int last_use_time = pPC->GetFlag("mirror_of_disapper.last_use_time");

									if (get_global_time() - last_use_time < 10*60)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÁ÷ »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}

									pPC->SetFlag("mirror_of_disapper.last_use_time", get_global_time());
								}
							}

							AddAffect(AFFECT_INVISIBILITY, POINT_NONE, 0, AFF_INVISIBILITY, 300, 0, true);
							item->SetCount(item->GetCount() - 1);
						}
						break;

					case USE_POTION_NODELAY:
						{
							if (GetMapIndex() == 192)
							{
								ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas utiliser cet objet ici. #%u", item->GetVnum());
								return false;
							}
							
							if (CArenaManager::instance().IsArenaMap(GetMapIndex()) == true)
							{
								if (quest::CQuestManager::instance().GetEventFlag("arena_potion_limit") > 0)
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·ÃÀå¿¡¼­ »ç¿ëÇÏ½Ç ¼ö ¾ø½À´Ï´Ù."));
									return false;
								}

								switch (item->GetVnum())
								{
									case 70020 :
									case 71018 :
									case 71019 :
									case 71020 :
										if (quest::CQuestManager::instance().GetEventFlag("arena_potion_limit_count") < 10000)
										{
											if (m_nPotionLimit <= 0)
											{
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»ç¿ë Á¦ÇÑ·®À» ÃÊ°úÇÏ¿´½À´Ï´Ù."));
												return false;
											}
										}
										break;

									default :
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·ÃÀå¿¡¼­ »ç¿ëÇÏ½Ç ¼ö ¾ø½À´Ï´Ù."));
										return false;
								}
							}

							bool used = false;

							if (item->GetValue(0) != 0) // HP Àý´ë°ª È¸º¹
							{
								if (GetHP() < GetMaxHP())
								{
									PointChange(POINT_HP, item->GetValue(0) * (100 + GetPoint(POINT_POTION_BONUS)) / 100);
									EffectPacket(SE_HPUP_RED);
									used = TRUE;
								}
							}

							if (item->GetValue(1) != 0)	// SP Àý´ë°ª È¸º¹
							{
								if (GetSP() < GetMaxSP())
								{
									PointChange(POINT_SP, item->GetValue(1) * (100 + GetPoint(POINT_POTION_BONUS)) / 100);
									EffectPacket(SE_SPUP_BLUE);
									used = TRUE;
								}
							}

							if (item->GetValue(3) != 0) // HP % È¸º¹
							{
								if (GetHP() < GetMaxHP())
								{
									PointChange(POINT_HP, item->GetValue(3) * GetMaxHP() / 100);
									EffectPacket(SE_HPUP_RED);
									used = TRUE;
								}
							}

							if (item->GetValue(4) != 0) // SP % È¸º¹
							{
								if (GetSP() < GetMaxSP())
								{
									PointChange(POINT_SP, item->GetValue(4) * GetMaxSP() / 100);
									EffectPacket(SE_SPUP_BLUE);
									used = TRUE;
								}
							}

							if (used)
							{
								if (item->GetVnum() == 50085 || item->GetVnum() == 50086)
								{
									if (test_server)
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¿ùº´ ¶Ç´Â Á¾ÀÚ ¸¦ »ç¿ëÇÏ¿´½À´Ï´Ù"));
									SetUseSeedOrMoonBottleTime();
								}
								if (GetDungeon())
									GetDungeon()->UsePotion(this);

								if (GetWarMap())
									GetWarMap()->UsePotion(this, item);

								m_nPotionLimit--;

								//RESTRICT_USE_SEED_OR_MOONBOTTLE
								item->SetCount(item->GetCount() - 1);
								//END_RESTRICT_USE_SEED_OR_MOONBOTTLE
							}
						}
						break;

					case USE_POTION:
						if (GetMapIndex() == 192 && GetMapIndex() == 40)
						{
							switch (item->GetVnum())
							{
								case 27001: 
								case 27002:
								case 27003:
								case 27007:
								case 27116:
								case 27117:
								case 27118:
									ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas utiliser de potion de vie dans cet endroit.");
									return false;
									break;
							}
						}
						if (CArenaManager::instance().IsArenaMap(GetMapIndex()) == true)
						{
							if (quest::CQuestManager::instance().GetEventFlag("arena_potion_limit") > 0)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·ÃÀå¿¡¼­ »ç¿ëÇÏ½Ç ¼ö ¾ø½À´Ï´Ù."));
								return false;
							}
						
							switch (item->GetVnum())
							{
								case 27001 :
								case 27002 :
								case 27003 :
								case 27004 :
								case 27005 :
								case 27006 :
									if (quest::CQuestManager::instance().GetEventFlag("arena_potion_limit_count") < 10000)
									{
										if (m_nPotionLimit <= 0)
										{
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»ç¿ë Á¦ÇÑ·®À» ÃÊ°úÇÏ¿´½À´Ï´Ù."));
											return false;
										}
									}
									break;

								default :
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·ÃÀå¿¡¼­ »ç¿ëÇÏ½Ç ¼ö ¾ø½À´Ï´Ù."));
									return false;
							}
						}
						
						if (item->GetValue(1) != 0)
						{
							if (GetPoint(POINT_SP_RECOVERY) + GetSP() >= GetMaxSP())
							{
								return false;
							}

							PointChange(POINT_SP_RECOVERY, item->GetValue(1) * MIN(200, (100 + GetPoint(POINT_POTION_BONUS))) / 100);
							StartAffectEvent();
							EffectPacket(SE_SPUP_BLUE);
						}

						if (item->GetValue(0) != 0)
						{
							if (GetPoint(POINT_HP_RECOVERY) + GetHP() >= GetMaxHP())
							{
								return false;
							}

							PointChange(POINT_HP_RECOVERY, item->GetValue(0) * MIN(200, (100 + GetPoint(POINT_POTION_BONUS))) / 100);
							StartAffectEvent();
							EffectPacket(SE_HPUP_RED);
						}

						if (GetDungeon())
							GetDungeon()->UsePotion(this);

						if (GetWarMap())
							GetWarMap()->UsePotion(this, item);

						item->SetCount(item->GetCount() - 1);
						m_nPotionLimit--;
						break;

					case USE_POTION_CONTINUE:
						{
							if (item->GetValue(0) != 0)
							{	
								if (GetMapIndex() == 192)
								{
									ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas utiliser de potion de vie dans cet endroit. #%u", item->GetVnum());
									return false;
								}
								else
								{
									AddAffect(AFFECT_HP_RECOVER_CONTINUE, POINT_HP_RECOVER_CONTINUE, item->GetValue(0), 0, item->GetValue(2), 0, true);
								}
							}
							else if (item->GetValue(1) != 0)
							{
								AddAffect(AFFECT_SP_RECOVER_CONTINUE, POINT_SP_RECOVER_CONTINUE, item->GetValue(1), 0, item->GetValue(2), 0, true);
							}
							else
								return false;
						}

						if (GetDungeon())
							GetDungeon()->UsePotion(this);

						if (GetWarMap())
							GetWarMap()->UsePotion(this, item);

						item->SetCount(item->GetCount() - 1);
						break;

					case USE_ABILITY_UP:
						{
							switch (item->GetValue(0))
							{
								case APPLY_MOV_SPEED:
									AddAffect(AFFECT_MOV_SPEED, POINT_MOV_SPEED, item->GetValue(2), AFF_MOV_SPEED_POTION, item->GetValue(1), 0, true);
									EffectPacket(SE_DXUP_PURPLE);
									break;

								case APPLY_ATT_SPEED:
									AddAffect(AFFECT_ATT_SPEED, POINT_ATT_SPEED, item->GetValue(2), AFF_ATT_SPEED_POTION, item->GetValue(1), 0, true);
									EffectPacket(SE_SPEEDUP_GREEN);
									break;

								case APPLY_STR:
									AddAffect(AFFECT_STR, POINT_ST, item->GetValue(2), 0, item->GetValue(1), 0, true);
									break;

								case APPLY_DEX:
									AddAffect(AFFECT_DEX, POINT_DX, item->GetValue(2), 0, item->GetValue(1), 0, true);
									break;

								case APPLY_CON:
									AddAffect(AFFECT_CON, POINT_HT, item->GetValue(2), 0, item->GetValue(1), 0, true);
									break;

								case APPLY_INT:
									AddAffect(AFFECT_INT, POINT_IQ, item->GetValue(2), 0, item->GetValue(1), 0, true);
									break;

								case APPLY_CAST_SPEED:
									AddAffect(AFFECT_CAST_SPEED, POINT_CASTING_SPEED, item->GetValue(2), 0, item->GetValue(1), 0, true);
									break;

								case APPLY_ATTBONUS_MONSTER:
									AddAffect(AFFECT_BONUS_MONSTER, POINT_ATTBONUS_MONSTER, item->GetValue(2), 0, item->GetValue(1), 0, true);
									break;

								case APPLY_ATTBONUS_METIN:
									AddAffect(AFFECT_BONUS_METIN, POINT_ATTBONUS_METIN, item->GetValue(2), 0, item->GetValue(1), 0, true);
									break;

								case APPLY_ATTBONUS_BOSS:
									AddAffect(AFFECT_BONUS_BOSS, POINT_ATTBONUS_BOSS, item->GetValue(2), 0, item->GetValue(1), 0, true);
									break;

								case APPLY_CRITICAL_PCT:
									AddAffect(AFFECT_CRTICIAL_PCT, POINT_CRITICAL_PCT, item->GetValue(2), 0, item->GetValue(1), 0, true);
									break;

								case APPLY_PENETRATE_PCT:
									AddAffect(AFFECT_PENETRATE_PCT, POINT_PENETRATE_PCT, item->GetValue(2), 0, item->GetValue(1), 0, true);
									break;

								case APPLY_ATT_GRADE_BONUS:
									AddAffect(AFFECT_ATT_GRADE, POINT_ATT_GRADE_BONUS, 
											item->GetValue(2), 0, item->GetValue(1), 0, true);
									break;

								case APPLY_DEF_GRADE_BONUS:
									AddAffect(AFFECT_DEF_GRADE, POINT_DEF_GRADE_BONUS,
											item->GetValue(2), 0, item->GetValue(1), 0, true);
									break;
							}
						}

						if (GetDungeon())
							GetDungeon()->UsePotion(this);

						if (GetWarMap())
							GetWarMap()->UsePotion(this, item);

						item->SetCount(item->GetCount() - 1);
						break;

					case USE_POTION_PERM:
						{
							int apply_type;
							int affect_type;
							int flag;

							if (item->GetValue(0) == APPLY_MOV_SPEED)
							{
								apply_type = POINT_MOV_SPEED;
								affect_type = AFFECT_MOV_SPEED;
								flag = AFF_MOV_SPEED_POTION;
							}
							else
							{
								apply_type = POINT_ATT_SPEED;
								affect_type = AFFECT_ATT_SPEED;
								flag = AFF_ATT_SPEED_POTION;
							}
							CAffect * pAffect = FindAffect(affect_type, apply_type);

							if (NULL == pAffect)
							{
								AddAffect(affect_type, apply_type, item->GetValue(2), flag , INFINITE_AFFECT_DURATION, 0, true);
			
								item->Lock(true);
								item->SetSocket(0, true);
							}
							else if (item->GetSocket(0))
							{
								RemoveAffect(pAffect);
			
								item->Lock(false);
								item->SetSocket(0, false);
							}
							else
							{
								ChatPacket(CHAT_TYPE_INFO, "Vous avez d??une potion de ce type d'activ?.");
							}
						break;
						}

					case USE_TALISMAN:
						{
							const int TOWN_PORTAL	= 1;
							const int MEMORY_PORTAL = 2;


							// gm_guild_build, oxevent ¸Ê¿¡¼­ ±ÍÈ¯ºÎ ±ÍÈ¯±â¾ïºÎ ¸¦ »ç¿ë¸øÇÏ°Ô ¸·À½
							if (GetMapIndex() == 200 || GetMapIndex() == 113 || GetMapIndex() == 99)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÇöÀç À§Ä¡¿¡¼­ »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
								return false;
							}
						
											
							if (CArenaManager::instance().IsArenaMap(GetMapIndex()) == true)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·Ã Áß¿¡´Â ÀÌ¿ëÇÒ ¼ö ¾ø´Â ¹°Ç°ÀÔ´Ï´Ù."));
								return false;
							}

							if (m_pkWarpEvent)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌµ¿ÇÒ ÁØºñ°¡ µÇ¾îÀÖÀ½À¸·Î ±ÍÈ¯ºÎ¸¦ »ç¿ëÇÒ¼ö ¾ø½À´Ï´Ù"));
								return false;
							}

							if (GetLastAttackedTime() + 10 > get_global_time())
							{
								ChatPacket(CHAT_TYPE_INFO, "Vous devez attendre 10 secondes pour vous téléporter après avoir été attaqué.");
								return false;
							}
							// CONSUME_LIFE_WHEN_USE_WARP_ITEM
							int consumeLife = CalculateConsume(this);

							if (consumeLife < 0)
								return false;
							// END_OF_CONSUME_LIFE_WHEN_USE_WARP_ITEM

							if (item->GetValue(0) == TOWN_PORTAL) // ±ÍÈ¯ºÎ
							{
								if (item->GetSocket(0) == 0)
								{
									if (!GetDungeon())
										if (!GiveRecallItem(item))
											return false;

									PIXEL_POSITION posWarp;

									if (SECTREE_MANAGER::instance().GetRecallPositionByEmpire(GetMapIndex(), GetEmpire(), posWarp))
									{
										// CONSUME_LIFE_WHEN_USE_WARP_ITEM
										PointChange(POINT_HP, -consumeLife, false);
										// END_OF_CONSUME_LIFE_WHEN_USE_WARP_ITEM

										WarpSet(posWarp.x, posWarp.y);
									}
									else
									{
										sys_err("CHARACTER::UseItem : cannot find spawn position (name %s, %d x %d)", GetName(), GetX(), GetY());
									}
								}
								else
								{
									if (test_server)
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¿ø·¡ À§Ä¡·Î º¹±Í"));	

									ProcessRecallItem(item);
								}
							}
							else if (item->GetValue(0) == MEMORY_PORTAL) // ±ÍÈ¯±â¾ïºÎ
							{
								if (item->GetSocket(0) == 0)
								{
									if (GetDungeon())
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´øÀü ¾È¿¡¼­´Â %s%s »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."),
												item->GetName(),
												g_iUseLocale ? "" : (under_han(item->GetName()) ? LC_TEXT("À»") : LC_TEXT("¸¦")));
										return false;
									}

									if (!GiveRecallItem(item))
										return false;
								}
								else
								{
									// CONSUME_LIFE_WHEN_USE_WARP_ITEM
									PointChange(POINT_HP, -consumeLife, false);
									// END_OF_CONSUME_LIFE_WHEN_USE_WARP_ITEM

									ProcessRecallItem(item);
								}
							}
						}
						break;

					case USE_TUNING:
					case USE_DETACHMENT:
						{
							LPITEM item2;

							if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
								return false;

							if (item2->IsExchanging())
								return false;
							
							if (item2->IsEquipped())
							{
								ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas retirer les pierres d'un objet équipé.");
								return false;
							}

							std::vector<BYTE> allowedArmors = {ARMOR_BODY, ARMOR_HEAD, ARMOR_SHIELD, ARMOR_WRIST, ARMOR_FOOTS, ARMOR_NECK, ARMOR_EAR};

							if (item->GetVnum() == 25042 || item->GetVnum() == 25043 || item->GetVnum() == 25044)
							{
								if (item2->GetType() == ITEM_WEAPON
									|| (item2->GetType() == ITEM_ARMOR && std::find(allowedArmors.begin(), allowedArmors.end(), item2->GetSubType()) != allowedArmors.end())
									|| item2->GetType() == ITEM_BELT)
								{
									bool bCanUse = true;
									for (int i = 0; i < ITEM_LIMIT_MAX_NUM; ++i)
									{
										if (item2->GetLimitType(i) == LIMIT_LEVEL && item2->GetLimitValue(i) > 75)
										{
											bCanUse = false;
											break;
										}
									}
									if (false == bCanUse)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous ne pouvez pas l'utiliser sur des équipements supérieur au niveau 75."));
										return false;
									}
								}
							}

							if (item->GetVnum() == 25045 || item->GetVnum() == 25046 || item->GetVnum() == 25047)
							{
								if (item2->GetType() == ITEM_WEAPON
									|| (item2->GetType() == ITEM_ARMOR && std::find(allowedArmors.begin(), allowedArmors.end(), item2->GetSubType()) != allowedArmors.end())
									|| item2->GetType() == ITEM_BELT)
								{
									bool bCanUse = true;
									for (int i = 0; i < ITEM_LIMIT_MAX_NUM; ++i)
									{
										if (item2->GetLimitType(i) == LIMIT_LEVEL && (item2->GetLimitValue(i) < 76 || item2->GetLimitValue(i) > 104))
										{
											bCanUse = false;
											break;
										}
									}
									if (false == bCanUse)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous pouvez l'utiliser uniquement sur des équipements compris entre le niveau 76 à 104."));
										return false;
									}
								}
							}

							if (item->GetVnum() == 25048 || item->GetVnum() == 25049 || item->GetVnum() == 25050)
							{
								if (item2->GetType() == ITEM_WEAPON
									|| (item2->GetType() == ITEM_ARMOR && std::find(allowedArmors.begin(), allowedArmors.end(), item2->GetSubType()) != allowedArmors.end())
									|| item2->GetType() == ITEM_BELT)
								{
									bool bCanUse = true;
									for (int i = 0; i < ITEM_LIMIT_MAX_NUM; ++i)
									{
										if (item2->GetLimitType(i) == LIMIT_LEVEL && (item2->GetLimitValue(i) < 105 || item2->GetLimitValue(i) > 120))
										{
											bCanUse = false;
											break;
										}
									}
									if (false == bCanUse)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous pouvez l'utiliser uniquement sur des équipements compris entre le niveau 105 à 120."));
										return false;
									}
								}
							}

							if (item->GetVnum() == 25051)
							{
								if (item2->GetType() != ITEM_METIN)
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¿µ¼®Àº ÀÌ ¾ÆÀÌÅÛÀ¸·Î °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù"));
									return false;
								}
							}

							const bool isFirstCrystalRange = (item2->GetVnum() >= 90400 && item2->GetVnum() <= 90419) ? true : false;
							const bool isSecondCrystalRange = (item2->GetVnum() >= 90420 && item2->GetVnum() <= 90425) ? true : false;
							if (
								(item->GetVnum() == 90426 && !isFirstCrystalRange) || (item->GetVnum() != 90426 && isFirstCrystalRange) ||
								(item->GetVnum() == 90427 && !isSecondCrystalRange) || (item->GetVnum() != 90427 && isSecondCrystalRange)
								)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("This item cannot be improved with this combination."));
								return false;
							}
							if (item2->IsActive() && (isFirstCrystalRange || isSecondCrystalRange))
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You cannot use on this active energy crystal."));
								return false;
							}


							if (item2->GetVnum() >= 28330 && item2->GetVnum() <= 28343) // ¿µ¼®+3
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("+3 ¿µ¼®Àº ÀÌ ¾ÆÀÌÅÛÀ¸·Î °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù"));
								return false;
							}
							
							if (item2->GetVnum() >= 28430 && item2->GetVnum() <= 28443)  // ¿µ¼®+4
							{
								if (item->GetVnum() == 25051) // Ã»·æÀÇ¼û°á
								{
									RefineItem(item, item2);
								}
								else
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¿µ¼®Àº ÀÌ ¾ÆÀÌÅÛÀ¸·Î °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù"));
								}
							}
							else
							{
								RefineItem(item, item2);
							}
						}
						break;

						//  ACCESSORY_REFINE & ADD/CHANGE_ATTRIBUTES
					case USE_PUT_INTO_BELT_SOCKET:
					case USE_PUT_INTO_RING_SOCKET:
					case USE_PUT_INTO_ACCESSORY_SOCKET:
					case USE_ADD_ACCESSORY_SOCKET:
					case USE_CLEAN_SOCKET:
					case USE_CHANGE_ATTRIBUTE:
					case USE_CHANGE_ATTRIBUTE2 :
					case USE_ADD_ATTRIBUTE:
					case USE_ADD_ATTRIBUTE2:
					case USE_DS_CHANGE_ATTR:
						{
							LPITEM item2;
							if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
								return false;

							// [NOTE] ÄÚ½ºÆ¬ ¾ÆÀÌÅÛ¿¡´Â ¾ÆÀÌÅÛ ÃÖÃÊ »ý¼º½Ã ·£´ý ¼Ó¼ºÀ» ºÎ¿©ÇÏµÇ, Àç°æÀç°¡ µîµîÀº ¸·¾Æ´Þ¶ó´Â ¿äÃ»ÀÌ ÀÖ¾úÀ½.
							// ¿ø·¡ ANTI_CHANGE_ATTRIBUTE °°Àº ¾ÆÀÌÅÛ Flag¸¦ Ãß°¡ÇÏ¿© ±âÈ¹ ·¹º§¿¡¼­ À¯¿¬ÇÏ°Ô ÄÁÆ®·Ñ ÇÒ ¼ö ÀÖµµ·Ï ÇÒ ¿¹Á¤ÀÌ¾úÀ¸³ª
							// ±×µý°Å ÇÊ¿ä¾øÀ¸´Ï ´ÚÄ¡°í »¡¸® ÇØ´Þ·¡¼­ ±×³É ¿©±â¼­ ¸·À½... -_-
							if (ITEM_COSTUME == item2->GetType())
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
								return false;
							}
#ifdef __PENDANT__
							if (item2->IsExchanging() || (item2->IsEquipped() && !item2->IsPendantSoul()))
								return false;
							if (!item->CheckEnchantToItem(item2))
							{
								ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas l'utiliser sur cet item !");
								return false;
							}
#endif
							switch (item->GetSubType())
							{
								case USE_CLEAN_SOCKET:
									{
										int i;
										for (i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
										{
											if (item2->GetSocket(i) == ITEM_BROKEN_METIN_VNUM)
												break;
										}

										if (i == ITEM_SOCKET_MAX_NUM)
										{
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Ã»¼ÒÇÒ ¼®ÀÌ ¹ÚÇôÀÖÁö ¾Ê½À´Ï´Ù."));
											return false;
										}

										int j = 0;

										for (i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
										{
											if (item2->GetSocket(i) != ITEM_BROKEN_METIN_VNUM && item2->GetSocket(i) != 0)
												item2->SetSocket(j++, item2->GetSocket(i));
										}

										for (; j < ITEM_SOCKET_MAX_NUM; ++j)
										{
											if (item2->GetSocket(j) > 0)
												item2->SetSocket(j, 1);
										}

										{
											char buf[21];
											snprintf(buf, sizeof(buf), "%u", item2->GetID());
											LogManager::instance().ItemLog(this, item, "CLEAN_SOCKET", buf);
										}

										item->SetCount(item->GetCount() - 1);

									}
									break;

								case USE_CHANGE_ATTRIBUTE :
								
									if (item2->GetAttributeSetIndex() == -1)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
										return false;
									}
									
									if (item2->GetAttributeCount() == 0)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("º¯°æÇÒ ¼Ó¼ºÀÌ ¾ø½À´Ï´Ù."));
										return false;
									}

									if (item->GetSubType() == USE_CHANGE_ATTRIBUTE2)
									{
										int aiChangeProb[ITEM_ATTRIBUTE_MAX_LEVEL] = 
										{
											0, 0, 30, 40, 3
										};

										item2->ChangeAttribute(aiChangeProb);
									}
									else if (item->GetVnum() == 76014)
									{
										int aiChangeProb[ITEM_ATTRIBUTE_MAX_LEVEL] = 
										{
											0, 10, 50, 39, 1
										};

										item2->ChangeAttribute(aiChangeProb);
									}

									else
									{
										// ¿¬Àç°æ Æ¯¼öÃ³¸®
										// Àý´ë·Î ¿¬Àç°¡ Ãß°¡ ¾ÈµÉ°Å¶ó ÇÏ¿© ÇÏµå ÄÚµùÇÔ.
										if (item->GetVnum() == 71151 || item->GetVnum() == 76023)
										{
											bool bCanUse = true;
											for (int i = 0; i < ITEM_LIMIT_MAX_NUM; ++i)
											{
												if (item2->GetLimitType(i) == LIMIT_LEVEL && item2->GetLimitValue(i) > 40)
												{
													bCanUse = false;
													break;
												}
											}
											if (false == bCanUse)
											{
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Àû¿ë ·¹º§º¸´Ù ³ô¾Æ »ç¿ëÀÌ ºÒ°¡´ÉÇÕ´Ï´Ù."));
												break;
											}
										}
										item2->ChangeAttribute();
									}

									//ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÏ¿´½À´Ï´Ù."));
									//{
									//	char buf[21];
									//	snprintf(buf, sizeof(buf), "%u", item2->GetID());
									//	LogManager::instance().ItemLog(this, item, "CHANGE_ATTRIBUTE", buf);
									//}

									item->SetCount(item->GetCount() - 1);
									break;

								case USE_DS_CHANGE_ATTR:
									if (item2->IsEquipped())
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You cannot use that on equipped items."));
										return false;
									}

									if (!item2->IsDragonSoul())
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("This item is no dragon soul item."));
										return false;
									}

									if (!DSManager::instance().RerollAttributes(item2))
										return false;

									LogManager::instance().ItemLog(this, item, "DS_CHANGE_ATTR", "");
									SetQuestItemPtr(item);
									// quest::CQuestManager::instance().OnItemUsed(GetPlayerID());
									item->SetCount(item->GetCount() - 1);
									break;

								case USE_ADD_ATTRIBUTE :
									if (item2->GetAttributeSetIndex() == -1)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
										return false;
									}
									
									if (item2->GetAttributeCount() == 4)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´õÀÌ»ó ÀÌ ¾ÆÀÌÅÛÀ» ÀÌ¿ëÇÏ¿© ¼Ó¼ºÀ» Ãß°¡ÇÒ ¼ö ¾ø½À´Ï´Ù."));
										return false;
									}
									
									if (item2->IsPendant() || item2->IsPendantSoul())
										return false;
									
									while (item2->GetAttributeCount() < 4)
									{
										item2->AddAttribute();
									}
									
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼º Ãß°¡¿¡ ¼º°øÇÏ¿´½À´Ï´Ù."));
									break;

								case USE_ADD_ATTRIBUTE2 :
									// Ãàº¹ÀÇ ±¸½½ 
									// Àç°¡ºñ¼­¸¦ ÅëÇØ ¼Ó¼ºÀ» 4°³ Ãß°¡ ½ÃÅ² ¾ÆÀÌÅÛ¿¡ ´ëÇØ¼­ ÇÏ³ªÀÇ ¼Ó¼ºÀ» ´õ ºÙ¿©ÁØ´Ù.
									if (item2->GetAttributeSetIndex() == -1)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
										return false;
									}
									// ¼Ó¼ºÀÌ ÀÌ¹Ì 4°³ Ãß°¡ µÇ¾úÀ» ¶§¸¸ ¼Ó¼ºÀ» Ãß°¡ °¡´ÉÇÏ´Ù.
									if (item2->GetAttributeCount() == 4)
									{
										char buf[21];
										snprintf(buf, sizeof(buf), "%u", item2->GetID());

										if (number(1, 100) <= aiItemAttributeAddPercent[item2->GetAttributeCount()])
										{
											item2->AddAttribute();
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼º Ãß°¡¿¡ ¼º°øÇÏ¿´½À´Ï´Ù."));

											int iAddedIdx = item2->GetAttributeCount() - 1;
											LogManager::instance().ItemLog(
													GetPlayerID(),
													item2->GetAttributeType(iAddedIdx),
													item2->GetAttributeValue(iAddedIdx),
													item->GetID(),
													"ADD_ATTRIBUTE2_SUCCESS",
													buf,
													GetDesc()->GetHostName(),
													item->GetOriginalVnum());
										}
										else
										{
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼º Ãß°¡¿¡ ½ÇÆÐÇÏ¿´½À´Ï´Ù."));
											LogManager::instance().ItemLog(this, item, "ADD_ATTRIBUTE2_FAIL", buf);
										}

										item->SetCount(item->GetCount() - 1);
									}
									else if (item2->GetAttributeCount() == 5)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´õ ÀÌ»ó ÀÌ ¾ÆÀÌÅÛÀ» ÀÌ¿ëÇÏ¿© ¼Ó¼ºÀ» Ãß°¡ÇÒ ¼ö ¾ø½À´Ï´Ù."));
									}
									else if (item2->GetAttributeCount() < 4)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸ÕÀú Àç°¡ºñ¼­¸¦ ÀÌ¿ëÇÏ¿© ¼Ó¼ºÀ» Ãß°¡½ÃÄÑ ÁÖ¼¼¿ä."));
									}
									else
									{
										// wtf ?!
										sys_err("ADD_ATTRIBUTE2 : Item has wrong AttributeCount(%d)", item2->GetAttributeCount());
									}
									
									break;

								case USE_ADD_ACCESSORY_SOCKET:
									{
										char buf[21];
										snprintf(buf, sizeof(buf), "%u", item2->GetID());

										if (item2->IsAccessoryForSocket())
										{
											if (item2->GetAccessorySocketMaxGrade() < ITEM_ACCESSORY_SOCKET_MAX_NUM)
											{
												if (number(1, 100) <= 60)
												{
													item2->SetAccessorySocketMaxGrade(item2->GetAccessorySocketMaxGrade() + 1);
													ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÄÏÀÌ ¼º°øÀûÀ¸·Î Ãß°¡µÇ¾ú½À´Ï´Ù."));
													LogManager::instance().ItemLog(this, item, "ADD_SOCKET_SUCCESS", buf);
												}
												else
												{
													ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÄÏ Ãß°¡¿¡ ½ÇÆÐÇÏ¿´½À´Ï´Ù."));
													LogManager::instance().ItemLog(this, item, "ADD_SOCKET_FAIL", buf);
												}

												item->SetCount(item->GetCount() - 1);
											}
											else
											{
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ ¾×¼¼¼­¸®¿¡´Â ´õÀÌ»ó ¼ÒÄÏÀ» Ãß°¡ÇÒ °ø°£ÀÌ ¾ø½À´Ï´Ù."));
											}
										}
										else
										{
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ ¾ÆÀÌÅÛÀ¸·Î ¼ÒÄÏÀ» Ãß°¡ÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
										}
									}
									break;

			case USE_PUT_INTO_BELT_SOCKET:
			case USE_PUT_INTO_ACCESSORY_SOCKET:
#ifdef ENABLE_PERMA_ACCESSORY_SYSTEM
				if ( item2->IsAccessoryForSocket() && (item->CanPutInto(item2) || item->CanPutIntoNew(item2)))
#else
				if (item2->IsAccessoryForSocket() && item->CanPutInto(item2))
#endif
				{
					char buf[21];
					snprintf(buf, sizeof(buf), "%u", item2->GetID());

					if (item2->GetAccessorySocketGrade() < item2->GetAccessorySocketMaxGrade())
					{
						if (item2->GetSocket(2) == 99999 && ((item->GetVnum() >= 50621 && item->GetVnum() <= 50641) || item->GetVnum() == 18900))
						{
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("NO_PERMA_INTO_PERMA"));
							return false;
						}
						if (item2->GetSocket(2) != 99999 && item2->GetAccessorySocketGrade() != 0 && ((item->GetVnum() >= 50650 && item->GetVnum() <= 50668) || item->GetVnum() == 18901))
						{
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("PERMA_INTO_NO_PERMA"));
							return false;
						}
						
						if (number(1, 100) <= aiAccessorySocketPutPct[item2->GetAccessorySocketGrade()])
						{
#ifdef ENABLE_PERMA_ACCESSORY_SYSTEM
							if (item2->GetAccessorySocketGrade() == 0)
							{
								if ((item->GetVnum() >= 50650 && item->GetVnum() <= 50668) || item->GetVnum() == 18901)
									item2->SetSocket(2,99999);
							}
							if (item2->GetSocket(2) == 99999 && (item->GetVnum() >= 50650 && item->GetVnum() <= 50668))
							{
								item2->SetAccessorySocketGrade(item2->GetAccessorySocketGrade() + 1, true);
								item->SetCount(item->GetCount() - 1);
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀåÂø¿¡ ¼º°øÇÏ¿´½À´Ï´Ù."));
								return true;
							}
							else if (item2->GetSocket(2) == 99999 && item->GetVnum() == 18901)
							{
								item2->SetAccessorySocketGrade(item2->GetAccessorySocketGrade() + 1, true);
								item->SetCount(item->GetCount() - 1);
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀåÂø¿¡ ¼º°øÇÏ¿´½À´Ï´Ù."));
								return true;
							}
							else if (item2->GetSocket(2) != 99999 && item->GetVnum() >= 50623 && item->GetVnum() <= 50641)
							{
								item2->SetAccessorySocketGrade(item2->GetAccessorySocketGrade() + 1, false);
								item->SetCount(item->GetCount() - 1);
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀåÂø¿¡ ¼º°øÇÏ¿´½À´Ï´Ù."));
								return true;
							}
							else if (item2->GetSocket(2) != 99999 && item->GetVnum() == 18901)
							{
								// bo devam edecek
							}
							else if (item2->GetSocket(2) != 99999 && !(item->GetVnum() >= 50650 && item->GetVnum() <= 50668))
							{
								item2->SetAccessorySocketGrade(item2->GetAccessorySocketGrade() + 1, false);
								item->SetCount(item->GetCount() - 1);
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀåÂø¿¡ ¼º°øÇÏ¿´½À´Ï´Ù."));
								return true;
							}
#else
							item2->SetAccessorySocketGrade(item2->GetAccessorySocketGrade() + 1);
#endif
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀåÂø¿¡ ¼º°øÇÏ¿´½À´Ï´Ù."));
							LogManager::instance().ItemLog(this, item, "PUT_SOCKET_SUCCESS", buf);
						}
						else
						{
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀåÂø¿¡ ½ÇÆÐÇÏ¿´½À´Ï´Ù."));
							LogManager::instance().ItemLog(this, item, "PUT_SOCKET_FAIL", buf);
						}

						item->SetCount(item->GetCount() - 1);
					}
					else
					{
						if (item2->GetAccessorySocketMaxGrade() == 0)
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸ÕÀú ´ÙÀÌ¾Æ¸óµå·Î ¾Ç¼¼¼­¸®¿¡ ¼ÒÄÏÀ» Ãß°¡ÇØ¾ßÇÕ´Ï´Ù."));
						else if (item2->GetAccessorySocketMaxGrade() < ITEM_ACCESSORY_SOCKET_MAX_NUM)
						{
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ ¾×¼¼¼­¸®¿¡´Â ´õÀÌ»ó ÀåÂøÇÒ ¼ÒÄÏÀÌ ¾ø½À´Ï´Ù."));
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ÙÀÌ¾Æ¸óµå·Î ¼ÒÄÏÀ» Ãß°¡ÇØ¾ßÇÕ´Ï´Ù."));
						}
						else
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous ne pouvez plus ajouter de raffinement."));
					}
				
					break;
				}
			}
			if (item2->IsEquipped())
			{
				BuffOnAttr_AddBuffsFromItem(item2);
			}
		}
		break;
						//  END_OF_ACCESSORY_REFINE & END_OF_ADD_ATTRIBUTES & END_OF_CHANGE_ATTRIBUTES

					case USE_SPECIAL_BONUS:
								{
									LPITEM item2;
									if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
										return false;
										
									if (item2->IsEquipped())
									{
										ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas changer les bonus d'un objet équipé.");
										return false;
									}
									
									if (item2->IsExchanging())
									{
										ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas changer les bonus d'un objet en échange.");
										return false;
									}
									
									
									if (item2->GetType() != ITEM_ARMOR && item2->GetType() != ITEM_WEAPON) {
										ChatPacket(CHAT_TYPE_INFO, "Cet objet ne peut être utilisé uniquement sur un équipement.");
										return false;
									}
									
									if (item2->GetAttributeCount() < 5)
									{
										ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez utiliser cet objet enchanté que si votre objet à plus d'un bonus.");
										return false;
									}
									
									int bonusNumber = item->GetValue(0);
									
									if (bonusNumber == 0 || bonusNumber == 1) {
										if (item2->GetType() == ITEM_WEAPON && (item2->GetAttributeType(0) == APPLY_NORMAL_HIT_DAMAGE_BONUS || item2->GetAttributeType(1) == APPLY_SKILL_DAMAGE_BONUS)) {
										ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas utiliser cet objet enchanté sur une arme qui possède ces bonus.");
										return false;
										}
									}
									item2->SetForceAttribute(bonusNumber,0,0);
									item2->AddAttribute();
									item->SetCount(item->GetCount()-1);
								}
								break;

#ifdef ENABLE_TALISMAN_ATTR
					case USE_ADD_ATTRIBUTE_TALISMAN:
					{
						LPITEM item2;
						
						if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
							return false;
						if (item2->GetAttributeSetIndex() == -1)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
								return false;
							}
#ifdef __PENDANT__
						if (item2->IsExchanging() || (item2->IsEquipped() && !item2->IsPendantSoul()))
							return false;
						if (!item->CheckEnchantToItem(item2))
						{
							ChatPacket(CHAT_TYPE_INFO, "You can't use on this item!");
							return false;
						}
#else			
						if (item2->IsExchanging() || item2->IsEquipped())
							return false;
#endif

						if (item2->GetAttributeCount() < 4)
						{
							char buf[21];
							snprintf(buf, sizeof(buf), "%u", item2->GetID());

							if (number(1, 100) <= 50)
							{
								item2->AddAttribute();
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼º Ãß°¡¿¡ ¼º°øÇÏ¿´½À´Ï´Ù."));
								// item2->GetAttributeCount() - 1;
							}
							else
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼º Ãß°¡¿¡ ½ÇÆÐÇÏ¿´½À´Ï´Ù."));
								LogManager::instance().ItemLog(this, item, "ADD_ATTRIBUTE_TALISMAN_FAIL", buf);
							}

							item->SetCount(item->GetCount() - 1);
						}
						else
						{
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Il vous faut un Orbe de renforcement (Talisman) pour ajouter le dernier bonus."));
						}
					}
					break;


					case USE_CHANGE_ATTRIBUTE_TALISMAN:
					{
						LPITEM item2;
						
						if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
							return false;
						if (item2->GetAttributeSetIndex() == -1)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
								return false;
							}
						if (item2->IsEquipped())
						{
							ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas changer les bonus d'un objet équipé.");
							return false;
						}
						
						if (item2->IsExchanging())
						{
							ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas changer les bonus d'un objet en échange.");
							return false;
						}
						if (item2->GetAttributeSetIndex() == -1)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼ºÀ» º¯°æÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
								return false;
							}
							if (item2->GetAttributeCount() == 0)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("º¯°æÇÒ ¼Ó¼ºÀÌ ¾ø½À´Ï´Ù."));
								return false;
							}
							item2->ChangeAttribute();
							item->SetCount(item->GetCount() - 1);
					}
					break;


					case USE_ADD_ATTRIBUTE_5THBONUS_TALISMAN :
						LPITEM item2;
						if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
							return false;
						
									if (item2->GetAttributeCount() == 4)
									{
										char buf[21];
										snprintf(buf, sizeof(buf), "%u", item2->GetID());
										if (number(1, 100) <= 55)
										{
											item2->AddAttribute();
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼º Ãß°¡¿¡ ¼º°øÇÏ¿´½À´Ï´Ù."));
											int iAddedIdx = item2->GetAttributeCount() - 1;
											LogManager::instance().ItemLog(
													GetPlayerID(),
													item2->GetAttributeType(iAddedIdx),
													item2->GetAttributeValue(iAddedIdx),
													item->GetID(),
													"ADD_ATTRIBUTE2_SUCCESS",
													buf,
													GetDesc()->GetHostName(),
													item->GetOriginalVnum());
										}
										else
										{
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼º Ãß°¡¿¡ ½ÇÆÐÇÏ¿´½À´Ï´Ù."));
											LogManager::instance().ItemLog(this, item, "ADD_ATTRIBUTE2_TALISMAN_FAIL", buf);
										}
									item->SetCount(item->GetCount() - 1);
									}
									else if (item2->GetAttributeCount() == 5)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´õ ÀÌ»ó ÀÌ ¾ÆÀÌÅÛÀ» ÀÌ¿ëÇÏ¿© ¼Ó¼ºÀ» Ãß°¡ÇÒ ¼ö ¾ø½À´Ï´Ù."));
									}
									else if (item2->GetAttributeCount() < 4)
									{
										ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸ÕÀú Àç°¡ºñ¼­¸¦ ÀÌ¿ëÇÏ¿© ¼Ó¼ºÀ» Ãß°¡½ÃÄÑ ÁÖ¼¼¿ä."));
									}
									else
									{
										// wtf ?!
										sys_err("USE_ADD_ATTRIBUTE_5THBONUS_TALISMAN : Item has wrong AttributeCount(%d)", item2->GetAttributeCount());
									}
									break;
#endif

					case USE_BOOST_ATTR_ADD:
					{
						LPITEM item2;
						
						if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
							return false;
						
						if (item2->IsEquipped())
						{
							ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas changer les bonus d'un objet équipé.");
							return false;
						}
						
						if (item2->IsExchanging())
						{
							ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas changer les bonus d'un objet en échange.");
							return false;
						}
						if (item2->GetType() != ITEM_BOOSTER) 
						{
							ChatPacket(CHAT_TYPE_INFO, "Cet objet ne peut être utilisé uniquement sur un booster.");
							return false;
						}
						if (item2->GetAttributeCount() == 3 && item->GetValue(3) == 0)
						{
							ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas ajouter plus de bonus sur cet objet !");
							return false;
						}
						
						if (item2->GetSubType() != item->GetValue(0)) 
						{
							ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas ajouter ce bonus sur cet objet !");
							return false;
						}
						const TItemTable* proto = item->GetProto();
						BYTE attrType = proto->aApplies[0].bType;
						int attrValue = proto->aApplies[0].lValue;
						int requiredLevel = item->GetValue(3);
						
						int attrPosition = item2->GetAttributePosition(attrType);
						
						if (attrPosition < 0)
							attrPosition = item2->GetAttributeCount();
						
						int currentLevel = item2->GetSocket(attrPosition);

						// if (item2->GetAttributeCount() == 3 && currentLevel == 0)
						// {
							// ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas ajouter plus de bonus sur cet objet !");
							// return false;
						// }

						if (currentLevel != requiredLevel)
						{
							ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas ajouter ce bonus de palier 2 avant d'ajouter le premier palier !");
							return false;
						}


						// if (item2->GetAttributeCount() == 3 && requiredLevel != currentLevel)
						// {
							// ChatPacket(CHAT_TYPE_INFO, "123");
						// }
						// else if (item2->GetAttributeCount() == 3)
						// {
							// ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas ajouter plus de bonus sur cet objet !");
							// return false;
						// }
						
						item2->SetSocket(attrPosition, currentLevel + 1);
						item2->SetForceAttribute(attrPosition, attrType, attrValue);
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼Ó¼º Ãß°¡¿¡ ¼º°øÇÏ¿´½À´Ï´Ù."));
						item->SetCount(item->GetCount() - 1);
					}
					break;

					case USE_CLEAR_BOOSTER:
					{
						LPITEM item2;
						
						if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
							return false;
						
						if (item2->IsEquipped())
						{
							ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas changer les bonus d'un objet équipé.");
							return false;
						}
						
						if (item2->IsExchanging())
						{
							ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas changer les bonus d'un objet en échange.");
							return false;
						}
						if (item2->GetType() == ITEM_BOOSTER)
						{
							if (item2->GetAttributeCount() > 0)
							{
								item2->ClearAttribute();
								int j = 0;
								for (; j < ITEM_SOCKET_MAX_NUM; ++j)
								{
									item2->SetSocket(j,0);
								}
								ChatPacket(CHAT_TYPE_INFO, "Vous avez retirer tous les bonus de votre booster !");
								item->SetCount(item->GetCount() - 1);
							}
							else
							{
								ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas retirer les bonus de votre booster !");
								return false;
							}
						}
						else 
						{
							ChatPacket(CHAT_TYPE_INFO, "Cet objet ne peut ^tre utilisé uniquement sur un booster.");
							return false;
						}

					}
					break;


					case USE_BAIT:
						{

							if (m_pkFishingEvent)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("³¬½Ã Áß¿¡ ¹Ì³¢¸¦ °¥¾Æ³¢¿ï ¼ö ¾ø½À´Ï´Ù."));
								return false;
							}

							LPITEM weapon = GetWear(WEAR_WEAPON);

							if (!weapon || weapon->GetType() != ITEM_ROD)
								return false;

							if (weapon->GetSocket(2))
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ¹Ì ²ÈÇôÀÖ´ø ¹Ì³¢¸¦ »©°í %s¸¦ ³¢¿ó´Ï´Ù."), item->GetName());
							}
							else
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("³¬½Ã´ë¿¡ %s¸¦ ¹Ì³¢·Î ³¢¿ó´Ï´Ù."), item->GetName());
							}

							weapon->SetSocket(2, item->GetValue(0));
							item->SetCount(item->GetCount() - 1);
						}
						break;

					case USE_MOVE:
					case USE_TREASURE_BOX:
					case USE_MONEYBAG:
						break;

					case USE_AFFECT :
						{

#if defined(__BL_OFFICIAL_LOOT_FILTER__) && defined(__PREMIUM_LOOT_FILTER__)
							if (item->GetValue(0) == AFFECT_LOOTING_SYSTEM)
							{
								CAffect* pkAff = FindAffect(AFFECT_LOOTING_SYSTEM);
								long lDur = item->GetValue(3);

								if (pkAff)
								{
									if (lDur > 0)
									{
										if (pkAff->lDuration > LONG_MAX - lDur)
										{
											ChatPacket(CHAT_TYPE_NOTICE, "The duration of the affect cannot be increased any more.");
											return false;
										}
									}
									else
									{
										sys_err("AFFECT_LOOTING_SYSTEM, lDur not a positive value.");
										return false;
									}

									lDur += pkAff->lDuration;

									RemoveAffect(pkAff);
									ChatPacket(CHAT_TYPE_NOTICE, "Loot filter duration extended.");
								}
								else
								{
									ChatPacket(CHAT_TYPE_NOTICE, "Loot filter activated.");
								}

								AddAffect(AFFECT_LOOTING_SYSTEM, POINT_NONE, 0, AFF_NONE, lDur, 0, false);
								item->SetCount(item->GetCount() - 1);
								return true;
							}
#endif

							if (FindAffect(item->GetValue(0), aApplyInfo[item->GetValue(1)].bPointType))
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ¹Ì È¿°ú°¡ °É·Á ÀÖ½À´Ï´Ù."));
							}
							else
							{
								AddAffect(item->GetValue(0), aApplyInfo[item->GetValue(1)].bPointType, item->GetValue(2), 0, item->GetValue(3), 0, false);
								item->SetCount(item->GetCount() - 1);
							}
						}
						break;

					case USE_CREATE_STONE:
						AutoGiveItem(number(28000, 28013));
						item->SetCount(item->GetCount() - 1);
						break;

					// ¹°¾à Á¦Á¶ ½ºÅ³¿ë ·¹½ÃÇÇ Ã³¸®	
					case USE_RECIPE :
						{
							LPITEM pSource1 = FindSpecifyItem(item->GetValue(1));
							DWORD dwSourceCount1 = item->GetValue(2);

							LPITEM pSource2 = FindSpecifyItem(item->GetValue(3));
							DWORD dwSourceCount2 = item->GetValue(4);

							if (dwSourceCount1 != 0)
							{
								if (pSource1 == NULL)
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¹°¾à Á¶ÇÕÀ» À§ÇÑ Àç·á°¡ ºÎÁ·ÇÕ´Ï´Ù."));
									return false;
								}
							}

							if (dwSourceCount2 != 0)
							{
								if (pSource2 == NULL)
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¹°¾à Á¶ÇÕÀ» À§ÇÑ Àç·á°¡ ºÎÁ·ÇÕ´Ï´Ù."));
									return false;
								}
							}

							if (pSource1 != NULL)
							{
								if (pSource1->GetCount() < dwSourceCount1)
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Àç·á(%s)°¡ ºÎÁ·ÇÕ´Ï´Ù."), pSource1->GetName());
									return false;
								}

								pSource1->SetCount(pSource1->GetCount() - dwSourceCount1);
							}

							if (pSource2 != NULL)
							{
								if (pSource2->GetCount() < dwSourceCount2)
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Àç·á(%s)°¡ ºÎÁ·ÇÕ´Ï´Ù."), pSource2->GetName());
									return false;
								}

								pSource2->SetCount(pSource2->GetCount() - dwSourceCount2);
							}

							LPITEM pBottle = FindSpecifyItem(50901);

							if (!pBottle || pBottle->GetCount() < 1)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ºó º´ÀÌ ¸ðÀÚ¸¨´Ï´Ù."));
								return false;
							}

							pBottle->SetCount(pBottle->GetCount() - 1);

							if (number(1, 100) > item->GetValue(5))
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¹°¾à Á¦Á¶¿¡ ½ÇÆÐÇß½À´Ï´Ù."));
								return false;
							}

							AutoGiveItem(item->GetValue(0));
						}
						break;
				}
			}
			break;

		case ITEM_METIN:
			{
				LPITEM item2;

				if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
					return false;

				if (item2->IsExchanging())
					return false;

				if (item2->GetType() == ITEM_PICK) return false;
				if (item2->GetType() == ITEM_ROD) return false;

				int i;

				for (i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
				{
					DWORD dwVnum;   

					if ((dwVnum = item2->GetSocket(i)) <= 2)
						continue;

					TItemTable * p = ITEM_MANAGER::instance().GetTable(dwVnum);

					if (!p)
						continue;

					if (item->GetValue(5) == p->alValues[5])
					{
						if (!((item->GetVnum() == 28933 && dwVnum == 28934) || (item->GetVnum() == 28934 && dwVnum == 28933) || (item->GetVnum() == 28935 && dwVnum == 28936) || (item->GetVnum() == 28936 && dwVnum == 28935)))
						{
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°°Àº Á¾·ùÀÇ ¸ÞÆ¾¼®Àº ¿©·¯°³ ºÎÂøÇÒ ¼ö ¾ø½À´Ï´Ù."));
							return false;
						}
					}
				}

				if (item->GetVnum() == 28445 || item->GetVnum() == 28446)
				{
					if (item2->GetLevelLimit() >= 5)
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous ne pouvez équiper ces pierres là que sur le stuff du départ."));
						return false;
					}
				}

				if (item2->GetType() == ITEM_ARMOR)
				{
					if (!IS_SET(item->GetWearFlag(), WEARABLE_BODY) || !IS_SET(item2->GetWearFlag(), WEARABLE_BODY))
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ ¸ÞÆ¾¼®Àº Àåºñ¿¡ ºÎÂøÇÒ ¼ö ¾ø½À´Ï´Ù."));
						return false;
					}
				}
				else if (item2->GetType() == ITEM_WEAPON)
				{
					if (!IS_SET(item->GetWearFlag(), WEARABLE_WEAPON))
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ ¸ÞÆ¾¼®Àº ¹«±â¿¡ ºÎÂøÇÒ ¼ö ¾ø½À´Ï´Ù."));
						return false;
					}
				}
				else
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ºÎÂøÇÒ ¼ö ÀÖ´Â ½½·ÔÀÌ ¾ø½À´Ï´Ù."));
					return false;
				}

				for (i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
					if (item2->GetSocket(i) >= 1 && item2->GetSocket(i) <= 2 && item2->GetSocket(i) >= item->GetValue(2))
					{
						// ¼® È®·ü
						if (number(1, 100) <= 35)
						{
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸ÞÆ¾¼® ºÎÂø¿¡ ¼º°øÇÏ¿´½À´Ï´Ù."));
							item2->SetSocket(i, item->GetVnum());
						}
						else
						{
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸ÞÆ¾¼® ºÎÂø¿¡ ½ÇÆÐÇÏ¿´½À´Ï´Ù."));
						}

						LogManager::instance().ItemLog(this, item2, "SOCKET", item->GetName());
						item->SetCount(item->GetCount() - 1);
						break;
					}

				if (i == ITEM_SOCKET_MAX_NUM)
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ºÎÂøÇÒ ¼ö ÀÖ´Â ½½·ÔÀÌ ¾ø½À´Ï´Ù."));
			}
			break;

		case ITEM_AUTOUSE:
		case ITEM_MATERIAL:
		case ITEM_SPECIAL:
		case ITEM_TOOL:
		case ITEM_LOTTERY:
			break;

		case ITEM_TOTEM:
			{
				if (!item->IsEquipped())
					EquipItem(item);
			}
			break;
				
		case ITEM_EXTRACT:
			{
				LPITEM pDestItem = GetItem(DestCell);
				if (NULL == pDestItem)
				{
					return false;
				}
				switch (item->GetSubType())
				{
				case EXTRACT_DRAGON_SOUL:
					if (pDestItem->IsDragonSoul())
					{
						return DSManager::instance().PullOut(this, NPOS, pDestItem, item);
					}
					return false;
				case EXTRACT_DRAGON_HEART:
					if (pDestItem->IsDragonSoul())
					{
						return DSManager::instance().ExtractDragonHeart(this, pDestItem, item);
					}
					return false;
				default:
					return false;
				}
			}
			break;
		case ITEM_PET:
		{
			switch (item->GetSubType())
			{
				case PET_SKILL:
				{
					PetUpgradeSkillByItem(item);
				}
					break;

				case PET_FEEDSTUFF:
				{
					LPITEM item2;

					if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
						return false;

					if (item2->IsEquipped())
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous ne pouvez pas augmenter la duree d'un objet equipe."));
						return false;
					}

					if (item2->IsExchanging())
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous ne pouvez pas augmenter la duree d'un objet pendant un echange."));
						return false;
					}

					if (ITEM_PET != item2->GetType() || PET_UPBRINGING != item2->GetSubType())
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Cet objet ne peut etre utilise uniquement sur un famillier."));
						return false;
					}

					if (item2->IsActive())
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Veuillez renvoyer votre famillier."));
						return false;
					}

					int actualTime = item2->GetSocket(0);
					char szQuery1[1024];
					snprintf(szQuery1, sizeof(szQuery1), "SELECT tduration FROM new_petsystem WHERE id = %d ", item2->GetID());
					std::unique_ptr<SQLMsg> temps (DBManager::instance().DirectQuery(szQuery1));
					if (temps->Get()->uiNumRows == 0)
						return false;

					MYSQL_ROW row = mysql_fetch_row(temps->Get()->pSQLResult);
					int maxTime = atoi(row[0]);
					int additionalTime = maxTime/2;
					int newTime = actualTime+additionalTime;
					if (actualTime <= get_global_time())
					{
						newTime = get_global_time() + additionalTime;
					}
					newTime = MIN(get_global_time() + maxTime, newTime);
					item2->SetSocket(0,newTime);
					std::unique_ptr<SQLMsg> (DBManager::instance().DirectQuery("UPDATE new_petsystem SET duration = %d WHERE id = %u ",
					                                  newTime,item2->GetID()));


					item->SetCount(item->GetCount()-1);
				}
					break;
				case PET_BAG:
				{
					if (item->GetSocket(2))
					{
						DWORD dwPetId = item->GetSocket(2);
						DWORD dwSpentTime = get_global_time() - item->GetSocket(3);
						char query[4096];
						snprintf(query, sizeof(query),
						         "SELECT id, item_vnum, duration, tduration FROM new_petsystem WHERE id = %d", dwPetId);
						std::unique_ptr<SQLMsg> pkMsg(DBManager::instance().DirectQuery(query));
						SQLResult * pRes = pkMsg->Get();

						if (pRes->uiNumRows == 0)
						{
							sys_err("PET_BAG: pet item id not found (%d)", dwPetId);
							return false;
						}

						MYSQL_ROW row = mysql_fetch_row(pRes->pSQLResult);
						DWORD dwItemId = atoi(row[0]);
						DWORD dwItemVnum = atoi(row[1]);
						DWORD dwDuration = atoi(row[2]) + dwSpentTime;
						DWORD dwMaxDuration = atoi(row[3]);

						int iEmptyCell = item->GetCell();
						ITEM_MANAGER::instance().RemoveItem(item, "PET BAG USE");
						LPITEM newPetItem = ITEM_MANAGER::instance().CreateItem(dwItemVnum, 1, dwItemId);
						std::unique_ptr<SQLMsg> (DBManager::instance().DirectQuery("UPDATE new_petsystem SET duration = %d WHERE id = %u ",
						                                  dwDuration, dwPetId));

						newPetItem->SetSocket(0, dwDuration);
						newPetItem->SetSocket(1, dwMaxDuration);
						newPetItem->SetSocket(2, dwItemId);

						newPetItem->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
					}
					else
					{
						LPITEM item2;

						if (!IsValidItemPosition(DestCell) || !(item2 = GetItem(DestCell)))
							return false;

						if (item2->IsExchanging())
						{
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous ne pouvez pas augmenter la duree d'un objet pendant un echange."));
							return false;
						}

						if (ITEM_PET != item2->GetType() || PET_UPBRINGING != item2->GetSubType())
						{
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Cet objet ne peut etre utilise uniquement sur un famillier."));
							return false;
						}

						if (item2->IsActive())
						{
							ToggleItem(item2);
						}

						if (item2->GetSocket(0) < get_global_time())
							return false;

						item->SetSocket(2, item2->GetID());
						item->SetSocket(3, get_global_time());
						item->SetSocket(4, item2->GetSocket(0));
						ITEM_MANAGER::instance().RemoveItem(item2, "PET BAG");
					}
				}
					break;
			}
		}
			break;
		case ITEM_NONE:
			sys_err("Item type NONE %s", item->GetName());
			break;

		default:
			sys_log(0, "UseItemEx: Unknown type %s %d", item->GetName(), item->GetType());
			return false;
	}

	return true;
}

int g_nPortalLimitTime = 3;



bool CHARACTER::UseItem(TItemPos Cell, TItemPos DestCell)
{
	WORD wCell = Cell.cell;
	BYTE window_type = Cell.window_type;
	LPITEM item;

	if (!CanHandleItem())
		return false;

	if (!IsValidItemPosition(Cell) || !(item = GetItem(Cell)))
			return false;

#ifdef __PENDANT__
	if (item->IsPendantSoul())
		return false;
#endif

	sys_log(0, "%s: USE_ITEM %s (inven %d, cell: %d)", GetName(), item->GetName(), window_type, wCell);

	if (item->IsExchanging())
		return false;
	
#ifdef __ATTR_SWITCH_SYSTEM__
	if (Cell.IsSwitchbotPosition())
	{
		CSwitchbot* pkSwitchbot = CSwitchbotManager::Instance().FindSwitchbot(GetPlayerID());
		if (pkSwitchbot && pkSwitchbot->IsActive(Cell.cell))
			return false;

		int iEmptyCell = GetEmptyInventory(item->GetSize());

		if (iEmptyCell == -1)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Cannot remove item from switchbot. Inventory is full."));
			return false;
		}

		MoveItem(Cell, TItemPos(INVENTORY, iEmptyCell), item->GetCount());
		return true;
	}
#endif

	if (Cell.IsBuffiPosition())
	{
		int iEmptyCell = GetEmptyCostumeInventory(item->GetSize());
		
		if (iEmptyCell  == -1)
		{
			iEmptyCell = GetEmptyInventory(item->GetSize());

			if (iEmptyCell == -1)
			{
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇ°¿¡ ºó °ø°£ÀÌ ¾ø½À´Ï´Ù."));
				return false;
			}
		}

		MoveItem(Cell, TItemPos(INVENTORY, iEmptyCell), item->GetCount());
		return true;
	}

	if (!item->CanUsedBy(this))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("±ºÁ÷ÀÌ ¸ÂÁö¾Ê¾Æ ÀÌ ¾ÆÀÌÅÛÀ» »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return false;
	}

	if (IsStun())
		return false;

	if (false == FN_check_item_sex(this, item))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ºº°ÀÌ ¸ÂÁö¾Ê¾Æ ÀÌ ¾ÆÀÌÅÛÀ» »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return false;
	}
	
	//PREVENT_TRADE_WINDOW
	if (IS_SUMMON_ITEM(item->GetVnum()))
	{
		if (false == IS_SUMMONABLE_ZONE(GetMapIndex()))
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»ç¿ëÇÒ¼ö ¾ø½À´Ï´Ù."));
			return false;
		}

		// °æÈ¥¹ÝÁö »ç¿ëÁö »ó´ë¹æÀÌ SUMMONABLE_ZONE¿¡ ÀÖ´Â°¡´Â WarpToPC()¿¡¼­ Ã¼Å©
		
		//»ï°Å¸® °ü·Á ¸Ê¿¡¼­´Â ±ÍÈ¯ºÎ¸¦ ¸·¾Æ¹ö¸°´Ù.
		if (CThreeWayWar::instance().IsThreeWayWarMapIndex(GetMapIndex()))
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("»ï°Å¸® ÀüÅõ Âü°¡Áß¿¡´Â ±ÍÈ¯ºÎ,±ÍÈ¯±â¾ïºÎ¸¦ »ç¿ëÇÒ¼ö ¾ø½À´Ï´Ù."));
			return false;
		}
		int iPulse = thecore_pulse();

		//Ã¢°í ¿¬ÈÄ Ã¼Å©
		if (iPulse - GetSafeboxLoadTime() < PASSES_PER_SEC(g_nPortalLimitTime))
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Ã¢°í¸¦ ¿¬ÈÄ %dÃÊ ÀÌ³»¿¡´Â ±ÍÈ¯ºÎ,±ÍÈ¯±â¾ïºÎ¸¦ »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."), g_nPortalLimitTime);

			if (test_server)
				ChatPacket(CHAT_TYPE_INFO, "[TestOnly]Pulse %d LoadTime %d PASS %d", iPulse, GetSafeboxLoadTime(), PASSES_PER_SEC(g_nPortalLimitTime));
			return false; 
		}

		//°Å·¡°ü·Ã Ã¢ Ã¼Å©
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
		if (GetExchange() || GetMyShop() || GetShopOwner() || IsOpenSafebox() || IsCubeOpen() || IsChangeLookOpen() || IsAcceOpen())
#else
		if (GetExchange() || GetMyShop() || GetShopOwner() || IsOpenSafebox() || IsCubeOpen())
#endif
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°Å·¡Ã¢,Ã¢°í µîÀ» ¿¬ »óÅÂ¿¡¼­´Â ±ÍÈ¯ºÎ,±ÍÈ¯±â¾ïºÎ ¸¦ »ç¿ëÇÒ¼ö ¾ø½À´Ï´Ù."));
			return false;
		}

		//PREVENT_REFINE_HACK
		//°³·®ÈÄ ½Ã°£Ã¼Å© 
		{
			if (iPulse - GetRefineTime() < PASSES_PER_SEC(g_nPortalLimitTime))
			{
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ °³·®ÈÄ %dÃÊ ÀÌ³»¿¡´Â ±ÍÈ¯ºÎ,±ÍÈ¯±â¾ïºÎ¸¦ »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."), g_nPortalLimitTime);
				return false;
			}
		}
		//END_PREVENT_REFINE_HACK
		

		//PREVENT_ITEM_COPY
		{
			if (iPulse - GetMyShopTime() < PASSES_PER_SEC(g_nPortalLimitTime))
			{
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°³ÀÎ»óÁ¡ »ç¿ëÈÄ %dÃÊ ÀÌ³»¿¡´Â ±ÍÈ¯ºÎ,±ÍÈ¯±â¾ïºÎ¸¦ »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."), g_nPortalLimitTime);
				return false;
			}
			
		}
		//END_PREVENT_ITEM_COPY
		

		//±ÍÈ¯ºÎ °Å¸®Ã¼Å©
		if (item->GetVnum() != 70302)
		{
			PIXEL_POSITION posWarp;

			int x = 0;
			int y = 0;

			double nDist = 0;
			const double nDistant = 5000.0;
			//±ÍÈ¯±â¾ïºÎ 
			if (item->GetVnum() == 22010)
			{
				x = item->GetSocket(0) - GetX();
				y = item->GetSocket(1) - GetY();
			}
			//±ÍÈ¯ºÎ
			else if (item->GetVnum() == 22000) 
			{
				SECTREE_MANAGER::instance().GetRecallPositionByEmpire(GetMapIndex(), GetEmpire(), posWarp);

				if (item->GetSocket(0) == 0)
				{
					x = posWarp.x - GetX();
					y = posWarp.y - GetY();
				}
				else
				{
					x = item->GetSocket(0) - GetX();
					y = item->GetSocket(1) - GetY();
				}
			}

			nDist = sqrt(pow((float)x,2) + pow((float)y,2));

			if (nDistant > nDist)
			{
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌµ¿ µÇ¾îÁú À§Ä¡¿Í ³Ê¹« °¡±î¿ö ±ÍÈ¯ºÎ¸¦ »ç¿ëÇÒ¼ö ¾ø½À´Ï´Ù."));				
				if (test_server)
					ChatPacket(CHAT_TYPE_INFO, "PossibleDistant %f nNowDist %f", nDistant,nDist); 
				return false;
			}
		}

		//PREVENT_PORTAL_AFTER_EXCHANGE
		//±³È¯ ÈÄ ½Ã°£Ã¼Å©
		if (iPulse - GetExchangeTime()  < PASSES_PER_SEC(g_nPortalLimitTime))
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°Å·¡ ÈÄ %dÃÊ ÀÌ³»¿¡´Â ±ÍÈ¯ºÎ,±ÍÈ¯±â¾ïºÎµîÀ» »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."), g_nPortalLimitTime);
			return false;
		}
		//END_PREVENT_PORTAL_AFTER_EXCHANGE

	}

	//º¸µû¸® ºñ´Ü »ç¿ë½Ã °Å·¡Ã¢ Á¦ÇÑ Ã¼Å© 
	if (item->GetVnum() == 50200 || item->GetVnum() == 71049)
	{
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
		if (GetExchange() || GetMyShop() || GetShopOwner() || IsOpenSafebox() || IsCubeOpen() || IsChangeLookOpen() || IsAcceOpen())
#else
		if (GetExchange() || GetMyShop() || GetShopOwner() || IsOpenSafebox() || IsCubeOpen())
#endif
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°Å·¡Ã¢,Ã¢°í µîÀ» ¿¬ »óÅÂ¿¡¼­´Â º¸µû¸®,ºñ´Üº¸µû¸®¸¦ »ç¿ëÇÒ¼ö ¾ø½À´Ï´Ù."));
			return false;
		}

	}
	//END_PREVENT_TRADE_WINDOW

#ifdef __BATTLE_PASS__
	DWORD vnumUsed = item->GetVnum();
#endif

	if (IS_SET(item->GetFlag(), ITEM_FLAG_LOG)) // »ç¿ë ·Î±×¸¦ ³²±â´Â ¾ÆÀÌÅÛ Ã³¸®
	{
		DWORD vid = item->GetVID();
		DWORD oldCount = item->GetCount();
		DWORD vnum = item->GetVnum();

		char hint[ITEM_NAME_MAX_LEN + 32 + 1];
		int len = snprintf(hint, sizeof(hint) - 32, "%s", item->GetName());

		if (len < 0 || len >= (int) sizeof(hint) - 32)
			len = (sizeof(hint) - 32) - 1;

		bool ret = UseItemEx(item, DestCell);

#ifdef __BATTLE_PASS__
		if (ret)
			GiveProgressMissionBattlePass(4, vnumUsed);
#endif

		if (NULL == ITEM_MANAGER::instance().FindByVID(vid)) // UseItemEx¿¡¼­ ¾ÆÀÌÅÛÀÌ »èÁ¦ µÇ¾ú´Ù. »èÁ¦ ·Î±×¸¦ ³²±è
		{
			LogManager::instance().ItemLog(this, vid, vnum, "REMOVE", hint);
		}
		else if (oldCount != item->GetCount())
		{
			// snprintf(hint + len, sizeof(hint) - len, " %u", oldCount - 1);
			// LogManager::instance().ItemLog(this, vid, vnum, "USE_ITEM", hint);
		}
		return (ret);
	}
	
	LPITEM item2 = GetItem(DestCell);
	
	if (item2 && item->GetFlag() & ITEM_FLAG_MERGEABLE)
	{
		return MergeItem(item, item2);
	}
	else if (item->GetFlag() & ITEM_FLAG_TOGGLE)
	{
		return ToggleItem(item);
	}
	else
		return UseItemEx(item, DestCell);
}

bool CHARACTER::DropItem(TItemPos Cell, WORD bCount)
{
	LPITEM item = NULL; 

	if (!CanHandleItem())
	{
		if (NULL != DragonSoul_RefineWindow_GetOpener())
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°­È­Ã¢À» ¿¬ »óÅÂ¿¡¼­´Â ¾ÆÀÌÅÛÀ» ¿Å±æ ¼ö ¾ø½À´Ï´Ù."));
		return false;
	}

	if (IsDead())
		return false;

	if (!IsValidItemPosition(Cell) || !(item = GetItem(Cell)))
		return false;

	if (item->IsExchanging())
		return false;

	if (true == item->isLocked())
		return false;

	if (quest::CQuestManager::instance().GetPCForce(GetPlayerID())->IsRunning() == true)
		return false;

	if (IS_SET(item->GetAntiFlag(), ITEM_ANTIFLAG_DROP | ITEM_ANTIFLAG_GIVE))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¹ö¸± ¼ö ¾ø´Â ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
		return false;
	}

	if (bCount == 0 || bCount > item->GetCount())
		bCount = item->GetCount();

	SyncQuickslot(QUICKSLOT_TYPE_ITEM, Cell.cell, 255);	// Quickslot ¿¡¼­ Áö¿ò

	LPITEM pkItemToDrop;

	if (bCount == item->GetCount())
	{
		item->RemoveFromCharacter();
		pkItemToDrop = item;
	}
	else
	{
		if (bCount == 0)
		{
			if (test_server)
				sys_log(0, "[DROP_ITEM] drop item count == 0");
			return false;
		}
	
		// check non-split items for china
		//if (LC_IsNewCIBN())
		//	if (item->GetVnum() == 71095 || item->GetVnum() == 71050 || item->GetVnum() == 70038)
		//		return false;

		item->SetCount(item->GetCount() - bCount);
		ITEM_MANAGER::instance().FlushDelayedSave(item);

		pkItemToDrop = ITEM_MANAGER::instance().CreateItem(item->GetVnum(), bCount);

		// copy item socket -- by mhh
		FN_copy_item_socket(pkItemToDrop, item);

		char szBuf[51 + 1];
		snprintf(szBuf, sizeof(szBuf), "%u %u", pkItemToDrop->GetID(), pkItemToDrop->GetCount());
		LogManager::instance().ItemLog(this, item, "ITEM_SPLIT", szBuf);
	}

	PIXEL_POSITION pxPos = GetXYZ();

	if (pkItemToDrop->AddToGround(GetMapIndex(), pxPos))
	{
		// ÇÑ±¹¿¡´Â ¾ÆÀÌÅÛÀ» ¹ö¸®°í º¹±¸ÇØ´Þ¶ó´Â Áø»óÀ¯ÀúµéÀÌ ¸¹¾Æ¼­
		// ¾ÆÀÌÅÛÀ» ¹Ù´Ú¿¡ ¹ö¸± ½Ã ¼Ó¼º·Î±×¸¦ ³²±ä´Ù.
		if (LC_IsYMIR())
			item->AttrLog();

		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¶³¾îÁø ¾ÆÀÌÅÛÀº 3ºÐ ÈÄ »ç¶óÁý´Ï´Ù."));
		pkItemToDrop->StartDestroyEvent(30);

		ITEM_MANAGER::instance().FlushDelayedSave(pkItemToDrop);
		
		char szHint[32 + 1];
		snprintf(szHint, sizeof(szHint), "%s %u %u", pkItemToDrop->GetName(), pkItemToDrop->GetCount(), pkItemToDrop->GetOriginalVnum());
		LogManager::instance().ItemLog(this, pkItemToDrop, "DROP", szHint);
		//Motion(MOTION_PICKUP);
	}

	return true;
}

void CHARACTER::DestroyToFragment(LPITEM item)
{
	if (item->GetLevelLimit() >= 40)
	{
		int energyFragments = number(0, 5);

		if (energyFragments > 0)
		{
			LPITEM existingFragment = FindSpecifyItem(51001);

			if (existingFragment && existingFragment->GetCount() < gMaxItemCount)
			{
				int countToAdd = MIN(gMaxItemCount - existingFragment->GetCount(), energyFragments);
				existingFragment->SetCount(existingFragment->GetCount() + countToAdd);
				energyFragments -= countToAdd;
				
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez reçu %d fragment(s)."), countToAdd);
				
			}

			if (energyFragments > 0)
			{
				LPITEM newFragmentItem = ITEM_MANAGER::instance().CreateItem(51001, energyFragments);
				if (newFragmentItem)
				{
					AutoGiveItem(newFragmentItem);
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez reçu %d fragment(s)."), energyFragments);
				}
			}
		}
	}
}


#ifdef ENABLE_DESTROY_DROP_SYSTEM
bool CHARACTER::DestroyItem(TItemPos Cell)
{	
    LPITEM item = NULL;

    if (!CanHandleItem())
    {
        sys_log(0, "DestroyItem: Cannot handle item. DragonSoul Refine Window active or similar issue.");
        if (NULL != DragonSoul_RefineWindow_GetOpener())
            ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°­È­Ã¢À» ¿¬ »óÅÂ¿¡¼­´Â ¾ÆÀÌÅÛÀ» ¿Å±æ ¼ö ¾ø½À´Ï´Ù."));
        return false;
    }

    if (IsDead())
    {
        return false;
    }

    if (!IsValidItemPosition(Cell) || !(item = GetItem(Cell)))
    {
        return false;
    }

	if (item->GetColor() != COLOR_NONE)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("pastille1"));
		return false;
	}

    if (item->IsExchanging())
    {
        return false;
    }

    if (true == item->isLocked())
    {
        return false;
    }

    if (quest::CQuestManager::instance().GetPCForce(GetPlayerID())->IsRunning() == true)
    {
        return false;
    }

    if (item->GetCount() <= 0)
    {
        return false;
    }

#ifdef __BATTLE_PASS__
	GiveProgressMissionBattlePass(10, item->GetVnum(), item->GetCount());
#endif

	SyncQuickslot(QUICKSLOT_TYPE_ITEM, Cell.cell, 255);
	
	int clothCount = 0;
	int vnum = item->GetVnum();

	int lastDigit = vnum % 10;

	if (vnum >= 85001 && vnum <= 85018)
	{
		switch (lastDigit)
		{
			case 1:
			case 5:
				clothCount = 20;
				break;
			case 2:
			case 6:
				clothCount = 40;
				break;
			case 3:
			case 7:
				clothCount = 80;
				break;
			case 4:
			case 8:
				clothCount = 120;
				break;
			default:
				clothCount = 0;
				break;
		}
	}

	if (clothCount > 0)
	{
		LPITEM existingItem = FindSpecifyItem(85000);
		if (existingItem)
		{
			existingItem->SetCount(existingItem->GetCount() + clothCount);
		}
		else
		{
			AutoGiveItem(85000, clothCount);
		}

		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("destroy item tissufin give %d"), clothCount);
	}

    ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You destroyed %s."), item->GetName());
	DestroyToFragment(item);


	// TItemPos DestCell;
	// DestCell.window_type = RECOVERY_INVENTORY;
	// DestCell.cell = 0;
	// LPITEM last = GetItem(TItemPos(RECOVERY_INVENTORY, RECOVERY_INVENTORY_MAX_NUM -1));
	
	// if (last)
		// M2_DESTROY_ITEM(last);
	
	// for (int i = RECOVERY_INVENTORY_MAX_NUM - 1; i > 0; i--)
	// {
		// LPITEM prev = GetItem(TItemPos(RECOVERY_INVENTORY, i-1));
		// if (prev)
		// {
			// prev->RemoveFromCharacter();
			// SetItem(TItemPos(RECOVERY_INVENTORY, i), prev);
		// }
	// }
	
	// item->RemoveFromCharacter();
	// SetItem(DestCell, item);
	ITEM_MANAGER::instance().RemoveItem(item);
	return true;
}
#endif

bool CHARACTER::DropGold(int gold)
{
	if (gold <= 0 || gold > GetGold())
		return false;

	if (!CanHandleItem())
		return false;

	if (0 != g_GoldDropTimeLimitValue)
	{
		if (get_dword_time() < m_dwLastGoldDropTime+g_GoldDropTimeLimitValue)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÁ÷ °ñµå¸¦ ¹ö¸± ¼ö ¾ø½À´Ï´Ù."));
			return false;
		}
	}

	m_dwLastGoldDropTime = get_dword_time();

	LPITEM item = ITEM_MANAGER::instance().CreateItem(1, gold);

	if (item)
	{
		PIXEL_POSITION pos = GetXYZ();

		if (item->AddToGround(GetMapIndex(), pos))
		{
			//Motion(MOTION_PICKUP);
			PointChange(POINT_GOLD, -gold, true);

			// ºê¶óÁú¿¡ µ·ÀÌ ¾ø¾îÁø´Ù´Â ¹ö±×°¡ ÀÖ´Âµ¥,
			// °¡´ÉÇÑ ½Ã³ª¸®¿À Áß¿¡ ÇÏ³ª´Â,
			// ¸ÞÅ©·Î³ª, ÇÙÀ» ½á¼­ 1000¿ø ÀÌÇÏÀÇ µ·À» °è¼Ó ¹ö·Á °ñµå¸¦ 0À¸·Î ¸¸µé°í, 
			// µ·ÀÌ ¾ø¾îÁ³´Ù°í º¹±¸ ½ÅÃ»ÇÏ´Â °ÍÀÏ ¼öµµ ÀÖ´Ù.
			// µû¶ó¼­ ±×·± °æ¿ì¸¦ Àâ±â À§ÇØ ³·Àº ¼öÄ¡ÀÇ °ñµå¿¡ ´ëÇØ¼­µµ ·Î±×¸¦ ³²±è.
			if (LC_IsBrazil() == true)
			{
				if (gold >= 213)
					LogManager::instance().CharLog(this, gold, "DROP_GOLD", "");
			}
			else
			{
				if (gold > 1000) // Ãµ¿ø ÀÌ»ó¸¸ ±â·ÏÇÑ´Ù.
					LogManager::instance().CharLog(this, gold, "DROP_GOLD", "");
			}

			if (false == LC_IsBrazil())
			{
				item->StartDestroyEvent(150);
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¶³¾îÁø ¾ÆÀÌÅÛÀº %dºÐ ÈÄ »ç¶óÁý´Ï´Ù."), 150/60);
			}
			else
			{
				item->StartDestroyEvent(60);
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¶³¾îÁø ¾ÆÀÌÅÛÀº %dºÐ ÈÄ »ç¶óÁý´Ï´Ù."), 1);
			}
		}

		Save();
		return true;
	}

	return false;
}

bool CHARACTER::MoveItem(TItemPos Cell, TItemPos DestCell, WORD count)
{
	LPITEM item = NULL;

	if (!IsValidItemPosition(Cell))
		return false;

	if (!(item = GetItem(Cell)))
		return false;

#ifdef __PENDANT__
	if (item->IsPendantSoul())
		return false;
#endif

	if (item->IsExchanging())
		return false;

	if (item->GetCount() < count)
		return false;

	if (INVENTORY == Cell.window_type && Cell.cell >= INVENTORY_MAX_NUM && IS_SET(item->GetFlag(), ITEM_FLAG_IRREMOVABLE))
		return false;

	if (true == item->isLocked())
		return false;

	if (!IsValidItemPosition(DestCell))
	{
		return false;
	}
	
	if (!CanHandleItem())
	{
		if (NULL != DragonSoul_RefineWindow_GetOpener())
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°­È­Ã¢À» ¿¬ »óÅÂ¿¡¼­´Â ¾ÆÀÌÅÛÀ» ¿Å±æ ¼ö ¾ø½À´Ï´Ù."));
		return false;
	}
	
	// ±âÈ¹ÀÚÀÇ ¿äÃ»À¸·Î º§Æ® ÀÎº¥Åä¸®¿¡´Â Æ¯Á¤ Å¸ÀÔÀÇ ¾ÆÀÌÅÛ¸¸ ³ÖÀ» ¼ö ÀÖ´Ù.
	if (DestCell.IsBeltInventoryPosition() && false == CBeltInventoryHelper::CanMoveIntoBeltInventory(item))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Impossible de bouger un item."));
		return false;
	}

#if defined(__SPECIAL_INVENTORY_SYSTEM__)
	if (DestCell.IsSkillBookInventoryPosition() && (item->IsEquipped() || Cell.IsBeltInventoryPosition()))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can't move this item into this inventory."));
		return false;
	}

	if (DestCell.IsUpgradeItemsInventoryPosition() && (item->IsEquipped() || Cell.IsBeltInventoryPosition()))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can't move this item into this inventory."));
		return false;
	}

	if (DestCell.IsStoneInventoryPosition() && (item->IsEquipped() || Cell.IsBeltInventoryPosition()))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can't move this item into this inventory."));
		return false;
	}

	if (DestCell.IsGiftBoxInventoryPosition() && (item->IsEquipped() || Cell.IsBeltInventoryPosition()))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can't move this item into this inventory."));
		return false;
	}

	if (DestCell.IsEnchantInventoryPosition() && (item->IsEquipped() || Cell.IsBeltInventoryPosition()))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can't move this item into this inventory."));
		return false;
	}

	if (DestCell.IsCostumeInventoryPosition() && Cell.IsBeltInventoryPosition())
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can't move this item into this inventory."));
		return false;
	}

	if ((Cell.IsSkillBookInventoryPosition() && !DestCell.IsSkillBookInventoryPosition() && !DestCell.IsDefaultInventoryPosition()))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can't move this item into this inventory."));
		return false;
	}

	if (Cell.IsUpgradeItemsInventoryPosition() && !DestCell.IsUpgradeItemsInventoryPosition() && !DestCell.IsDefaultInventoryPosition())
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can't move this item into this inventory."));
		return false;
	}

	if (Cell.IsStoneInventoryPosition() && !DestCell.IsStoneInventoryPosition() && !DestCell.IsDefaultInventoryPosition())
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can't move this item into this inventory."));
		return false;
	}

	if (Cell.IsGiftBoxInventoryPosition() && !DestCell.IsGiftBoxInventoryPosition() && !DestCell.IsDefaultInventoryPosition())
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can't move this item into this inventory."));
		return false;
	}

	if (Cell.IsEnchantInventoryPosition() && !DestCell.IsEnchantInventoryPosition() && !DestCell.IsDefaultInventoryPosition())
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can't move this item into this inventory."));
		return false;
	}

	if (Cell.IsCostumeInventoryPosition() && !DestCell.IsCostumeInventoryPosition() && !DestCell.IsDefaultInventoryPosition() && !DestCell.IsEquipPosition() && !DestCell.IsBuffiPosition())
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can't move this item into this inventory."));
		return false;
	}

	if (Cell.IsDefaultInventoryPosition() && DestCell.IsSkillBookInventoryPosition())
	{
		if (!item->IsSkillBook())
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can only move skill books into this inventory."));
			return false;
		}
	}

	if (Cell.IsDefaultInventoryPosition() && DestCell.IsUpgradeItemsInventoryPosition())
	{
		if (!item->IsUpgradeItem())
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can only move upgrade items into this inventory."));
			return false;
		}
	}

	if (Cell.IsDefaultInventoryPosition() && DestCell.IsStoneInventoryPosition())
	{
		if (!item->IsStone())
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can only move stones into this inventory."));
			return false;
		}
	}

	if (Cell.IsDefaultInventoryPosition() && DestCell.IsGiftBoxInventoryPosition())
	{
		if (!item->IsGiftBox())
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can only move chests into this inventory."));
			return false;
		}
	}

	if (Cell.IsDefaultInventoryPosition() && DestCell.IsEnchantInventoryPosition())
	{
		if (!item->IsEnchant())
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can only move enchant bonus into this inventory."));
			return false;
		}
	}

	if ((Cell.IsDefaultInventoryPosition() || (item->IsEquipped())) && (DestCell.IsCostumeInventoryPosition()))
	{
		if (!item->IsCostume())
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can only move costumes into this inventory."));
			return false;
		}
	}
#endif

#ifdef __ATTR_SWITCH_SYSTEM__
	if (Cell.IsSwitchbotPosition() && CSwitchbotManager::Instance().IsActive(GetPlayerID(), Cell.cell))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You cannot move active items here."));
		return false;
	}

	if (DestCell.IsSwitchbotPosition() && !SwitchbotHelper::IsValidItem(item))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You cannot move this item here."));
		return false;
	}

	if ((DestCell.IsSwitchbotPosition() && item->IsEquipped()) || (Cell.IsSwitchbotPosition() && DestCell.IsEquipPosition()))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You cannot move equiped items here."));
		return false;
	}
#endif

	if (item->IsEquipped() && item->GetType() == ITEM_WEAPON && item->GetSubType() != WEAPON_ARROW && GetWear(WEAR_COSTUME_WEAPON))
	{
		ChatPacket(CHAT_TYPE_INFO, "Si vous souhaitez changer d'arme, vous devez d'abord retirer le costume d'arme.");
		return false;
	}
	else if (item->IsEquipped() && item->GetType() == ITEM_ARMOR && item->GetSubType() == ARMOR_ACCE && GetWear(WEAR_COSTUME_ACCE))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Si vous souhaitez changer d'etole, vous devez d'abord retirer le costume d'etole."));
		return false;
	}
	else if (item->IsEquipped() && item->GetType() == ITEM_COSTUME && item->GetSubType() == COSTUME_MOUNT)
	{
		if (GetHorse() || IsHorseRiding())
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Veuillez renvoyer votre monture avant d'equiper un costume de monture"));
			return false;
		}
	}
	else if (item->IsEquipped() && item->GetType() == ITEM_COSTUME && item->GetSubType() == COSTUME_PET)
	{
		if (GetPetSystem()->CountSummoned() > 0)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Veuillez renvoyer votre pet avant d'equiper un costume de pet"));
			return false;
		}
	}

	if (DestCell.IsBuffiPosition())
	{
		if (!BUFFI_MANAGER::instance().CanEquipItem(DestCell, item))
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Votre buffi ne peut pas porter cet objet"));
			return false;
		}
	}

	if (Cell.IsEquipPosition() && !CanUnequipNow(item))
		return false;

	if (DestCell.IsEquipPosition())
	{
		if (GetItem(DestCell))	// ÀåºñÀÏ °æ¿ì ÇÑ °÷¸¸ °Ë»çÇØµµ µÈ´Ù.
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ¹Ì Àåºñ¸¦ Âø¿ëÇÏ°í ÀÖ½À´Ï´Ù."));
			
			return false;
		}

		EquipItem(item, DestCell.cell - INVENTORY_MAX_NUM);
	}
	else
	{
		if (item->IsDragonSoul())
		{
			if (item->IsEquipped())
			{
				return DSManager::instance().PullOut(this, DestCell, item);
			}
			else
			{
				if (DestCell.window_type != DRAGON_SOUL_INVENTORY)
				{
					return false;
				}

				if (!DSManager::instance().IsValidCellForThisItem(item, DestCell))
					return false;
			}
		}
		// ¿ëÈ¥¼®ÀÌ ¾Æ´Ñ ¾ÆÀÌÅÛÀº ¿ëÈ¥¼® ÀÎº¥¿¡ µé¾î°¥ ¼ö ¾ø´Ù.
		else if (DRAGON_SOUL_INVENTORY == DestCell.window_type)
			return false;

		LPITEM item2;
		if ((item2 = GetItem(DestCell)) && item != item2 && item2->IsStackable() &&
				!IS_SET(item2->GetAntiFlag(), ITEM_ANTIFLAG_STACK) &&
				item2->GetVnum() == item->GetVnum()) // ÇÕÄ¥ ¼ö ÀÖ´Â ¾ÆÀÌÅÛÀÇ °æ¿ì
		{
			for (int i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
			{
				if ((item->GetVnum() == 27989 || item->GetVnum() == 76006) &&
					(item2->GetVnum() == 27989 || item2->GetVnum() == 76006) &&
					i == 0)
					continue;

				if (item2->GetSocket(i) != item->GetSocket(i))
					return false;
			}


			if (count == 0)
				count = item->GetCount();

			sys_log(0, "%s: ITEM_STACK %s (window: %d, cell : %d) -> (window:%d, cell %d) count %d", GetName(), item->GetName(), Cell.window_type, Cell.cell, 
				DestCell.window_type, DestCell.cell, count);
			count = MIN(ITEM_MAX_COUNT - item2->GetCount(), count);

			if ((item->GetVnum() == 27989 || item->GetVnum() == 76006) &&
				(item2->GetVnum() == 27989 || item2->GetVnum() == 76006))
			{
				long srcCount = item->GetCount();

				long srcUsed = MAX(0L, item->GetSocket(0));
				long dstUsed = MAX(0L, item2->GetSocket(0));

				long moveUsed = (srcCount > 0) ? (srcUsed * count) / srcCount : 0;

				item->SetSocket(0, srcUsed - moveUsed);
				item2->SetSocket(0, dstUsed + moveUsed);
			}

			item->SetCount(item->GetCount() - count);
			item2->SetCount(item2->GetCount() + count);
			return true;


		}
		
		if (!IsEmptyItemGrid(DestCell, item->GetSize(), Cell.cell))
			return false;

		if (count == 0 || count >= item->GetCount() || !item->IsStackable() || IS_SET(item->GetAntiFlag(), ITEM_ANTIFLAG_STACK))
		{
			sys_log(0, "%s: ITEM_MOVE %s (window: %d, cell : %d) -> (window:%d, cell %d) count %d", GetName(), item->GetName(), Cell.window_type, Cell.cell, 
				DestCell.window_type, DestCell.cell, count);
				
			
			if (Cell.IsEquipPosition())
			{
				if (item->GetType() == ITEM_WEAPON)
				{
					if (IsAffectFlag(AFF_GWIGUM))
						RemoveAffect(SKILL_GWIGEOM);

					if (IsAffectFlag(AFF_GEOMGYEONG))
						RemoveAffect(SKILL_GEOMKYUNG);
				}
				
				if (item->IsRideItem())
				{
					StopRiding();
					HorseSummon(false, false);
				}
			}
			
			item->RemoveFromCharacter();
			SetItem(DestCell, item);
			
			if (INVENTORY == Cell.window_type && INVENTORY == DestCell.window_type)
				SyncQuickslot(QUICKSLOT_TYPE_ITEM, Cell.cell, DestCell.cell);
		}
		else if (count < item->GetCount())
		{
			//check non-split items 
			//if (LC_IsNewCIBN())
			//{
			//	if (item->GetVnum() == 71095 || item->GetVnum() == 71050 || item->GetVnum() == 70038)
			//	{
			//		return false;
			//	}
			//}
			if ((item->GetVnum() == 27989 || item->GetVnum() == 76006) && count > 0)
			{
				ChatPacket(CHAT_TYPE_INFO, "Cet objet ne peut pas être déplacé partiellement.");
				return false;
			}

			sys_log(0, "%s: ITEM_SPLIT %s (window: %d, cell : %d) -> (window:%d, cell %d) count %d", GetName(), item->GetName(), Cell.window_type, Cell.cell, 
				DestCell.window_type, DestCell.cell, count);

			item->SetCount(item->GetCount() - count);
			LPITEM item2 = ITEM_MANAGER::instance().CreateItem(item->GetVnum(), count);

			// copy socket -- by mhh
			FN_copy_item_socket(item2, item);

			item2->Highlight(false);
			item2->AddToCharacter(this, DestCell);


			char szBuf[51+1];
			snprintf(szBuf, sizeof(szBuf), "%u %u %u %u ", item2->GetID(), item2->GetCount(), item->GetCount(), item->GetCount() + item2->GetCount());
			LogManager::instance().ItemLog(this, item, "ITEM_SPLIT", szBuf);
		}
	}

	return true;
}

namespace NPartyPickupDistribute
{
	struct FFindOwnership
	{
		LPITEM item;
		LPCHARACTER owner;

		FFindOwnership(LPITEM item) 
			: item(item), owner(NULL)
		{
		}

		void operator () (LPCHARACTER ch)
		{
			if (item->IsOwnership(ch))
				owner = ch;
		}
	};

	struct FCountNearMember
	{
		int		total;
		int		x, y;

		FCountNearMember(LPCHARACTER center )
			: total(0), x(center->GetX()), y(center->GetY())
		{
		}

		void operator () (LPCHARACTER ch)
		{
			if (DISTANCE_APPROX(ch->GetX() - x, ch->GetY() - y) <= PARTY_DEFAULT_RANGE)
				total += 1;
		}
	};

	struct FMoneyDistributor
	{
		int		total;
		LPCHARACTER	c;
		int		x, y;
		int		iMoney;

		FMoneyDistributor(LPCHARACTER center, int iMoney) 
			: total(0), c(center), x(center->GetX()), y(center->GetY()), iMoney(iMoney) 
		{
		}

		void operator ()(LPCHARACTER ch)
		{
			if (ch!=c)
				if (DISTANCE_APPROX(ch->GetX() - x, ch->GetY() - y) <= PARTY_DEFAULT_RANGE)
				{
					ch->PointChange(POINT_GOLD, iMoney, true);

					if (iMoney > 1000) // Ãµ¿ø ÀÌ»ó¸¸ ±â·ÏÇÑ´Ù.
						LogManager::instance().CharLog(ch, iMoney, "GET_GOLD", "");
				}
		}
	};
#if defined(__GEM_SYSTEM__)
	struct FGemDistributor
	{
		int total;
		LPCHARACTER c;
		int x, y;
		int iGem;

		FGemDistributor(LPCHARACTER center, int iGem)
			: total(0), c(center), x(center->GetX()), y(center->GetY()), iGem(iGem)
		{
		}

		void operator ()(LPCHARACTER ch)
		{
			if (ch != c)
				if (DISTANCE_APPROX(ch->GetX() - x, ch->GetY() - y) <= PARTY_DEFAULT_RANGE)
				{
					ch->PointChange(POINT_GEM, iGem, true);

					if (iGem > 1000)
						LogManager::instance().CharLog(ch, iGem, "GET_GEM", "");
				}
		}
	};
#endif
}

void CHARACTER::GiveGold(long long iAmount)
{
	if (iAmount <= 0)
		return;

	sys_log(0, "GIVE_GOLD: %s %lld", GetName(), iAmount);

	if (GetParty())
	{
		LPPARTY pParty = GetParty();

		long long dwTotal = iAmount;
		long long dwMyAmount = dwTotal;

		NPartyPickupDistribute::FCountNearMember funcCountNearMember(this);
		pParty->ForEachOnlineMember(funcCountNearMember);

		if (funcCountNearMember.total > 1)
		{
			DWORD dwShare = dwTotal / funcCountNearMember.total;
			dwMyAmount -= dwShare * (funcCountNearMember.total - 1);

			NPartyPickupDistribute::FMoneyDistributor funcMoneyDist(this, dwShare);

			pParty->ForEachOnlineMember(funcMoneyDist);
		}

		PointChange(POINT_GOLD, dwMyAmount, true);

		// if (dwMyAmount > 1000) // Ãµ¿ø ÀÌ»ó¸¸ ±â·ÏÇÑ´Ù.
			// LogManager::instance().CharLog(this, dwMyAmount, "GET_GOLD", "");
	}
	else
	{
		PointChange(POINT_GOLD, iAmount, true);

		// ºê¶óÁú¿¡ µ·ÀÌ ¾ø¾îÁø´Ù´Â ¹ö±×°¡ ÀÖ´Âµ¥,
		// °¡´ÉÇÑ ½Ã³ª¸®¿À Áß¿¡ ÇÏ³ª´Â,
		// ¸ÞÅ©·Î³ª, ÇÙÀ» ½á¼­ 1000¿ø ÀÌÇÏÀÇ µ·À» °è¼Ó ¹ö·Á °ñµå¸¦ 0À¸·Î ¸¸µé°í, 
		// µ·ÀÌ ¾ø¾îÁ³´Ù°í º¹±¸ ½ÅÃ»ÇÏ´Â °ÍÀÏ ¼öµµ ÀÖ´Ù.
		// µû¶ó¼­ ±×·± °æ¿ì¸¦ Àâ±â À§ÇØ ³·Àº ¼öÄ¡ÀÇ °ñµå¿¡ ´ëÇØ¼­µµ ·Î±×¸¦ ³²±è.
		// if (LC_IsBrazil() == true)
		// {
			// if (iAmount >= 213)
				// LogManager::instance().CharLog(this, iAmount, "GET_GOLD", "");
		// }
		// else
		// {
			// if (iAmount > 1000) // Ãµ¿ø ÀÌ»ó¸¸ ±â·ÏÇÑ´Ù.
				// LogManager::instance().CharLog(this, iAmount, "GET_GOLD", "");
		// }
	}
}

#if defined(__GEM_SYSTEM__)
void CHARACTER::GiveGem(int iAmount)
{
	if (iAmount <= 0)
		return;

	sys_log(0, "GIVE_GEM: %s %lld", GetName(), iAmount);

	if (GetParty())
	{
		LPPARTY pParty = GetParty();

		DWORD dwTotal = iAmount;
		DWORD dwMyAmount = dwTotal;

		NPartyPickupDistribute::FCountNearMember funcCountNearMember(this);
		pParty->ForEachOnlineMember(funcCountNearMember);

		if (funcCountNearMember.total > 1)
		{
			DWORD dwShare = dwTotal / funcCountNearMember.total;
			dwMyAmount -= dwShare * (funcCountNearMember.total - 1);

			NPartyPickupDistribute::FGemDistributor funcGemDist(this, dwShare);

			pParty->ForEachOnlineMember(funcGemDist);
		}

		PointChange(POINT_GEM, dwMyAmount, true);

		if (dwMyAmount > 1000)
			LogManager::instance().CharLog(this, dwMyAmount, "GET_GEM", "");
	}
	else
	{
		PointChange(POINT_GEM, iAmount, true);

		if (LC_IsBrazil() == true)
		{
			if (iAmount >= 213)
				LogManager::instance().CharLog(this, iAmount, "GET_GEM", "");
		}
		else
		{
			if (iAmount > 1000)
				LogManager::instance().CharLog(this, iAmount, "GET_GEM", "");
		}
	}
}
#endif

bool CHARACTER::AutoSellItem(LPITEM item)
{
	if (!item)
		return false;
	
	if (!item->HasOwnershipEvent())
		return false;

	if (item->GetType() != ITEM_WEAPON && item->GetType() != ITEM_ARMOR)
		return false;
	
	if (item->IsOwnership(this))
	{
		if (!GetLootFilter()->CanPickUpItem(item))
		{
			if (FindAffect(AFFECT_AUTO_SELL))
			{
				long long dwPrice = item->GetShopBuyPrice();
				if (IS_SET(item->GetFlag(), ITEM_FLAG_COUNT_PER_1GOLD))
				{
					if (dwPrice == 0)
						dwPrice = item->GetCount();
					else
						dwPrice = item->GetCount() / dwPrice;
				}
				else
					dwPrice *= item->GetCount();

				dwPrice /= 5;
				PointChange(POINT_GOLD, dwPrice, false);

				item->RemoveFromGround();
				M2_DESTROY_ITEM(item);
				// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("L'objet a Ã©tÃ© automatiquement vendu pour %lld yang."), dwPrice);
				return true;
			}
		}
	}
	return false;
}

bool CHARACTER::AutoDestroyItem(LPITEM item)
{
	if (!item)
		return false;

	if (!item->HasOwnershipEvent())
		return false;

	if (item->GetType() != ITEM_WEAPON && item->GetType() != ITEM_ARMOR)
		return false;
	
	if (item->IsOwnership(this))
	{
		if (!GetLootFilter()->CanPickUpItem(item))
		{
			item->RemoveFromGround();
			DestroyToFragment(item);
			return true;
		}
	}
	return false;
}

bool CHARACTER::PickupItem(DWORD dwVID)
{
	LPITEM item = ITEM_MANAGER::instance().FindByVID(dwVID);

	if (IsObserverMode())
		return false;

	if (!item || !item->GetSectree())
		return false;

	if (item->DistanceValid(this))
	{
		item->Highlight(true);
		if (item->IsOwnership(this))
		{

#if defined(__BL_OFFICIAL_LOOT_FILTER__)
			if (GetLootFilter() && !GetLootFilter()->CanPickUpItem(item))
			{
				if (FindAffect(AFFECT_AUTO_DESTROY))
				{
					AutoDestroyItem(item);
					return true;
				}
				else if (FindAffect(AFFECT_AUTO_SELL))
				{
					AutoSellItem(item);
					return true;
				}
				if (!GetLootFilter()->IsLootFilteredItem(dwVID))
				{
					GetLootFilter()->InsertLootFilteredItem(dwVID);

					if (GetDesc())
					{
						TPacketGCLootFilter p;
						p.header = HEADER_GC_LOOT_FILTER;
						p.enable = false;
						p.vid = dwVID;
						GetDesc()->Packet(&p, sizeof(p));
					}
				}
				
				// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("No loot will be collected as the loot filter is deactivated."));
				return false;
			}
#endif

			// ¸¸¾à ÁÖÀ¸·Á ÇÏ´Â ¾ÆÀÌÅÛÀÌ ¿¤Å©¶ó¸é
			if (item->GetType() == ITEM_ELK)
			{
				GiveGold(item->GetCount());
				item->RemoveFromGround();

				M2_DESTROY_ITEM(item);

				Save();
			}
			// Æò¹üÇÑ ¾ÆÀÌÅÛÀÌ¶ó¸é
			else
			{
				if (item->IsStackable() && !IS_SET(item->GetAntiFlag(), ITEM_ANTIFLAG_STACK))
				{
					WORD bCount = item->GetCount();

					for (int i = 0; i < INVENTORY_MAX_NUM; ++i)
					{
						LPITEM item2 = GetInventoryItem(i);

						if (!item2)
							continue;

						if (item2->GetVnum() == item->GetVnum())
						{
							int j;

							for (j = 0; j < ITEM_SOCKET_MAX_NUM; ++j)

								if (item2->GetSocket(j) != item->GetSocket(j))
									break;


							if (j != ITEM_SOCKET_MAX_NUM)
								continue;

							WORD bCount2 = MIN(ITEM_MAX_COUNT - item2->GetCount(), bCount);
							bCount -= bCount2;

							item2->SetCount(item2->GetCount() + bCount2);

							if (bCount == 0)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s x%d"), item2->GetName(), bCount2);
								M2_DESTROY_ITEM(item);
								if (item2->GetType() == ITEM_QUEST)
									quest::CQuestManager::instance().PickupItem (GetPlayerID(), item2);
								return true;
							}
						}
					}

					item->SetCount(bCount);
				}

#if defined(__SPECIAL_INVENTORY_SYSTEM__)
				if ((item->IsSkillBook() || item->IsUpgradeItem() || item->IsStone() || item->IsGiftBox() || item->IsEnchant() || item->IsCostume()) && item->IsStackable() && !IS_SET(item->GetAntiFlag(), ITEM_ANTIFLAG_STACK))
				{
					WORD bCount = item->GetCount();

					for (int i = SKILL_BOOK_INVENTORY_SLOT_START; i < COSTUME_INVENTORY_SLOT_END; ++i)
					{
						LPITEM item2 = GetInventoryItem(i);

						if (!item2)
							continue;

						if (item2->GetVnum() == item->GetVnum())
						{
							int j;

							for (j = 0; j < ITEM_SOCKET_MAX_NUM; ++j)
								if (item2->GetSocket(j) != item->GetSocket(j))
									break;

							if (j != ITEM_SOCKET_MAX_NUM)
								continue;

							WORD bCount2 = MIN(gMaxItemCount - item2->GetCount(), bCount);
							bCount -= bCount2;

							item2->SetCount(item2->GetCount() + bCount2);

							if (bCount == 0)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s x%d"), item2->GetName(), bCount2);
								M2_DESTROY_ITEM(item);

								//if (item2->GetType() == ITEM_QUEST)
								quest::CQuestManager::instance().PickupItem(GetPlayerID(), item2);
								return true;
							}
						}
					}

					item->SetCount(bCount);
				}
#endif

				int iEmptyCell;
				if (item->IsDragonSoul())
				{
					if ((iEmptyCell = GetEmptyDragonSoulInventory(item)) == -1)
					{
						sys_log(0, "No empty ds inventory pid %u size %ud itemid %u", GetPlayerID(), item->GetSize(), item->GetID());
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
				else if (item->IsSkillBook())
				{
					if ((iEmptyCell = GetEmptySkillBookInventory(item->GetSize())) == -1)
					{
						sys_log(0, "No empty skill book inventory pid %u size %ud itemid %u", GetPlayerID(), item->GetSize(), item->GetID());
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
				else if (item->IsUpgradeItem())
				{
					if ((iEmptyCell = GetEmptyUpgradeItemsInventory(item->GetSize())) == -1)
					{
						sys_log(0, "No empty refine inventory pid %u size %ud itemid %u", GetPlayerID(), item->GetSize(), item->GetID());
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
				else if (item->IsStone())
				{
					if ((iEmptyCell = GetEmptyStoneInventory(item->GetSize())) == -1)
					{
						sys_log(0, "No empty stone inventory pid %u size %ud itemid %u", GetPlayerID(), item->GetSize(), item->GetID());
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
				else if (item->IsGiftBox())
				{
					if ((iEmptyCell = GetEmptyGiftBoxInventory(item->GetSize())) == -1)
					{
						sys_log(0, "No empty gift box inventory pid %u size %ud itemid %u", GetPlayerID(), item->GetSize(), item->GetID());
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
				else if (item->IsEnchant())
				{
					if ((iEmptyCell = GetEmptyEnchantInventory(item->GetSize())) == -1)
					{
						sys_log(0, "No empty enchant inventory pid %u size %ud itemid %u", GetPlayerID(), item->GetSize(), item->GetID());
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
				else if (item->IsCostume())
				{
					if ((iEmptyCell = GetEmptyCostumeInventory(item->GetSize())) == -1)
					{
						sys_log(0, "No empty costume inventory pid %u size %ud itemid %u", GetPlayerID(), item->GetSize(), item->GetID());
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
#endif
				else
				{
					if ((iEmptyCell = GetEmptyInventory(item->GetSize())) == -1)
					{
						sys_log(0, "No empty inventory pid %u size %ud itemid %u", GetPlayerID(), item->GetSize(), item->GetID());
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}


				item->RemoveFromGround();
				
				if (item->IsDragonSoul())
					item->AddToCharacter(this, TItemPos(DRAGON_SOUL_INVENTORY, iEmptyCell));
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
				else if (item->IsSkillBook())
					item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
				else if (item->IsUpgradeItem())
					item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
				else if (item->IsStone())
					item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
				else if (item->IsGiftBox())
					item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
				else if (item->IsEnchant())
					item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
				else if (item->IsCostume())
					item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
#endif
				else
					item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));

				char szHint[32+1];
				snprintf(szHint, sizeof(szHint), "%s %u %u", item->GetName(), item->GetCount(), item->GetOriginalVnum());
				LogManager::instance().ItemLog(this, item, "GET", szHint);
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s"), item->GetName());

				if (item->GetType() == ITEM_QUEST)
					quest::CQuestManager::instance().PickupItem (GetPlayerID(), item);
			}

			//Motion(MOTION_PICKUP);
			return true;
		}
		else if (!IS_SET(item->GetAntiFlag(), ITEM_ANTIFLAG_GIVE | ITEM_ANTIFLAG_DROP) && GetParty())
		{
			// ?? ??? ??? ???? ???? ???
			NPartyPickupDistribute::FFindOwnership funcFindOwnership(item);

			GetParty()->ForEachOnlineMember(funcFindOwnership);

			LPCHARACTER owner = funcFindOwnership.owner;
			// if (!owner)
				// return false;

			int iEmptyCell;
			
		//FIX_DROP_PARTY
			if (owner)
			{
				if (item->IsStackable() && !IS_SET(item->GetAntiFlag(), ITEM_ANTIFLAG_STACK))
				{
					BYTE bCount = item->GetCount();
					for (int i = 0; i < INVENTORY_MAX_NUM; ++i)
					{
						LPITEM item2 = owner->GetInventoryItem(i);

						if (!item2)
							continue;
						if (item2->GetVnum() == item->GetVnum())
						{
							int j;

							for (j = 0; j < ITEM_SOCKET_MAX_NUM; ++j)
							if (item2->GetSocket(j) != item->GetSocket(j))
								break;

							if (j != ITEM_SOCKET_MAX_NUM)
								continue;

							BYTE bCount2 = MIN(50000 - item2->GetCount(), bCount);
							bCount -= bCount2;

							item2->SetCount(item2->GetCount() + bCount2);

							if (bCount == 0)
							{
								owner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s ´ÔÀ¸·ÎºÎÅÍ %s"), GetName(), item2->GetName());
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ Àü´Þ: %s ´Ô¿¡°Ô %s"), owner->GetName(), item2->GetName());
								M2_DESTROY_ITEM(item);
								if (item2->GetType() == ITEM_QUEST)
									quest::CQuestManager::instance().PickupItem(owner->GetPlayerID(), item2);
								return true;
							}
						}
					}
					item->SetCount(bCount);

				}

			}
			//END FIX_DROP_PARTY
			
			if (item->IsDragonSoul())
			{
				if (!(owner && (iEmptyCell = owner->GetEmptyDragonSoulInventory(item)) != -1))
				{
					owner = this;

					if ((iEmptyCell = GetEmptyDragonSoulInventory(item)) == -1)
					{
						owner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
			}
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
			else if (item->IsSkillBook())
			{
				if (!(owner && (iEmptyCell = owner->GetEmptySkillBookInventory(item->GetSize())) != -1))
				{
					owner = this;

					if ((iEmptyCell = GetEmptySkillBookInventory(item->GetSize())) == -1)
					{
						owner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
			}
			else if (item->IsUpgradeItem())
			{
				if (!(owner && (iEmptyCell = owner->GetEmptyUpgradeItemsInventory(item->GetSize())) != -1))
				{
					owner = this;

					if ((iEmptyCell = GetEmptyUpgradeItemsInventory(item->GetSize())) == -1)
					{
						owner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
			}
			else if (item->IsStone())
			{
				if (!(owner && (iEmptyCell = owner->GetEmptyStoneInventory(item->GetSize())) != -1))
				{
					owner = this;

					if ((iEmptyCell = GetEmptyStoneInventory(item->GetSize())) == -1)
					{
						owner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
			}
			else if (item->IsGiftBox())
			{
				if (!(owner && (iEmptyCell = owner->GetEmptyGiftBoxInventory(item->GetSize())) != -1))
				{
					owner = this;

					if ((iEmptyCell = GetEmptyGiftBoxInventory(item->GetSize())) == -1)
					{
						owner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
			}
			else if (item->IsEnchant())
			{
				if (!(owner && (iEmptyCell = owner->GetEmptyEnchantInventory(item->GetSize())) != -1))
				{
					owner = this;

					if ((iEmptyCell = GetEmptyEnchantInventory(item->GetSize())) == -1)
					{
						owner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
			}
			else if (item->IsCostume())
			{
				if (!(owner && (iEmptyCell = owner->GetEmptyCostumeInventory(item->GetSize())) != -1))
				{
					owner = this;

					if ((iEmptyCell = GetEmptyCostumeInventory(item->GetSize())) == -1)
					{
						owner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
			}
#endif
			else
			{
				if (!(owner && (iEmptyCell = owner->GetEmptyInventory(item->GetSize())) != -1))
				{
					owner = this;

					if ((iEmptyCell = GetEmptyInventory(item->GetSize())) == -1)
					{
						owner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇÏ°í ÀÖ´Â ¾ÆÀÌÅÛÀÌ ³Ê¹« ¸¹½À´Ï´Ù."));
						return false;
					}
				}
			}

#if defined(__BL_OFFICIAL_LOOT_FILTER__)
			if (owner->GetLootFilter() && !owner->GetLootFilter()->CanPickUpItem(item))
			{
				if (owner == this)
				{
					if (!owner->GetLootFilter()->IsLootFilteredItem(dwVID))
					{
						owner->GetLootFilter()->InsertLootFilteredItem(dwVID);

						if (owner->GetDesc())
						{
							TPacketGCLootFilter p;
							p.header = HEADER_GC_LOOT_FILTER;
							p.enable = false;
							p.vid = dwVID;
							owner->GetDesc()->Packet(&p, sizeof(p));
						}
					}

					// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("No loot will be collected as the loot filter is deactivated."));
				}
				else
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("No loot will be collected as a party member's loot filter is deactivated."));
				}

				return false;
			}
#endif

			item->RemoveFromGround();

			if (item->IsDragonSoul())
				item->AddToCharacter(owner, TItemPos(DRAGON_SOUL_INVENTORY, iEmptyCell));
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
			else if (item->IsSkillBook())
				item->AddToCharacter(owner, TItemPos(INVENTORY, iEmptyCell));
			else if (item->IsUpgradeItem())
				item->AddToCharacter(owner, TItemPos(INVENTORY, iEmptyCell));
			else if (item->IsStone())
				item->AddToCharacter(owner, TItemPos(INVENTORY, iEmptyCell));
			else if (item->IsGiftBox())
				item->AddToCharacter(owner, TItemPos(INVENTORY, iEmptyCell));
			else if (item->IsEnchant())
				item->AddToCharacter(owner, TItemPos(INVENTORY, iEmptyCell));
			else if (item->IsCostume())
				item->AddToCharacter(owner, TItemPos(INVENTORY, iEmptyCell));
#endif
			else
				item->AddToCharacter(owner, TItemPos(INVENTORY, iEmptyCell));

			char szHint[32+1];
			snprintf(szHint, sizeof(szHint), "%s %u %u", item->GetName(), item->GetCount(), item->GetOriginalVnum());
			LogManager::instance().ItemLog(owner, item, "GET", szHint);

			if (owner == this)
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s"), item->GetName());
			else
			{
				owner->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s ´ÔÀ¸·ÎºÎÅÍ %s"), GetName(), item->GetName());
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ Àü´Þ: %s ´Ô¿¡°Ô %s"), owner->GetName(), item->GetName());
			}

			if (item->GetType() == ITEM_QUEST)
				quest::CQuestManager::instance().PickupItem (owner->GetPlayerID(), item);

			return true;
		}
	}

	return false;
}

bool CHARACTER::SwapItem(WORD bCell, WORD bDestCell)
{

	if (!CanHandleItem())
		return false;

	TItemPos srcCell(INVENTORY, bCell), destCell(INVENTORY, bDestCell);

	if (srcCell.IsDragonSoulEquipPosition() || destCell.IsDragonSoulEquipPosition())
		return false;

	if (bCell == bDestCell)
		return false;

	if (srcCell.IsEquipPosition() && destCell.IsEquipPosition())
		return false;

	LPITEM item1, item2;

	if (srcCell.IsEquipPosition())
	{
		item1 = GetInventoryItem(bDestCell);
		item2 = GetInventoryItem(bCell);
	}
	else
	{
		item1 = GetInventoryItem(bCell);
		item2 = GetInventoryItem(bDestCell);
	}

	if (!item1 || !item2)
		return false;

	if (item1 == item2)
	{
		sys_log(0, "[WARNING][HACK USER!] : %s %d %d", m_stName.c_str(), bCell, bDestCell);
		return false;
	}

	if (!IsEmptyItemGrid(TItemPos(INVENTORY, item1->GetCell()), item2->GetSize(), item1->GetCell()))
		return false;

	if (TItemPos(EQUIPMENT, item2->GetCell()).IsEquipPosition())
	{
		BYTE bEquipCell = item2->GetCell() - INVENTORY_MAX_NUM;
		WORD bInvenCell = item1->GetCell();

		if (false == CanEquipNow(item1))
			return false;

		if (bEquipCell != item1->FindEquipCell(this))
			return false;

		item2->RemoveFromCharacter();

		if (item1->EquipTo(this, bEquipCell))
		{
			if (!GetInventoryItem(bInvenCell))
				item2->AddToCharacter(this, TItemPos(INVENTORY, bInvenCell));
			else
				AutoGiveItem(item2);
		}
		else
		{
			sys_err("SwapItem cannot equip %s! item1 %s", item2->GetName(), item1->GetName());
			return false;
		}
	}
	else
	{
		WORD bCell1 = item1->GetCell();
		WORD bCell2 = item2->GetCell();

		item1->RemoveFromCharacter();
		item2->RemoveFromCharacter();

		item1->AddToCharacter(this, TItemPos(INVENTORY, bCell2));
		item2->AddToCharacter(this, TItemPos(INVENTORY, bCell1));

	}

	return true;
}

bool CHARACTER::UnequipItem(LPITEM item)
{
	int pos;

	if (false == CanUnequipNow(item))
		return false;
	
	if (item->GetType() == ITEM_WEAPON && item->GetSubType() != WEAPON_ARROW)
	{
		if (GetWear(WEAR_COSTUME_WEAPON))
		{
			LPITEM item = GetWear(WEAR_COSTUME_WEAPON);
			UnequipItem(item);
		}
	}
	else if (item->GetType() == ITEM_ARMOR && item->GetSubType() == ARMOR_ACCE)
	{
		if (LPITEM costumeEtole = GetWear(WEAR_COSTUME_ACCE))
		{
			UnequipItem(costumeEtole);
		}
	}
	else if (item->GetType() == ITEM_COSTUME && item->GetSubType() == COSTUME_MOUNT)
	{
		if (GetHorse() || IsHorseRiding())
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Veuillez renvoyer votre monture avant d'equiper un costume de monture"));
			return false;
		}
	}
	else if (item->GetType() == ITEM_COSTUME && item->GetSubType() == COSTUME_PET)
	{
		if (GetPetSystem()->CountSummoned() > 0)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Veuillez renvoyer votre pet avant d'equiper un costume de pet"));
			return false;
		}
	}

	if (item->IsDragonSoul())
		pos = GetEmptyDragonSoulInventory(item);
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
	else if (item->IsSkillBook())
		pos = GetEmptySkillBookInventory(item->GetSize());
	else if (item->IsUpgradeItem())
		pos = GetEmptyUpgradeItemsInventory(item->GetSize());
	else if (item->IsStone())
		pos = GetEmptyStoneInventory(item->GetSize());
	else if (item->IsGiftBox())
		pos = GetEmptyGiftBoxInventory(item->GetSize());
	else if (item->IsEnchant())
		pos = GetEmptyEnchantInventory(item->GetSize());
	else if (item->IsCostume())
		pos = GetEmptyCostumeInventory(item->GetSize());
#endif
	else
		pos = GetEmptyInventory(item->GetSize());

	// HARD CODING
	if (item->GetVnum() == UNIQUE_ITEM_HIDE_ALIGNMENT_TITLE)
		ShowAlignment(true);

	if (item->IsRideItem())
	{
		StopRiding();
		HorseSummon(false, false);
	}

	item->RemoveFromCharacter();
	if (item->IsDragonSoul())
		item->AddToCharacter(this, TItemPos(DRAGON_SOUL_INVENTORY, pos));
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
	else if (item->IsSkillBook())
#if defined(__WJ_PICKUP_ITEM_EFFECT__)
		item->AddToCharacter(this, TItemPos(INVENTORY, pos), false);
#else
		item->AddToCharacter(this, TItemPos(INVENTORY, pos));
#endif
	else if (item->IsUpgradeItem())
#if defined(__WJ_PICKUP_ITEM_EFFECT__)
		item->AddToCharacter(this, TItemPos(INVENTORY, pos), false);
#else
		item->AddToCharacter(this, TItemPos(INVENTORY, pos));
#endif
	else if (item->IsStone())
#if defined(__WJ_PICKUP_ITEM_EFFECT__)
		item->AddToCharacter(this, TItemPos(INVENTORY, pos), false);
#else
		item->AddToCharacter(this, TItemPos(INVENTORY, pos));
#endif
	else if (item->IsGiftBox())
#if defined(__WJ_PICKUP_ITEM_EFFECT__)
		item->AddToCharacter(this, TItemPos(INVENTORY, pos), false);
#else
		item->AddToCharacter(this, TItemPos(INVENTORY, pos));
#endif
	else if (item->IsEnchant())
#if defined(__WJ_PICKUP_ITEM_EFFECT__)
		item->AddToCharacter(this, TItemPos(INVENTORY, pos), false);
#else
		item->AddToCharacter(this, TItemPos(INVENTORY, pos));
#endif
	else if (item->IsCostume())
#if defined(__WJ_PICKUP_ITEM_EFFECT__)
		item->AddToCharacter(this, TItemPos(INVENTORY, pos), false);
#else
		item->AddToCharacter(this, TItemPos(INVENTORY, pos));
#endif
#endif
	else
#if defined(__WJ_PICKUP_ITEM_EFFECT__)
		item->AddToCharacter(this, TItemPos(INVENTORY, pos), false);
#else
		item->AddToCharacter(this, TItemPos(INVENTORY, pos));
#endif

	CheckMaximumPoints();

	return true;
}

bool CHARACTER::EquipItem(LPITEM item, int iCandidateCell)
{
	if (item->IsExchanging())
		return false;

	if (false == item->IsEquipable())
		return false;

	if (false == CanEquipNow(item))
		return false;

	int iWearCell = item->FindEquipCell(this, iCandidateCell);

	if (iWearCell < 0)
		return false;

	if (iWearCell == WEAR_BODY && IsRiding() && (item->GetVnum() >= 11901 && item->GetVnum() <= 11904))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸»À» Åº »óÅÂ¿¡¼­ ¿¹º¹À» ÀÔÀ» ¼ö ¾ø½À´Ï´Ù."));
		return false;
	}

	if (iWearCell != WEAR_ARROW && IsPolymorphed())
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("µÐ°© Áß¿¡´Â Âø¿ëÁßÀÎ Àåºñ¸¦ º¯°æÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return false;
	}

	if (FN_check_item_sex(this, item) == false)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ºº°ÀÌ ¸ÂÁö¾Ê¾Æ ÀÌ ¾ÆÀÌÅÛÀ» »ç¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return false;
	}

	if(item->IsRideItem() && IsRiding())
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ¹Ì Å»°ÍÀ» ÀÌ¿ëÁßÀÔ´Ï´Ù."));
		return false;
	}
	
	if (item->IsRideItem() && GetHorse())
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Veuillez renvoyer votre monture avant d'en appeler une nouvelle."));
		return false;
	}

	if (item->GetType() == ITEM_COSTUME && item->GetSubType() == COSTUME_WEAPON)
	{
		LPITEM weapon = GetWear(WEAR_WEAPON);
		if (weapon)
		{
			if ((weapon->GetSubType() != item->GetValue(3) &&  weapon->GetSubType() != WEAPON_ARROW) || weapon->GetType() == ITEM_ROD || weapon->GetType() == ITEM_PICK)
			{
				ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas choisir ce costume pour cette arme.");
				return false;
			}
		}
		else
		{
			ChatPacket(CHAT_TYPE_INFO, "Vous devez équiper une arme pour utiliser un costume d'arme.");
			return false;
		}
	}
	else if (item->GetType() == ITEM_COSTUME && item->GetSubType() == COSTUME_ACCE)
	{
		LPITEM acce = GetWear(WEAR_ACCE);
		if (!acce)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous devez equiper une etole pour utiliser un costume d'etole."));
			return false;
		}
	}
	else if (item->GetType() == ITEM_COSTUME && item->GetSubType() == COSTUME_MOUNT)
	{
		if (GetHorse() || IsHorseRiding())
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Veuillez renvoyer votre monture avant d'equiper un costume de monture"));
			return false;
		}
	}
	else if (item->GetType() == ITEM_COSTUME && item->GetSubType() == COSTUME_PET)
	{
		if (GetPetSystem()->CountSummoned() > 0)
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Veuillez renvoyer votre pet avant d'equiper un costume de pet"));
			return false;
		}
	}
	else if (item->GetType() == ITEM_WEAPON)
	{
		LPITEM costume = GetWear(WEAR_COSTUME_WEAPON);
		if (costume)
		{
			if (item->GetSubType() != costume->GetValue(3) && item->GetSubType() != WEAPON_ARROW)
			{
				ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas choisir ce costume pour cette arme.");
				return false;
			}
		}
	}
	else if (item->GetType() == ITEM_ROD || item->GetType() == ITEM_PICK)
	{
		LPITEM costume = GetWear(WEAR_COSTUME_WEAPON);
		if (costume)
		{
			ChatPacket(CHAT_TYPE_INFO, "Vous ne pouvez pas ?uiper cet objet avec un costume d'arme");
			return false;
		}
	}

	// DWORD dwCurTime = get_dword_time();

	// if (iWearCell != WEAR_ARROW 
		// && (dwCurTime - GetLastAttackTime() <= 1500 || dwCurTime - m_dwLastSkillTime <= 1500))
	// {
		// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("?????? ???? ???? ?????? ?? ??????."));
		// return false;
	// }

	if (item->IsDragonSoul())
	{
		if(GetInventoryItem(INVENTORY_MAX_NUM + iWearCell))
		{
			ChatPacket(CHAT_TYPE_INFO, "ÀÌ¹Ì °°Àº Á¾·ùÀÇ ¿ëÈ¥¼®À» Âø¿ëÇÏ°í ÀÖ½À´Ï´Ù.");
			return false;
		}
		
		if (!item->EquipTo(this, iWearCell))
		{
			return false;
		}
	}
	else
	{
		if (GetWear(iWearCell) && !IS_SET(GetWear(iWearCell)->GetFlag(), ITEM_FLAG_IRREMOVABLE))
		{
			if (item->GetWearFlag() == WEARABLE_ABILITY) 
				return false;

			if (false == SwapItem(item->GetCell(), INVENTORY_MAX_NUM + iWearCell))
			{
				return false;
			}
		}
		else
		{
			BYTE bOldCell = item->GetCell();

			if (item->EquipTo(this, iWearCell))
			{
				SyncQuickslot(QUICKSLOT_TYPE_ITEM, bOldCell, iWearCell);
			}
		}
	}

	if (true == item->IsEquipped())
	{
		if (ITEM_LIMIT_MAX_NUM != item->GetProto()->cLimitRealTimeFirstUseIndex)
		{
			if (!item->IsCostume() || item->GetSocket(2) == 0)
			{
				if (0 == item->GetSocket(1))
				{
					long duration = (0 != item->GetSocket(0)) ? item->GetSocket(0) : item->GetProto()->aLimits[item->GetProto()->cLimitRealTimeFirstUseIndex].lValue;

					if (0 == duration)
						duration = 60 * 60 * 24 * 7;

					item->SetSocket(0, time(0) + duration);
					item->StartRealTimeExpireEvent();
				}

				item->SetSocket(1, item->GetSocket(1) + 1);
			}
		}

		if (item->GetVnum() == UNIQUE_ITEM_HIDE_ALIGNMENT_TITLE)
			ShowAlignment(false);

		const DWORD& dwVnum = item->GetVnum();

		if (true == CItemVnumHelper::IsRamadanMoonRing(dwVnum))
		{
			this->EffectPacket(SE_EQUIP_RAMADAN_RING);
		}
		else if (true == CItemVnumHelper::IsHalloweenCandy(dwVnum))
		{
			this->EffectPacket(SE_EQUIP_HALLOWEEN_CANDY);
		}
		// Çàº¹ÀÇ ¹ÝÁö(71143) Âø¿ë½Ã ÀÌÆåÆ® ¹ßµ¿
		else if (true == CItemVnumHelper::IsHappinessRing(dwVnum))
		{
			this->EffectPacket(SE_EQUIP_HAPPINESS_RING);
		}
		// »ç¶ûÀÇ ÆÒ´øÆ®(71145) Âø¿ë½Ã ÀÌÆåÆ® ¹ßµ¿
		else if (true == CItemVnumHelper::IsLovePendant(dwVnum))
		{
			this->EffectPacket(SE_EQUIP_LOVE_PENDANT);
		}
		// ITEM_UNIQUEÀÇ °æ¿ì, SpecialItemGroup¿¡ Á¤ÀÇµÇ¾î ÀÖ°í, (item->GetSIGVnum() != NULL)
		// 
		else if (ITEM_UNIQUE == item->GetType() && 0 != item->GetSIGVnum())
		{
			const CSpecialItemGroup* pGroup = ITEM_MANAGER::instance().GetSpecialItemGroup(item->GetSIGVnum());
			if (NULL != pGroup)
			{
				const CSpecialAttrGroup* pAttrGroup = ITEM_MANAGER::instance().GetSpecialAttrGroup(pGroup->GetAttrVnum(item->GetVnum()));
				if (NULL != pAttrGroup)
				{
					const std::string& std = pAttrGroup->m_stEffectFileName;
					SpecificEffectPacket(std.c_str());
				}
			}
		}

		if (UNIQUE_SPECIAL_RIDE == item->GetSubType() && IS_SET(item->GetFlag(), ITEM_FLAG_QUEST_USE) && ITEM_UNIQUE == item->GetType())
		{
			quest::CQuestManager::instance().UseItem(GetPlayerID(), item, false);
		}
		
#ifdef __ITEM_SHINING__
		if (item->GetType() == ITEM_SHINING)
			this->UpdatePacket();
#endif
	}

	return true;
}

void CHARACTER::BuffOnAttr_AddBuffsFromItem(LPITEM pItem)
{
	for (int i = 0; i < sizeof(g_aBuffOnAttrPoints)/sizeof(g_aBuffOnAttrPoints[0]); i++)
	{
		TMapBuffOnAttrs::iterator it = m_map_buff_on_attrs.find(g_aBuffOnAttrPoints[i]);
		if (it != m_map_buff_on_attrs.end())
		{
			it->second->AddBuffFromItem(pItem);
		}
	}
}

void CHARACTER::BuffOnAttr_RemoveBuffsFromItem(LPITEM pItem)
{
	for (int i = 0; i < sizeof(g_aBuffOnAttrPoints)/sizeof(g_aBuffOnAttrPoints[0]); i++)
	{
		TMapBuffOnAttrs::iterator it = m_map_buff_on_attrs.find(g_aBuffOnAttrPoints[i]);
		if (it != m_map_buff_on_attrs.end())
		{
			it->second->RemoveBuffFromItem(pItem);
		}
	}
}

void CHARACTER::BuffOnAttr_ClearAll()
{
	for (TMapBuffOnAttrs::iterator it = m_map_buff_on_attrs.begin(); it != m_map_buff_on_attrs.end(); it++)
	{
		CBuffOnAttributes* pBuff = it->second;
		if (pBuff)
		{
			pBuff->Initialize();
		}
	}
}

void CHARACTER::BuffOnAttr_ValueChange(BYTE bType, BYTE bOldValue, BYTE bNewValue)
{
	TMapBuffOnAttrs::iterator it = m_map_buff_on_attrs.find(bType);

	if (0 == bNewValue)
	{
		if (m_map_buff_on_attrs.end() == it)
			return;
		else
			it->second->Off();
	}
	else if(0 == bOldValue)
	{
		CBuffOnAttributes* pBuff;
		if (m_map_buff_on_attrs.end() == it)
		{
			switch (bType)
			{
			case POINT_ENERGY:
				{
					static BYTE abSlot[] = { WEAR_BODY, WEAR_HEAD, WEAR_FOOTS, WEAR_WRIST, WEAR_WEAPON, WEAR_NECK, WEAR_EAR, WEAR_SHIELD };
					static std::vector <BYTE> vec_slots (abSlot, abSlot + _countof(abSlot));
					pBuff = M2_NEW CBuffOnAttributes(this, bType, &vec_slots);
				}
				break;
			case POINT_COSTUME_ATTR_BONUS:
				{
					static BYTE abSlot[] = {
						WEAR_COSTUME_BODY,
						WEAR_COSTUME_HAIR,					
#ifdef ENABLE_WEAPON_COSTUME_SYSTEM
						WEAR_COSTUME_WEAPON,
#endif
					};
					static std::vector <BYTE> vec_slots (abSlot, abSlot + _countof(abSlot));
					pBuff = M2_NEW CBuffOnAttributes(this, bType, &vec_slots);
				}
				break;
			default:
				break;
			}
			m_map_buff_on_attrs.insert(TMapBuffOnAttrs::value_type(bType, pBuff));

		}
		else
			pBuff = it->second;
			
		pBuff->On(bNewValue);
	}
	else
	{
		if (m_map_buff_on_attrs.end() == it)
			return;
		else
			it->second->ChangeBuffValue(bNewValue);
	}
}


LPITEM CHARACTER::FindSpecifyItem(DWORD vnum) const
{
	for (int i = 0; i < INVENTORY_MAX_NUM; ++i)
		if (GetInventoryItem(i) && GetInventoryItem(i)->GetVnum() == vnum)
			return GetInventoryItem(i);

	for (int i = SKILL_BOOK_INVENTORY_SLOT_START; i < COSTUME_INVENTORY_SLOT_END; ++i)
	{
		if (GetInventoryItem(i) && GetInventoryItem(i)->GetVnum() == vnum)
			return GetInventoryItem(i);
	}

	return NULL;
}

LPITEM CHARACTER::FindItemByID(DWORD id) const
{
	for (int i=0 ; i < INVENTORY_MAX_NUM ; ++i)
	{
		if (NULL != GetInventoryItem(i) && GetInventoryItem(i)->GetID() == id)
			return GetInventoryItem(i);
	}

	for (int i=BELT_INVENTORY_SLOT_START; i < BELT_INVENTORY_SLOT_END ; ++i)
	{
		if (NULL != GetInventoryItem(i) && GetInventoryItem(i)->GetID() == id)
			return GetInventoryItem(i);
	}

	for (int i = SKILL_BOOK_INVENTORY_SLOT_START; i < COSTUME_INVENTORY_SLOT_END; ++i)
	{
		if (GetInventoryItem(i) && GetInventoryItem(i)->GetVnum() == id)
			return GetInventoryItem(i);
	}

	return NULL;
}

int CHARACTER::CountSpecifyItem(DWORD vnum) const
{
	int	count = 0;
	LPITEM item;

	for (int i = 0; i < INVENTORY_MAX_NUM; ++i)
	{
		item = GetInventoryItem(i);
		if (NULL != item && item->GetVnum() == vnum)
		{
			// °³ÀÎ »óÁ¡¿¡ µî·ÏµÈ ¹°°ÇÀÌ¸é ³Ñ¾î°£´Ù.
			if (m_pkMyShop && m_pkMyShop->IsSellingItem(item->GetID()))
			{
				continue;
			}
			else
			{
				count += item->GetCount();
			}
		}
	}

	for (int i = 0; i < DRAGON_SOUL_INVENTORY_MAX_NUM; ++i)
	{
		item = GetDragonSoulItem(i);
		if (item && item->GetVnum() == vnum)
		{
			count += item->GetCount();
		}
	}
	
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
	for (int i = SKILL_BOOK_INVENTORY_SLOT_START; i < COSTUME_INVENTORY_SLOT_END; ++i)
	{
		item = GetInventoryItem(i);
		if (NULL != item && item->GetVnum() == vnum)
		{
			// °³ÀÎ »óÁ¡¿¡ µî·ÏµÈ ¹°°ÇÀÌ¸é ³Ñ¾î°£´Ù.
			if (m_pkMyShop && m_pkMyShop->IsSellingItem(item->GetID()))
			{
				continue;
			}
			else
			{
				count += item->GetCount();
			}
		}
	}
#endif

	return count;
}

void CHARACTER::RemoveSpecifyItem(DWORD vnum, DWORD count)
{
	if (0 == count)
		return;

	for (UINT i = 0; i < INVENTORY_MAX_NUM; ++i)
	{
		if (NULL == GetInventoryItem(i))
			continue;

		if (GetInventoryItem(i)->GetVnum() != vnum)
			continue;

		if (GetInventoryItem(i)->IsActive())
		{
			ToggleItem(GetInventoryItem(i));
		}
		//°³ÀÎ »óÁ¡¿¡ µî·ÏµÈ ¹°°ÇÀÌ¸é ³Ñ¾î°£´Ù. (°³ÀÎ »óÁ¡¿¡¼­ ÆÇ¸ÅµÉ¶§ ÀÌ ºÎºÐÀ¸·Î µé¾î¿Ã °æ¿ì ¹®Á¦!)
		if(m_pkMyShop)
		{
			bool isItemSelling = m_pkMyShop->IsSellingItem(GetInventoryItem(i)->GetID());
			if (isItemSelling)
				continue;
		}

		if (vnum >= 80003 && vnum <= 80007)
			LogManager::instance().GoldBarLog(GetPlayerID(), GetInventoryItem(i)->GetID(), QUEST, "RemoveSpecifyItem");

		if (count >= GetInventoryItem(i)->GetCount())
		{
			count -= GetInventoryItem(i)->GetCount();
			GetInventoryItem(i)->SetCount(0);

			if (0 == count)
				return;
		}
		else
		{
			GetInventoryItem(i)->SetCount(GetInventoryItem(i)->GetCount() - count);
			return;
		}
	}

	for (UINT i = 0; i < DRAGON_SOUL_INVENTORY_MAX_NUM; ++i)
	{
		if (NULL == GetDragonSoulItem(i))
			continue;

		if (GetDragonSoulItem(i)->GetVnum() != vnum)
			continue;

		if (count >= GetDragonSoulItem(i)->GetCount())
		{
			count -= GetDragonSoulItem(i)->GetCount();
			GetDragonSoulItem(i)->SetCount(0);

			if (0 == count)
				return;
		}
		else
		{
			GetDragonSoulItem(i)->SetCount(GetInventoryItem(i)->GetCount() - count);
			return;
		}
	}
	
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
	for (UINT i = SKILL_BOOK_INVENTORY_SLOT_START; i < COSTUME_INVENTORY_SLOT_END; ++i)
	{
		if (NULL == GetInventoryItem(i))
			continue;

		if (GetInventoryItem(i)->GetVnum() != vnum)
			continue;

		//°³ÀÎ »óÁ¡¿¡ µî·ÏµÈ ¹°°ÇÀÌ¸é ³Ñ¾î°£´Ù. (°³ÀÎ »óÁ¡¿¡¼­ ÆÇ¸ÅµÉ¶§ ÀÌ ºÎºÐÀ¸·Î µé¾î¿Ã °æ¿ì ¹®Á¦!)
		if (m_pkMyShop)
		{
			bool isItemSelling = m_pkMyShop->IsSellingItem(GetInventoryItem(i)->GetID());
			if (isItemSelling)
				continue;
		}

		if (vnum >= 80003 && vnum <= 80007)
			LogManager::instance().GoldBarLog(GetPlayerID(), GetInventoryItem(i)->GetID(), QUEST, "RemoveSpecifyItem");

		if (count >= GetInventoryItem(i)->GetCount())
		{
			count -= GetInventoryItem(i)->GetCount();
			GetInventoryItem(i)->SetCount(0);

			if (0 == count)
				return;
		}
		else
		{
			GetInventoryItem(i)->SetCount(GetInventoryItem(i)->GetCount() - count);
			return;
		}
	}
#endif

	// ¿¹¿ÜÃ³¸®°¡ ¾àÇÏ´Ù.
	if (count)
		sys_log(0, "CHARACTER::RemoveSpecifyItem cannot remove enough item vnum %u, still remain %d", vnum, count);
}

int CHARACTER::CountSpecifyTypeItem(BYTE type) const
{
	int	count = 0;

	for (int i = 0; i < INVENTORY_MAX_NUM; ++i)
	{
		LPITEM pItem = GetInventoryItem(i);
		if (pItem != NULL && pItem->GetType() == type)
		{
			count += pItem->GetCount();
		}
	}

	return count;
}

void CHARACTER::RemoveSpecifyTypeItem(BYTE type, DWORD count)
{
	if (0 == count)
		return;

	for (UINT i = 0; i < INVENTORY_MAX_NUM; ++i)
	{
		if (NULL == GetInventoryItem(i))
			continue;

		if (GetInventoryItem(i)->GetType() != type)
			continue;

		//°³ÀÎ »óÁ¡¿¡ µî·ÏµÈ ¹°°ÇÀÌ¸é ³Ñ¾î°£´Ù. (°³ÀÎ »óÁ¡¿¡¼­ ÆÇ¸ÅµÉ¶§ ÀÌ ºÎºÐÀ¸·Î µé¾î¿Ã °æ¿ì ¹®Á¦!)
		if(m_pkMyShop)
		{
			bool isItemSelling = m_pkMyShop->IsSellingItem(GetInventoryItem(i)->GetID());
			if (isItemSelling)
				continue;
		}

		if (count >= GetInventoryItem(i)->GetCount())
		{
			count -= GetInventoryItem(i)->GetCount();
			GetInventoryItem(i)->SetCount(0);

			if (0 == count)
				return;
		}
		else
		{
			GetInventoryItem(i)->SetCount(GetInventoryItem(i)->GetCount() - count);
			return;
		}
	}
	
	for (UINT i = 0; i < DRAGON_SOUL_INVENTORY_MAX_NUM; ++i)
	{
		if (NULL == GetDragonSoulItem(i))
			continue;

		if (GetDragonSoulItem(i)->GetType() != type)
			continue;

		if (count >= GetDragonSoulItem(i)->GetCount())
		{
			count -= GetDragonSoulItem(i)->GetCount();
			GetDragonSoulItem(i)->SetCount(0);

			if (0 == count)
				return;
		}
		else
		{
			GetDragonSoulItem(i)->SetCount(GetInventoryItem(i)->GetCount() - count);
			return;
		}
	}
	
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
	for (UINT i = SKILL_BOOK_INVENTORY_SLOT_START; i < COSTUME_INVENTORY_SLOT_END; ++i)
	{
		if (NULL == GetInventoryItem(i))
			continue;

		if (GetInventoryItem(i)->GetType() != type)
			continue;

		// °³ÀÎ »óÁ¡¿¡ µî·ÏµÈ ¹°°ÇÀÌ¸é ³Ñ¾î°£´Ù. (°³ÀÎ »óÁ¡¿¡¼­ ÆÇ¸ÅµÉ¶§ ÀÌ ºÎºÐÀ¸·Î µé¾î¿Ã °æ¿ì ¹®Á¦!)
		if (m_pkMyShop)
		{
			bool isItemSelling = m_pkMyShop->IsSellingItem(GetInventoryItem(i)->GetID());
			if (isItemSelling)
				continue;
		}

		if (count >= GetInventoryItem(i)->GetCount())
		{
			count -= GetInventoryItem(i)->GetCount();
			GetInventoryItem(i)->SetCount(0);

			if (0 == count)
				return;
		}
		else
		{
			GetInventoryItem(i)->SetCount(GetInventoryItem(i)->GetCount() - count);
			return;
		}
	}
#endif
}

// void CHARACTER::CheckDragonSoulFragment()
// {
    // DWORD dwTotalCount = CountSpecifyItem(30270);
    // DWORD dwCorAdd = dwTotalCount / 10;
    // DWORD dwRemove = dwCorAdd * 10;
    // if (dwCorAdd > 0)
    // {
        // RemoveSpecifyItem(30270, dwRemove);
        // AutoGiveItem(50255, dwCorAdd);
    // }
// }

void CHARACTER::CheckDragonSoulFragment()
{
    DWORD dwTotalCount = CountSpecifyItem(30270);
    DWORD dwCorAdd = dwTotalCount / 10;
    DWORD dwRemove = dwCorAdd * 10;

    int eyeLeft = GetQuestFlag("dragon_soul.eye_left");
    if (eyeLeft <= 0)
        return;

    if (dwCorAdd > 0)
    {
        RemoveSpecifyItem(30270, dwRemove);
        AutoGiveItem(50255, dwCorAdd);

        eyeLeft -= dwCorAdd;
        if (eyeLeft < 0)
            eyeLeft = 0;

        SetQuestFlag("dragon_soul.eye_left", eyeLeft);

        if (eyeLeft == 0)
        {
            ChatPacket(CHAT_TYPE_INFO, "Il n'y a plus de fragments de pierre-dragon.");
        }
    }
}

void CHARACTER::AutoGiveItem(LPITEM item, bool longOwnerShip)
{
	if (NULL == item)
	{
		sys_err ("NULL point.");
		return;
	}
	if (item->GetOwner())
	{
		sys_err ("item %d 's owner exists!",item->GetID());
		return;
	}

	int cell;
	if (item->IsDragonSoul())
	{
		cell = GetEmptyDragonSoulInventory(item);
	}
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
	else if (item->IsSkillBook())
	{
		cell = GetEmptySkillBookInventory(item->GetSize());
	}
	else if (item->IsUpgradeItem())
	{
		cell = GetEmptyUpgradeItemsInventory(item->GetSize());
	}
	else if (item->IsStone())
	{
		cell = GetEmptyStoneInventory(item->GetSize());
	}
	else if (item->IsGiftBox())
	{
		cell = GetEmptyGiftBoxInventory(item->GetSize());
	}
	else if (item->IsEnchant())
	{
		cell = GetEmptyEnchantInventory(item->GetSize());
	}
	else if (item->IsCostume())
	{
		cell = GetEmptyCostumeInventory(item->GetSize());
	}
#endif
	else
	{
		cell = GetEmptyInventory (item->GetSize());
	}

	if (cell != -1)
	{
		if (item->IsDragonSoul())
			item->AddToCharacter(this, TItemPos(DRAGON_SOUL_INVENTORY, cell));
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
		else if (item->IsSkillBook())
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));
		else if (item->IsUpgradeItem())
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));
		else if (item->IsStone())
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));
		else if (item->IsGiftBox())
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));
		else if (item->IsEnchant())
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));
		else if (item->IsCostume())
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));
#endif
		else
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));

		LogManager::instance().ItemLog(this, item, "SYSTEM", item->GetName());

		if (item->GetType() == ITEM_USE && item->GetSubType() == USE_POTION)
		{
			TQuickslot * pSlot;

			if (GetQuickslot(0, &pSlot) && pSlot->type == QUICKSLOT_TYPE_NONE)
			{
				TQuickslot slot;
				slot.type = QUICKSLOT_TYPE_ITEM;
				slot.pos = cell;
				SetQuickslot(0, slot);
			}
		}
	}
	else
	{
		item->AddToGround (GetMapIndex(), GetXYZ());
		item->StartDestroyEvent();

		if (longOwnerShip)
			item->SetOwnership (this, 300);
		else
			item->SetOwnership (this, 60);
		LogManager::instance().ItemLog(this, item, "SYSTEM_DROP", item->GetName());
	}
}

LPITEM CHARACTER::AutoGiveItem(DWORD dwItemVnum, WORD bCount, int iRarePct, bool bMsg)
{
	TItemTable * p = ITEM_MANAGER::instance().GetTable(dwItemVnum);

	if (!p)
		return NULL;

	DBManager::instance().SendMoneyLog(MONEY_LOG_DROP, dwItemVnum, bCount);


	if (p->dwFlags & ITEM_FLAG_STACKABLE && p->bType != ITEM_BLEND) 
	{

		for (int i = 0; i < INVENTORY_MAX_NUM; ++i)
		{
			LPITEM item = GetInventoryItem(i);

			if (!item)
				continue;

			if (item->GetVnum() == dwItemVnum && FN_check_item_socket(item))
			{
				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (bCount < p->alValues[1])
						bCount = p->alValues[1];
				}

				WORD bCount2 = MIN(ITEM_MAX_COUNT - item->GetCount(), bCount);
				bCount -= bCount2;

				item->SetCount(item->GetCount() + bCount2);

				if (bCount == 0)
				{
					if (bMsg)
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s"), item->GetName());

					return item;
				}
			}
		}

#if defined(__SPECIAL_INVENTORY_SYSTEM__)
		for (int i = SKILL_BOOK_INVENTORY_SLOT_START; i < SKILL_BOOK_INVENTORY_SLOT_END; ++i)
		{
			LPITEM item = GetSkillBookInventoryItem(i);

			if (!item)
				continue;

			if (item->GetVnum() == dwItemVnum && FN_check_item_socket(item))
			{
				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (bCount < p->alValues[1])
						bCount = p->alValues[1];
				}

				WORD bCount2 = MIN(gMaxItemCount - item->GetCount(), bCount);
				bCount -= bCount2;

				item->SetCount(item->GetCount() + bCount2);

				if (bCount == 0)
				{
					if (bMsg)
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s"), item->GetName());
					return item;
				}
			}
		}

		for (int i = UPGRADE_ITEMS_INVENTORY_SLOT_START; i < UPGRADE_ITEMS_INVENTORY_SLOT_END; ++i)
		{
			LPITEM item = GetUpgradeItemsInventoryItem(i);

			if (!item)
				continue;

			if (item->GetVnum() == dwItemVnum && FN_check_item_socket(item))
			{
				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (bCount < p->alValues[1])
						bCount = p->alValues[1];
				}

				WORD bCount2 = MIN(gMaxItemCount - item->GetCount(), bCount);
				bCount -= bCount2;

				item->SetCount(item->GetCount() + bCount2);

				if (bCount == 0)
				{
					if (bMsg)
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s"), item->GetName());


					return item;
				}
			}
		}

		for (int i = STONE_INVENTORY_SLOT_START; i < STONE_INVENTORY_SLOT_END; ++i)
		{
			LPITEM item = GetStoneInventoryItem(i);

			if (!item)
				continue;

			if (item->GetVnum() == dwItemVnum && FN_check_item_socket(item))
			{
				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (bCount < p->alValues[1])
						bCount = p->alValues[1];
				}

				WORD bCount2 = MIN(gMaxItemCount - item->GetCount(), bCount);
				bCount -= bCount2;

				item->SetCount(item->GetCount() + bCount2);

				if (bCount == 0)
				{
					if (bMsg)

						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s"), item->GetName());


					return item;
				}
			}
		}

		for (int i = GIFT_BOX_INVENTORY_SLOT_START; i < GIFT_BOX_INVENTORY_SLOT_END; ++i)
		{
			LPITEM item = GetGiftBoxInventoryItem(i);

			if (!item)
				continue;

			if (item->GetVnum() == dwItemVnum && FN_check_item_socket(item))
			{

				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (bCount < p->alValues[1])
						bCount = p->alValues[1];
				}

				WORD bCount2 = MIN(gMaxItemCount - item->GetCount(), bCount);
				bCount -= bCount2;

				item->SetCount(item->GetCount() + bCount2);

				if (bCount == 0)
				{
					if (bMsg)

						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s"), item->GetName());

					return item;
				}
			}
		}

		for (int i = ENCHANT_INVENTORY_SLOT_START; i < ENCHANT_INVENTORY_SLOT_END; ++i)
		{
			LPITEM item = GetEnchantInventoryItem(i);

			if (!item)
				continue;

			if (item->GetVnum() == dwItemVnum && FN_check_item_socket(item))
			{
				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (bCount < p->alValues[1])
						bCount = p->alValues[1];
				}

				WORD bCount2 = MIN(gMaxItemCount - item->GetCount(), bCount);
				bCount -= bCount2;

				item->SetCount(item->GetCount() + bCount2);

				if (bCount == 0)
				{
					if (bMsg)

						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s"), item->GetName());


					return item;
				}
			}
		}

		for (int i = COSTUME_INVENTORY_SLOT_START; i < COSTUME_INVENTORY_SLOT_END; ++i)
		{
			LPITEM item = GetCostumeInventoryItem(i);

			if (!item)
				continue;

			if (item->GetVnum() == dwItemVnum && FN_check_item_socket(item))
			{
				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (bCount < p->alValues[1])
						bCount = p->alValues[1];
				}

				WORD bCount2 = MIN(gMaxItemCount - item->GetCount(), bCount);
				bCount -= bCount2;

				item->SetCount(item->GetCount() + bCount2);

				if (bCount == 0)
				{
					if (bMsg)

						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s"), item->GetName());


					return item;
				}
			}
		}
#endif
	}
	
	LPITEM item = ITEM_MANAGER::instance().CreateItem(dwItemVnum, bCount, 0, true);

	if (!item)
	{
		sys_err("cannot create item by vnum %u (name: %s)", dwItemVnum, GetName());
		return NULL;
	}

	if (item->GetType() == ITEM_BLEND)
	{
		for (int i=0; i < INVENTORY_MAX_NUM; i++)
		{
			LPITEM inv_item = GetInventoryItem(i);

			if (inv_item == NULL) continue;

			if (inv_item->GetType() == ITEM_BLEND)
			{
				if (inv_item->GetVnum() == item->GetVnum() && !inv_item->IsActive())
				{
					if (inv_item->GetSocket(0) == item->GetSocket(0) &&
							inv_item->GetSocket(1) == item->GetSocket(1) &&
							inv_item->GetSocket(2) == item->GetSocket(2) &&
							inv_item->GetCount() < ITEM_MAX_COUNT)
					{
						inv_item->SetCount(inv_item->GetCount() + item->GetCount());
						return inv_item;
					}
				}
			}
		}
	}

	int iEmptyCell;
	if (item->IsDragonSoul())
		iEmptyCell = GetEmptyDragonSoulInventory(item);
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
	else if (item->IsSkillBook())
		iEmptyCell = GetEmptySkillBookInventory(item->GetSize());
	else if (item->IsUpgradeItem())
		iEmptyCell = GetEmptyUpgradeItemsInventory(item->GetSize());
	else if (item->IsStone())
		iEmptyCell = GetEmptyStoneInventory(item->GetSize());
	else if (item->IsGiftBox())
		iEmptyCell = GetEmptyGiftBoxInventory(item->GetSize());
	else if (item->IsEnchant())
		iEmptyCell = GetEmptyEnchantInventory(item->GetSize());
	else if (item->IsCostume())
		iEmptyCell = GetEmptyCostumeInventory(item->GetSize());
#endif
	else
		iEmptyCell = GetEmptyInventory(item->GetSize());

	if (iEmptyCell != -1)
	{

		if (bMsg)
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛ È¹µæ: %s"), item->GetName());

		if (item->IsDragonSoul())
			item->AddToCharacter(this, TItemPos(DRAGON_SOUL_INVENTORY, iEmptyCell));
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
		else if (item->IsSkillBook())
			item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
		else if (item->IsUpgradeItem())
			item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
		else if (item->IsStone())
			item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
		else if (item->IsGiftBox())
			item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
		else if (item->IsEnchant())
			item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
		else if (item->IsCostume())
			item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
#endif
		else
			item->AddToCharacter(this, TItemPos(INVENTORY, iEmptyCell));
		LogManager::instance().ItemLog(this, item, "SYSTEM", item->GetName());

		if (item->GetType() == ITEM_USE && item->GetSubType() == USE_POTION)
		{
			TQuickslot * pSlot;

			if (GetQuickslot(0, &pSlot) && pSlot->type == QUICKSLOT_TYPE_NONE)
			{
				TQuickslot slot;
				slot.type = QUICKSLOT_TYPE_ITEM;
				slot.pos = iEmptyCell;
				SetQuickslot(0, slot);
			}
		}
	}
	else
	{

		item->AddToGround(GetMapIndex(), GetXYZ());
		item->StartDestroyEvent();
		// Dans le cas d'un objet avec le flag "anti-drop",
		// s'il est drop et qu'il n'a pas de propriétaire visible dans les environs,
		// il sera automatiquement détruit après un certain temps (300 secondes).
		if (IS_SET(item->GetAntiFlag(), ITEM_ANTIFLAG_DROP))
			item->SetOwnership(this, 300);
		else
			item->SetOwnership(this, 60);
		LogManager::instance().ItemLog(this, item, "SYSTEM_DROP", item->GetName());
	}

	sys_log(0, 
		"7: %d %d", dwItemVnum, bCount);
	return item;
}

bool CHARACTER::GiveItem(LPCHARACTER victim, TItemPos Cell)
{
	if (!CanHandleItem())
		return false;

	LPITEM item = GetItem(Cell);

	if (item && !item->IsExchanging())
	{
		if (victim->CanReceiveItem(this, item))
		{
			victim->ReceiveItem(this, item);
			return true;
		}
	}

	return false;
}

bool CHARACTER::CanReceiveItem(LPCHARACTER from, LPITEM item) const
{
	if (IsPC())
		return false;

	// TOO_LONG_DISTANCE_EXCHANGE_BUG_FIX
	if (DISTANCE_APPROX(GetX() - from->GetX(), GetY() - from->GetY()) > 2000)
		return false;
	// END_OF_TOO_LONG_DISTANCE_EXCHANGE_BUG_FIX

	switch (GetRaceNum())
	{
		case fishing::CAMPFIRE_MOB:
			if (item->GetType() == ITEM_FISH && 
					(item->GetSubType() == FISH_ALIVE || item->GetSubType() == FISH_DEAD))
				return true;
			break;

		case fishing::FISHER_MOB:
			if (item->GetType() == ITEM_ROD)
				return true;
			break;

			// BUILDING_NPC
		case BLACKSMITH_WEAPON_MOB:
		case DEVILTOWER_BLACKSMITH_WEAPON_MOB:
			if (item->GetType() == ITEM_WEAPON && 
					item->GetRefinedVnum())
				return true;
			else
				return false;
			break;

		case BLACKSMITH_ARMOR_MOB:
		case DEVILTOWER_BLACKSMITH_ARMOR_MOB:
			if (item->GetType() == ITEM_ARMOR && 
					(item->GetSubType() == ARMOR_BODY || item->GetSubType() == ARMOR_SHIELD || item->GetSubType() == ARMOR_HEAD) &&
					item->GetRefinedVnum())
				return true;
			else
				return false;
			break;

		case BLACKSMITH_ACCESSORY_MOB:
		case DEVILTOWER_BLACKSMITH_ACCESSORY_MOB:
			if (item->GetType() == ITEM_ARMOR &&
					!(item->GetSubType() == ARMOR_BODY || item->GetSubType() == ARMOR_SHIELD || item->GetSubType() == ARMOR_HEAD) &&
					item->GetRefinedVnum())
				return true;
			else
				return false;
			break;
			// END_OF_BUILDING_NPC

		case BLACKSMITH_MOB:
			if (item->GetRefinedVnum() && item->GetRefineSet() < 500)
			{
				return true;
			}
			else
			{
				return false;
			}

		case BLACKSMITH2_MOB:
			if (item->GetRefineSet() >= 500 && item->GetRefineSet() < 800)
			{
				return true;
			}
			else
			{
				return false;
			}

		case ALCHEMIST_MOB:
			if (item->GetRefinedVnum())
				return true;
			break;

		case 20101:
		case 20102:
		case 20103:
			// ÃÊ±Þ ¸»
			if (item->GetVnum() == ITEM_REVIVE_HORSE_1)
			{
				if (!IsDead())
				{
					from->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Á×Áö ¾ÊÀº ¸»¿¡°Ô ¼±ÃÊ¸¦ ¸ÔÀÏ ¼ö ¾ø½À´Ï´Ù."));
					return false;
				}
				return true;
			}
			else if (item->GetVnum() == ITEM_HORSE_FOOD_1)
			{
				if (IsDead())
				{
					from->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Á×Àº ¸»¿¡°Ô »ç·á¸¦ ¸ÔÀÏ ¼ö ¾ø½À´Ï´Ù."));
					return false;
				}
				return true;
			}
			else if (item->GetVnum() == ITEM_HORSE_FOOD_2 || item->GetVnum() == ITEM_HORSE_FOOD_3)
			{
				return false;
			}
			break;
		case 20104:
		case 20105:
		case 20106:
			// Áß±Þ ¸»
			if (item->GetVnum() == ITEM_REVIVE_HORSE_2)
			{
				if (!IsDead())
				{
					from->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Á×Áö ¾ÊÀº ¸»¿¡°Ô ¼±ÃÊ¸¦ ¸ÔÀÏ ¼ö ¾ø½À´Ï´Ù."));
					return false;
				}
				return true;
			}
			else if (item->GetVnum() == ITEM_HORSE_FOOD_2)
			{
				if (IsDead())
				{
					from->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Á×Àº ¸»¿¡°Ô »ç·á¸¦ ¸ÔÀÏ ¼ö ¾ø½À´Ï´Ù."));
					return false;
				}
				return true;
			}
			else if (item->GetVnum() == ITEM_HORSE_FOOD_1 || item->GetVnum() == ITEM_HORSE_FOOD_3)
			{
				return false;
			}
			break;
		case 20107:
		case 20108:
		case 20109:
			// °í±Þ ¸»
			if (item->GetVnum() == ITEM_REVIVE_HORSE_3)
			{
				if (!IsDead())
				{
					from->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Á×Áö ¾ÊÀº ¸»¿¡°Ô ¼±ÃÊ¸¦ ¸ÔÀÏ ¼ö ¾ø½À´Ï´Ù."));
					return false;
				}
				return true;
			}
			else if (item->GetVnum() == ITEM_HORSE_FOOD_3)
			{
				if (IsDead())
				{
					from->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Á×Àº ¸»¿¡°Ô »ç·á¸¦ ¸ÔÀÏ ¼ö ¾ø½À´Ï´Ù."));
					return false;
				}
				return true;
			}
			else if (item->GetVnum() == ITEM_HORSE_FOOD_1 || item->GetVnum() == ITEM_HORSE_FOOD_2)
			{
				return false;
			}
			break;
	}

	//if (IS_SET(item->GetFlag(), ITEM_FLAG_QUEST_GIVE))
	{
		return true;
	}

	return false;
}

void CHARACTER::ReceiveItem(LPCHARACTER from, LPITEM item)
{
	if (IsPC())
		return;

	switch (GetRaceNum())
	{
		case fishing::CAMPFIRE_MOB:
			if (item->GetType() == ITEM_FISH && (item->GetSubType() == FISH_ALIVE || item->GetSubType() == FISH_DEAD))
				fishing::Grill(from, item);
			else
			{
				// TAKE_ITEM_BUG_FIX
				from->SetQuestNPCID(GetVID());
				// END_OF_TAKE_ITEM_BUG_FIX
				quest::CQuestManager::instance().TakeItem(from->GetPlayerID(), GetRaceNum(), item);
			}
			break;

			// DEVILTOWER_NPC 
		case DEVILTOWER_BLACKSMITH_WEAPON_MOB:
		case DEVILTOWER_BLACKSMITH_ARMOR_MOB:
		case DEVILTOWER_BLACKSMITH_ACCESSORY_MOB:
			if (item->GetRefinedVnum() != 0 && item->GetRefineSet() != 0 && item->GetRefineSet() < 500 && item->GetLevelLimit() <= 75)
			{
				from->SetRefineNPC(this);
				from->RefineInformation(item->GetCell(), REFINE_TYPE_MONEY_ONLY);
			}
			else
			{
				from->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ ¾ÆÀÌÅÛÀº °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù."));
			}
			break;
			// END_OF_DEVILTOWER_NPC

		case BLACKSMITH_MOB:
		case BLACKSMITH2_MOB:
		case BLACKSMITH_WEAPON_MOB:
		case BLACKSMITH_ARMOR_MOB:
		case BLACKSMITH_ACCESSORY_MOB:
			if (item->GetRefinedVnum())
			{
				from->SetRefineNPC(this);
				from->RefineInformation(item->GetCell(), REFINE_TYPE_NORMAL);
			}
			else
			{
				from->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ ¾ÆÀÌÅÛÀº °³·®ÇÒ ¼ö ¾ø½À´Ï´Ù."));
			}
			break;

		case 20101:
		case 20102:
		case 20103:
		case 20104:
		case 20105:
		case 20106:
		case 20107:
		case 20108:
		case 20109:
			if (item->GetVnum() == ITEM_REVIVE_HORSE_1 ||
					item->GetVnum() == ITEM_REVIVE_HORSE_2 ||
					item->GetVnum() == ITEM_REVIVE_HORSE_3)
			{
				from->ReviveHorse();
				item->SetCount(item->GetCount()-1);
				from->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸»¿¡°Ô ¼±ÃÊ¸¦ ÁÖ¾ú½À´Ï´Ù."));
			}
			else if (item->GetVnum() == ITEM_HORSE_FOOD_1 ||
					item->GetVnum() == ITEM_HORSE_FOOD_2 ||
					item->GetVnum() == ITEM_HORSE_FOOD_3)
			{
				from->FeedHorse();
				from->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¸»¿¡°Ô »ç·á¸¦ ÁÖ¾ú½À´Ï´Ù."));
				item->SetCount(item->GetCount()-1);
				EffectPacket(SE_HPUP_RED);
			}
			break;

		default:
			sys_log(0, "TakeItem %s %d %s", from->GetName(), GetRaceNum(), item->GetName());
			from->SetQuestNPCID(GetVID());
			quest::CQuestManager::instance().TakeItem(from->GetPlayerID(), GetRaceNum(), item);
			break;
	}
}

bool CHARACTER::IsEquipUniqueItem(DWORD dwItemVnum) const
{
	{
		LPITEM u = GetWear(WEAR_UNIQUE1);

		if (u && u->GetVnum() == dwItemVnum)
			return true;
	}

	{
		LPITEM u = GetWear(WEAR_UNIQUE2);

		if (u && u->GetVnum() == dwItemVnum)
			return true;
	}

	// ¾ð¾î¹ÝÁöÀÎ °æ¿ì ¾ð¾î¹ÝÁö(°ßº») ÀÎÁöµµ Ã¼Å©ÇÑ´Ù.
	if (dwItemVnum == UNIQUE_ITEM_RING_OF_LANGUAGE)
		return IsEquipUniqueItem(UNIQUE_ITEM_RING_OF_LANGUAGE_SAMPLE);

	return false;
}

// CHECK_UNIQUE_GROUP
bool CHARACTER::IsEquipUniqueGroup(DWORD dwGroupVnum) const
{
	{
		LPITEM u = GetWear(WEAR_UNIQUE1);

		if (u && u->GetSpecialGroup() == (int) dwGroupVnum)
			return true;
	}

	{
		LPITEM u = GetWear(WEAR_UNIQUE2);

		if (u && u->GetSpecialGroup() == (int) dwGroupVnum)
			return true;
	}

	return false;
}
// END_OF_CHECK_UNIQUE_GROUP

void CHARACTER::SetRefineMode(int iAdditionalCell)
{
	m_iRefineAdditionalCell = iAdditionalCell;
	m_bUnderRefine = true;
}

void CHARACTER::ClearRefineMode()
{
	m_bUnderRefine = false;
	SetRefineNPC( NULL );
}

bool CHARACTER::GiveItemFromSpecialItemGroup(DWORD dwGroupNum, std::vector<DWORD> &dwItemVnums, 
											std::vector<DWORD> &dwItemCounts, std::vector <LPITEM> &item_gets, int &count)
{
	const CSpecialItemGroup* pGroup = ITEM_MANAGER::instance().GetSpecialItemGroup(dwGroupNum);

	if (!pGroup)
	{
		sys_err("cannot find special item group %d", dwGroupNum);
		return false;
	}

	std::vector <int> idxes;
	int n = pGroup->GetMultiIndex(idxes);

	bool bSuccess;

	for (int i = 0; i < n; i++)
	{
		bSuccess = false;
		int idx = idxes[i];
		DWORD dwVnum = pGroup->GetVnum(idx);
		DWORD dbCount = pGroup->GetCount(idx);
		int	iRarePct = pGroup->GetRarePct(idx);
		LPITEM item_get = NULL;
		switch (dwVnum)
		{
			case CSpecialItemGroup::GOLD:
				PointChange(POINT_GOLD, dbCount);
				LogManager::instance().CharLog(this, dbCount, "TREASURE_GOLD", "");

				bSuccess = true;
				break;
			case CSpecialItemGroup::GEM:
				PointChange(POINT_GEM, dbCount);
				LogManager::instance().CharLog(this, dbCount, "TREASURE_GEM", "");

				bSuccess = true;
				break;
			case CSpecialItemGroup::EXP:
				{
					PointChange(POINT_EXP, dbCount);
					LogManager::instance().CharLog(this, dbCount, "TREASURE_EXP", "");

					bSuccess = true;
				}
				break;

			case CSpecialItemGroup::MOB:
				{
					sys_log(0, "CSpecialItemGroup::MOB %d", dbCount);
					int x = GetX() + number(-500, 500);
					int y = GetY() + number(-500, 500);

					LPCHARACTER ch = CHARACTER_MANAGER::instance().SpawnMob(dbCount, GetMapIndex(), x, y, 0, true, -1);
					if (ch)
						ch->SetAggressive();
					bSuccess = true;
				}
				break;
			case CSpecialItemGroup::SLOW:
				{
					sys_log(0, "CSpecialItemGroup::SLOW %d", -(int)dbCount);
					AddAffect(AFFECT_SLOW, POINT_MOV_SPEED, -(int)dbCount, AFF_SLOW, 300, 0, true);
					bSuccess = true;
				}
				break;
			case CSpecialItemGroup::DRAIN_HP:
				{
					int iDropHP = GetMaxHP()*dbCount/100;
					sys_log(0, "CSpecialItemGroup::DRAIN_HP %d", -iDropHP);
					iDropHP = MIN(iDropHP, GetHP()-1);
					sys_log(0, "CSpecialItemGroup::DRAIN_HP %d", -iDropHP);
					PointChange(POINT_HP, -iDropHP);
					bSuccess = true;
				}
				break;
			case CSpecialItemGroup::POISON:
				{
					AttackedByPoison(NULL);
					bSuccess = true;
				}
				break;

			case CSpecialItemGroup::MOB_GROUP:
				{
					int sx = GetX() - number(300, 500);
					int sy = GetY() - number(300, 500);
					int ex = GetX() + number(300, 500);
					int ey = GetY() + number(300, 500);
					CHARACTER_MANAGER::instance().SpawnGroup(dbCount, GetMapIndex(), sx, sy, ex, ey, NULL, true);

					bSuccess = true;
				}
				break;
			default:
				{
					item_get = AutoGiveItem(dwVnum, dbCount, iRarePct);

					if (item_get)
					{
						bSuccess = true;
					}
				}
				break;
		}
	
		if (bSuccess)
		{
			dwItemVnums.push_back(dwVnum);
			dwItemCounts.push_back(dbCount);
			item_gets.push_back(item_get);
			count++;

		}
		else
		{
			return false;
		}
	}
	return bSuccess;
}

// NEW_HAIR_STYLE_ADD
bool CHARACTER::ItemProcess_Hair(LPITEM item, int iDestCell)
{
	if (item->CheckItemUseLevel(GetLevel()) == false)
	{
		// ·¹º§ Á¦ÇÑ¿¡ °É¸²
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÁ÷ ÀÌ ¸Ó¸®¸¦ »ç¿ëÇÒ ¼ö ¾ø´Â ·¹º§ÀÔ´Ï´Ù."));
		return false;
	}

	DWORD hair = item->GetVnum();

	switch (GetJob())
	{
		case JOB_WARRIOR :
			hair -= 72000; // 73001 - 72000 = 1001 ºÎÅÍ Çì¾î ¹øÈ£ ½ÃÀÛ
			break;

		case JOB_ASSASSIN :
			hair -= 71250;
			break;

		case JOB_SURA :
			hair -= 70500;
			break;

		case JOB_SHAMAN :
			hair -= 69750;
			break;

		default :
			return false;
			break;
	}

	if (hair == GetPart(PART_HAIR))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("µ¿ÀÏÇÑ ¸Ó¸® ½ºÅ¸ÀÏ·Î´Â ±³Ã¼ÇÒ ¼ö ¾ø½À´Ï´Ù."));
		return true;
	}

	item->SetCount(item->GetCount() - 1);

	SetPart(PART_HAIR, hair);
	UpdatePacket();

	return true;
}
// END_NEW_HAIR_STYLE_ADD

bool CHARACTER::ItemProcess_Polymorph(LPITEM item)
{
	if (IsPolymorphed())
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("ÀÌ¹Ì µÐ°©ÁßÀÎ »óÅÂÀÔ´Ï´Ù."));
		return false;
	}

	if (true == IsRiding())
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("µÐ°©ÇÒ ¼ö ¾ø´Â »óÅÂÀÔ´Ï´Ù."));
		return false;
	}

	DWORD dwVnum = item->GetSocket(0);

	if (dwVnum == 0)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Àß¸øµÈ µÐ°© ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
		item->SetCount(item->GetCount()-1);
		return false;
	}

	const CMob* pMob = CMobManager::instance().Get(dwVnum);

	if (pMob == NULL)
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Àß¸øµÈ µÐ°© ¾ÆÀÌÅÛÀÔ´Ï´Ù."));
		item->SetCount(item->GetCount()-1);
		return false;
	}

	switch (item->GetVnum())
	{
		case 70104 :
		case 70105 :
		case 70106 :
		case 70107 :
		case 71093 :
			{
				// µÐ°©±¸ Ã³¸®
				sys_log(0, "USE_POLYMORPH_BALL PID(%d) vnum(%d)", GetPlayerID(), dwVnum);

				// ·¹º§ Á¦ÇÑ Ã¼Å©
				int iPolymorphLevelLimit = MAX(0, 20 - GetLevel() * 3 / 10);
				if (pMob->m_table.bLevel >= GetLevel() + iPolymorphLevelLimit)
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("³ªº¸´Ù ³Ê¹« ³ôÀº ·¹º§ÀÇ ¸ó½ºÅÍ·Î´Â º¯½Å ÇÒ ¼ö ¾ø½À´Ï´Ù."));
					return false;
				}

				int iDuration = GetSkillLevel(POLYMORPH_SKILL_ID) == 0 ? 5 : (5 + (5 + GetSkillLevel(POLYMORPH_SKILL_ID)/40 * 25));
				iDuration *= 60;

				DWORD dwBonus = 0;
				
				if (true == LC_IsYMIR() || true == LC_IsKorea())
				{
					dwBonus = GetSkillLevel(POLYMORPH_SKILL_ID) + 60;
				}
				else
				{
					dwBonus = (2 + GetSkillLevel(POLYMORPH_SKILL_ID)/40) * 100;
				}

				AddAffect(AFFECT_POLYMORPH, POINT_POLYMORPH, dwVnum, AFF_POLYMORPH, iDuration, 0, true);
				AddAffect(AFFECT_POLYMORPH, POINT_ATT_BONUS, dwBonus, AFF_POLYMORPH, iDuration, 0, false);
				
				item->SetCount(item->GetCount()-1);
			}
			break;

		case 50322:
			{
				// º¸·ù

				// µÐ°©¼­ Ã³¸®
				// ¼ÒÄÏ0                ¼ÒÄÏ1           ¼ÒÄÏ2   
				// µÐ°©ÇÒ ¸ó½ºÅÍ ¹øÈ£   ¼ö·ÃÁ¤µµ        µÐ°©¼­ ·¹º§
				sys_log(0, "USE_POLYMORPH_BOOK: %s(%u) vnum(%u)", GetName(), GetPlayerID(), dwVnum);

				if (CPolymorphUtils::instance().PolymorphCharacter(this, item, pMob) == true)
				{
					CPolymorphUtils::instance().UpdateBookPracticeGrade(this, item);
				}
				else
				{
				}
			}
			break;

		default :
			sys_err("POLYMORPH invalid item passed PID(%d) vnum(%d)", GetPlayerID(), item->GetOriginalVnum());
			return false;
	}

	return true;
}

bool CHARACTER::CanDoCube() const
{
	if (m_bIsObserver)	return false;
	if (GetShop())		return false;
	if (GetMyShop())	return false;
	if (m_bUnderRefine)	return false;
	if (IsWarping())	return false;
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
	if (IsChangeLookOpen()) return false;
#endif	
	return true;
}

bool CHARACTER::UnEquipSpecialRideUniqueItem()
{
	LPITEM Unique1 = GetWear(WEAR_UNIQUE1);
	LPITEM Unique2 = GetWear(WEAR_UNIQUE2);

	if( NULL != Unique1 )
	{
		if( UNIQUE_GROUP_SPECIAL_RIDE == Unique1->GetSpecialGroup() )
		{
			return UnequipItem(Unique1);
		}
	}

	if( NULL != Unique2 )
	{
		if( UNIQUE_GROUP_SPECIAL_RIDE == Unique2->GetSpecialGroup() )
		{
			return UnequipItem(Unique2);
		}
	}

	return true;
}

void CHARACTER::AutoRecoveryItemProcess(const EAffectTypes type)
{
	if (true == IsDead() || true == IsStun())
		return;

	if (false == IsPC())
		return;

	if (AFFECT_AUTO_HP_RECOVERY != type && AFFECT_AUTO_SP_RECOVERY != type)
		return;

	if (NULL != FindAffect(AFFECT_STUN))
		return;
	
	if (GetMapIndex() == 192 && type != AFFECT_AUTO_SP_RECOVERY)
		return;

	{
		const DWORD stunSkills[] = { SKILL_TANHWAN, SKILL_GEOMPUNG, SKILL_BYEURAK, SKILL_GIGUNG };

		for (size_t i=0 ; i < sizeof(stunSkills)/sizeof(DWORD) ; ++i)
		{
			const CAffect* p = FindAffect(stunSkills[i]);

			if (NULL != p && AFF_STUN == p->dwFlag)
				return;
		}
	}

	const CAffect* pAffect = FindAffect(type);
	const size_t idx_of_amount_of_used = 1;
	const size_t idx_of_amount_of_full = 2;

	if (NULL != pAffect)
	{
		LPITEM pItem = FindItemByID(pAffect->dwFlag);

		if (NULL != pItem && true == pItem->GetSocket(3))
		{
			if (false == CArenaManager::instance().IsArenaMap(GetMapIndex()))
			{
				const long amount_of_used = pItem->GetSocket(idx_of_amount_of_used);
				const long amount_of_full = pItem->GetSocket(idx_of_amount_of_full);
				
				const int32_t avail = amount_of_full - amount_of_used;

				int32_t amount = 0;

				if (AFFECT_AUTO_HP_RECOVERY == type)
				{
					amount = GetMaxHP() - (GetHP() + GetPoint(POINT_HP_RECOVERY));
				}
				else if (AFFECT_AUTO_SP_RECOVERY == type)
				{
					amount = GetMaxSP() - (GetSP() + GetPoint(POINT_SP_RECOVERY));
				}

				if (amount > 0)
				{
					if (pItem->GetVnum() != 72731 && pItem->GetVnum() != 72732)
					{
						if (avail > amount)
						{
							const int pct_of_used = amount_of_used * 100 / amount_of_full;
							const int pct_of_will_used = (amount_of_used + amount) * 100 / amount_of_full;

							bool bLog = false;
							// »ç¿ë·®ÀÇ 10% ´ÜÀ§·Î ·Î±×¸¦ ³²±è
							// (»ç¿ë·®ÀÇ %¿¡¼­, ½ÊÀÇ ÀÚ¸®°¡ ¹Ù²ð ¶§¸¶´Ù ·Î±×¸¦ ³²±è.)
							if ((pct_of_will_used / 10) - (pct_of_used / 10) >= 1)
								bLog = true;
							pItem->SetSocket(idx_of_amount_of_used, amount_of_used + amount, bLog);
						}
						else
						{
							amount = avail;
						
							ITEM_MANAGER::instance().RemoveItem( pItem );
						}
					}

					if (AFFECT_AUTO_HP_RECOVERY == type)
					{
						PointChange( POINT_HP_RECOVERY, amount );
						EffectPacket( SE_AUTO_HPUP );
					}
					else if (AFFECT_AUTO_SP_RECOVERY == type)
					{
						PointChange( POINT_SP_RECOVERY, amount );
						EffectPacket( SE_AUTO_SPUP );
					}
				}
			}
			else
			{
				pItem->Lock(false);
				pItem->SetSocket(3, false);
				RemoveAffect( const_cast<CAffect*>(pAffect) );
			}
		}
		else
		{
			RemoveAffect( const_cast<CAffect*>(pAffect) );
		}
	}
}

bool CHARACTER::IsValidItemPosition(TItemPos Pos) const
{
	BYTE window_type = Pos.window_type;
	WORD cell = Pos.cell;
	
	switch (window_type)
	{
	case RESERVED_WINDOW:
		return false;

	case INVENTORY:
	case EQUIPMENT:
		return cell < (INVENTORY_AND_EQUIP_SLOT_MAX);

	case DRAGON_SOUL_INVENTORY:
		return cell < (DRAGON_SOUL_INVENTORY_MAX_NUM);

	case SAFEBOX:
		if (NULL != m_pkSafebox)
			return m_pkSafebox->IsValidPosition(cell);
		else
			return false;

	case MALL:
		if (NULL != m_pkMall)
			return m_pkMall->IsValidPosition(cell);
		else
			return false;
		
#ifdef __ATTR_SWITCH_SYSTEM__
	case SWITCHBOT:
		return cell < SWITCHBOT_SLOT_COUNT;
#endif
	case BUFFI_INVENTORY:
		return cell < BUFFI_INVENTORY_SLOT_COUNT;
		
	// case RECOVERY_INVENTORY:
		// return cell < RECOVERY_INVENTORY_MAX_NUM;
		
	default:
		return false;
	}
}


// ±ÍÂú¾Æ¼­ ¸¸µç ¸ÅÅ©·Î.. exp°¡ true¸é msg¸¦ Ãâ·ÂÇÏ°í return false ÇÏ´Â ¸ÅÅ©·Î (ÀÏ¹ÝÀûÀÎ verify ¿ëµµ¶ûÀº return ¶§¹®¿¡ ¾à°£ ¹Ý´ë¶ó ÀÌ¸§¶§¹®¿¡ Çò°¥¸± ¼öµµ ÀÖ°Ú´Ù..)
#define VERIFY_MSG(exp, msg)  \
	if (true == (exp)) { \
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT(msg)); \
			return false; \
	}

		
/// ÇöÀç Ä³¸¯ÅÍÀÇ »óÅÂ¸¦ ¹ÙÅÁÀ¸·Î ÁÖ¾îÁø itemÀ» Âø¿ëÇÒ ¼ö ÀÖ´Â Áö È®ÀÎÇÏ°í, ºÒ°¡´É ÇÏ´Ù¸é Ä³¸¯ÅÍ¿¡°Ô ÀÌÀ¯¸¦ ¾Ë·ÁÁÖ´Â ÇÔ¼ö
bool CHARACTER::CanEquipNow(const LPITEM item, const TItemPos& srcCell, const TItemPos& destCell) /*const*/
{
	const TItemTable* itemTable = item->GetProto();

	{
		switch (GetJob())
		{
		case JOB_WARRIOR:
			if (item->GetAntiFlag() & ITEM_ANTIFLAG_WARRIOR)
				return false;
			break;

		case JOB_ASSASSIN:
			if (item->GetAntiFlag() & ITEM_ANTIFLAG_ASSASSIN)
				return false;
			break;

		case JOB_SHAMAN:
			if (item->GetAntiFlag() & ITEM_ANTIFLAG_SHAMAN)
				return false;
			break;

		case JOB_SURA:
			if (item->GetAntiFlag() & ITEM_ANTIFLAG_SURA)
				return false;
			break;

		}
	}

	for (int i = 0; i < ITEM_LIMIT_MAX_NUM; ++i)
	{
		long limit = itemTable->aLimits[i].lValue;
		switch (itemTable->aLimits[i].bType)
		{
			case LIMIT_LEVEL:
				if (GetLevel() < limit)
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("·¹º§ÀÌ ³·¾Æ Âø¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
					return false;
				}
				break;

			case LIMIT_STR:
				if (GetPoint(POINT_ST) < limit)
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("±Ù·ÂÀÌ ³·¾Æ Âø¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
					return false;
				}
				break;

			case LIMIT_INT:
				if (GetPoint(POINT_IQ) < limit)
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Áö´ÉÀÌ ³·¾Æ Âø¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
					return false;
				}
				break;

			case LIMIT_DEX:
				if (GetPoint(POINT_DX) < limit)
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¹ÎÃ¸ÀÌ ³·¾Æ Âø¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
					return false;
				}
				break;

			case LIMIT_CON:
				if (GetPoint(POINT_HT) < limit)
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Ã¼·ÂÀÌ ³·¾Æ Âø¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
					return false;
				}
				break;
		}
	}

	if (item->GetWearFlag() & WEARABLE_UNIQUE)
	{
		if ((GetWear(WEAR_UNIQUE1) && GetWear(WEAR_UNIQUE1)->IsSameSpecialGroup(item)) ||
			(GetWear(WEAR_UNIQUE2) && GetWear(WEAR_UNIQUE2)->IsSameSpecialGroup(item)))
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°°Àº Á¾·ùÀÇ À¯´ÏÅ© ¾ÆÀÌÅÛ µÎ °³¸¦ µ¿½Ã¿¡ ÀåÂøÇÒ ¼ö ¾ø½À´Ï´Ù."));
			return false;
		}

		if (marriage::CManager::instance().IsMarriageUniqueItem(item->GetVnum()) &&
			!marriage::CManager::instance().IsMarried(GetPlayerID()))
		{
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("°áÈ¥ÇÏÁö ¾ÊÀº »óÅÂ¿¡¼­ ¿¹¹°À» Âø¿ëÇÒ ¼ö ¾ø½À´Ï´Ù."));
			return false;
		}

	}

#ifdef ENABLE_DS_SET
	if ((DragonSoul_IsDeckActivated()) && (item->IsDragonSoul())) {
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("DS_DEACTIVATE_REQ"));
		return false;
	}
#endif

	return true;
}

/// ÇöÀç Ä³¸¯ÅÍÀÇ »óÅÂ¸¦ ¹ÙÅÁÀ¸·Î Âø¿ë ÁßÀÎ itemÀ» ¹þÀ» ¼ö ÀÖ´Â Áö È®ÀÎÇÏ°í, ºÒ°¡´É ÇÏ´Ù¸é Ä³¸¯ÅÍ¿¡°Ô ÀÌÀ¯¸¦ ¾Ë·ÁÁÖ´Â ÇÔ¼ö
bool CHARACTER::CanUnequipNow(const LPITEM item, const TItemPos& srcCell, const TItemPos& destCell) /*const*/
{	

	if (ITEM_BELT == item->GetType())
		VERIFY_MSG(CBeltInventoryHelper::IsExistItemInBeltInventory(this), "º§Æ® ÀÎº¥Åä¸®¿¡ ¾ÆÀÌÅÛÀÌ Á¸ÀçÇÏ¸é ÇØÁ¦ÇÒ ¼ö ¾ø½À´Ï´Ù.");

	// ¿µ¿øÈ÷ ÇØÁ¦ÇÒ ¼ö ¾ø´Â ¾ÆÀÌÅÛ
	if (IS_SET(item->GetFlag(), ITEM_FLAG_IRREMOVABLE))
		return false;

	{
		if (item->GetType() == ITEM_WEAPON)
		{
			if (IsAffectFlag(AFF_GWIGUM))
				RemoveAffect(SKILL_GWIGEOM);

			if (IsAffectFlag(AFF_GEOMGYEONG))
				RemoveAffect(SKILL_GEOMKYUNG);
		}
	}
#ifdef ENABLE_DS_SET
	if ((DragonSoul_IsDeckActivated()) && (item->IsDragonSoul())) {
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("DS_DEACTIVATE_REQ"));
		return false;
	}
#endif

	// ¾ÆÀÌÅÛ unequip½Ã ÀÎº¥Åä¸®·Î ¿Å±æ ¶§ ºó ÀÚ¸®°¡ ÀÖ´Â Áö È®ÀÎ
	{
		int pos = -1;

		if (item->IsDragonSoul())
			pos = GetEmptyDragonSoulInventory(item);
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
		else if (item->IsSkillBook())
			pos = GetEmptySkillBookInventory(item->GetSize());
		else if (item->IsUpgradeItem())
			pos = GetEmptyUpgradeItemsInventory(item->GetSize());
		else if (item->IsStone())
			pos = GetEmptyStoneInventory(item->GetSize());
		else if (item->IsGiftBox())
			pos = GetEmptyGiftBoxInventory(item->GetSize());
		else if (item->IsEnchant())
			pos = GetEmptyEnchantInventory(item->GetSize());
		else if (item->IsCostume())
			pos = GetEmptyCostumeInventory(item->GetSize());
#endif
		else
			pos = GetEmptyInventory(item->GetSize());

		VERIFY_MSG( -1 == pos, "¼ÒÁöÇ°¿¡ ºó °ø°£ÀÌ ¾ø½À´Ï´Ù." );
	}
	
	// DWORD dwCurTime = get_dword_time();

	// if (item->GetType() != WEAPON_ARROW 
		// && (dwCurTime - GetLastAttackTime() <= 1500 || dwCurTime - m_dwLastSkillTime <= 1500))
	// {
		// ChatPacket(CHAT_TYPE_INFO, LC_TEXT("?????? ???? ???? ?????? ?? ??????."));
		// return false;
	// }

	return true;
}

bool CHARACTER::MergeItem(LPITEM srcItem, LPITEM dstItem)
{
	if (!srcItem || !dstItem)
		return false;

	if (srcItem->GetType() != dstItem->GetType())
		return false;

	if (!(srcItem->GetFlag() & ITEM_FLAG_MERGEABLE))
		return false;

	if (!(dstItem->GetFlag() & ITEM_FLAG_MERGEABLE))
		return false;

	sys_log(0, "%s: MERGE_ITEM %s (inven %d, cell: %d) -> %s (inven %d, cell: %d)",
		GetName(), srcItem->GetName(), srcItem->GetWindow(), srcItem->GetCell(),
		dstItem->GetName(), dstItem->GetWindow(), dstItem->GetCell());

	if (srcItem->GetSocket(0))
	{
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("MERGE_ITEM_DEACTIVATE_FIRST"));
	}

	switch (srcItem->GetType())
	{
		case ITEM_BLEND:
		{
			const TItemTable* srcProto = srcItem->GetProto();
			BYTE srcApply = srcProto->aApplies[0].bType;

			const TItemTable* dstProto = dstItem->GetProto();
			BYTE dstApply = dstProto->aApplies[0].bType;

			if (srcApply != dstApply)
			{
				ChatPacket(CHAT_TYPE_INFO, LC_TEXT("BLEND_MERGE_DIFFERENT_TYPE"));
				return false;
			}

			dstItem->SetSocket(ITEM_SOCKET_UNIQUE_REMAIN_TIME,
				dstItem->GetSocket(ITEM_SOCKET_UNIQUE_REMAIN_TIME) + srcItem->GetSocket(ITEM_SOCKET_UNIQUE_REMAIN_TIME));
			dstItem->SetSocket(ITEM_SOCKET_REMAIN_SEC,
				dstItem->GetSocket(ITEM_SOCKET_REMAIN_SEC) + srcItem->GetSocket(ITEM_SOCKET_REMAIN_SEC));
		}
		break;

		default:
		{
			sys_log(0, "MergeItem: Unknown type %s %d", srcItem->GetName(), srcItem->GetType());
			return false;
		}
	}

	for (int i = 0; i < ITEM_SOCKET_MAX_NUM; i++)
		srcItem->SetSocket(i, 0);

	srcItem->SetCount(srcItem->GetCount() - 1);
	return true;
}


#ifdef ENABLE_SHOW_CHEST_DROP
bool CHARACTER::OpenChest(LPITEM item, WORD openCount)
{
	if (openCount > item->GetCount())
		openCount = item->GetCount();

	if (openCount > 1000)
		openCount = 1000;

	std::map<DWORD, DWORD> dwItemVnums;
	const WORD openCountCache = openCount;
	if (GiveItemFromSpecialItemGroupNew(item->GetVnum(), openCount))
	{
		if (openCount != 0)
		{
#ifdef __RANKING_SYSTEM__
			SetOpenedChest(GetOpenedChest() + (openCountCache - openCount));
#endif
			ChatPacket(CHAT_TYPE_INFO, LC_TEXT("1096"), (openCountCache - openCount));
			item->SetCount(item->GetCount() - (openCountCache - openCount));
		}
		else
		{
#ifdef __RANKING_SYSTEM__
			SetOpenedChest(GetOpenedChest() + openCountCache);
#endif
			item->SetCount(item->GetCount() - openCountCache);
		}
		return true;
	}
	else
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("976"));
	return false;
}
bool CHARACTER::AutoGiveItemChest(LPITEM item, DWORD& itemCount, std::map<LPITEM, WORD>& vecUpdateItems)
{
	TItemTable * p = ITEM_MANAGER::instance().GetTable(item->GetVnum());

	if (!p)
		return false;

	const DWORD itemMaxCount = 5000;

	int cell;
	if (item->IsDragonSoul())
		cell = GetEmptyDragonSoulInventory(item);
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
	else if (item->IsSkillBook())
		cell = GetEmptySkillBookInventory(item->GetSize());
	else if (item->IsUpgradeItem())
		cell = GetEmptyUpgradeItemsInventory(item->GetSize());
	else if (item->IsStone())
		cell = GetEmptyStoneInventory(item->GetSize());
	else if (item->IsGiftBox())
		cell = GetEmptyGiftBoxInventory(item->GetSize());
	else if (item->IsEnchant())
		cell = GetEmptyEnchantInventory(item->GetSize());
	else if (item->IsCostume())
		cell = GetEmptyCostumeInventory(item->GetSize());
#endif
	else
		cell = GetEmptyInventory(item->GetSize());
	if (cell == -1)
	{
		item->AddToGround(GetMapIndex(), GetXYZ());
		item->StartDestroyEvent();

		if (IS_SET(item->GetAntiFlag(), ITEM_ANTIFLAG_DROP))
			item->SetOwnership(this, 300);
		else
			item->SetOwnership(this, 120);

		// LogManager::instance().ItemLog(this, item, "AUTO_CHEST_DROP", item->GetName());

		return true;
	}

	const DWORD itemVnum = item->GetVnum();
	WORD wCount = item->GetCount();

	if (item->IsStackable() && item->GetType() != ITEM_BLEND)
	{
		for (auto it = vecUpdateItems.begin(); it != vecUpdateItems.end(); ++it)
		{
			LPITEM item2 = it->first;
			if (itemVnum == item2->GetVnum())
			{
				const DWORD item2Count = item2->GetCount();
				const WORD bCount2 = MIN(itemMaxCount - item2Count, wCount);
				if (bCount2 > 0)
				{
					wCount -= bCount2;
					item2->SetCount(item2Count + bCount2);
					if (wCount == 0)
					{
						itemCount = 0;
						return true;
					}
				}
			}
		}
		for (int i = 0; i < INVENTORY_MAX_NUM; ++i)
		{
			LPITEM item2 = GetInventoryItem(i);

			if (!item2)
				continue;

			if (item2->GetVnum() == itemVnum && FN_check_item_socket(item2))
			{
				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (wCount < p->alValues[1])
						wCount = p->alValues[1];
				}

				WORD bCount2 = MIN(ITEM_MAX_COUNT - item2->GetCount(), wCount);
				wCount -= bCount2;

				item2->SetCount(item2->GetCount() + bCount2);

					if (wCount == 0)
					{
						itemCount = 0;
						return true;
					}
			}
		}

#if defined(__SPECIAL_INVENTORY_SYSTEM__)
		for (int i = SKILL_BOOK_INVENTORY_SLOT_START; i < SKILL_BOOK_INVENTORY_SLOT_END; ++i)
		{
			LPITEM item2 = GetSkillBookInventoryItem(i);

			if (!item2)
				continue;

			if (item2->GetVnum() == itemVnum && FN_check_item_socket(item2))
			{
				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (wCount < p->alValues[1])
						wCount = p->alValues[1];
				}

				WORD bCount2 = MIN(gMaxItemCount - item2->GetCount(), wCount);
				wCount -= bCount2;

				item2->SetCount(item2->GetCount() + bCount2);

					if (wCount == 0)
					{
						itemCount = 0;
						return true;
					}
			}
		}

		for (int i = UPGRADE_ITEMS_INVENTORY_SLOT_START; i < UPGRADE_ITEMS_INVENTORY_SLOT_END; ++i)
		{
			LPITEM item2 = GetUpgradeItemsInventoryItem(i);

			if (!item2)
				continue;

			if (item2->GetVnum() == itemVnum && FN_check_item_socket(item2))
			{
				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (wCount < p->alValues[1])
						wCount = p->alValues[1];
				}

				WORD bCount2 = MIN(gMaxItemCount - item2->GetCount(), wCount);
				wCount -= bCount2;

				item2->SetCount(item2->GetCount() + bCount2);

					if (wCount == 0)
					{
						itemCount = 0;
						return true;
					}
			}
		}

		for (int i = STONE_INVENTORY_SLOT_START; i < STONE_INVENTORY_SLOT_END; ++i)
		{
			LPITEM item2 = GetStoneInventoryItem(i);

			if (!item2)
				continue;

			if (item2->GetVnum() == itemVnum && FN_check_item_socket(item2))
			{
				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (wCount < p->alValues[1])
						wCount = p->alValues[1];
				}

				WORD bCount2 = MIN(gMaxItemCount - item2->GetCount(), wCount);
				wCount -= bCount2;

				item2->SetCount(item2->GetCount() + bCount2);

					if (wCount == 0)
					{
						itemCount = 0;
						return true;
					}
			}
		}

		for (int i = GIFT_BOX_INVENTORY_SLOT_START; i < GIFT_BOX_INVENTORY_SLOT_END; ++i)
		{
			LPITEM item2 = GetGiftBoxInventoryItem(i);

			if (!item2)
				continue;

			if (item2->GetVnum() == itemVnum && FN_check_item_socket(item2))
			{
				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (wCount < p->alValues[1])
						wCount = p->alValues[1];
				}

				WORD bCount2 = MIN(gMaxItemCount - item2->GetCount(), wCount);
				wCount -= bCount2;

				item2->SetCount(item2->GetCount() + bCount2);

					if (wCount == 0)
					{
						itemCount = 0;
						return true;
					}
			}
		}

		for (int i = ENCHANT_INVENTORY_SLOT_START; i < ENCHANT_INVENTORY_SLOT_END; ++i)
		{
			LPITEM item2 = GetEnchantInventoryItem(i);

			if (!item2)
				continue;

			if (item2->GetVnum() == itemVnum && FN_check_item_socket(item2))
			{
				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (wCount < p->alValues[1])
						wCount = p->alValues[1];
				}

				WORD bCount2 = MIN(gMaxItemCount - item2->GetCount(), wCount);
				wCount -= bCount2;

				item2->SetCount(item2->GetCount() + bCount2);

					if (wCount == 0)
					{
						itemCount = 0;
						return true;
					}
			}
		}

		for (int i = COSTUME_INVENTORY_SLOT_START; i < COSTUME_INVENTORY_SLOT_END; ++i)
		{
			LPITEM item2 = GetCostumeInventoryItem(i);

			if (!item2)
				continue;

			if (item2->GetVnum() == itemVnum && FN_check_item_socket(item2))
			{
				if (IS_SET(p->dwFlags, ITEM_FLAG_MAKECOUNT))
				{
					if (wCount < p->alValues[1])
						wCount = p->alValues[1];
				}

				WORD bCount2 = MIN(gMaxItemCount - item2->GetCount(), wCount);
				wCount -= bCount2;

				item2->SetCount(item2->GetCount() + bCount2);

					if (wCount == 0)
					{
						itemCount = 0;
						return true;
					}
			}
		}
#endif
		// for (int i = 0; i < INVENTORY_AND_EQUIP_SLOT_MAX; ++i)
		// {
			// LPITEM item2 = GetInventoryItem(i);
			// if (!item2)
				// continue;
			// if (item2->GetVnum() == itemVnum)
			// {
				// BYTE j;
				// for (j = 0; j < ITEM_SOCKET_MAX_NUM; ++j)
					// if (item2->GetSocket(j) != item->GetSocket(j))
						// break;
				// if (j != ITEM_SOCKET_MAX_NUM)
					// continue;
				// const DWORD item2Count = item2->GetCount();
				// const WORD bCount2 = MIN(itemMaxCount - item2Count, wCount);
				// if (bCount2 > 0)
				// {
					// const auto itItem = vecUpdateItems.find(item2);
					// if (itItem == vecUpdateItems.end())
						// vecUpdateItems.emplace(item2, item2Count);
					// wCount -= bCount2;
					// item2->SetUpdateStatus(true);
					// item2->SetCount(item2Count + bCount2);
					// if (wCount == 0)
					// {
						// itemCount = 0;
						// return true;
					// }
				// }
			// }
		// }
	}
	if (wCount > 0)
	{
		item->SetCount(wCount);
		if (item->IsDragonSoul())
			item->AddToCharacter(this, TItemPos(DRAGON_SOUL_INVENTORY, cell));
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
		else if (item->IsSkillBook())
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));
		else if (item->IsUpgradeItem())
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));
		else if (item->IsStone())
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));
		else if (item->IsGiftBox())
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));
		else if (item->IsEnchant())
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));
		else if (item->IsCostume())
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));
#endif
		else
			item->AddToCharacter(this, TItemPos(INVENTORY, cell));
		if (item->IsStackable())
		{
			item->SetUpdateStatus(true);
			const auto itItem = vecUpdateItems.find(item);
			if (itItem == vecUpdateItems.end())
				vecUpdateItems.emplace(item, wCount);
		}
		itemCount = wCount;
		return true;
	}
	return false;
}

bool CHARACTER::GiveItemFromSpecialItemGroupNew(DWORD dwGroupNum, WORD& loopCount)
{
	const CSpecialItemGroup* pGroup = ITEM_MANAGER::instance().GetSpecialItemGroup(dwGroupNum);
	if (!pGroup)
	{
		sys_err("cannot find special item group %d", dwGroupNum);
		return false;
	}
	std::map<DWORD, WORD> vecItemCounts;
	std::map<LPITEM, WORD> vecUpdateItems;
	const WORD constCount = loopCount;
	WORD workCount = loopCount;

	int returnCount = 5;

	for (DWORD j = 0; j < constCount; ++j)
	{
		if (returnCount <= 0 || workCount <= 0)
			break;
		std::vector <int> idxes;
		const int n = pGroup->GetMultiIndex(idxes);

		bool isOkey = false;

		for (int i = 0; i < n; i++)
		{
			const int idx = idxes[i];
			const DWORD dwVnum = pGroup->GetVnum(idx);
			DWORD dwCount = pGroup->GetCount(idx);

			switch (dwVnum)
			{
			case CSpecialItemGroup::GOLD:
				PointChange(POINT_GOLD, dwCount);
				if (isOkey == false)
				{
					isOkey = true;
					workCount -= 1;
				}
				break;
			case CSpecialItemGroup::GEM:
				PointChange(POINT_GEM, dwCount);
				if (isOkey == false)
				{
					isOkey = true;
					workCount -= 1;
				}
				break;
			case CSpecialItemGroup::POISON:
				AttackedByPoison(NULL);
				if (isOkey == false)
				{
					isOkey = true;
					workCount -= 1;
				}
				break;
			case CSpecialItemGroup::EXP:
				PointChange(POINT_EXP, dwCount);
				if (isOkey == false)
				{
					isOkey = true;
					workCount -= 1;
				}
				break;
			case CSpecialItemGroup::MOB:
			{
				LPCHARACTER ch = CHARACTER_MANAGER::instance().SpawnMob(dwCount, GetMapIndex(), GetX() + number(-500, 500), GetY() + number(-500, 500), 0, true, -1);
				if (ch)
					ch->SetAggressive();

				if (isOkey == false)
				{
					isOkey = true;
					workCount -= 1;
				}
			}
			break;
			case CSpecialItemGroup::MOB_GROUP:
				CHARACTER_MANAGER::instance().SpawnGroup(dwCount, GetMapIndex(), GetX() - number(300, 500), GetY() - number(300, 500), GetX() + number(300, 500), GetY() + number(300, 500), NULL, true);
				if (isOkey == false)
				{
					isOkey = true;
					workCount -= 1;
				}
				break;
			case CSpecialItemGroup::SLOW:
				AddAffect(AFFECT_SLOW, POINT_MOV_SPEED, -(int)dwCount, AFF_SLOW, 300, 0, true);
				if (isOkey == false)
				{
					isOkey = true;
					workCount -= 1;
				}
				break;
			case CSpecialItemGroup::DRAIN_HP:
			{
				int iDropHP = GetMaxHP() * dwCount / 100;
				iDropHP = MIN(iDropHP, GetHP() - 1);
				PointChange(POINT_HP, -iDropHP);
				if (isOkey == false)
				{
					isOkey = true;
					workCount -= 1;
				}
			}
			break;
#ifdef ENABLE_WOLFMAN
			case CSpecialItemGroup::BLEEDING:
			{
				AttackedByBleeding(NULL);
				if (isOkey == false)
				{
					isOkey = true;
					workCount -= 1;
				}
			}
			break;
#endif
			default:
			{
				LPITEM item = ITEM_MANAGER::Instance().CreateItem(dwVnum, dwCount, 0, true);
				if (item)
				{
					if (AutoGiveItemChest(item, dwCount, vecUpdateItems))
					{
						if (isOkey == false)
						{
							isOkey = true;
							workCount -= 1;
						}

						auto itCount = vecItemCounts.find(dwVnum);
						if (itCount != vecItemCounts.end())
							itCount->second += pGroup->GetCount(idx);
						else
							vecItemCounts.emplace(dwVnum, pGroup->GetCount(idx));

						if (dwCount == 0)
						{
							M2_DESTROY_ITEM(item);
							continue;
						}
					}
					else
					{
						M2_DESTROY_ITEM(item);
						returnCount -= 1;
					}
				}
			}
			}
		}
	}
	for (auto it = vecUpdateItems.begin(); it != vecUpdateItems.end(); ++it)
	{
		LPITEM item = it->first;
		item->SetUpdateStatus(false);
		if (item->GetCount() != it->second)
			item->UpdatePacket();
		if (item->GetType() == ITEM_QUEST || item->GetType() == ITEM_MATERIAL)
			quest::CQuestManager::instance().PickupItem(GetPlayerID(), item);
	}

	for (auto it = vecItemCounts.begin(); it != vecItemCounts.end(); ++it)
	{
		TItemTable * p = ITEM_MANAGER::instance().GetTable(it->first);
		if (!p)
			continue;
#ifdef __CHAT_SETTINGS__
		ChatPacket(CHAT_TYPE_ITEM_INFO, LC_TEXT("111"), p->szLocaleName, it->second);
#else
		ChatPacket(CHAT_TYPE_INFO, LC_TEXT("111"), p->szLocaleName, it->second);
#endif
	}

	loopCount = workCount;
	return (workCount != constCount);
}
#endif

void CHARACTER::SummonPetItem(LPITEM item)
{
	if (!item)
		return;
	
	CPetSystem* petSystem = GetPetSystem();

	if (!petSystem)
		return;

	DWORD dwMobVnum = item->GetValue(0);

	LPITEM costume = GetWear(WEAR_COSTUME_PET);

	if (costume)
		dwMobVnum = costume->GetValue(0);

	if (dwMobVnum == 0)
		return;
	
	const CMob* pkMob = NULL;
	if (!(pkMob = CMobManager::instance().Get(dwMobVnum)))
		return;
	
	petSystem->Summon(dwMobVnum, item, pkMob->m_table.szLocaleName, false);
}
void CHARACTER::UnsummonPetItem(LPITEM item)
{
	if (!item)
		return;
	
	CPetSystem* petSystem = GetPetSystem();

	if (!petSystem)
		return;
		
	DWORD dwMobVnum = item->GetValue(0);

	LPITEM costume = GetWear(WEAR_COSTUME_PET);

	if (costume)
		dwMobVnum = costume->GetValue(0);

	if (dwMobVnum == 0)
		return;
	
	petSystem->Unsummon(dwMobVnum);
}

void CHARACTER::SummonNewPetItem(LPITEM item)
{
	if (!item)
		return;

	CNewPetSystem* petSystem = GetNewPetSystem();

	if (!petSystem)
		return;

	petSystem->Summon(item, false);
}

void CHARACTER::UnsummonNewPetItem(LPITEM item)
{
	if (!item)
		return;

	CNewPetSystem* petSystem = GetNewPetSystem();

	if (!petSystem)
		return;

	DWORD dwMobVnum = item->GetValue(0);

	if (dwMobVnum == 0)
		return;

	petSystem->Unsummon(dwMobVnum);
}

bool CHARACTER::ToggleItem(LPITEM item, bool bForceActive)
{
	switch (item->GetType())
	{
		case ITEM_USE:
			{
				switch (item->GetSubType())
				{
					case USE_SPECIAL:
						{
							switch (item->GetVnum())
							{
								case ITEM_AUTO_HP_RECOVERY_S:
								case ITEM_AUTO_HP_RECOVERY_M:
								case ITEM_AUTO_HP_RECOVERY_L:
								case ITEM_AUTO_HP_RECOVERY_L_STARTER:
								case ITEM_AUTO_HP_RECOVERY_X:
								case ITEM_AUTO_HP_RECOVERY_INFINI:
								case ITEM_AUTO_SP_RECOVERY_S:
								case ITEM_AUTO_SP_RECOVERY_M:
								case ITEM_AUTO_SP_RECOVERY_L:
								case ITEM_AUTO_SP_RECOVERY_L_STARTER:
								case ITEM_AUTO_SP_RECOVERY_X:
								case ITEM_AUTO_SP_RECOVERY_INFINI:
								// ¹«½Ã¹«½ÃÇÏÁö¸¸ ÀÌÀü¿¡ ÇÏ´ø °É °íÄ¡±â´Â ¹«¼·°í...
								// ±×·¡¼­ ±×³É ÇÏµå ÄÚµù. ¼±¹° »óÀÚ¿ë ÀÚµ¿¹°¾à ¾ÆÀÌÅÛµé.
								case REWARD_BOX_ITEM_AUTO_SP_RECOVERY_XS: 
								case REWARD_BOX_ITEM_AUTO_SP_RECOVERY_S: 
								case REWARD_BOX_ITEM_AUTO_HP_RECOVERY_XS: 
								case REWARD_BOX_ITEM_AUTO_HP_RECOVERY_S:
								case FUCKING_BRAZIL_ITEM_AUTO_SP_RECOVERY_S:
								case FUCKING_BRAZIL_ITEM_AUTO_HP_RECOVERY_S:
									{
										if (CArenaManager::instance().IsArenaMap(GetMapIndex()) == true)
										{
											ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´ë·ÃÀå¿¡¼­ »ç¿ëÇÏ½Ç ¼ö ¾ø½À´Ï´Ù."));
											return false;
										}

										EAffectTypes type = AFFECT_NONE;
										bool isSpecialPotion = false;

										switch (item->GetVnum())
										{
											case ITEM_AUTO_HP_RECOVERY_X:
												isSpecialPotion = true;

											case ITEM_AUTO_HP_RECOVERY_S:
											case ITEM_AUTO_HP_RECOVERY_M:
											case ITEM_AUTO_HP_RECOVERY_L:
											case ITEM_AUTO_HP_RECOVERY_L_STARTER:
											case ITEM_AUTO_HP_RECOVERY_INFINI:
											case REWARD_BOX_ITEM_AUTO_HP_RECOVERY_XS:
											case REWARD_BOX_ITEM_AUTO_HP_RECOVERY_S:
											case FUCKING_BRAZIL_ITEM_AUTO_HP_RECOVERY_S:
												type = AFFECT_AUTO_HP_RECOVERY;
												break;

											case ITEM_AUTO_SP_RECOVERY_X:
												isSpecialPotion = true;

											case ITEM_AUTO_SP_RECOVERY_S:
											case ITEM_AUTO_SP_RECOVERY_M:
											case ITEM_AUTO_SP_RECOVERY_L:
											case ITEM_AUTO_SP_RECOVERY_L_STARTER:
											case ITEM_AUTO_SP_RECOVERY_INFINI:
											case REWARD_BOX_ITEM_AUTO_SP_RECOVERY_XS:
											case REWARD_BOX_ITEM_AUTO_SP_RECOVERY_S:
											case FUCKING_BRAZIL_ITEM_AUTO_SP_RECOVERY_S:
												type = AFFECT_AUTO_SP_RECOVERY;
												break;
										}

										if (AFFECT_NONE == type)
											break;

										if (item->GetCount() > 1)
										{
											int pos = GetEmptyInventory(item->GetSize());

											if (-1 == pos)
											{
												ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¼ÒÁöÇ°¿¡ ºó °ø°£ÀÌ ¾ø½À´Ï´Ù."));
												break;
											}

											item->SetCount( item->GetCount() - 1 );

											LPITEM item2 = ITEM_MANAGER::instance().CreateItem( item->GetVnum(), 1 );
											item2->AddToCharacter(this, TItemPos(INVENTORY, pos));

											if (item->GetSocket(1) != 0)
											{
												item2->SetSocket(1, item->GetSocket(1));
											}

											item = item2;
										}

										CAffect* pAffect = FindAffect( type );

										if (NULL == pAffect)
										{
											EPointTypes bonus = POINT_NONE;

											if (true == isSpecialPotion)
											{
												if (type == AFFECT_AUTO_HP_RECOVERY)
												{
													bonus = POINT_MAX_HP_PCT;
												}
												else if (type == AFFECT_AUTO_SP_RECOVERY)
												{
													bonus = POINT_MAX_SP_PCT;
												}
											}

											AddAffect( type, bonus, 4, item->GetID(), INFINITE_AFFECT_DURATION, 0, true, false);

											item->Lock(true);
											item->SetSocket(3, true);

											AutoRecoveryItemProcess( type );
										}
										else
										{
											if (item->GetID() == pAffect->dwFlag)
											{
												RemoveAffect( pAffect );

												item->Lock(false);
												item->SetSocket(3, false);
											}
											else
											{
												LPITEM old = FindItemByID( pAffect->dwFlag );

												if (NULL != old)
												{
													old->Lock(false);
													old->SetSocket(3, false);
												}

												RemoveAffect( pAffect );

												EPointTypes bonus = POINT_NONE;

												if (true == isSpecialPotion)
												{
													if (type == AFFECT_AUTO_HP_RECOVERY)
													{
														bonus = POINT_MAX_HP_PCT;
													}
													else if (type == AFFECT_AUTO_SP_RECOVERY)
													{
														bonus = POINT_MAX_SP_PCT;
													}
												}

												AddAffect( type, bonus, 4, item->GetID(), INFINITE_AFFECT_DURATION, 0, true, false);

												item->Lock(true);
												item->SetSocket(3, true);

												AutoRecoveryItemProcess( type );
											}
										}
									}
									break;
							}
							break;
						}
						break;
				}
			}
			break;
		case ITEM_BLEND:
			{
				const TItemTable* proto = item->GetProto();
				BYTE apply = proto->aApplies[0].bType;
				int value = proto->aApplies[0].lValue;
				int apply_type = aApplyInfo[apply].bPointType;
				
				bool bHasLimit = false;
				
				for (int i=0; i < ITEM_LIMIT_MAX_NUM; i++)
				{
					if (item->GetLimitType(i) == LIMIT_TIMER_ACTIVE)
					{
						bHasLimit = true;
						break;
					}
				}

				for (int i=0; i < ITEM_LIMIT_MAX_NUM; i++)
				{
					if (item->GetLimitType(i) == LIMIT_LEVEL) 
					{
						if (GetLevel() < item->GetLimitValue(i))
						{
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛÀÇ ·¹º§ Á¦ÇÑº¸´Ù ·¹º§ÀÌ ³·½À´Ï´Ù."));
							return false;
						}
					}
				}

				if (apply_type != 0)
				{
					CAffect * pAffect = FindAffect(AFFECT_BLEND, apply_type);

					if (NULL == pAffect)
					{
						AddAffect(AFFECT_BLEND, apply_type, value, 0, INFINITE_AFFECT_DURATION, 0, false);

						// item->Lock(true);
						// item->SetSocket(0, true);
						
						item->SetActive(true);
						
						if (bHasLimit)
							item->StartTimerActiveExpireEvent();
					}
					else if (item->IsActive())
					{
						RemoveAffect(pAffect);

						// item->Lock(false);
						// item->SetSocket(0, false);
						item->SetActive(false);
						
						if (bHasLimit)
							item->StopTimerActiveExpireEvent();
					}
					else
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez déjà une rosée de ce type d'activée."));
					}
				}
			}
			break;
		case ITEM_CRYSTAL:
			{
				const TItemTable* proto = item->GetProto();

				bool bHasLimit = false;
				
				for (int i=0; i < ITEM_LIMIT_MAX_NUM; i++)
				{
					if (item->GetLimitType(i) == LIMIT_TIMER_ACTIVE)
					{
						bHasLimit = true;
						break;
					}
				}

				for (int i=0; i < ITEM_LIMIT_MAX_NUM; i++)
				{
					if (item->GetLimitType(i) == LIMIT_LEVEL) 
					{
						if (GetLevel() < item->GetLimitValue(i))
						{
							ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛÀÇ ·¹º§ Á¦ÇÑº¸´Ù ·¹º§ÀÌ ³·½À´Ï´Ù."));
							return false;
						}
					}
				}
				CAffect * pAffect = FindAffect(AFFECT_CRYSTAL);

				if (!item->IsActive())
				{
					if (pAffect != NULL)
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez déjà un cristal d'énergie d'activée."));
						return false;
					}
					
					for (int i=0; i < ITEM_APPLY_MAX_NUM; i++)
					{
						BYTE apply = proto->aApplies[i].bType;;
						int value = proto->aApplies[i].lValue;;
						int point_type = aApplyInfo[apply].bPointType;

						if (point_type != 0)
						{
							
							AddAffect(AFFECT_CRYSTAL, point_type, value, 0, INFINITE_AFFECT_DURATION, 0, false);
							
						}
					}
					item->SetActive(true);
					
					if (bHasLimit)
						item->StartTimerActiveExpireEvent();
				}
				else
				{
					RemoveAffect(AFFECT_CRYSTAL);
					item->SetActive(false);
					
					if (bHasLimit)
						item->StopTimerActiveExpireEvent();
				}

			}
			break;

		case ITEM_EVENT:
			{
				switch (item->GetSubType())
				{
					case EVENT_BATTLEPASS:
					{
						const TItemTable* proto = item->GetProto();

						bool bHasRealTime = false;
						int  realTimeSec  = 0;
						
						for (int i=0; i < ITEM_LIMIT_MAX_NUM; i++)
						{
							if (item->GetLimitType(i) == LIMIT_REAL_TIME)
							{
								bHasRealTime = true;
								realTimeSec  = item->GetLimitValue(i);
								break;
							}
						}

						for (int i=0; i < ITEM_LIMIT_MAX_NUM; i++)
						{
							if (item->GetLimitType(i) == LIMIT_LEVEL) 
							{
								if (GetLevel() < item->GetLimitValue(i))
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛÀÇ ·¹º§ Á¦ÇÑº¸´Ù ·¹º§ÀÌ ³·½À´Ï´Ù."));
									return false;
								}
							}
						}
						CAffect * pAffect = FindAffect(AFFECT_EVENT_BATTLEPASS);

						if (!item->IsActive())
						{
							if (pAffect != NULL)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez deja un item de ce type d'active."));
								return false;
							}
							
							for (int i=0; i < ITEM_APPLY_MAX_NUM; i++)
							{
								BYTE apply = proto->aApplies[i].bType;;
								int value = proto->aApplies[i].lValue;;
								int point_type = aApplyInfo[apply].bPointType;

								if (point_type != 0)
								{
									int duration = bHasRealTime ? realTimeSec : INFINITE_AFFECT_DURATION;
									AddAffect(AFFECT_EVENT_BATTLEPASS, point_type, value, 0, duration, 0, false);
								}
							}
							item->SetActive(true);
							
							if (bHasRealTime)
								item->StartRealTimeExpireEvent();
						}
						else
						{
							RemoveAffect(AFFECT_EVENT_BATTLEPASS);
							item->SetActive(false);
							
							if (bHasRealTime)
								item->StopRealTimeExpireEvent();
						}
					}
					break;

					case EVENT_EASTER:
					{
						const TItemTable* proto = item->GetProto();

						bool bHasRealTime = false;
						int  realTimeSec  = 0;
						
						for (int i=0; i < ITEM_LIMIT_MAX_NUM; i++)
						{
							if (item->GetLimitType(i) == LIMIT_REAL_TIME)
							{
								bHasRealTime = true;
								realTimeSec  = item->GetLimitValue(i);
								break;
							}
						}

						for (int i=0; i < ITEM_LIMIT_MAX_NUM; i++)
						{
							if (item->GetLimitType(i) == LIMIT_LEVEL) 
							{
								if (GetLevel() < item->GetLimitValue(i))
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛÀÇ ·¹º§ Á¦ÇÑº¸´Ù ·¹º§ÀÌ ³·½À´Ï´Ù."));
									return false;
								}
							}
						}
						CAffect * pAffect = FindAffect(AFFECT_EVENT_EASTER);

						if (!item->IsActive())
						{
							if (pAffect != NULL)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez deja un item de ce type d'active."));
								return false;
							}
							
							for (int i=0; i < ITEM_APPLY_MAX_NUM; i++)
							{
								BYTE apply = proto->aApplies[i].bType;;
								int value = proto->aApplies[i].lValue;;
								int point_type = aApplyInfo[apply].bPointType;

								if (point_type != 0)
								{
									int duration = bHasRealTime ? realTimeSec : INFINITE_AFFECT_DURATION;
									AddAffect(AFFECT_EVENT_EASTER, point_type, value, 0, duration, 0, false);
								}
							}
							item->SetActive(true);
							
							if (bHasRealTime)
								item->StartRealTimeExpireEvent();
						}
						else
						{
							RemoveAffect(AFFECT_EVENT_EASTER);
							item->SetActive(false);
							
							if (bHasRealTime)
								item->StopRealTimeExpireEvent();
						}
					}
					break;

					case SHARD_CRYSTAL:
					{
						const TItemTable* proto = item->GetProto();

						bool bHasLimit = false;
						
						for (int i=0; i < ITEM_LIMIT_MAX_NUM; i++)
						{
							if (item->GetLimitType(i) == LIMIT_TIMER_ACTIVE)
							{
								bHasLimit = true;
								break;
							}
						}

						for (int i=0; i < ITEM_LIMIT_MAX_NUM; i++)
						{
							if (item->GetLimitType(i) == LIMIT_LEVEL) 
							{
								if (GetLevel() < item->GetLimitValue(i))
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("¾ÆÀÌÅÛÀÇ ·¹º§ Á¦ÇÑº¸´Ù ·¹º§ÀÌ ³·½À´Ï´Ù."));
									return false;
								}
							}
						}
						CAffect * pAffect = FindAffect(AFFECT_SHARD_CRYSTAL);

						if (!item->IsActive())
						{
							if (pAffect != NULL)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Vous avez deja un item de ce type d'active."));
								return false;
							}
							
							for (int i=0; i < ITEM_APPLY_MAX_NUM; i++)
							{
								BYTE apply = proto->aApplies[i].bType;;
								int value = proto->aApplies[i].lValue;;
								int point_type = aApplyInfo[apply].bPointType;

								if (point_type != 0)
								{
									AddAffect(AFFECT_SHARD_CRYSTAL, point_type, value, 0, INFINITE_AFFECT_DURATION, 0, false);
								}
							}
							item->SetActive(true);
							
							if (bHasLimit)
								item->StartTimerActiveExpireEvent();
						}
						else
						{
							RemoveAffect(AFFECT_SHARD_CRYSTAL);
							item->SetActive(false);
							
							if (bHasLimit)
								item->StopTimerActiveExpireEvent();
						}
					}
					break;

				}
				break;
			}
			break;

		case ITEM_MOUNT:
		{
			bool bHasLimit = false;
			
			for (int i=0; i < ITEM_LIMIT_MAX_NUM; i++)
			{
				if (item->GetLimitType(i) == LIMIT_TIMER_ACTIVE)
				{
					bHasLimit = true;
					break;
				}
			}
			
			if (!item->IsActive())
			{
				if (GetHorse() || IsHorseRiding())
				{
					ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Veuillez renvoyer votre monture avant d'en appeler une nouvelle."));
					return false;
				}
				
				DWORD dwMountVnum = item->GetValue(1);
				
				LPITEM costume = GetWear(WEAR_COSTUME_MOUNT);

				if (costume)
					dwMountVnum = costume->GetValue(1);
				
				if (dwMountVnum == 0)
				{
					return false;
				}
				
				item->SetActive(true);
				SetHorseSummonItem(item);
					
				if (bHasLimit)
					item->StartTimerActiveExpireEvent();
				
				HorseSummon(true, false, dwMountVnum);
				AddAffect(AFFECT_MOUNT, POINT_MOUNT, dwMountVnum, AFF_NONE, INFINITE_AFFECT_DURATION, 0, true);
			}
			else
			{
				DisableHorseItem(item);
			}
		}
		break;


		case ITEM_PET:
			switch (item->GetSubType())
			{
				case PET_PAY:
				{
					CPetSystem* petSystem = GetPetSystem();

					if (NULL != petSystem)
					{
						if (!item->IsActive())
						{
							if (petSystem->CountSummoned() > 0)
							{
								ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´õÀÌ»ó ¼ÒÈ¯ÇÒ ¼ö ¾ø½À´Ï´Ù."));
								return false;
							}
							
							SummonPetItem(item);
							
							item->SetActive(true);
						}
						else
						{
							UnsummonPetItem(item);
							item->SetActive(false);
						}
					}
				}
				break;

				case PET_UPBRINGING:
				{
					CNewPetSystem* petSystem = GetNewPetSystem();

					if (NULL != petSystem)
					{
						if (!item->IsActive())
						{
							if (petSystem->CountSummoned() > 0)
							{
								LPITEM summonItem = NULL;
								bool valid = false;
								if ((summonItem = petSystem->GetItem()))
									valid = ToggleItem(summonItem);

								if (!valid)
								{
									ChatPacket(CHAT_TYPE_INFO, LC_TEXT("´õÀÌ»ó ¼ÒÈ¯ÇÒ ¼ö ¾ø½À´Ï´Ù."));
									return false;
								}
							}

							const time_t current = get_global_time();
							if (current <= item->GetSocket(0))
							{
								SummonNewPetItem(item);
								item->SetActive(true);
							}
						}
						else
						{
							UnsummonNewPetItem(item);
							item->SetActive(false);
						}
					}

					SendPetItemsInformation();
				}
					break;
			}
			break;
		case ITEM_BUFFI:
			switch (item->GetSubType())
			{
				case BUFFI_SCROLL:
				{
					const int now = get_global_time();
					if (GetProtectTime("buffi_next_level") > now)
					{
						ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You need little bit slow. You need wait %d second."), GetProtectTime("buffi_next_level") - now);
						return false;
					}
					SetProtectTime("buffi_next_level", now + 1);
					BUFFI_MANAGER::Instance().Summon(!item->GetSocket(1), item);
				}
				break;
			}
			break;
	}

	return true;
}

#ifdef RENEWAL_PICKUP_AFFECT
bool CHARACTER::CanPickupDirectly()
{
	return FindAffect(AFFECT_PICKUP_ENABLE) != NULL;
}
#endif

LPITEM CHARACTER::FindActivePet(bool isNew)
{
	LPITEM item;

	for (int i = 0; i < INVENTORY_MAX_NUM; i++)
	{
		if ((item = GetInventoryItem(i)) && item->GetType() == ITEM_PET)
		{
			if (isNew)
			{
				if (item->GetSubType() == PET_UPBRINGING && item->IsActive())
					return item;
			}
			else
			{
				if (item->GetSubType() == PET_PAY && item->IsActive())
					return item;
			}
		}
	}

	return NULL;
}

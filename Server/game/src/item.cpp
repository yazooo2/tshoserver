#include "stdafx.h"
#include "utils.h"
#include "config.h"
#include "char.h"
#include "desc.h"
#include "sectree_manager.h"
#include "packet.h"
#include "protocol.h"
#include "log.h"
#include "skill.h"
#include "unique_item.h"
#include "profiler.h"
#include "marriage.h"
#include "item_addon.h"
#include "dev_log.h"
#include "locale_service.h"
#include "item.h"
#include "item_manager.h"
#include "affect.h"
#include "DragonSoul.h"
#include "buff_on_attributes.h"
#include "belt_inventory_helper.h"
#include "../../common/VnumHelper.h"
#include "questmanager.h"

CItem::CItem(DWORD dwVnum)
	: m_dwVnum(dwVnum), m_bWindow(0), m_dwID(0), m_bEquipped(false), m_dwVID(0), m_wCell(0), m_dwCount(0), m_lFlag(0), m_dwLastOwnerPID(0),
	m_bExchanging(false), m_bHighlight(false), m_pkDestroyEvent(NULL), m_pkExpireEvent(NULL), m_pkUniqueExpireEvent(NULL),
	m_pkTimerBasedOnWearExpireEvent(NULL), m_pkRealTimeExpireEvent(NULL),
   	m_pkAccessorySocketExpireEvent(NULL), m_pkOwnershipEvent(NULL), m_pkTimerActiveExpireEvent(NULL), m_dwOwnershipPID(0), m_bSkipSave(false), m_isLocked(false),
	m_dwMaskVnum(0), m_dwSIGVnum (0)
{
	memset( &m_alSockets, 0, sizeof(m_alSockets) );
	memset( &m_aAttr, 0, sizeof(m_aAttr) );
}

CItem::~CItem()
{
	Destroy();
}

void CItem::Initialize()
{
	CEntity::Initialize(ENTITY_ITEM);

	m_bWindow = RESERVED_WINDOW;
	m_pOwner = NULL;
	m_dwID = 0;
	m_bEquipped = false;
	m_dwVID = m_wCell = m_dwCount = m_lFlag = 0;
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
	m_dwChangeLookVnum = 0;
#endif
	m_switchCount = 0;
	m_bColor = COLOR_NONE;
	m_pProto = NULL;
	m_bExchanging = false;
	m_bHighlight = false;
	memset(&m_alSockets, 0, sizeof(m_alSockets));
	memset(&m_aAttr, 0, sizeof(m_aAttr));
#ifdef ENABLE_RENEWAL_ITEMS_PACKETS
	m_bUpdateStatus = false;
#endif
	m_pkDestroyEvent = NULL;
	m_pkOwnershipEvent = NULL;
	m_dwOwnershipPID = 0;
	m_pkUniqueExpireEvent = NULL;
	m_pkTimerBasedOnWearExpireEvent = NULL;
	m_pkRealTimeExpireEvent = NULL;

	m_pkAccessorySocketExpireEvent = NULL;
	m_pkTimerActiveExpireEvent = NULL;

	m_bSkipSave = false;
	m_dwLastOwnerPID = 0;
}

void CItem::Destroy()
{
	event_cancel(&m_pkDestroyEvent);
	event_cancel(&m_pkOwnershipEvent);
	event_cancel(&m_pkUniqueExpireEvent);
	event_cancel(&m_pkTimerBasedOnWearExpireEvent);
	event_cancel(&m_pkRealTimeExpireEvent);
	event_cancel(&m_pkAccessorySocketExpireEvent);
	event_cancel(&m_pkTimerActiveExpireEvent);

	CEntity::Destroy();

	if (GetSectree())
		GetSectree()->RemoveEntity(this);
}

EVENTFUNC(item_destroy_event)
{
	item_event_info* info = dynamic_cast<item_event_info*>( event->info );

	if ( info == NULL )
	{
		sys_err( "item_destroy_event> <Factor> Null pointer" );
		return 0;
	}

	LPITEM pkItem = info->item;

	if (pkItem->GetOwner())
		sys_err("item_destroy_event: Owner exist. (item %s owner %s)", pkItem->GetName(), pkItem->GetOwner()->GetName());

	pkItem->SetDestroyEvent(NULL);
	M2_DESTROY_ITEM(pkItem);
	return 0;
}

void CItem::SetDestroyEvent(LPEVENT pkEvent)
{
	m_pkDestroyEvent = pkEvent;
}

void CItem::StartDestroyEvent(int iSec)
{
	if (m_pkDestroyEvent)
		return;

	item_event_info* info = AllocEventInfo<item_event_info>();
	info->item = this;

	SetDestroyEvent(event_create(item_destroy_event, info, PASSES_PER_SEC(iSec)));
}

void CItem::EncodeInsertPacket(LPENTITY ent)
{
	LPDESC d;

	if (!(d = ent->GetDesc()))
		return;

	const PIXEL_POSITION & c_pos = GetXYZ();

	struct packet_item_ground_add pack;

	pack.bHeader	= HEADER_GC_ITEM_GROUND_ADD;
	pack.x		= c_pos.x;
	pack.y		= c_pos.y;
	pack.z		= c_pos.z;
	pack.dwVnum		= GetVnum();
	pack.dwVID		= m_dwVID;
	pack.dwCount = GetCount();
	//pack.count	= m_dwCount;

	d->Packet(&pack, sizeof(pack));

	if (m_pkOwnershipEvent != NULL)
	{
		item_event_info * info = dynamic_cast<item_event_info *>(m_pkOwnershipEvent->info);

		if ( info == NULL )
		{
			sys_err( "CItem::EncodeInsertPacket> <Factor> Null pointer" );
			return;
		}

		TPacketGCItemOwnership p;

		p.bHeader = HEADER_GC_ITEM_OWNERSHIP;
		p.dwVID = m_dwVID;
		strlcpy(p.szName, info->szOwnerName, sizeof(p.szName));

		d->Packet(&p, sizeof(TPacketGCItemOwnership));
	}
}

void CItem::EncodeRemovePacket(LPENTITY ent)
{
	LPDESC d;

	if (!(d = ent->GetDesc()))
		return;

	struct packet_item_ground_del pack;

	pack.bHeader	= HEADER_GC_ITEM_GROUND_DEL;
	pack.dwVID		= m_dwVID;

	d->Packet(&pack, sizeof(pack));
	sys_log(2, "Item::EncodeRemovePacket %s to %s", GetName(), ((LPCHARACTER) ent)->GetName());
}

void CItem::SetProto(const TItemTable * table)
{
	assert(table != NULL);
	m_pProto = table;
	SetFlag(m_pProto->dwFlags);
}

void CItem::UsePacketEncode(LPCHARACTER ch, LPCHARACTER victim, struct packet_item_use *packet)
{
	if (!GetVnum())
		return;

	packet->header 	= HEADER_GC_ITEM_USE;
	packet->ch_vid 	= ch->GetVID();
	packet->victim_vid 	= victim->GetVID();
	packet->Cell = TItemPos(GetWindow(), m_wCell);
	packet->vnum	= GetVnum();
}

void CItem::RemoveFlag(int bit)
{
	REMOVE_BIT(m_lFlag, bit);
}

void CItem::AddFlag(int bit)
{
	SET_BIT(m_lFlag, bit);
}

void CItem::UpdatePacket()
{
#ifdef ENABLE_RENEWAL_ITEMS_PACKETS
	if (GetUpdateStatus())
		return;
#endif

	if (!m_pOwner || !m_pOwner->GetDesc())
		return;

#ifdef __ATTR_SWITCH_SYSTEM__
	if (m_bWindow == SWITCHBOT)
		return;
#endif

	TPacketGCItemUpdate pack;

	pack.header = HEADER_GC_ITEM_UPDATE;
	pack.Cell = TItemPos(GetWindow(), m_wCell);
	pack.count	= m_dwCount;
#ifdef ENABLE_CHANGE_LOOK_SYSTEM
	pack.changeLookVnum = m_dwChangeLookVnum;
#endif

	for (int i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
		pack.alSockets[i] = m_alSockets[i];

	thecore_memcpy(pack.aAttr, GetAttributes(), sizeof(pack.aAttr));
	pack.color = m_bColor;

	sys_log(2, "UpdatePacket %s -> %s", GetName(), m_pOwner->GetName());
	m_pOwner->GetDesc()->Packet(&pack, sizeof(pack));
}

DWORD CItem::GetCount()
{
	if (GetType() == ITEM_ELK) return MIN(m_dwCount, INT_MAX);
	else
	{
		return MIN(m_dwCount, ITEM_MAX_COUNT);
	}
}

bool CItem::SetCount(DWORD count)
{
	 bool bAdd = false;

		if (GetType() == ITEM_ELK)
		{
			m_dwCount = MIN(count, INT_MAX);
		}
		else
		{
			if (count > m_dwCount)
				bAdd = true;

			m_dwCount = MIN(count, ITEM_MAX_COUNT);
		}
			
	if (count == 0 && m_pOwner)
	{
		if (GetSubType() == USE_ABILITY_UP || GetSubType() == USE_POTION || GetVnum() == 70020)
		{
			LPCHARACTER pOwner = GetOwner();
			WORD wCell = GetCell();

			RemoveFromCharacter();

			if (!IsDragonSoul())
			{
				LPITEM pItem = pOwner->FindSpecifyItem(GetVnum());

				if (NULL != pItem)
				{
					pOwner->ChainQuickslotItem(pItem, QUICKSLOT_TYPE_ITEM, wCell);
				}
				else
				{
					pOwner->SyncQuickslot(QUICKSLOT_TYPE_ITEM, wCell, 255);
				}
			}

			M2_DESTROY_ITEM(this);
		}
		else
		{
			if (!IsDragonSoul())
			{
				m_pOwner->SyncQuickslot(QUICKSLOT_TYPE_ITEM, m_wCell, 255);
			}
			M2_DESTROY_ITEM(RemoveFromCharacter());
		}

		return false;
	}

	UpdatePacket();

	Save();

	if (GetVnum() == 30270)
		if (bAdd && m_pOwner)
			m_pOwner->CheckDragonSoulFragment();
				
	return true;
}

LPITEM CItem::RemoveFromCharacter(bool bCheckActive)
{
	if (!m_pOwner)
	{
		sys_err("Item::RemoveFromCharacter owner null");
		return (this);
	}

	LPCHARACTER pOwner = m_pOwner;

	if (bCheckActive && IsActive())
	{
		pOwner->ToggleItem(this);
	}
	
	if (m_bEquipped)	// 장착되었는가?
	{
		Unequip();
		//pOwner->UpdatePacket();

		SetWindow(RESERVED_WINDOW);
		Save();
		return (this);
	}
	else
	{
		if (GetWindow() != SAFEBOX && GetWindow() != MALL
#ifdef ENABLE_IKASHOP_RENEWAL
			&& GetWindow() != IKASHOP_OFFLINESHOP 
			&& GetWindow() != IKASHOP_AUCTION
			&& GetWindow() != IKASHOP_SAFEBOX
#endif
		)
		{
			if (IsDragonSoul())
			{
				if (m_wCell >= DRAGON_SOUL_INVENTORY_MAX_NUM)
					sys_err("CItem::RemoveFromCharacter: pos >= DRAGON_SOUL_INVENTORY_MAX_NUM");
				else
					pOwner->SetItem(TItemPos(m_bWindow, m_wCell), NULL);
			}
#ifdef __ATTR_SWITCH_SYSTEM__
			else if (m_bWindow == SWITCHBOT)
			{
				if (m_wCell >= SWITCHBOT_SLOT_COUNT)
					sys_err("CItem::RemoveFromCharacter: pos >= SWITCHBOT_SLOT_COUNT");
				else
					pOwner->SetItem(TItemPos(SWITCHBOT, m_wCell), NULL);
			}
#endif

			else if (m_bWindow == BUFFI_INVENTORY)
			{
				if (m_wCell >= BUFFI_INVENTORY_SLOT_COUNT)
					sys_err("CItem::RemoveFromCharacter: pos >= BUFFI_INVENTORY_SLOT_COUNT");
				else
					pOwner->SetItem(TItemPos(BUFFI_INVENTORY, m_wCell), NULL);
			}

			// else if (m_bWindow == RECOVERY_INVENTORY)
			// {
				// if (m_wCell >= RECOVERY_INVENTORY_MAX_NUM)
					// sys_err("CItem::RemoveFromCharacter: pos >= RECOVERY_INVENTORY_MAX_NUM");
				// else
					// pOwner->SetItem(TItemPos(RECOVERY_INVENTORY, m_wCell), NULL);
			// }
			
			else
			{
				TItemPos cell(INVENTORY, m_wCell);

				if (false == cell.IsDefaultInventoryPosition() && false == cell.IsBeltInventoryPosition() && false == cell.IsDragonSoulEquipPosition()
#if defined(__SPECIAL_INVENTORY_SYSTEM__)
					&& false == cell.IsSkillBookInventoryPosition() && false == cell.IsUpgradeItemsInventoryPosition() && false == cell.IsStoneInventoryPosition() && false == cell.IsGiftBoxInventoryPosition()
					&& false == cell.IsEnchantInventoryPosition() && false == cell.IsCostumeInventoryPosition()
#endif
					) // 아니면 소지품에?
				{
					sys_err("CItem::RemoveFromCharacter: Invalid Item Position");
				}
				else
				{
					pOwner->SetItem(cell, NULL);
				}
			}
		}

		m_pOwner = NULL;
		m_wCell = 0;

		SetWindow(RESERVED_WINDOW);
		Save();
		return (this);
	}
}

bool CItem::AddToCharacter(LPCHARACTER ch, TItemPos Cell)
{
	assert(GetSectree() == NULL);
	assert(m_pOwner == NULL);
	WORD pos = Cell.cell;
	BYTE window_type = Cell.window_type;
	
	if (INVENTORY == window_type)
	{
		if (m_wCell >= INVENTORY_MAX_NUM && BELT_INVENTORY_SLOT_START > m_wCell)
		{
			sys_err("CItem::AddToCharacter: cell overflow: %s to %s cell %d", m_pProto->szName, ch->GetName(), m_wCell);
			return false;
		}
	}
	else if (DRAGON_SOUL_INVENTORY == window_type)
	{
		if (m_wCell >= DRAGON_SOUL_INVENTORY_MAX_NUM)
		{
			sys_err("CItem::AddToCharacter: cell overflow: %s to %s cell %d", m_pProto->szName, ch->GetName(), m_wCell);
			return false;
		}
	}
#ifdef __ATTR_SWITCH_SYSTEM__
	else if (SWITCHBOT == window_type)
	{
		if (m_wCell >= SWITCHBOT_SLOT_COUNT)
		{
			sys_err("CItem::AddToCharacter:switchbot cell overflow: %s to %s cell %d", m_pProto->szName, ch->GetName(), m_wCell);
			return false;
		}
	}
#endif

	else if (BUFFI_INVENTORY == window_type)
	{
		if (m_wCell >= BUFFI_INVENTORY_SLOT_COUNT)
		{
			sys_err("CItem::AddToCharacter:buffi cell overflow: %s to %s cell %d", m_pProto->szName, ch->GetName(), m_wCell);
			return false;
		}
	}
	
	// else if (RECOVERY_INVENTORY == window_type)
	// {
		// if (m_wCell >= RECOVERY_INVENTORY_MAX_NUM)
		// {
			// sys_err("CItem::AddToCharacter:buffi cell overflow: %s to %s cell %d", m_pProto->szName, ch->GetName(), m_wCell);
			// return false;
		// }
	// }
	
	if (ch->GetDesc())
		m_dwLastOwnerPID = ch->GetPlayerID();

	event_cancel(&m_pkDestroyEvent);

	ch->SetItem(TItemPos(window_type, pos), this);
	m_pOwner = ch;

	Save();

	if (GetVnum() == 30270)
				ch->CheckDragonSoulFragment();

	return true;
}

LPITEM CItem::RemoveFromGround()
{
	if (GetSectree())
	{
		SetOwnership(NULL);
		
		GetSectree()->RemoveEntity(this);
		
		ViewCleanup();

		Save();
	}

	return (this);
}

bool CItem::AddToGround(int lMapIndex, const PIXEL_POSITION & pos, bool skipOwnerCheck)
{
	if (0 == lMapIndex)
	{
		sys_err("wrong map index argument: %d", lMapIndex);
		return false;
	}

	if (GetSectree())
	{
		sys_err("sectree already assigned");
		return false;
	}

	if (!skipOwnerCheck && m_pOwner)
	{
		sys_err("owner pointer not null");
		return false;
	}

	LPSECTREE tree = SECTREE_MANAGER::instance().Get(lMapIndex, pos.x, pos.y);

	if (!tree)
	{
		sys_err("cannot find sectree by %dx%d", pos.x, pos.y);
		return false;
	}

	//tree->Touch();

	SetWindow(GROUND);
	SetXYZ(pos.x, pos.y, pos.z);
	tree->InsertEntity(this);
	UpdateSectree();
	Save();
	return true;
}

bool CItem::DistanceValid(LPCHARACTER ch)
{
	if (!GetSectree())
		return false;

	int iDist = DISTANCE_APPROX(GetX() - ch->GetX(), GetY() - ch->GetY());

	if (iDist > 1000)
		return false;

	return true;
}

bool CItem::CanUsedBy(LPCHARACTER ch)
{
	// Anti flag check
	switch (ch->GetJob())
	{
		case JOB_WARRIOR:
			if (GetAntiFlag() & ITEM_ANTIFLAG_WARRIOR)
				return false;
			break;

		case JOB_ASSASSIN:
			if (GetAntiFlag() & ITEM_ANTIFLAG_ASSASSIN)
				return false;
			break;

		case JOB_SHAMAN:
			if (GetAntiFlag() & ITEM_ANTIFLAG_SHAMAN)
				return false;
			break;

		case JOB_SURA:
			if (GetAntiFlag() & ITEM_ANTIFLAG_SURA)
				return false;
			break;
	}

	return true;
}

int CItem::FindEquipCell(LPCHARACTER ch, int iCandidateCell)
{
	if (GetWearFlag() == 0)
	{
		switch (GetType())
		{
			case ITEM_TOTEM:
				return -1;
			case ITEM_DS:
			case ITEM_SPECIAL_DS:
				{
					if (iCandidateCell < 0)
					{
						return WEAR_MAX_NUM + GetSubType();
					}
					else
					{
						for (int i = 0; i < DRAGON_SOUL_DECK_MAX_NUM; i++)
						{
							if (WEAR_MAX_NUM + i * DS_SLOT_MAX + GetSubType() == iCandidateCell)
							{
								return iCandidateCell;
							}
						}
						return -1;
					}
				}
				break;
			case ITEM_BELT:
				return WEAR_BELT;
			case ITEM_COSTUME:
				{
					switch (GetSubType())
					{
						case COSTUME_BODY:
							return WEAR_COSTUME_BODY;
						case COSTUME_HAIR:
							return WEAR_COSTUME_HAIR;
						case COSTUME_MOUNT:
							return WEAR_COSTUME_MOUNT;
						case COSTUME_WEAPON:
							return WEAR_COSTUME_WEAPON;
						case COSTUME_ACCE:
							return WEAR_COSTUME_ACCE;
						case COSTUME_PET:
							return WEAR_COSTUME_PET;
					}
				}
				break;
#ifdef __ITEM_SHINING__
			case ITEM_SHINING:
				{
					switch (GetSubType())
					{
						case SHINING_WEAPON:
							{
								return WEAR_SHINING_WEAPON_1;
							}
							break;
						case SHINING_ARMOR:
							{
								return WEAR_SHINING_ARMOR_1;
							}
							break;
						case SHINING_SPECIAL:
							return WEAR_SHINING_SPECIAL;
						
					}
				}
				break;
#endif
			case ITEM_ARMOR:
				{
					if (GetSubType() == ARMOR_ACCE)
						return WEAR_ACCE;
				}
				break;
		}
		
		return -1;
	}

	// 용혼석 슬롯을 WEAR로 처리할 수가 없어서(WEAR는 최대 32개까지 가능한데 용혼석을 추가하면 32가 넘는다.)
	// 인벤토리의 특정 위치((INVENTORY_MAX_NUM + WEAR_MAX_NUM)부터 (INVENTORY_MAX_NUM + WEAR_MAX_NUM + DRAGON_SOUL_DECK_MAX_NUM * DS_SLOT_MAX - 1)까지)를
	// 용혼석 슬롯으로 정함.
	// return 할 때에, INVENTORY_MAX_NUM을 뺀 이유는,
	// 본래 WearCell이 INVENTORY_MAX_NUM를 빼고 return 하기 때문.
	if (GetType() == ITEM_DS || GetType() == ITEM_SPECIAL_DS)
	{
		if (iCandidateCell < 0)
		{
			return WEAR_MAX_NUM + GetSubType();
		}
		else
		{
			for (int i = 0; i < DRAGON_SOUL_DECK_MAX_NUM; i++)
			{
				if (WEAR_MAX_NUM + i * DS_SLOT_MAX + GetSubType() == iCandidateCell)
				{
					return iCandidateCell;
				}
			}
			return -1;
		}
	}

#ifdef __PENDANT__
	else if (GetType() == ITEM_ARMOR && GetSubType() >= ARMOR_PENDANT_FIRE && GetSubType() <= ARMOR_PENDANT_SOUL)
	{
		switch (GetSubType())
		{
		case ARMOR_PENDANT_FIRE:
			return WEAR_PENDANT_FIRE;
		case ARMOR_PENDANT_ICE:
			return WEAR_PENDANT_ICE;
		case ARMOR_PENDANT_THUNDER:
			return WEAR_PENDANT_THUNDER;
		case ARMOR_PENDANT_WIND:
			return WEAR_PENDANT_WIND;
		case ARMOR_PENDANT_DARK:
			return WEAR_PENDANT_DARK;
		case ARMOR_PENDANT_EARTH:
			return WEAR_PENDANT_EARTH;
		case ARMOR_PENDANT_SOUL:
			return !m_pOwner->GetWear(WEAR_PENDANT_SOUL_FIRST) ? WEAR_PENDANT_SOUL_FIRST : WEAR_PENDANT_SOUL_SECOND;
		}
		return -1;
	}
#endif

#ifdef __ITEM_SHINING__
	else if (GetType() == ITEM_SHINING)
	{
		if (GetSubType() == SHINING_WEAPON) 
		{
			return WEAR_SHINING_WEAPON_1;
		}
		else if (GetSubType() == SHINING_ARMOR) 
		{
			return WEAR_SHINING_ARMOR_1;
		}
		else if (GetSubType() == SHINING_SPECIAL) 
		{
			return WEAR_SHINING_SPECIAL;
		}
	}
#endif

	else if (GetType() == ITEM_COSTUME)
	{
		if (GetSubType() == COSTUME_BODY)
			return WEAR_COSTUME_BODY;
		
		else if (GetSubType() == COSTUME_HAIR)
			return WEAR_COSTUME_HAIR;
		
		else if (GetSubType() == COSTUME_MOUNT)
			return WEAR_COSTUME_MOUNT;
		
		else if (GetSubType() == COSTUME_WEAPON)
			return WEAR_COSTUME_WEAPON;
		
		else if (GetSubType() == COSTUME_PET)
			return WEAR_COSTUME_PET;
	}
	else if (GetType() == ITEM_RING)
	{
		if (GetSubType() == RING_PVP)
			return WEAR_RING1;
		else
			return WEAR_RING2;
	}
	else if (GetType() == ITEM_BELT)
		return WEAR_BELT;
	else if (GetWearFlag() & WEARABLE_BODY)
		return WEAR_BODY;
	else if (GetWearFlag() & WEARABLE_HEAD)
		return WEAR_HEAD;
	else if (GetWearFlag() & WEARABLE_FOOTS)
		return WEAR_FOOTS;
	else if (GetWearFlag() & WEARABLE_WRIST)
		return WEAR_WRIST;
	else if (GetWearFlag() & WEARABLE_WEAPON)
		return WEAR_WEAPON;
	else if (GetWearFlag() & WEARABLE_SHIELD)
		return WEAR_SHIELD;
	else if (GetWearFlag() & WEARABLE_NECK)
		return WEAR_NECK;
	else if (GetWearFlag() & WEARABLE_EAR)
		return WEAR_EAR;
	else if (GetWearFlag() & WEARABLE_ARROW)
		return WEAR_ARROW;
	else if (GetWearFlag() & WEARABLE_UNIQUE)
	{
		if (ch->GetWear(WEAR_UNIQUE1))
			return WEAR_UNIQUE2;
		else
			return WEAR_UNIQUE1;		
	}
	// else if (GetSubType() == RING_PVP || GetWearFlag() & WEARABLE_RING) 
		// return WEAR_RING1 ;
	// else if (GetSubType() == RING_PVE || GetWearFlag() & WEARABLE_RING) 
		// return WEAR_RING2 ;
	else if (GetSubType() == BOOSTER_HEAD || GetWearFlag() & WEARABLE_BOOSTER) 
		return WEAR_BOOSTER_HEAD ;
	
	else if (GetSubType() == BOOSTER_BODY || GetWearFlag() & WEARABLE_BOOSTER) 
		return WEAR_BOOSTER_BODY ;
	
	else if (GetSubType() == BOOSTER_WEAPON || GetWearFlag() & WEARABLE_BOOSTER) 
		return WEAR_BOOSTER_WEAPON ;
	
	else if (GetSubType() == BOOSTER_SASH || GetWearFlag() & WEARABLE_BOOSTER) 
		return WEAR_BOOSTER_SASH ;
	
	else if (GetWearFlag() & WEARABLE_ABILITY)
	{
		if (!ch->GetWear(WEAR_ABILITY1))
		{
			return WEAR_ABILITY1;
		}
		else if (!ch->GetWear(WEAR_ABILITY2))
		{
			return WEAR_ABILITY2;
		}
		else if (!ch->GetWear(WEAR_ABILITY3))
		{
			return WEAR_ABILITY3;
		}
		else if (!ch->GetWear(WEAR_ABILITY4))
		{
			return WEAR_ABILITY4;
		}
		else if (!ch->GetWear(WEAR_ABILITY5))
		{
			return WEAR_ABILITY5;
		}
		else if (!ch->GetWear(WEAR_ABILITY6))
		{
			return WEAR_ABILITY6;
		}
		else if (!ch->GetWear(WEAR_ABILITY7))
		{
			return WEAR_ABILITY7;
		}
		else if (!ch->GetWear(WEAR_ABILITY8))
		{
			return WEAR_ABILITY8;
		}
		else
		{
			return -1;
		}
	}
	return -1;
}

void CItem::ModifyPoints(bool bAdd)
{
	if (!m_pOwner)
		return;
		
#ifdef __PENDANT__
	if (IsPendantSoul() && m_pOwner)
	{
		for (BYTE i = WEAR_PENDANT_FIRE; i <= WEAR_PENDANT_EARTH; ++i)
		{
			LPITEM item = m_pOwner->GetWear(i);
			if (!item)
				return;
			if (item->GetRefineLevel() != 25)
				return;
		}
		if (GetCell() - (180 + WEAR_PENDANT_SOUL_FIRST) != m_pOwner->GetQuestFlag("pendant.idx"))
			return;
	}
#endif

	int accessoryGrade;

	// 무기와 갑옷만 소켓을 적용시킨다.
	if (false == IsAccessoryForSocket())
	{
		if (m_pProto->bType == ITEM_WEAPON || (m_pProto->bType == ITEM_ARMOR && m_pProto->bSubType != ARMOR_ACCE))
		{
			// 소켓이 속성강화에 사용되는 경우 적용하지 않는다 (ARMOR_WRIST ARMOR_NECK ARMOR_EAR)
			for (int i = 0; i < GetSocketCount(); ++i)
			{
				DWORD dwVnum;

				if ((dwVnum = GetSocket(i)) <= 2)
					continue;

				TItemTable * p = ITEM_MANAGER::instance().GetTable(dwVnum);

				if (!p)
				{
					sys_err("cannot find table by vnum %u", dwVnum);
					continue;
				}

				if (ITEM_METIN == p->bType)
				{
					//m_pOwner->ApplyPoint(p->alValues[0], bAdd ? p->alValues[1] : -p->alValues[1]);
					for (int i = 0; i < ITEM_APPLY_MAX_NUM; ++i)
					{
						if (p->aApplies[i].bType == APPLY_NONE)
							continue;

						if (p->aApplies[i].bType == APPLY_SKILL)
							m_pOwner->ApplyPoint(p->aApplies[i].bType, bAdd ? p->aApplies[i].lValue : p->aApplies[i].lValue ^ 0x00800000);
						else
							m_pOwner->ApplyPoint(p->aApplies[i].bType, bAdd ? p->aApplies[i].lValue : -p->aApplies[i].lValue);
					}
				}
			}
		}

		accessoryGrade = 0;
	}
	else
	{
		accessoryGrade = MIN(GetAccessorySocketGrade(), ITEM_ACCESSORY_SOCKET_MAX_NUM);
	}

	for (int i = 0; i < ITEM_APPLY_MAX_NUM; ++i)
	{
		if (m_pProto->aApplies[i].bType == APPLY_NONE)
			continue;

		BYTE bType = m_pProto->aApplies[i].bType;
		long value = m_pProto->aApplies[i].lValue;
		
		if (bType != APPLY_SKILL)
		{
			if (0 != accessoryGrade)
				value += MAX(accessoryGrade, value * aiAccessorySocketEffectivePct[accessoryGrade] / 100);

			m_pOwner->ApplyPoint(bType, bAdd ? value : -value);
		}
		else
			m_pOwner->ApplyPoint(bType, bAdd ? value : value ^ 0x00800000);
	}
	if (m_pProto->bType == ITEM_ARMOR && m_pProto->bSubType == ARMOR_ACCE)
	{
		float drainRate = 0;
		if (m_pProto->dwRefinedVnum == 0)
		{
			drainRate = GetSocket(1) / 100.0;
		}
		else
		{
			drainRate = m_pProto->aApplies[0].lValue / 100.0;
		}
		
		DWORD dwAbsItemVnum = GetSocket(0);
		
		if (dwAbsItemVnum > 0)
		{
			TItemTable * absProto = ITEM_MANAGER::instance().GetTable(dwAbsItemVnum);
			
			if (!absProto)
			{
				sys_err("cannot find table by vnum %u", dwAbsItemVnum);
				return;
			}
			
			for (int i = 0; i < ITEM_APPLY_MAX_NUM; ++i)
			{
				if (absProto->aApplies[i].bType == APPLY_NONE)
					continue;
				
				BYTE bType = absProto->aApplies[i].bType;
				int value = absProto->aApplies[i].lValue;
				value = MAX(value * drainRate, 1);
				m_pOwner->ApplyPoint(bType, bAdd ? value : -value);
			}
		}
	}
	
	
	// 초승달의 반지, 할로윈 사탕, 행복의 반지, 영원한 사랑의 펜던트의 경우
	// 기존의 하드 코딩으로 강제로 속성을 부여했지만,
	// 그 부분을 제거하고 special item group 테이블에서 속성을 부여하도록 변경하였다.
	// 하지만 하드 코딩되어있을 때 생성된 아이템이 남아있을 수도 있어서 특수처리 해놓는다.
	// 이 아이템들의 경우, 밑에 ITEM_UNIQUE일 때의 처리로 속성이 부여되기 때문에,
	// 아이템에 박혀있는 attribute는 적용하지 않고 넘어간다.
	if (true == CItemVnumHelper::IsRamadanMoonRing(GetVnum()) || true == CItemVnumHelper::IsHalloweenCandy(GetVnum())
		|| true == CItemVnumHelper::IsHappinessRing(GetVnum()) || true == CItemVnumHelper::IsLovePendant(GetVnum()))
	{
		// Do not anything.
	}
	else
	{
		for (int i = 0; i < ITEM_ATTRIBUTE_MAX_NUM; ++i)
		{
			if (GetAttributeType(i))
			{
				const TPlayerItemAttribute& ia = GetAttribute(i);
				long sValue = ia.sValue;
				
				if (m_pProto->bType == ITEM_ARMOR && m_pProto->bSubType == ARMOR_ACCE)
				{
					float drainRate = 0;
					if (m_pProto->dwRefinedVnum == 0)
					{
						drainRate = GetSocket(1) / 100.0;
					}
					else
					{
						drainRate = m_pProto->aApplies[0].lValue / 100.0;
					}
					
					sValue = MAX(sValue * drainRate, 1);
				}

#ifdef ENABLE_DS_SET
				if ((IsDragonSoul()) && (m_pOwner->FindAffect(AFFECT_DS_SET)))
					sValue += i < DSManager::instance().GetApplyCount(GetVnum()) ? DSManager::instance().GetBasicApplyValue(GetVnum(), ia.bType, true) : DSManager::instance().GetAdditionalApplyValue(GetVnum(), ia.bType, true);
#endif

				m_pOwner->ApplyPoint(ia.bType, bAdd ? sValue : -sValue);
			}
		}
	}

	switch (m_pProto->bType)
	{
		case ITEM_PICK:
		case ITEM_ROD:
			{
				if (bAdd)
				{
					if (m_wCell == INVENTORY_MAX_NUM + WEAR_WEAPON)
						m_pOwner->SetPart(PART_WEAPON, GetVnum());
				}
				else
				{
					if (m_wCell == INVENTORY_MAX_NUM + WEAR_WEAPON)
						m_pOwner->SetPart(PART_WEAPON, 0);
				}
			}
			break;

		case ITEM_WEAPON:
			{
				if (m_pOwner->GetWear(WEAR_COSTUME_WEAPON) != 0)
					break;
				if (bAdd)
				{
					if (m_wCell == INVENTORY_MAX_NUM + WEAR_WEAPON) {
						m_pOwner->SetPart(PART_WEAPON, GetChangeLookVnum() != 0 ? GetChangeLookVnum() : GetVnum());
					}
				}
				else
				{
					if (m_wCell == INVENTORY_MAX_NUM + WEAR_WEAPON) {
						m_pOwner->SetPart(PART_WEAPON, 0);
					}
				}
			}
			break;

		case ITEM_ARMOR:
			{
				// 코스츔 body를 입고있다면 armor는 벗던 입던 상관 없이 비주얼에 영향을 주면 안 됨.
				if (0 != m_pOwner->GetWear(WEAR_COSTUME_BODY) && GetSubType() != ARMOR_ACCE)
					break;

				if (GetSubType() == ARMOR_BODY || GetSubType() == ARMOR_HEAD || GetSubType() == ARMOR_FOOTS || GetSubType() == ARMOR_SHIELD || GetSubType() == ARMOR_ACCE)
				{
					if (GetSubType() == ARMOR_ACCE)
						if (m_pOwner->GetWear(WEAR_COSTUME_ACCE) != 0)
							break;
						
					if (bAdd)
					{
						if (GetProto()->bSubType == ARMOR_BODY)
							m_pOwner->SetPart(PART_MAIN, GetChangeLookVnum() != 0 ? GetChangeLookVnum() : GetVnum());
						else if (GetProto()->bSubType == ARMOR_ACCE)
							m_pOwner->SetPart(PART_ACCE, GetVnum());
					}
					else
					{
						if (GetProto()->bSubType == ARMOR_BODY)
							m_pOwner->SetPart(PART_MAIN, m_pOwner->GetOriginalPart(PART_MAIN));
						else if (GetProto()->bSubType == ARMOR_ACCE)
							m_pOwner->SetPart(PART_ACCE, 0);
					}
				}
			}
			break;

		// 코스츔 아이템 입었을 때 캐릭터 parts 정보 세팅. 기존 스타일대로 추가함..
		case ITEM_COSTUME:
			{
				DWORD toSetValue = this->GetVnum();
				EParts toSetPart = PART_MAX_NUM;

				if (GetSubType() == COSTUME_BODY)
				{
					toSetPart = PART_MAIN;

					if (false == bAdd)
					{
						// 코스츔 갑옷을 벗었을 때 원래 갑옷을 입고 있었다면 그 갑옷으로 look 세팅, 입지 않았다면 default look
						const CItem* pArmor = m_pOwner->GetWear(WEAR_BODY);
						toSetValue = m_pOwner->GetOriginalPart(PART_MAIN);
						
						if (NULL != pArmor)
						{
							if (pArmor->GetChangeLookVnum() > 0)
							{
								toSetValue = pArmor->GetChangeLookVnum();
							}
							else
							{
								toSetValue = pArmor->GetVnum();
							}
						}
					}
					else
					{
						toSetValue = GetChangeLookVnum() ? GetChangeLookVnum() : GetVnum();
					}
					
				}
				else if (GetSubType() == COSTUME_WEAPON)
				{
					toSetPart = PART_WEAPON;
					if (!bAdd)
					{
						const CItem* pWeapon = m_pOwner->GetWear(WEAR_WEAPON);
						toSetValue = m_pOwner->GetPart(PART_WEAPON);

						if (NULL != pWeapon)
						{
							if (pWeapon->GetChangeLookVnum() > 0)
							{
								toSetValue = pWeapon->GetChangeLookVnum();
							}
							else
							{
								toSetValue = pWeapon->GetVnum();
							}
						}						
					}
					else
					{
						toSetValue = GetChangeLookVnum() ? GetChangeLookVnum() : GetVnum();
					}
				}
				// ?? ???
				else if (GetSubType() == COSTUME_HAIR)
				{
					toSetPart = PART_HAIR;
					
					if (!bAdd)
					{
						toSetValue = 0;
					}
					else
					{
						DWORD dwChangeLookVnum = GetChangeLookVnum();
						if (dwChangeLookVnum != 0)
						{
							const TItemTable * pChangeLookItem = ITEM_MANAGER::instance().GetTable(dwChangeLookVnum);
							
							if (!pChangeLookItem)
							{
								sys_err("HairPart : cannot find table by dwChangeLookVnum %u", dwChangeLookVnum);
							}
							else
							{
								toSetValue = pChangeLookItem->alValues[3]; 
							}
						}
						else
						{
							toSetValue = GetValue(3);
						}
					}
				}
				else if (GetSubType() == COSTUME_ACCE)
				{
					toSetPart = PART_ACCE;
					if (!bAdd)
					{
						const CItem* pAcce = m_pOwner->GetWear(WEAR_ACCE);
						toSetValue = m_pOwner->GetPart(WEAR_ACCE);

						if (NULL != pAcce)
						{
							toSetValue = pAcce->GetVnum();
						}
					}
					else
					{
						toSetValue = GetVnum();
					}
				}
				if (PART_MAX_NUM != toSetPart)
				{
					m_pOwner->SetPart((BYTE)toSetPart, toSetValue);
					m_pOwner->UpdatePacket();
				}
			}
			break;
		case ITEM_UNIQUE:
			{
				if (0 != GetSIGVnum())
				{
					const CSpecialItemGroup* pItemGroup = ITEM_MANAGER::instance().GetSpecialItemGroup(GetSIGVnum());
					if (NULL == pItemGroup)
						break;
					DWORD dwAttrVnum = pItemGroup->GetAttrVnum(GetVnum());
					const CSpecialAttrGroup* pAttrGroup = ITEM_MANAGER::instance().GetSpecialAttrGroup(dwAttrVnum);
					if (NULL == pAttrGroup)
						break;
					for (itertype (pAttrGroup->m_vecAttrs) it = pAttrGroup->m_vecAttrs.begin(); it != pAttrGroup->m_vecAttrs.end(); it++)
					{
						m_pOwner->ApplyPoint(it->apply_type, bAdd ? it->apply_value : -it->apply_value);
					}
				}
			}
			break;
	}
}

bool CItem::IsEquipable() const
{
	switch (this->GetType())
	{
	case ITEM_COSTUME:
	case ITEM_ARMOR:
	case ITEM_WEAPON:
	case ITEM_ROD:
	case ITEM_PICK:
	case ITEM_UNIQUE:
	case ITEM_DS:
	case ITEM_SPECIAL_DS:
	case ITEM_RING:
	case ITEM_BELT:
#ifdef __ITEM_SHINING__
	case ITEM_SHINING:
#endif
	case ITEM_BOOSTER:
		return true;
	}

	return false;
}

// return false on error state
bool CItem::EquipTo(LPCHARACTER ch, BYTE bWearCell)
{
	if (!ch)
	{
		sys_err("EquipTo: nil character");
		return false;
	}

	// 용혼석 슬롯 index는 WEAR_MAX_NUM 보다 큼.
	if (IsDragonSoul())
	{
		if (bWearCell < WEAR_MAX_NUM || bWearCell >= WEAR_MAX_NUM + DRAGON_SOUL_DECK_MAX_NUM * DS_SLOT_MAX)
		{
			sys_err("EquipTo: invalid dragon soul cell (this: #%d %s wearflag: %d cell: %d)", GetOriginalVnum(), GetName(), GetSubType(), bWearCell - WEAR_MAX_NUM);
			return false;
		}
	}
	else
	{
		if (bWearCell >= WEAR_MAX_NUM)
		{
			sys_err("EquipTo: invalid wear cell (this: #%d %s wearflag: %d cell: %d)", GetOriginalVnum(), GetName(), GetWearFlag(), bWearCell);
			return false;
		}
	}

	if (ch->GetWear(bWearCell))
	{
		sys_err("EquipTo: item already exist (this: #%d %s cell: %d %s)", GetOriginalVnum(), GetName(), bWearCell, ch->GetWear(bWearCell)->GetName());
		return false;
	}
	

    if (GetType() == ITEM_COSTUME)
    {
        ch->SetLastEquipItemTime(get_dword_time());
    }

	if (GetOwner())
	{
		if (IsStackable() && GetCount() > 1)
		{
			int count = GetCount();
			LPITEM item2 = ITEM_MANAGER::instance().CreateItem(GetVnum(), count - 1);
			ITEM_MANAGER::instance().RealCopy(this, item2);
			SetCount(1);
			LPCHARACTER owner = GetOwner();
			int cell = GetCell();
			RemoveFromCharacter();
			item2->AddToCharacter(owner, TItemPos(INVENTORY,cell));
		}
		else
		{
			RemoveFromCharacter();
		}
	}

	ch->SetWear(bWearCell, this); // 여기서 패킷 나감

	m_pOwner = ch;
	m_bEquipped = true;
	m_wCell	= INVENTORY_MAX_NUM + bWearCell;


	DWORD dwImmuneFlag = 0;

	for (int i = 0 ; i < WEAR_MAX_NUM; i++) 
	{
		LPITEM pItem = m_pOwner->GetWear(i);
		if (pItem)
		{
			SET_BIT(dwImmuneFlag, m_pOwner->GetWear(i)->GetImmuneFlag());
		}
	}

	if (IsDragonSoul())
	{
		DSManager::instance().ActivateDragonSoul(this);
	}
	else
	{
		ModifyPoints(true);	
		StartUniqueExpireEvent();
		if (ITEM_LIMIT_MAX_NUM != GetProto()->cLimitTimerBasedOnWearIndex)
			StartTimerBasedOnWearExpireEvent();

		// ACCESSORY_REFINE
		StartAccessorySocketExpireEvent();
		// END_OF_ACCESSORY_REFINE
	}

	ch->BuffOnAttr_AddBuffsFromItem(this);

	m_pOwner->ComputeBattlePoints();

#ifdef __PENDANT__
	if (IsPendant())
		m_pOwner->ComputePoints();
	else
		m_pOwner->UpdatePacket();
#endif

	Save();

	return (true);
}

bool CItem::Unequip()
{
	if (!m_pOwner || GetCell() < INVENTORY_MAX_NUM)
	{
		// ITEM_OWNER_INVALID_PTR_BUG
		sys_err("%s %u m_pOwner %p, GetCell %d", 
				GetName(), GetID(), get_pointer(m_pOwner), GetCell());
		// END_OF_ITEM_OWNER_INVALID_PTR_BUG
		return false;
	}
	
	if (this != m_pOwner->GetWear(GetCell() - INVENTORY_MAX_NUM))
	{
		sys_err("m_pOwner->GetWear() != this");
		return false;
	}

	if (IsDragonSoul())
	{
		DSManager::instance().DeactivateDragonSoul(this);
	}
	else
	{
		ModifyPoints(false);
	}

	StopUniqueExpireEvent();

	if (ITEM_LIMIT_MAX_NUM != GetProto()->cLimitTimerBasedOnWearIndex)
		StopTimerBasedOnWearExpireEvent();

	// ACCESSORY_REFINE
	StopAccessorySocketExpireEvent();
	// END_OF_ACCESSORY_REFINE

	m_pOwner->BuffOnAttr_RemoveBuffsFromItem(this);

	m_pOwner->SetWear(GetCell() - INVENTORY_MAX_NUM, NULL);

	DWORD dwImmuneFlag = 0;

	for (int i = 0 ; i < WEAR_MAX_NUM; i++) 
	{
		LPITEM pItem = m_pOwner->GetWear(i);
		if (pItem)
		{
			SET_BIT(dwImmuneFlag, m_pOwner->GetWear(i)->GetImmuneFlag());
		}
	}

	m_pOwner->ComputeBattlePoints();

#ifdef __PENDANT__
	quest::CQuestManager& q = quest::CQuestManager::instance();
	quest::PC* pPC = q.GetPC(m_pOwner->GetPlayerID());
	if (IsPendant() && pPC)
		m_pOwner->ComputePoints();
	else
		m_pOwner->UpdatePacket();
#endif

	m_pOwner = NULL;
	m_wCell = 0;
	m_bEquipped	= false;

	return true;
}

int CItem::GetValue(DWORD idx)
{
	assert(idx < ITEM_VALUES_MAX_NUM);
	return GetProto()->alValues[idx];
}

void CItem::SetExchanging(bool bOn)
{
	m_bExchanging = bOn;
}

void CItem::Save()
{
	if (m_bSkipSave)
		return;

	ITEM_MANAGER::instance().DelayedSave(this);
}

bool CItem::CreateSocket(BYTE bSlot, BYTE bGold)
{
	assert(bSlot < ITEM_SOCKET_MAX_NUM);

	if (m_alSockets[bSlot] != 0)
	{
		sys_err("Item::CreateSocket : socket already exist %s %d", GetName(), bSlot);
		return false;
	}

	if (bGold)
		m_alSockets[bSlot] = 2;
	else
		m_alSockets[bSlot] = 1;

	UpdatePacket();

	Save();
	return true;
}

void CItem::SetSockets(const int * c_al)
{
	thecore_memcpy(m_alSockets, c_al, sizeof(m_alSockets));
	Save();
}

void CItem::SetSocket(int i, int v, bool bLog)
{
	assert(i < ITEM_SOCKET_MAX_NUM);
	m_alSockets[i] = v;
	UpdatePacket();
	Save();
	if (bLog)
		LogManager::instance().ItemLog(i, v, 0, GetID(), "SET_SOCKET", "", "", GetOriginalVnum());
}

long long CItem::GetGold()
{
	if (IS_SET(GetFlag(), ITEM_FLAG_COUNT_PER_1GOLD))
	{
		if (GetProto()->dwGold == 0)
			return GetCount();
		else
			return GetCount() / GetProto()->dwGold;
	}
	else
		return GetProto()->dwGold;
}

long long CItem::GetShopBuyPrice()
{
	return GetProto()->dwShopBuyPrice;
}

bool CItem::IsOwnership(LPCHARACTER ch)
{
	if (!m_pkOwnershipEvent)
		return true;

	return m_dwOwnershipPID == ch->GetPlayerID() ? true : false;
}

EVENTFUNC(ownership_event)
{
	item_event_info* info = dynamic_cast<item_event_info*>( event->info );

	if ( info == NULL )
	{
		sys_err( "ownership_event> <Factor> Null pointer" );
		return 0;
	}

	LPITEM pkItem = info->item;

	pkItem->SetOwnershipEvent(NULL);

	TPacketGCItemOwnership p;

	p.bHeader	= HEADER_GC_ITEM_OWNERSHIP;
	p.dwVID	= pkItem->GetVID();
	p.szName[0]	= '\0';

	pkItem->PacketAround(&p, sizeof(p));
	return 0;
}

void CItem::SetOwnershipEvent(LPEVENT pkEvent)
{
	m_pkOwnershipEvent = pkEvent;
}

void CItem::SetOwnership(LPCHARACTER ch, int iSec)
{
	if (!ch)
	{
		if (m_pkOwnershipEvent)
		{
			event_cancel(&m_pkOwnershipEvent);
			m_dwOwnershipPID = 0;

			TPacketGCItemOwnership p;

			p.bHeader	= HEADER_GC_ITEM_OWNERSHIP;
			p.dwVID	= m_dwVID;
			p.szName[0]	= '\0';

			PacketAround(&p, sizeof(p));
		}
		return;
	}

	if (m_pkOwnershipEvent)
		return;

	if (true == LC_IsEurope())
	{
		if (iSec <= 10)
			iSec = 30;
	}

	m_dwOwnershipPID = ch->GetPlayerID();

	item_event_info* info = AllocEventInfo<item_event_info>();
	strlcpy(info->szOwnerName, ch->GetName(), sizeof(info->szOwnerName));
	info->item = this;

	SetOwnershipEvent(event_create(ownership_event, info, PASSES_PER_SEC(iSec)));

	TPacketGCItemOwnership p;

	p.bHeader = HEADER_GC_ITEM_OWNERSHIP;
	p.dwVID = m_dwVID;
	strlcpy(p.szName, ch->GetName(), sizeof(p.szName));

	PacketAround(&p, sizeof(p));
}

bool CItem::HasOwnershipEvent() const
{
	return m_pkOwnershipEvent != NULL;
}

int CItem::GetSocketCount()
{	
	if (IsRealTimeItem())
		return 0;
	
	for (int i = 0; i < ITEM_SOCKET_MAX_NUM; i++)
	{
		if (GetSocket(i) == 0)
			return i;
	}
	return ITEM_SOCKET_MAX_NUM;
}

bool CItem::AddSocket()
{
	int count = GetSocketCount();
	if (count == ITEM_SOCKET_MAX_NUM)
		return false;
	m_alSockets[count] = 1;
	return true;
}

void CItem::AlterToSocketItem(int iSocketCount)
{
	if (iSocketCount >= ITEM_SOCKET_MAX_NUM)
	{
		sys_log(0, "Invalid Socket Count %d, set to maximum", ITEM_SOCKET_MAX_NUM);
		iSocketCount = ITEM_SOCKET_MAX_NUM;
	}

	for (int i = 0; i < iSocketCount; ++i)
		SetSocket(i, 1);
}

void CItem::AlterToMagicItem()
{
	int idx = GetAttributeSetIndex();

	if (idx < 0)
		return;

	//      Appeariance Second Third
	// Weapon 50        20     5
	// Armor  30        10     2
	// Acc    20        10     1

	int iSecondPct;
	int iThirdPct;

	if (g_iUseLocale)
	{
		switch (GetType())
		{
			case ITEM_WEAPON:
				iSecondPct = 20;
				iThirdPct = 5;
				break;

			case ITEM_ARMOR:
			case ITEM_COSTUME:
				if (GetSubType() == ARMOR_BODY)
				{
					iSecondPct = 10;
					iThirdPct = 2;
				}
				else
				{
					iSecondPct = 10;
					iThirdPct = 1;
				}
				break;

			default:
				return;
		}
	}
	else
	{
		switch (GetType())
		{
			case ITEM_WEAPON:
				iSecondPct = 30;
				iThirdPct = 15;
				break;

			case ITEM_ARMOR:
			case ITEM_COSTUME:
				if (GetSubType() == ARMOR_BODY)
				{
					iSecondPct = 20;
					iThirdPct = 10;
				}
				else
				{
					iSecondPct = 10;
					iThirdPct = 5;
				}
				break;

			default:
				return;
		}
	}

	// 100% 확률로 좋은 속성 하나
	PutAttribute(aiItemMagicAttributePercentHigh);

	if (GetType() != ITEM_COSTUME)
	{
		if (number(1, 100) <= iSecondPct)
			PutAttribute(aiItemMagicAttributePercentLow);

		if (number(1, 100) <= iThirdPct)
			PutAttribute(aiItemMagicAttributePercentLow);
	}
}

DWORD CItem::GetRefineFromVnum()
{
	return ITEM_MANAGER::instance().GetRefineFromVnum(GetVnum());
}

int CItem::GetRefineLevel()
{
	const char* name = GetBaseName();
	char* p = const_cast<char*>(strrchr(name, '+'));

	if (!p)
		return 0;

	int	rtn = 0;
	str_to_number(rtn, p+1);

	const char* locale_name = GetName();
	p = const_cast<char*>(strrchr(locale_name, '+'));

	if (p)
	{
		int	locale_rtn = 0;
		str_to_number(locale_rtn, p+1);
		if (locale_rtn != rtn)
		{
			sys_err("refine_level_based_on_NAME(%d) is not equal to refine_level_based_on_LOCALE_NAME(%d).", rtn, locale_rtn);
		}
	}

	return rtn;
}

bool CItem::IsPolymorphItem()
{
	return GetType() == ITEM_POLYMORPH;
}

#if defined(__BL_OFFICIAL_LOOT_FILTER__)
long CItem::GetWearingLevelLimit() const
{
	if (m_pProto)
	{
		for (int i = 0; i < ITEM_LIMIT_MAX_NUM; ++i)
			if (m_pProto->aLimits[i].bType == LIMIT_LEVEL)
				return m_pProto->aLimits[i].lValue;
	}
	
	return 0;
}

bool CItem::IsHairDye() const
{
	switch (GetVnum())
	{
	case 70202:
	case 70203:
	case 70204:
	case 70205:
	case 70206:
		return true;
	default:
		return false;
	}
}
#endif

EVENTFUNC(unique_expire_event)
{
	item_event_info* info = dynamic_cast<item_event_info*>( event->info );

	if ( info == NULL )
	{
		sys_err( "unique_expire_event> <Factor> Null pointer" );
		return 0;
	}

	LPITEM pkItem = info->item;

	if (pkItem->GetValue(2) == 0)
	{
		if (pkItem->GetSocket(ITEM_SOCKET_UNIQUE_REMAIN_TIME) <= 1)
		{
			sys_log(0, "UNIQUE_ITEM: expire %s %u", pkItem->GetName(), pkItem->GetID());
			pkItem->SetUniqueExpireEvent(NULL);
			ITEM_MANAGER::instance().RemoveItem(pkItem, "UNIQUE_EXPIRE");
			return 0;
		}
		else
		{
			pkItem->SetSocket(ITEM_SOCKET_UNIQUE_REMAIN_TIME, pkItem->GetSocket(ITEM_SOCKET_UNIQUE_REMAIN_TIME) - 1);
			return PASSES_PER_SEC(60);
		}
	}
	else
	{
		time_t cur = get_global_time();
		
		if (pkItem->GetSocket(ITEM_SOCKET_UNIQUE_REMAIN_TIME) <= cur)
		{
			pkItem->SetUniqueExpireEvent(NULL);
			ITEM_MANAGER::instance().RemoveItem(pkItem, "UNIQUE_EXPIRE");
			return 0;
		}
		else
		{
			// 게임 내에 시간제 아이템들이 빠릿빠릿하게 사라지지 않는 버그가 있어
			// 수정
			// by rtsummit
			if (pkItem->GetSocket(ITEM_SOCKET_UNIQUE_REMAIN_TIME) - cur < 600)
				return PASSES_PER_SEC(pkItem->GetSocket(ITEM_SOCKET_UNIQUE_REMAIN_TIME) - cur);
			else
				return PASSES_PER_SEC(600);
		}
	}
}

// 시간 후불제
// timer를 시작할 때에 시간 차감하는 것이 아니라, 
// timer가 발화할 때에 timer가 동작한 시간 만큼 시간 차감을 한다.
EVENTFUNC(timer_based_on_wear_expire_event)
{
	item_event_info* info = dynamic_cast<item_event_info*>( event->info );

	if ( info == NULL )
	{
		sys_err( "expire_event <Factor> Null pointer" );
		return 0;
	}

	LPITEM pkItem = info->item;
	int remain_time = pkItem->GetSocket(ITEM_SOCKET_REMAIN_SEC) - processing_time/passes_per_sec;
	if (remain_time <= 0)
	{
		sys_log(0, "ITEM EXPIRED : expired %s %u", pkItem->GetName(), pkItem->GetID());
		pkItem->SetTimerBasedOnWearExpireEvent(NULL);
		pkItem->SetSocket(ITEM_SOCKET_REMAIN_SEC, 0);
	
		// 일단 timer based on wear 용혼석은 시간 다 되었다고 없애지 않는다.
		if (pkItem->IsDragonSoul())
		{
			DSManager::instance().DeactivateDragonSoul(pkItem);
		}
		else
		{
			ITEM_MANAGER::instance().RemoveItem(pkItem, "TIMER_BASED_ON_WEAR_EXPIRE");
		}
		return 0;
	}
	pkItem->SetSocket(ITEM_SOCKET_REMAIN_SEC, remain_time);
	return PASSES_PER_SEC (MIN (60, remain_time));
}

EVENTFUNC(timer_active_expire_event)
{
	item_event_info* info = dynamic_cast<item_event_info*>(event->info);

	if (info == NULL)
	{
		sys_err("timer_active_expire_event> <Factor> Null pointer" );
		return 0;
	}

	LPITEM pkItem = info->item;

	if (pkItem->GetSocket(ITEM_SOCKET_UNIQUE_REMAIN_TIME) <= 1)
	{
		sys_log(0, "ACTIVE_ITEM: expire %s %u", pkItem->GetName(), pkItem->GetID());
		pkItem->SetTimerActiveExpireEvent(NULL);
		pkItem->SetSocket(ITEM_SOCKET_REMAIN_SEC, 0);
		
		if (pkItem->GetType() == ITEM_BLEND)
		{
			const TItemTable* proto = pkItem->GetProto();
			BYTE apply = proto->aApplies[0].bType;
			int apply_type = aApplyInfo[apply].bPointType;
			LPCHARACTER owner = pkItem->GetOwner();
			
			if (owner)
			{
				CAffect * pAffect = owner->FindAffect(AFFECT_BLEND, apply_type);
				
				if (pAffect)
					owner->RemoveAffect(pAffect);
			}
		}
		else if (pkItem->GetType() == ITEM_MOUNT)
		{
			LPCHARACTER owner = pkItem->GetOwner();

			if (owner)
			{
				owner->HorseUnsummon();
			}
		}
		else if (pkItem->GetType() == ITEM_PET)
		{
			LPCHARACTER owner = pkItem->GetOwner();

			if (owner)
			{
				owner->UnsummonPetItem(pkItem);
			}
		}
		else if (pkItem->GetType() == ITEM_EVENT)
		{
			const TItemTable* proto = pkItem->GetProto();
			BYTE apply = proto->aApplies[0].bType;
			int apply_type = aApplyInfo[apply].bPointType;
			LPCHARACTER owner = pkItem->GetOwner();
			
			if (owner)
			{
				CAffect * pAffect = owner->FindAffect(AFFECT_SHARD_CRYSTAL, apply_type);
				
				if (pAffect)
					owner->RemoveAffect(pAffect);
			}
		}
		ITEM_MANAGER::instance().RemoveItem(pkItem, "ACTIVE_EXPIRE");
		return 0;
	}
	else
	{
		pkItem->SetSocket(ITEM_SOCKET_UNIQUE_REMAIN_TIME, pkItem->GetSocket(ITEM_SOCKET_UNIQUE_REMAIN_TIME) - 1);
		return PASSES_PER_SEC(60);
	}
}

void CItem::SetUniqueExpireEvent(LPEVENT pkEvent)
{
	m_pkUniqueExpireEvent = pkEvent;
}

void CItem::SetTimerBasedOnWearExpireEvent(LPEVENT pkEvent)
{
	m_pkTimerBasedOnWearExpireEvent = pkEvent;
}

EVENTFUNC(real_time_expire_event)
{
	const item_vid_event_info* info = reinterpret_cast<const item_vid_event_info*>(event->info);

	if (NULL == info)
		return 0;

	const LPITEM item = ITEM_MANAGER::instance().FindByVID( info->item_vid );

	if (NULL == item)
		return 0;

	const time_t current = get_global_time();

	if (current > item->GetSocket(0))
	{
		if (item->GetType() == ITEM_PET && item->GetSubType() == PET_UPBRINGING)
		{
			if (item->IsActive())
			{
				item->GetOwner()->ToggleItem(item);
			}
		}
		else
		{
			if (item->GetType() == ITEM_MOUNT)
			{
				LPCHARACTER owner = item->GetOwner();

				if (owner)
				{
					owner->HorseUnsummon();
				}
			}
			else if (item->GetType() == ITEM_PET)
			{
				LPCHARACTER owner = item->GetOwner();

				if (owner)
				{
					owner->UnsummonPetItem(item);
				}
			}

			else if (item->GetType() == ITEM_EVENT )
			{
				LPCHARACTER owner = item->GetOwner();
				
				if (item->IsActive())
				{
					owner->ToggleItem(item);
				}
			}

			sys_log(0, "REAL_TIME_EXPIRE: vnum %d window %d pos %d", item->GetVnum(), item->GetWindow(), item->GetCell());
			ITEM_MANAGER::instance().RemoveItem(item, "REAL_TIME_EXPIRE");
		}

		return 0;
	}

	return PASSES_PER_SEC(1);
}

void CItem::StartRealTimeExpireEvent()
{
	if (m_pkRealTimeExpireEvent)
		return;
	
	for (int i=0 ; i < ITEM_LIMIT_MAX_NUM ; i++)
	{
		if (LIMIT_REAL_TIME == GetProto()->aLimits[i].bType || LIMIT_REAL_TIME_START_FIRST_USE == GetProto()->aLimits[i].bType)
		{
			if (GetSocket(2) == 1)
				return;
			
			item_vid_event_info* info = AllocEventInfo<item_vid_event_info>();
			info->item_vid = GetVID();

			m_pkRealTimeExpireEvent = event_create( real_time_expire_event, info, PASSES_PER_SEC(1));

			sys_log(0, "REAL_TIME_EXPIRE: StartRealTimeExpireEvent");

			return;
		}
	}
}

void CItem::StopRealTimeExpireEvent()
{
	event_cancel(&m_pkRealTimeExpireEvent);
}

bool CItem::IsRealTimeItem()
{
	if(!GetProto())
		return false;
	for (int i=0 ; i < ITEM_LIMIT_MAX_NUM ; i++)
	{
		if (LIMIT_REAL_TIME == GetProto()->aLimits[i].bType)
			return true;
	}
	return false;
}

void CItem::StartUniqueExpireEvent()
{
	if (GetType() != ITEM_UNIQUE)
		return;

	if (m_pkUniqueExpireEvent)
		return;

	//기간제 아이템일 경우 시간제 아이템은 동작하지 않는다
	if (IsRealTimeItem())
		return;

	// HARD CODING
	if (GetVnum() == UNIQUE_ITEM_HIDE_ALIGNMENT_TITLE)
		m_pOwner->ShowAlignment(false);

	int iSec = GetSocket(ITEM_SOCKET_UNIQUE_SAVE_TIME);

	if (iSec == 0)
		iSec = 60;
	else
		iSec = MIN(iSec, 60);

	SetSocket(ITEM_SOCKET_UNIQUE_SAVE_TIME, 0);

	item_event_info* info = AllocEventInfo<item_event_info>();
	info->item = this;

	SetUniqueExpireEvent(event_create(unique_expire_event, info, PASSES_PER_SEC(iSec)));
}

// 시간 후불제
// timer_based_on_wear_expire_event 설명 참조
void CItem::StartTimerBasedOnWearExpireEvent()
{
	if (m_pkTimerBasedOnWearExpireEvent)
		return;

	//기간제 아이템일 경우 시간제 아이템은 동작하지 않는다
	if (IsRealTimeItem())
		return;

	if (ITEM_LIMIT_MAX_NUM == GetProto()->cLimitTimerBasedOnWearIndex)
		return;

	int iSec = GetSocket(0);
	
	// 남은 시간을 분단위로 끊기 위해...
	if (0 != iSec)
	{
		iSec %= 60;
		if (0 == iSec)
			iSec = 60;
	}

	item_event_info* info = AllocEventInfo<item_event_info>();
	info->item = this;

	SetTimerBasedOnWearExpireEvent(event_create(timer_based_on_wear_expire_event, info, PASSES_PER_SEC(iSec)));
}

void CItem::SetTimerActiveExpireEvent(LPEVENT pkEvent)
{
	m_pkTimerActiveExpireEvent = pkEvent;
}


void CItem::StartTimerActiveExpireEvent()
{
	if (m_pkTimerActiveExpireEvent)
		return;

	int iSec = GetSocket(ITEM_SOCKET_UNIQUE_SAVE_TIME);

	if (iSec == 0)
		iSec = 60;
	else
		iSec = MIN(iSec, 60);

	SetSocket(ITEM_SOCKET_UNIQUE_SAVE_TIME, 0);

	item_event_info* info = AllocEventInfo<item_event_info>();
	info->item = this;

	SetTimerActiveExpireEvent(event_create(timer_active_expire_event, info, PASSES_PER_SEC(iSec)));
}

void CItem::StopUniqueExpireEvent()
{
	if (!m_pkUniqueExpireEvent)
		return;

	if (GetValue(2) != 0) // 게임시간제 이외의 아이템은 UniqueExpireEvent를 중단할 수 없다.
		return;

	// HARD CODING
	if (GetVnum() == UNIQUE_ITEM_HIDE_ALIGNMENT_TITLE)
		m_pOwner->ShowAlignment(true);

	SetSocket(ITEM_SOCKET_UNIQUE_SAVE_TIME, event_time(m_pkUniqueExpireEvent) / passes_per_sec);
	event_cancel(&m_pkUniqueExpireEvent);

	ITEM_MANAGER::instance().SaveSingleItem(this);
}

void CItem::StopTimerBasedOnWearExpireEvent()
{
	if (!m_pkTimerBasedOnWearExpireEvent)
		return;

	int remain_time = GetSocket(ITEM_SOCKET_REMAIN_SEC) - event_processing_time(m_pkTimerBasedOnWearExpireEvent) / passes_per_sec;

	SetSocket(ITEM_SOCKET_REMAIN_SEC, remain_time);
	event_cancel(&m_pkTimerBasedOnWearExpireEvent);

	ITEM_MANAGER::instance().SaveSingleItem(this);
}

void CItem::StopTimerActiveExpireEvent()
{	
	if (!m_pkTimerActiveExpireEvent)
		return;

	SetSocket(ITEM_SOCKET_UNIQUE_SAVE_TIME, event_time(m_pkTimerActiveExpireEvent) / passes_per_sec);
	event_cancel(&m_pkTimerActiveExpireEvent);

	ITEM_MANAGER::instance().SaveSingleItem(this);
}

void CItem::ApplyAddon(int iAddonType)
{
	CItemAddonManager::instance().ApplyAddonTo(iAddonType, this);
}

int CItem::GetSpecialGroup() const
{ 
	return ITEM_MANAGER::instance().GetSpecialGroupFromItem(GetVnum()); 
}

//
// 악세서리 소켓 처리.
//
bool CItem::IsAccessoryForSocket()
{
	return (m_pProto->bType == ITEM_ARMOR && (m_pProto->bSubType == ARMOR_WRIST || m_pProto->bSubType == ARMOR_NECK || m_pProto->bSubType == ARMOR_EAR)) ||
		(m_pProto->bType == ITEM_BELT);				// 2013년 2월 새로 추가된 '벨트' 아이템의 경우 기획팀에서 악세서리 소켓 시스템을 그대로 이용하자고 함.
}

#ifdef ENABLE_PERMA_ACCESSORY_SYSTEM
void CItem::SetAccessorySocketGrade(int iGrade, bool is_perma) 
{ 
	SetSocket(0, MINMAX(0, iGrade, GetAccessorySocketMaxGrade())); 
	int iDownTime = aiAccessorySocketDegradeTime[GetAccessorySocketGrade()];
	if (is_perma)
		SetAccessorySocketDownGradeTime(0);
	else
		SetAccessorySocketDownGradeTime(iDownTime);
}
#else
void CItem::SetAccessorySocketGrade(int iGrade)
{
	SetSocket(0, MINMAX(0, iGrade, GetAccessorySocketMaxGrade()));

	int iDownTime = aiAccessorySocketDegradeTime[GetAccessorySocketGrade()];

	//if (test_server)
	//	iDownTime /= 60;

	SetAccessorySocketDownGradeTime(iDownTime);
}
#endif

void CItem::SetAccessorySocketMaxGrade(int iMaxGrade) 
{ 
	SetSocket(1, MINMAX(0, iMaxGrade, ITEM_ACCESSORY_SOCKET_MAX_NUM)); 
}

void CItem::SetAccessorySocketDownGradeTime(DWORD time)
{
#ifdef ENABLE_PERMA_ACCESSORY_SYSTEM
	if (GetSocket(2) != 99999)
#endif
		SetSocket(2, time);

	if (test_server && GetOwner())
		GetOwner()->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%s에서 소켓 빠질때까지 남은 시간 %d"), GetName(), time);
}

EVENTFUNC(accessory_socket_expire_event)
{
	item_vid_event_info* info = dynamic_cast<item_vid_event_info*>( event->info );

	if ( info == NULL )
	{
		sys_err( "accessory_socket_expire_event> <Factor> Null pointer" );
		return 0;
	}

	LPITEM item = ITEM_MANAGER::instance().FindByVID(info->item_vid);

	if (item->GetAccessorySocketDownGradeTime() <= 1)
	{
degrade:
		item->SetAccessorySocketExpireEvent(NULL);
		item->AccessorySocketDegrade();
		return 0;
	}
	else
	{
		int iTime = item->GetAccessorySocketDownGradeTime() - 60;

		if (iTime <= 1)
			goto degrade;

		item->SetAccessorySocketDownGradeTime(iTime);

		if (iTime > 60)
			return PASSES_PER_SEC(60);
		else
			return PASSES_PER_SEC(iTime);
	}
}

void CItem::StartAccessorySocketExpireEvent()
{
	if (!IsAccessoryForSocket())
		return;

	if (m_pkAccessorySocketExpireEvent)
		return;

	if (GetAccessorySocketMaxGrade() == 0)
		return;

	if (GetAccessorySocketGrade() == 0)
		return;

	int iSec = GetAccessorySocketDownGradeTime();
	SetAccessorySocketExpireEvent(NULL);

	if (iSec <= 1)
		iSec = 5;
	else
		iSec = MIN(iSec, 60);

	item_vid_event_info* info = AllocEventInfo<item_vid_event_info>();
	info->item_vid = GetVID();

	SetAccessorySocketExpireEvent(event_create(accessory_socket_expire_event, info, PASSES_PER_SEC(iSec)));
}

void CItem::StopAccessorySocketExpireEvent()
{
	if (!m_pkAccessorySocketExpireEvent)
		return;

	if (!IsAccessoryForSocket())
		return;

	int new_time = GetAccessorySocketDownGradeTime() - (60 - event_time(m_pkAccessorySocketExpireEvent) / passes_per_sec);

	event_cancel(&m_pkAccessorySocketExpireEvent);

	if (new_time <= 1)
	{
		AccessorySocketDegrade();
	}
	else
	{
		SetAccessorySocketDownGradeTime(new_time);
	}
}
		
bool CItem::IsRideItem()
{
	if (ITEM_UNIQUE == GetType() && UNIQUE_SPECIAL_RIDE == GetSubType())
		return true;
	if (ITEM_UNIQUE == GetType() && UNIQUE_SPECIAL_MOUNT_RIDE == GetSubType())
		return true;
	return false;
}
		
bool CItem::IsRamadanRing()
{
	if (GetVnum() == UNIQUE_ITEM_RAMADAN_RING)
		return true;
	return false;
}

void CItem::ClearMountAttributeAndAffect()
{
	// LPCHARACTER ch = GetOwner();

	// ch->RemoveAffect(AFFECT_MOUNT);
	// ch->RemoveAffect(AFFECT_MOUNT_BONUS);

	// ch->MountVnum(0);

	// ch->PointChange(POINT_ST, 0);
	// ch->PointChange(POINT_DX, 0);
	// ch->PointChange(POINT_HT, 0);
	// ch->PointChange(POINT_IQ, 0);
}

// fixme
// 이거 지금은 안쓴데... 근데 혹시나 싶어서 남겨둠.
// by rtsummit
bool CItem::IsNewMountItem()
{
	// switch(GetVnum())
	// {
		// case 76000: case 76001: case 76002: case 76003: 
		// case 76004: case 76005: case 76006: case 76007:
		// case 76008: case 76009: case 76010: case 76011: 
		// case 76012: case 76013: case 76014:
			// return true;
	// }
	return false;
}

void CItem::SetAccessorySocketExpireEvent(LPEVENT pkEvent)
{
	m_pkAccessorySocketExpireEvent = pkEvent;
}

void CItem::AccessorySocketDegrade()
{
	if (GetAccessorySocketGrade() > 0)
	{
		LPCHARACTER ch = GetOwner();

#ifdef ENABLE_PERMA_ACCESSORY_SYSTEM
		if (GetSocket(2) == 99999)
			return;
#endif

		if (ch)
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("%s에 박혀있던 보석이 사라집니다."), GetName());
		}

		ModifyPoints(false);
		SetAccessorySocketGrade(GetAccessorySocketGrade() - 1);
		ModifyPoints(true);

		int iDownTime = aiAccessorySocketDegradeTime[GetAccessorySocketGrade()];

		if (test_server)
			iDownTime /= 60;

#ifdef ENABLE_PERMA_ACCESSORY_SYSTEM
		if (GetSocket(2) != 99999)
#endif
			SetAccessorySocketDownGradeTime(iDownTime);

		if (iDownTime)
			StartAccessorySocketExpireEvent();
	}
}

// ring에 item을 박을 수 있는지 여부를 체크해서 리턴
static const bool CanPutIntoRing(LPITEM ring, LPITEM item)
{
	return false;
}

bool CItem::CanPutInto(LPITEM item)
{
	if (item->GetType() == ITEM_BELT)
		return this->GetSubType() == USE_PUT_INTO_BELT_SOCKET;

	else if(item->GetType() == ITEM_RING)
		return CanPutIntoRing(item, this);

	else if (item->GetType() != ITEM_ARMOR)
		return false;
	
	std::map<DWORD, std::vector<DWORD>> infos = {
		{ 50623,	{14000,	16000,	17000} }, // Bois
		{ 50624,	{14020,	16020,	17020} }, // Cuivre
		{ 50625,	{14040,	16040,	17040} }, // Argent
		{ 50626,	{14060,	16060,	17060} }, // Or
		{ 50627,	{14080,	16080,	17080} }, // Jade
		{ 50628,	{14100,	16100,	17100} }, //  b?e
		{ 50629,	{14120,	16120,	17120} }, // Perle
		{ 50630,	{14140,	16140,	17140} }, // Or blanc
		{ 50631,	{14160,	16160,	17160} }, // Cristal
		{ 50632,	{14180,	16180,	17180} }, // Am?hyste
		{ 50633,	{14200,	16200,	17200} }, // Larme celeste
		{ 50634,	{14220,	16220,	17220} }, // Cristal d'?e
		{ 50635,	{14500,	16500,	17500} }, // Rubis
		{ 50636,	{14520,	16520,	17520} }, // Grenat
		{ 50637,	{14540,	16540,	17540} }, // Emeraude
		{ 50638,	{14560,	16560,	17560} }, // Saphir
		{ 50639,	{14570,	16570,	17620} }, // Tourmaline
		{ 50640,	{14580,	16580,	17580} }, // Or de dragon
		{ 50641,	{14590,	16590,	17590} }, // Kyanite
		// PERMAS
		{ 50650,	{14000,	16000,	17000} }, // Bois
		{ 50651,	{14020,	16020,	17020} }, // Cuivre
		{ 50652,	{14040,	16040,	17040} }, // Argent
		{ 50653,	{14060,	16060,	17060} }, // Or
		{ 50654,	{14080,	16080,	17080} }, // Jade
		{ 50655,	{14100,	16100,	17100} }, //  b?e
		{ 50656,	{14120,	16120,	17120} }, // Perle
		{ 50657,	{14140,	16140,	17140} }, // Or blanc
		{ 50658,	{14160,	16160,	17160} }, // Cristal
		{ 50659,	{14180,	16180,	17180} }, // Am?hyste
		{ 50660,	{14200,	16200,	17200} }, // Larme celeste
		{ 50661,	{14220,	16220,	17220} }, // Cristal d'?e
		{ 50662,	{14500,	16500,	17500} }, // Rubis
		{ 50663,	{14520,	16520,	17520} }, // Grenat
		{ 50664,	{14540,	16540,	17540} }, // Emeraude
		{ 50665,	{14560,	16560,	17560} }, // Saphir
		{ 50666,	{14570,	16570,	17620} }, // Tourmaline
		{ 50667,	{14580,	16580,	17580} }, // Or de dragon
		{ 50668,	{14590,	16590,	17590} }, // Kyanite
	};

	DWORD vnum = item->GetVnum();
	DWORD item_type = item->GetVnum() - (item->GetVnum() % 10);
	DWORD jewel = GetVnum();
	
	const auto& it = std::find_if(infos.begin(), infos.end(), [&] (const auto& data) {
		return std::find(data.second.begin(), data.second.end(), item_type) != data.second.end();
	});
	
	if (it != infos.end())
	{
		const auto& entry = infos.find(jewel);
		
		if (entry != infos.end())
		{
			const auto& found = std::find(entry->second.begin(), entry->second.end(), item_type);
			if (found != entry->second.end())
				return true;
		}
	
		return false;
	}
	
	if (item->GetSubType() == ARMOR_WRIST)
		vnum -= 14000;
	else if (item->GetSubType() == ARMOR_NECK)
		vnum -= 16000;
	else if (item->GetSubType() == ARMOR_EAR)
		vnum -= 17000;
	else
		return false;

	DWORD type = vnum / 20;

	if (type < 0 || type > 11)
	{
		type = (vnum - 170) / 20;

		if (50623 + type != GetVnum())
			return false;
		else
			return true;
	}
	else if (item->GetVnum() >= 16210 && item->GetVnum() <= 16219)
	{
		if (50625 != GetVnum())
			return false;
		else
			return true;
	}
	else if (item->GetVnum() >= 16230 && item->GetVnum() <= 16239)
	{
		if (50626 != GetVnum())
			return false;
		else
			return true;
	}

	return 50623 + type == GetVnum();
}

#ifdef ENABLE_PERMA_ACCESSORY_SYSTEM
bool CItem::CanPutIntoNew(LPITEM item)
{
	if (item->GetType() == ITEM_BELT)
		return this->GetSubType() == USE_PUT_INTO_BELT_SOCKET;
	else if(item->GetType() == ITEM_RING)
		return CanPutIntoRing(item, this);
	else if (item->GetType() != ITEM_ARMOR)
		return false;
	DWORD vnum = item->GetVnum();
	struct JewelAccessoryInfo
	{
		DWORD jewel;
		DWORD wrist;
		DWORD neck;
		DWORD ear;
	};
	const static JewelAccessoryInfo infos[] = { 
		{ 50623,	14000,	16000,	17000 }, // Bois
		{ 50624,	14020,	16020,	17020 }, // Cuivre
		{ 50625,	14040,	16040,	17040 }, // Argent
		{ 50626,	14060,	16060,	17060 }, // Or
		{ 50627,	14080,	16080,	17080 }, // Jade
		{ 50628,	14100,	16100,	17100 }, //  b?e
		{ 50629,	14120,	16120,	17120 }, // Perle
		{ 50630,	14140,	16140,	17140 }, // Or blanc
		{ 50631,	14160,	16160,	17160 }, // Cristal
		{ 50632,	14180,	16180,	17180 }, // Am?hyste
		{ 50633,	14200,	16200,	17200 }, // Larme celeste
		{ 50634,	14220,	16220,	17220 }, // Cristal d'?e
		{ 50635,	14500,	16500,	17500 }, // Rubis
		{ 50636,	14520,	16520,	17520 }, // Grenat
		{ 50637,	14540,	16540,	17540 }, // Emeraude
		{ 50638,	14560,	16560,	17560 }, // Saphir
		{ 50639,	14570,	16570,	17570 }, // Tourmaline
		{ 50640,	14580,	16580,	17580 }, // Or de dragon
		{ 50641,	14590,	16590,	17590 }, // Kyanite
		// PERMAS
		{ 50650,	14000,	16000,	17000 }, // Bois
		{ 50651,	14020,	16020,	17020 }, // Cuivre
		{ 50652,	14040,	16040,	17040 }, // Argent
		{ 50653,	14060,	16060,	17060 }, // Or
		{ 50654,	14080,	16080,	17080 }, // Jade
		{ 50655,	14100,	16100,	17100 }, //  b?e
		{ 50656,	14120,	16120,	17120 }, // Perle
		{ 50657,	14140,	16140,	17140 }, // Or blanc
		{ 50658,	14160,	16160,	17160 }, // Cristal
		{ 50659,	14180,	16180,	17180 }, // Am?hyste
		{ 50660,	14200,	16200,	17200 }, // Larme celeste
		{ 50661,	14220,	16220,	17220 }, // Cristal d'?e
		{ 50662,	14500,	16500,	17500 }, // Rubis
		{ 50663,	14520,	16520,	17520 }, // Grenat
		{ 50664,	14540,	16540,	17540 }, // Emeraude
		{ 50665,	14560,	16560,	17560 }, // Saphir
		{ 50666,	14570,	16570,	17570 }, // Tourmaline
		{ 50667,	14580,	16580,	17580 }, // Or de dragon
		{ 50668,	14590,	16590,	17590 }, // Kyanite
	};
	
	
	
	DWORD item_type = (item->GetVnum() / 10) * 10;
	for (unsigned int i = 0; i < sizeof(infos) / sizeof(infos[0]); i++)
	{
		const JewelAccessoryInfo& info = infos[i];
		switch(item->GetSubType())
		{
		case ARMOR_WRIST:
			if (info.wrist == item_type)
			{
				if (info.jewel == GetVnum())
				{
					return true;
				}
				else
				{
					return false;
				}
			}
			break;
		case ARMOR_NECK:
			if (info.neck == item_type)
			{
				if (info.jewel == GetVnum())
				{
					return true;
				}
				else
				{
					return false;
				}
			}
			break;
		case ARMOR_EAR:
			if (info.ear == item_type)
			{
				if (info.jewel == GetVnum())
				{
					return true;
				}
				else
				{
					return false;
				}
			}
			break;
		}
	}
	if (item->GetSubType() == ARMOR_WRIST)
		vnum -= 14000;
	else if (item->GetSubType() == ARMOR_NECK)
		vnum -= 16000;
	else if (item->GetSubType() == ARMOR_EAR)
		vnum -= 17000;
	else
		return false;
	DWORD type = vnum / 20;
	if (type < 0 || type > 11)
	{
		type = (vnum - 170) / 20;
		if (50623 + type != GetVnum())
			return false;
		else
			return true;
	}
	else if (item->GetVnum() >= 16210 && item->GetVnum() <= 16219)
	{
		if (50625 != GetVnum())
			return false;
		else
			return true;
	}
	else if (item->GetVnum() >= 16230 && item->GetVnum() <= 16239)
	{
		if (50626 != GetVnum())
			return false;
		else
			return true;
	}
	return 50623 + type == GetVnum();
}
#endif

bool CItem::CheckItemUseLevel(int nLevel)
{
	for (int i = 0; i < ITEM_LIMIT_MAX_NUM; ++i)
	{
		if (this->m_pProto->aLimits[i].bType == LIMIT_LEVEL)
		{
			if (this->m_pProto->aLimits[i].lValue > nLevel) return false;
			else return true;
		}
	}
	return true;
}

int CItem::FindApplyValue(BYTE bApplyType)
{
	if (m_pProto == NULL)
		return 0;

	for (int i = 0; i < ITEM_APPLY_MAX_NUM; ++i)
	{
		if (m_pProto->aApplies[i].bType == bApplyType)
			return m_pProto->aApplies[i].lValue;
	}

	return 0;
}

void CItem::CopySocketTo(LPITEM pItem)
{
	for (int i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
	{
		pItem->m_alSockets[i] = m_alSockets[i];
	}
}

int CItem::GetAccessorySocketGrade()
{
   	return MINMAX(0, GetSocket(0), GetAccessorySocketMaxGrade()); 
}

int CItem::GetAccessorySocketMaxGrade()
{
   	return MINMAX(0, GetSocket(1), ITEM_ACCESSORY_SOCKET_MAX_NUM);
}

int CItem::GetAccessorySocketDownGradeTime()
{
	return MINMAX(0, GetSocket(2), aiAccessorySocketDegradeTime[GetAccessorySocketGrade()]);
}

void CItem::AttrLog()
{
	const char * pszIP = NULL;

	if (GetOwner() && GetOwner()->GetDesc())
		pszIP = GetOwner()->GetDesc()->GetHostName();

	for (int i = 0; i < ITEM_SOCKET_MAX_NUM; ++i)
	{
		if (m_alSockets[i])
		{
			LogManager::instance().ItemLog(i, m_alSockets[i], 0, GetID(), "INFO_SOCKET", "", pszIP ? pszIP : "", GetOriginalVnum());
		}
	}

	for (int i = 0; i<ITEM_ATTRIBUTE_MAX_NUM; ++i)
	{
		int	type	= m_aAttr[i].bType;
		int value	= m_aAttr[i].sValue;

		if (type)
			LogManager::instance().ItemLog(i, type, value, GetID(), "INFO_ATTR", "", pszIP ? pszIP : "", GetOriginalVnum());
	}
}

int CItem::GetLevelLimit()
{
	for (int i = 0; i < ITEM_LIMIT_MAX_NUM; ++i)
	{
		if (this->m_pProto->aLimits[i].bType == LIMIT_LEVEL)
		{
			return this->m_pProto->aLimits[i].lValue;
		}
	}
	return 0;
}

bool CItem::OnAfterCreatedItem()
{
	// 아이템을 한 번이라도 사용했다면, 그 이후엔 사용 중이지 않아도 시간이 차감되는 방식
	if (ITEM_LIMIT_MAX_NUM != this->GetProto()->cLimitRealTimeFirstUseIndex)
	{
		// Socket1에 아이템의 사용 횟수가 기록되어 있으니, 한 번이라도 사용한 아이템은 타이머를 시작한다.
		if (0 != GetSocket(1))
		{
			StartRealTimeExpireEvent();
		}
	}

	return true;
}

bool CItem::IsDragonSoul()
{
	return GetType() == ITEM_DS;
}


int CItem::GiveMoreTime_Per(float fPercent)
{
	if (IsDragonSoul())
	{
		DWORD duration = DSManager::instance().GetDuration(this);
		int remain_sec = GetSocket(ITEM_SOCKET_REMAIN_SEC);
		int given_time = fPercent * duration / 100;
		if (remain_sec == duration)
			return false;
		if ((given_time + remain_sec) >= duration)
		{
			SetSocket(ITEM_SOCKET_REMAIN_SEC, duration);
			return duration - remain_sec;
		}
		else
		{
			SetSocket(ITEM_SOCKET_REMAIN_SEC, given_time + remain_sec);
			return given_time;
		}
	}
	// 우선 용혼석에 관해서만 하도록 한다.
	else
		return 0;
}

int CItem::GiveMoreTime_Fix(DWORD dwTime)
{
	if (IsDragonSoul())
	{
		DWORD duration = DSManager::instance().GetDuration(this);
		int remain_sec = GetSocket(ITEM_SOCKET_REMAIN_SEC);
		if (remain_sec == duration)
			return false;
		if ((dwTime + remain_sec) >= duration)
		{
			SetSocket(ITEM_SOCKET_REMAIN_SEC, duration);
			return duration - remain_sec; 
		}
		else
		{
			SetSocket(ITEM_SOCKET_REMAIN_SEC, dwTime + remain_sec);
			return dwTime;
		}
	}
	// 우선 용혼석에 관해서만 하도록 한다.
	else
		return 0;
}


int	CItem::GetDuration()
{
	if(!GetProto())
		return -1;

	for (int i=0 ; i < ITEM_LIMIT_MAX_NUM ; i++)
	{
		if (LIMIT_REAL_TIME == GetProto()->aLimits[i].bType)
			return GetProto()->aLimits[i].lValue;
	}
	
	if (ITEM_LIMIT_MAX_NUM != GetProto()->cLimitTimerBasedOnWearIndex)
		return GetProto()->aLimits[GetProto()->cLimitTimerBasedOnWearIndex].lValue;	

	return -1;
}

bool CItem::IsSameSpecialGroup(const LPITEM item) const
{
	// 서로 VNUM이 같다면 같은 그룹인 것으로 간주
	if (this->GetVnum() == item->GetVnum())
		return true;

	if (GetSpecialGroup() && (item->GetSpecialGroup() == GetSpecialGroup()))
		return true;

	return false;
}

#ifdef ENABLE_CHANGE_LOOK_SYSTEM

void CItem::SetChangeLook(DWORD changeLookVnum)
{
	SetChangeLookVnum(changeLookVnum);

	UpdatePacket();

	Save();
}

bool CItem::IsPossibleChangeLookLeft()
{
	switch (GetType())
	{
		case ITEM_WEAPON:
		{
			if (GetSubType() == WEAPON_ARROW)
				return false;

			return true;
		}
		case ITEM_ARMOR:
		{
			if (GetSubType() != ARMOR_BODY)
				return false;

			return true;
		}
		case ITEM_COSTUME:
		{
			switch (GetSubType())
			{
				case COSTUME_ACCE:
				case COSTUME_MOUNT:
				case COSTUME_PET:
					return false;
			}

			return true;
		}
		default:
			return false;
	}

	return false;
}

bool CItem::IsPossibleChangeLookRight(LPITEM left)
{
	
	if (left->GetVnum() == GetVnum())
		return false;

	if (GetType() == ITEM_COSTUME)
	{
		if (left->GetType() == ITEM_ARMOR && left->GetSubType() == ARMOR_BODY)
			return GetSubType() == COSTUME_BODY;
		
		if (left->GetType() == ITEM_COSTUME && left->GetSubType() == COSTUME_BODY)
			return GetSubType() == COSTUME_BODY;
		
		if (left->GetType() == ITEM_COSTUME && left->GetSubType() == COSTUME_HAIR)
			return GetSubType() == COSTUME_HAIR;
		
		if (left->GetType() == ITEM_WEAPON)
			return GetSubType() == COSTUME_WEAPON && GetValue(3) == left->GetSubType();
		
		return false;

	}

	if (left->GetType() == ITEM_COSTUME)
	{
		if (GetType() == ITEM_ARMOR && GetSubType() == ARMOR_BODY)
			return left->GetSubType() == COSTUME_BODY;
		if (GetType() == ITEM_WEAPON)
			return left->GetSubType() == COSTUME_WEAPON && left->GetValue(3) == GetSubType();
		
		return false;
	}
	
	if (GetType() == left->GetType() && GetSubType() == left->GetSubType())
		return true;
		
	if (left->GetType() == ITEM_WEAPON && GetType() == ITEM_WEAPON)
		return false;
	
	if (GetWearFlag() == left->GetWearFlag())
		return true;

	return false;
}
#endif

#ifdef __SPECIAL_INVENTORY_SYSTEM__
bool CItem::IsSkillBook()
{
	if (GetType() == ITEM_SKILLBOOK)
		return true;

	switch (GetVnum())
	{
		case 50513:
		case 61031:
		case 39008:
		case 39030:
		case 71001:
		case 71094:
		case 70102:
		case 50301:
		case 50302:
		case 50303:
		case 50304:
		case 50305:
		case 50306:
		case 50335:
		case 50336:
		case 50337:
		case 50338:
		case 50339:
		case 50340:
		case 50341:
		case 50342:
		case 50343:
		case 50344:
		case 50345:
		case 50346:
		case 50347:
		case 50348:
		case 50349:
		case 50600:
		case 50314:
		case 50315:
		case 50316:
		case 50525:
		case 55010:
		case 55011:
		case 55012:
		case 55013:
		case 55014:
		case 55015:
		case 55016:
		case 55017:
		case 55018:
		case 55019:
		case 55020:
		case 55021:
		case 55022:
		case 55023:
		case 55024:
		case 55025:
		case 55026:
		case 55027:
		case 50350:
		case 50351:
		case 50352:
			return true;
	}

	return false;
}

bool CItem::IsUpgradeItem()
{
	switch (GetVnum())
	{
	case 30003:
	case 30004:
	case 30005:
	case 30006:
	case 30007:
	case 30008:
	case 30009:
	case 30010:
	case 30011:
	case 30014:
	case 30015:
	case 30016:
	case 30017:
	case 30018:
	case 30019:
	case 30021:
	case 30022:
	case 30023:
	case 30025:
	case 30027:
	case 30028:
	case 30030:
	case 30031:
	case 30032:
	case 30033:
	case 30034:
	case 30035:
	case 30037:
	case 30038:
	case 30039:
	case 30040:
	case 30041:
	case 30042:
	case 30045:
	case 30046:
	case 30047:
	case 30048:
	case 30049:
	case 30050:
	case 30051:
	case 30052:
	case 30053:
	case 30055:
	case 30056:
	case 30057:
	case 30058:
	case 30059:
	case 30060:
	case 30061:
	case 30067:
	case 30069:
	case 30070:
	case 30071:
	case 30072:
	case 30073:
	case 30074:
	case 30075:
	case 30076:
	case 30077:
	case 30078:
	case 30079:
	case 30080:
	case 30081:
	case 30082:
	case 30083:
	case 30084:
	case 30085:
	case 30086:
	case 30087:
	case 30088:
	case 30089:
	case 30090:
	case 30091:
	case 30092:
	case 30192:
	case 30193:
	case 30194:
	case 30195:
	case 30196:
	case 30197:
	case 30198:
	case 30199:
	case 30220:
	case 30221:
	case 30222:
	case 30223:
	case 30224:
	case 30225:
	case 30226:
	case 30227:
	case 30228:
	case 30251:
	case 30252:
	case 30253:
	case 30254:
	case 30500:
	case 30501:
	case 30502:
	case 30503:
	case 30504:
	case 30505:
	case 30506:
	case 30507:
	case 30508:
	case 30509:
	case 30510:
	case 30511:
	case 30512:
	case 30513:
	case 30514:
	case 30515:
	case 30516:
	case 30517:
	case 30518:
	case 30519:
	case 30520:
	case 30521:
	case 30522:
	case 30523:
	case 30524:
	case 30525:
	case 30600:
	case 30601:
	case 30602:
	case 30603:
	case 30604:
	case 30605:
	case 30606:
	case 30607:
	case 30608:
	case 30609:
	case 30610:
	case 30611:
	case 30612:
	case 30614:
	case 30615:
	case 30616:
	case 30617:
	case 30618:
	case 30619:
	case 27799:
	case 27992:
	case 27993:
	case 27994:
	case 27987:
	case 30630:
	case 30629:
	case 30628:
	case 30627:
	case 30626:
	case 30625:
	case 30624:
	case 30623:
	case 85000:
	case 70254:
	case 70253:
	case 70252:
	case 70251:
	case 51001:
	case 30622:
	case 30621:
	case 30620:
	case 30559:
	case 30558:
	case 30557:
	case 30556:
	case 30555:
	case 30554:
	case 30550:
	case 30168:
	case 30167:
	case 30166:
	case 30165:
	case 27990:
	case 71123:
	case 71129:
	case 91106:
	case 91107:
	case 90080:
	case 90081:
	case 90082:
	case 97081:
	case 96065:
	case 96066:
	case 96067:
	case 96068:
	case 96069:
	case 96070:
	case 97086:
	//case 90210:
	//case 90216:
	case 90218:
	case 56002:
	case 56003:
	case 56004:
	case 56005:
	case 56006:
	case 56007:
	case 96092:
	case 91108:
	// case 90222:
	case 90200:
	case 90214:
	case 91110:
	case 91111:
	case 91109:
	case 30270:
	case 90428:
	case 90429:
	case 91118:
	case 91119:
	case 91010:
	case 91011:
	case 91012:
	case 91013:
	case 91014:
	case 91015:
	case 90010:
	case 90011:
	case 90012:
	case 91115:
	case 91116:
	case 91117:
	case 100300:
	case 100400:
	case 100500:
	case 55003:
	case 55004:
	case 55005:
	case 70031:
	case 50031:
		return true;
	}

	return false;
}

bool CItem::IsStone()
{
	if (GetType() == ITEM_METIN || (GetType() == ITEM_USE && GetSubType() == USE_PUT_INTO_ACCESSORY_SOCKET))
		return true;

	switch (GetVnum())
	{
		case 50601:
		case 50602:
		case 50603:
		case 50604:
		case 50605:
		case 50606:
		case 50607:
		case 50608:
		case 50609:
		case 50610:
		case 50611:
		case 50612:
		case 50613:
		case 50614:
		case 50615:
		case 50616:
		case 50617:
		case 50618:
		case 50619:
			return true;
	}

	return false;
}

bool CItem::IsGiftBox()
{
	if (GetType() == ITEM_GIFTBOX || GetType() == ITEM_TREASURE_BOX || GetType() == ITEM_TREASURE_KEY)
		return true;

	switch (GetVnum())
	{
		case 91123:
			return true;
	}

	return false;
}

bool CItem::IsEnchant()
{
	if (GetType()==ITEM_USE && GetSubType() == USE_BOOST_ATTR_ADD)
		return true;

	switch (GetVnum())
	{
		case 71084:
		case 100700:
		case 100701:
		case 71085:
		case 71151:
		case 10785:
		case 10786:
		case 10787:
		case 39004:
		case 71051:
		case 71052:
		case 91105:
			return true;
	}

	return false;
}

bool CItem::IsCostume()
{
	return GetType() == ITEM_COSTUME || GetType() == ITEM_SHINING;
}
#endif

#ifdef __PENDANT__
bool CItem::CheckEnchantToItem(LPITEM item2)
{
	const BYTE enchantType = GetSubType();
	const DWORD itemIdx = GetVnum();

	if (enchantType == USE_CHANGE_ATTRIBUTE)
	{
		if ((item2->IsPendant() && itemIdx != 10780) || (!item2->IsPendant() && itemIdx == 10780))
			return false;
		else if ((item2->IsPendantSoul() && itemIdx != 10785) || (!item2->IsPendantSoul() && itemIdx == 10785))
			return false;
	}
	else if (enchantType == USE_ADD_ATTRIBUTE_TALISMAN)
	{
		if ((item2->IsPendant() && itemIdx != 10781) || (!item2->IsPendant() && itemIdx == 10781))
			return false;
		else if ((item2->IsPendantSoul() && itemIdx != 10786) || (!item2->IsPendantSoul() && itemIdx == 10786))
			return false;
	}
	else if (enchantType == USE_ADD_ATTRIBUTE2)
	{
		if ((item2->IsPendant() && itemIdx != 10782) || (!item2->IsPendant() && itemIdx == 10782))
			return false;
		else if ((item2->IsPendantSoul() && itemIdx != 10787) || (!item2->IsPendantSoul() && itemIdx == 10787))
			return false;
	}
	return true;
}
bool CItem::IsPendantSoul()
{
	return (GetType() == ITEM_ARMOR && GetSubType() == ARMOR_PENDANT_SOUL) ? true : false;
}
bool CItem::IsPendant()
{
	if (GetType() == ITEM_ARMOR)
	{
		switch (GetSubType())
		{
		case ARMOR_PENDANT_FIRE:
		case ARMOR_PENDANT_ICE:
		case ARMOR_PENDANT_THUNDER:
		case ARMOR_PENDANT_WIND:
		case ARMOR_PENDANT_DARK:
		case ARMOR_PENDANT_EARTH:
			return true;
		}
	}
	return false;
}
#endif

bool CItem::IsAwake30Item()
{
	switch (GetVnum())
	{
		case 400:
		case 410:
		case 420:
		case 430:
		case 440:
		case 450:
			return true;
	}
	return false;
}

bool CItem::IsAwake75Item()
{
	switch (GetVnum())
	{
		case 600:
		case 610:
		case 620:
		case 630:
		case 640:
		case 650:
			return true;
	}
	return false;
}

bool CItem::IsActive()
{
	return (GetFlag() & ITEM_FLAG_TOGGLE) && GetSocket(ITEM_SOCKET_TOGGLE_ACTIVE) == 1;
}

void CItem::SetActive(bool active)
{
	if (!(GetFlag() & ITEM_FLAG_TOGGLE))
		return;

	if (active)
	{
		SetSocket(ITEM_SOCKET_TOGGLE_ACTIVE, 1);
		Lock(true);
	}
	else
	{
		SetSocket(ITEM_SOCKET_TOGGLE_ACTIVE, 0);
		Lock(false);
	}
}

#include "stdafx.h"
#include "utils.h"
#include "vector.h"
#include "char.h"
#include "sectree_manager.h"
#include "char_manager.h"
#include "mob_manager.h"
#include "New_PetSystem.h"
#include "../../common/VnumHelper.h"
#include "packet.h"
#include "item_manager.h"
#include "item.h"
#include "db.h"
#include "desc.h"
#include "skill.h"
#include "config.h"

extern int passes_per_sec;
EVENTINFO(newpetsystem_event_info)
{
	CNewPetSystem* pPetSystem;
};

// PetSystem을 update 해주는 event.
// PetSystem은 CHRACTER_MANAGER에서 기존 FSM으로 update 해주는 기존 chracters와 달리,
// Owner의 STATE를 update 할 때 _UpdateFollowAI 함수로 update 해준다.
// 그런데 owner의 state를 update를 CHRACTER_MANAGER에서 해주기 때문에,
// petsystem을 update하다가 pet을 unsummon하는 부분에서 문제가 생겼다.
// (CHRACTER_MANAGER에서 update 하면 chracter destroy가 pending되어, CPetSystem에서는 dangling 포인터를 가지고 있게 된다.)
// 따라서 PetSystem만 업데이트 해주는 event를 발생시킴.
EVENTFUNC(newpetsystem_update_event)
{
	newpetsystem_event_info* info = dynamic_cast<newpetsystem_event_info*>( event->info );
	if ( info == NULL )
	{
		sys_err( "check_speedhack_event> <Factor> Null pointer" );
		return 0;
	}

	CNewPetSystem*	pPetSystem = info->pPetSystem;

	if (NULL == pPetSystem)
		return 0;


	pPetSystem->Update(0);
	// 0.25초마다 갱신.
	return PASSES_PER_SEC(1) / 4;
}

DWORD GetNextPetExp(DWORD pet_level)
{
	if (pet_level >= PET_MAX_LEVEL)
		return INT_MAX;
	else
		return exppet_table[pet_level];
}

CNewPetActor::CNewPetActor(LPCHARACTER owner, DWORD vnum, DWORD options)
{
	m_dwVnum = vnum;
	m_dwVID = 0;
	m_dwLevel = 1;
	m_dwExp = 0;
	m_dwOptions = options;
	m_dwLastActionTime = 0;

	m_pkChar = 0;
	m_pkOwner = owner;

	m_originalMoveSpeed = 0;

	m_dwSummonItemVID = 0;
	m_dwSummonItemID = 0;
	m_dwSummonItemVnum = 0;

	m_dwEvolution = 0;
	m_dwduration = 0;
	m_dwtduration = 0;

	m_dwBirthday = 0;

	for (int x = 0; x < 3; ++x)
	{
		m_fbonuspet[x] = 0;
	}

	m_dwPetType = 0;
	m_dwSkillCount = 0;
	m_fIncrease_hp = 0.0;
	m_fIncrease_def = 0.0;
	m_fIncrease_att = 0.0;

	for (int i = 0; i < PET_SKILL_MAX; i++)
	{
		m_aPetSkills[i].vnum = 0;
		m_aPetSkills[i].level = 0;
	}
}

CNewPetActor::~CNewPetActor()
{
	Unsummon();

	m_pkOwner = 0;
}

void CNewPetActor::SetName(const std::string& name)
{
	std::string petName = "";

	if (0 != m_pkOwner &&
	    name.empty() &&
	    0 != m_pkOwner->GetName())
	{
		petName += "'s Pet";
	}
	else
		petName += name;

	if (true == IsSummoned())
		m_pkChar->SetName(petName);

	m_name = petName;
}

void CNewPetActor::SetLevel(DWORD level)
{
	m_pkChar->SetLevel(static_cast<char>(level));
	m_dwLevel = level;
	if(m_dwLevel == 81)
	{
		if (m_pkChar)
			CHARACTER_MANAGER::Instance().SetRewardData(REWARD_PET_81, m_pkOwner->GetName(), true);
	}
	else if (m_dwLevel == 105)
	{
		if (m_pkChar)
			CHARACTER_MANAGER::Instance().SetRewardData(REWARD_PET_105, m_pkOwner->GetName(), true);
	}
	else if (m_dwLevel == 120)
	{
		if (m_pkChar)
			CHARACTER_MANAGER::Instance().SetRewardData(REWARD_PET_120, m_pkOwner->GetName(), true);
	}
}

bool CNewPetActor::CanEvolve()
{
	if (GetEvolution() >= PET_GROWTH_EVOL_MAX)
		return false;

	if (GetLevel() >= 81 && GetEvolution() < PET_GROWTH_SKILL_OPEN_EVOL_LEVEL)
		return true;

	if (GetLevel() == 40 || GetLevel() == 80)
		if (GetExp() == GetNextPetExp(GetLevel()))
			return true;
	return false;
}

void CNewPetActor::EvolvePet()
{
	if (!CanEvolve())
		return;

	m_dwEvolution++;
	if (m_dwEvolution != PET_GROWTH_SKILL_OPEN_EVOL_LEVEL)
	{
		m_dwExp = 0;
		m_dwLevel++;
	}

	std::unique_ptr<SQLMsg> (DBManager::instance().DirectQuery("UPDATE new_petsystem SET level = %d, evolution=%d, exp=%d WHERE id = %u ",
	                                  GetLevel(), m_dwEvolution, GetExp(), ITEM_MANAGER::instance().FindByVID(GetSummonItemVID())->GetID()));

	LPITEM item = m_pSummonItem;

	Unsummon();
	Summon(item);

	if (m_pkOwner)
		m_pkOwner->SendPetItemsInformation();
}

void CNewPetActor::CheckEvolLevel()
{
	if (CanEvolve())
	{
		TPacketGCPet packet;
		packet.header = HEADER_GC_PET;
		packet.subheader = PET_SUBHEADER_GC_FLASH_EVENT;
		packet.size = sizeof(packet) + sizeof(BYTE);

		if (m_pkOwner && m_pkOwner->GetDesc())
		{
			BYTE bIndex = 1;
			m_pkOwner->GetDesc()->BufferedPacket(&packet, sizeof(packet));
			m_pkOwner->GetDesc()->Packet(&bIndex, sizeof(bIndex));
		}
	}
}

void CNewPetActor::GiveExp(DWORD exp)
{
	if (GetLevel() >= PET_MAX_LEVEL)
		return;
	
	if (!m_pkOwner)
		return;
	
	DWORD max_level = MIN(m_pkOwner->GetLevel(), gPlayerMaxLevel);
	
	if (GetLevel() > max_level)
		return;

	if (exp <= 0)
		return;

	DWORD next_exp = GetNextPetExp(GetLevel());
	DWORD current_exp = GetExp();
	DWORD new_exp = 0;
	DWORD new_level = GetLevel();

	bool block_exp = false;
	bool bUpdate = false;
	while (current_exp + exp >= next_exp)
	{
		if (new_level >= PET_MAX_LEVEL)
		{
			exp = 0;
			break;
		}
		
		if (new_level >= max_level)
		{
			new_level = max_level;
			new_exp = next_exp;
			exp = 0;
			block_exp = true;
			break;
		}

		if (new_level == 40 || new_level == 80)
		{
			new_exp = next_exp;
			exp = 0;
			block_exp = true;
			break;
		}
		else
		{
			new_level++;
			if (new_level % 5 == 0)
			{
				// if (!bUpdate)
				// ClearBuff();
				bUpdate = true;
				m_fbonuspet[0] += m_fIncrease_hp;
				m_fbonuspet[1] += m_fIncrease_def;
				m_fbonuspet[2] += m_fIncrease_att;
			}

			exp -= next_exp - current_exp;
			current_exp = 0;

			if (exp <= 0)
				break;
		}

		next_exp = GetNextPetExp(new_level);
	}

	if (!block_exp)
	{
		if (exp > 0)
			new_exp = current_exp + exp;
		else
			new_exp = 0;
	}

	if (new_level != GetLevel())
		SendLevelUpEffect(std::abs<uint32_t>(new_level-GetLevel()));

	SetLevel(new_level);
	if (new_level >= PET_MAX_LEVEL)
	{
		new_exp = 0;
	}

	m_dwExp = new_exp;

	std::unique_ptr<SQLMsg> (DBManager::instance().DirectQuery("UPDATE new_petsystem SET level = %d, exp=%d, hp_bonus=%f, def_bonus=%f, att_bonus=%f WHERE id = %u ", GetLevel(), GetExp(), m_fbonuspet[0], m_fbonuspet[1], m_fbonuspet[2], ITEM_MANAGER::instance().FindByVID(GetSummonItemVID())->GetID()));

	if (bUpdate)
	{
		m_pkOwner->ComputePoints();
	}

	m_pkOwner->SendPetItemsInformation();

	CheckEvolLevel();
}

void CNewPetActor::SendLevelUpEffect(DWORD amount)
{
	if (!m_pkChar)
		return;

	TPacketGCPointChange pack;

	pack.header = HEADER_GC_CHARACTER_POINT_CHANGE;
	pack.dwVID = m_pkChar->GetVID();
	pack.type = POINT_LEVEL;
	pack.value = GetLevel();
	pack.amount = amount;
	m_pkChar->PacketAround(&pack, sizeof(pack));
}

void CNewPetActor::LearnSkill(BYTE skillSlotIndex, int skillVnum)
{
	m_aPetSkills[skillSlotIndex].vnum = skillVnum;
	m_aPetSkills[skillSlotIndex].level = 1;

	std::unique_ptr<SQLMsg> (DBManager::instance().DirectQuery("UPDATE new_petsystem SET skill1=%d, skill_level1=%d, skill2=%d, skill_level2=%d, skill3=%d, skill_level3=%d WHERE id = %u ",
	                                  m_aPetSkills[0].vnum, m_aPetSkills[0].level, m_aPetSkills[1].vnum, m_aPetSkills[1].level, m_aPetSkills[2].vnum, m_aPetSkills[2].level, ITEM_MANAGER::instance().FindByVID(GetSummonItemVID())->GetID()));

	if (m_pkOwner)
	{
		m_pkOwner->ComputePoints();
		m_pkOwner->SendPetItemsInformation();
	}
}

void CNewPetActor::UpgradeSkill(BYTE skillSlotIndex, int skillVnum)
{
	m_aPetSkills[skillSlotIndex].level++;

	std::unique_ptr<SQLMsg> (DBManager::instance().DirectQuery("UPDATE new_petsystem SET skill1=%d, skill_level1=%d, skill2=%d, skill_level2=%d, skill3=%d, skill_level3=%d WHERE id = %u ",
	                                  m_aPetSkills[0].vnum, m_aPetSkills[0].level, m_aPetSkills[1].vnum, m_aPetSkills[1].level, m_aPetSkills[2].vnum, m_aPetSkills[2].level, ITEM_MANAGER::instance().FindByVID(GetSummonItemVID())->GetID()));

	if (m_pkOwner)
	{
		m_pkOwner->ComputePoints();
		m_pkOwner->SendPetItemsInformation();
	}
}

void CNewPetActor::Unsummon()
{
	if (true == IsSummoned())
	{
		std::unique_ptr<SQLMsg> (DBManager::instance().DirectQuery("UPDATE new_petsystem SET level = %d, evolution=%d, exp=%d WHERE id = %u ",
		                                  GetLevel(), m_dwEvolution, GetExp(), ITEM_MANAGER::instance().FindByVID(GetSummonItemVID())->GetID()));

		this->ClearBuff();
		SetSummonItem(NULL);

		if (NULL != m_pkChar)
			M2_DESTROY_CHARACTER(m_pkChar);

		m_pkChar = 0;
		if (m_pkOwner)
			m_pkOwner->ComputePoints();
		m_dwVID = 0;
		m_dwLevel = 1;
		m_dwExp = 0;
	}
}

DWORD CNewPetActor::Summon(LPITEM pSummonItem, bool bSpawnFar)
{
	m_pSummonItem = pSummonItem;
	long x = m_pkOwner->GetX();
	long y = m_pkOwner->GetY();
	long z = m_pkOwner->GetZ();

	if (true == bSpawnFar)
	{
		x += (number(0, 1) * 2 - 1) * number(2000, 2500);
		y += (number(0, 1) * 2 - 1) * number(2000, 2500);
	}
	else
	{
		x += number(-100, 100);
		y += number(-100, 100);
	}

	if (0 != m_pkChar)
	{
		m_pkChar->Show (m_pkOwner->GetMapIndex(), x, y);
		m_dwVID = m_pkChar->GetVID();

		return m_dwVID;
	}

	char szQuery1[1024];
	snprintf(szQuery1, sizeof(szQuery1),
	         "SELECT name,level,exp,hp_bonus,def_bonus,att_bonus,"
	         "duration,tduration,evolution,birthday,pet_type,increase_hp,increase_def,increase_att,"
	         "skill_count, skill1, skill_level1, skill2, skill_level2, skill3, skill_level3, revealed FROM new_petsystem WHERE id = %d ", pSummonItem->GetID());
	std::unique_ptr<SQLMsg> pmsg2(DBManager::instance().DirectQuery(szQuery1));
	if (pmsg2->Get()->uiNumRows > 0)
	{
		int col = 0;
		MYSQL_ROW row = mysql_fetch_row(pmsg2->Get()->pSQLResult);
		m_name = row[col++];
		m_dwLevel = atoi(row[col++]);
		m_dwExp = atoi(row[col++]);
		m_fbonuspet[0] = atof(row[col++]);
		m_fbonuspet[1] = atof(row[col++]);
		m_fbonuspet[2] = atof(row[col++]);
		m_dwduration = atoi(row[col++]);
		m_dwtduration = atoi(row[col++]);
		m_dwEvolution = atoi(row[col++]);
		m_dwBirthday = atoi(row[col++]);
		m_dwPetType = atoi(row[col++]);
		m_fIncrease_hp = atof(row[col++]);
		m_fIncrease_def = atof(row[col++]);
		m_fIncrease_att = atof(row[col++]);
		m_dwSkillCount = atoi(row[col++]);
		for (int i = 0; i < PET_SKILL_MAX; i++)
		{
			m_aPetSkills[i].vnum = atoi(row[col++]);
			m_aPetSkills[i].level = atoi(row[col++]);
		}
		m_bRevealed = atoi(row[col++]);
	}
	else
	{
		sys_err("[CPetSystem::Summon] Failed to summon the pet. (item ID: %d)", pSummonItem->GetID());
		return 0;
	}

	DWORD dwSummonVnum = m_dwVnum;

	if (m_dwEvolution >= PET_GROWTH_EVOL_MAX)
	{
		DWORD mobVnum = pSummonItem->GetValue(3);

		if (mobVnum != 0)
		{
			const CMob* pkMob = NULL;
			if (!(pkMob = CMobManager::instance().Get(mobVnum)))
				sys_err("mob vnum evolution max doesn't exist (mob vnum %d item %d)", mobVnum, pSummonItem->GetVnum());
			else
				dwSummonVnum = mobVnum;
		}
		else
		{
			sys_log(0, "pet evolution max mob vnum not defined (item %d)", pSummonItem->GetVnum());
		}
	}

	m_pkChar = CHARACTER_MANAGER::instance().SpawnMob(
			dwSummonVnum,
			m_pkOwner->GetMapIndex(),
			x, y, z,
			false, (int)(m_pkOwner->GetRotation()+180), false);

	if (0 == m_pkChar)
	{
		sys_err("[CPetSystem::Summon] Failed to summon the pet. (vnum: %d)", m_dwVnum);
		return 0;
	}
	m_pkChar->SetPetEvolution(m_dwEvolution);

	SetName(m_name);
	SetLevel(m_dwLevel);
	SetExp(m_dwExp);
	m_pkChar->SetPet();

	m_pkChar->SetEmpire(m_pkOwner->GetEmpire());

	m_dwVID = m_pkChar->GetVID();

	SetSummonItem(pSummonItem);

	m_pkOwner->ComputePoints();
	m_pkChar->Show(m_pkOwner->GetMapIndex(), x, y, z);

	TPacketGCPet packet;
	packet.header = HEADER_GC_PET;
	packet.subheader = PET_SUBHEADER_GC_EVOL_INFO;
	packet.size = sizeof(packet) + sizeof(TPacketGCPetEvolInfo) * PET_GROWTH_EVOL_MAX;

	TPacketGCPetEvolInfo packet2;
	packet2.dwEvolLevel[0] = 40;
	packet2.dwEvolLevel[1] = 80;
	packet2.dwEvolLevel[2] = 1;
	packet2.dwEvolLevel[3] = 0;

	if (m_pkOwner && m_pkOwner->GetDesc())
	{
		m_pkOwner->GetDesc()->BufferedPacket(&packet, sizeof(packet));
		m_pkOwner->GetDesc()->Packet(&packet2, sizeof(packet2));
	}

	CheckEvolLevel();

	return m_dwVID;
}

void CNewPetActor::Reveal()
{
	if (!IsSummoned())
		return;

	m_bRevealed = 1;
	std::unique_ptr<SQLMsg> (DBManager::instance().DirectQuery("UPDATE new_petsystem SET revealed = %d WHERE id = %u ",
	                                  m_bRevealed, ITEM_MANAGER::instance().FindByVID(GetSummonItemVID())->GetID()));

	if (m_pkOwner)
		m_pkOwner->SendPetItemsInformation();
}

bool CNewPetActor::_UpdatAloneActionAI(float fMinDist, float fMaxDist)
{
	float fDist = number(fMinDist, fMaxDist);
	float r = (float)number (0, 359);
	float dest_x = GetOwner()->GetX() + fDist * cos(r);
	float dest_y = GetOwner()->GetY() + fDist * sin(r);

	m_pkChar->SetNowWalking(true);

	if (!m_pkChar->IsStateMove() && m_pkChar->Goto(dest_x, dest_y))
		m_pkChar->SendMovePacket(FUNC_WAIT, 0, 0, 0, 0);

	m_dwLastActionTime = get_dword_time();

	return true;
}

bool CNewPetActor::_UpdateFollowAI()
{
	if (0 == m_pkChar->m_pkMobData)
	{
		return false;
	}

	if (0 == m_originalMoveSpeed)
	{
		const CMob* mobData = CMobManager::Instance().Get(m_dwVnum);

		if (0 != mobData)
			m_originalMoveSpeed = mobData->m_table.sMovingSpeed;
	}
	float	START_FOLLOW_DISTANCE = 300.0f;
	float	START_RUN_DISTANCE = 900.0f;

	float	RESPAWN_DISTANCE = 4500.f;
	int		APPROACH = 290;

	//bool bDoMoveAlone = true;
	bool bRun = false;

	DWORD currentTime = get_dword_time();

	long ownerX = m_pkOwner->GetX();		long ownerY = m_pkOwner->GetY();
	long charX = m_pkChar->GetX();			long charY = m_pkChar->GetY();

	float fDist = DISTANCE_APPROX(charX - ownerX, charY - ownerY);

	if (fDist >= RESPAWN_DISTANCE)
	{
		float fOwnerRot = m_pkOwner->GetRotation() * 3.141592f / 180.f;
		float fx = -APPROACH * cos(fOwnerRot);
		float fy = -APPROACH * sin(fOwnerRot);
		if (m_pkChar->Show(m_pkOwner->GetMapIndex(), ownerX + fx, ownerY + fy))
		{
			return true;
		}
	}

	if (fDist >= START_FOLLOW_DISTANCE)
	{
		if( fDist >= START_RUN_DISTANCE)
		{
			bRun = true;
		}

		m_pkChar->SetNowWalking(!bRun);

		Follow(APPROACH);

		m_pkChar->SetLastAttacked(currentTime);
		m_dwLastActionTime = currentTime;
	}

	else
		m_pkChar->SendMovePacket(FUNC_WAIT, 0, 0, 0, 0);

	return true;
}

bool CNewPetActor::Update(DWORD deltaTime)
{
	bool bResult = true;

	if (NULL == ITEM_MANAGER::instance().FindByVID(GetSummonItemVID())
	    || ITEM_MANAGER::instance().FindByVID(GetSummonItemVID())->GetOwner() != GetOwner()
			)
	{
		Unsummon();
		return true;
	}

	if (IsSummoned() && HasOption(EPetOption_Followable))
		bResult = bResult && _UpdateFollowAI();

	return bResult;
}

bool CNewPetActor::Follow(float fMinDistance)
{
	if( !m_pkOwner || !m_pkChar)
		return false;

	float fOwnerX = m_pkOwner->GetX();
	float fOwnerY = m_pkOwner->GetY();

	float fPetX = m_pkChar->GetX();
	float fPetY = m_pkChar->GetY();

	float fDist = DISTANCE_SQRT(fOwnerX - fPetX, fOwnerY - fPetY);
	if (fDist <= fMinDistance)
		return false;

	m_pkChar->SetRotationToXY(fOwnerX, fOwnerY);

	float fx, fy;

	float fDistToGo = fDist - fMinDistance;
	GetDeltaByDegree(m_pkChar->GetRotation(), fDistToGo, &fx, &fy);

	if (!m_pkChar->Goto((int)(fPetX+fx+0.5f), (int)(fPetY+fy+0.5f)) )
		return false;

	m_pkChar->SendMovePacket(FUNC_WAIT, 0, 0, 0, 0, 0);

	return true;
}

void CNewPetActor::SetSummonItem (LPITEM pItem)
{
	if (NULL == pItem)
	{
		m_dwSummonItemVID = 0;
		m_dwSummonItemID = 0;
		m_dwSummonItemVnum = 0;
		return;
	}

	m_dwSummonItemVID = pItem->GetVID();
	m_dwSummonItemID = pItem->GetID();
	m_dwSummonItemVnum = pItem->GetVnum();
}


void CNewPetActor::GiveBuff()
{
	if (NULL == m_pkOwner)
		return;

	m_pkOwner->ApplyPoint(APPLY_MAX_HP_PCT, std::round(m_fbonuspet[0]));
	m_pkOwner->ApplyPoint(APPLY_MALL_DEFBONUS, std::round(m_fbonuspet[1]));
	m_pkOwner->ApplyPoint(APPLY_MALL_ATTBONUS, std::round(m_fbonuspet[2]));
	for (int i = 0; i < m_dwSkillCount; i++)
	{
		DWORD skillIndex = m_aPetSkills[i].vnum;
		DWORD skillLevel = m_aPetSkills[i].level;

		if (skillIndex == 0 || skillLevel == 0)
			continue;

		DWORD applyOn = CSkillManager::instance().GetPetSkillPoint(skillIndex);

		if (applyOn == 0)
			continue;

		DWORD value = CSkillManager::instance().GetPetSkillValue(skillIndex, skillLevel);

		m_pkOwner->ApplyPoint(applyOn, value);
	}
}

void CNewPetActor::ClearBuff()
{
	if (NULL == m_pkOwner)
		return;

	m_pkOwner->ApplyPoint(APPLY_MAX_HP_PCT, -std::round(m_fbonuspet[0]));
	m_pkOwner->ApplyPoint(APPLY_MALL_DEFBONUS, -std::round(m_fbonuspet[1]));
	m_pkOwner->ApplyPoint(APPLY_MALL_ATTBONUS, -std::round(m_fbonuspet[2]));
	for (int i = 0; i < m_dwSkillCount; i++)
	{
		DWORD skillIndex = m_aPetSkills[i].vnum;
		DWORD skillLevel = m_aPetSkills[i].level;

		if (skillIndex == 0 || skillLevel == 0)
			continue;

		DWORD applyOn = CSkillManager::instance().GetPetSkillPoint(skillIndex);

		if (applyOn == 0)
			continue;

		DWORD value = CSkillManager::instance().GetPetSkillValue(skillIndex, skillLevel);

		m_pkOwner->ApplyPoint(applyOn, -value);
	}
}

CNewPetSystem::CNewPetSystem(LPCHARACTER owner)
{

	m_pkOwner = owner;
	m_dwUpdatePeriod = 400;

	m_dwLastUpdateTime = 0;
}

CNewPetSystem::~CNewPetSystem()
{
	Destroy();
}

void CNewPetSystem::Destroy()
{
	for (TNewPetActorMap::iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;

		if (0 != petActor)
		{
			delete petActor;
		}
	}
	event_cancel(&m_pkPetSystemUpdateEvent);
	m_petActorMap.clear();
}

bool CNewPetSystem::Update(DWORD deltaTime)
{
	bool bResult = true;

	DWORD currentTime = get_dword_time();

	if (m_dwUpdatePeriod > currentTime - m_dwLastUpdateTime)
		return true;

	std::vector <CNewPetActor*> v_garbageActor;

	for (TNewPetActorMap::iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;

		if (0 != petActor && petActor->IsSummoned())
		{
			LPCHARACTER pPet = petActor->GetCharacter();

			if (NULL == CHARACTER_MANAGER::instance().Find(pPet->GetVID()))
			{
				v_garbageActor.push_back(petActor);
			}
			else
			{
				bResult = bResult && petActor->Update(deltaTime);
			}
		}
	}
	for (std::vector<CNewPetActor*>::iterator it = v_garbageActor.begin(); it != v_garbageActor.end(); it++)
		DeletePet(*it);

	m_dwLastUpdateTime = currentTime;

	return bResult;
}

void CNewPetSystem::DeletePet(DWORD mobVnum)
{
	TNewPetActorMap::iterator iter = m_petActorMap.find(mobVnum);

	if (m_petActorMap.end() == iter)
	{
		sys_err("[CPetSystem::DeletePet] Can't find pet on my list (VNUM: %d)", mobVnum);
		return;
	}

	CNewPetActor* petActor = iter->second;

	if (0 == petActor)
		sys_err("[CPetSystem::DeletePet] Null Pointer (petActor)");
	else
		delete petActor;

	m_petActorMap.erase(iter);
}

void CNewPetSystem::DeletePet(CNewPetActor* petActor)
{
	for (TNewPetActorMap::iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		if (iter->second == petActor)
		{
			delete petActor;
			m_petActorMap.erase(iter);

			return;
		}
	}

	sys_err("[CPetSystem::DeletePet] Can't find petActor(0x%x) on my list(size: %d) ", petActor, m_petActorMap.size());
}

void CNewPetSystem::Unsummon(DWORD vnum, bool bDeleteFromList)
{
	CNewPetActor* actor = GetByVnum(vnum);

	if (0 == actor)
	{
		sys_err("[CPetSystem::GetByVnum(%d)] Null Pointer (petActor)", vnum);
		return;
	}
	actor->Unsummon();

	if (true == bDeleteFromList)
		DeletePet(actor);

	bool bActive = false;
	for (TNewPetActorMap::iterator it = m_petActorMap.begin(); it != m_petActorMap.end(); it++)
	{
		bActive |= it->second->IsSummoned();
	}
	if (false == bActive)
	{
		event_cancel(&m_pkPetSystemUpdateEvent);
		m_pkPetSystemUpdateEvent = NULL;
	}
}

bool CNewPetSystem::IsActivePet()
{
	bool state = false;
	for (TNewPetActorMap::iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;
		if (petActor != 0)
		{
			if (petActor->IsSummoned()) {
				state = true;
				break;
			}
		}
	}
	return state;

}

void CNewPetSystem::GiveExp(int iExp)
{
	for (TNewPetActorMap::iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;
		if (petActor != 0)
		{
			if (petActor->IsSummoned()) {
				petActor->GiveExp(iExp);
				break;
			}
		}
	}
}

int CNewPetSystem::GetEvolution()
{
	for (TNewPetActorMap::iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;
		if (petActor != 0)
		{
			if (petActor->IsSummoned()) {
				return petActor->GetEvolution();
			}
		}
	}
	return -1;
}

int CNewPetSystem::GetLevel()
{
	for (TNewPetActorMap::iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;
		if (petActor != 0)
		{
			if (petActor->IsSummoned()) {
				return petActor->GetLevel();
			}
		}
	}
	return -1;
}

int CNewPetSystem::GetExp()
{
	for (TNewPetActorMap::iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;
		if (petActor != 0)
		{
			if (petActor->IsSummoned()) {
				return petActor->GetExp();
			}
		}
	}
	return 0;
}

bool CNewPetSystem::CanEvolve()
{
	for (TNewPetActorMap::iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;
		if (petActor != 0)
		{
			if (petActor->IsSummoned()) {
				return petActor->CanEvolve();
			}
		}
	}
	return 0;
}

void CNewPetSystem::EvolvePet()
{
	for (TNewPetActorMap::iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;
		if (petActor != 0)
		{
			if (petActor->IsSummoned()) {
				petActor->EvolvePet();
				return;
			}
		}
	}
}

int CNewPetSystem::GetPetType()
{
	for (TNewPetActorMap::iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;
		if (petActor != 0)
		{
			if (petActor->IsSummoned())
			{
				return petActor->GetPetType();
			}
		}
	}
	return -1;
}

CNewPetActor* CNewPetSystem::Summon(LPITEM pSummonItem, bool bSpawnFar, DWORD options)
{
	DWORD mobVnum = pSummonItem->GetValue(0);

	if (mobVnum == 0)
	{
		sys_err("item vnum %d invalid value", pSummonItem->GetVnum());
		return NULL;
	}

	const CMob* pkMob = NULL;
	if (!(pkMob = CMobManager::instance().Get(mobVnum)))
	{
		sys_err("mob vnum %d doesn't exist", mobVnum);
		return NULL;
	}

	CNewPetActor* petActor = GetByVnum(mobVnum);

	if (0 == petActor)
	{
		petActor = M2_NEW CNewPetActor(m_pkOwner, mobVnum, options);
		m_petActorMap.insert(std::make_pair(mobVnum, petActor));
	}

	petActor->Summon(pSummonItem, bSpawnFar);

	if (NULL == m_pkPetSystemUpdateEvent)
	{
		newpetsystem_event_info* info = AllocEventInfo<newpetsystem_event_info>();

		info->pPetSystem = this;

		m_pkPetSystemUpdateEvent = event_create(newpetsystem_update_event, info, PASSES_PER_SEC(1) / 4);	// 0.25초	
	}

	return petActor;
}

CNewPetActor* CNewPetSystem::GetByVID(DWORD vid) const
{
	CNewPetActor* petActor = 0;

	bool bFound = false;

	for (TNewPetActorMap::const_iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		petActor = iter->second;

		if (0 == petActor)
		{
			sys_err("[CPetSystem::GetByVID(%d)] Null Pointer (petActor)", vid);
			continue;
		}

		bFound = petActor->GetVID() == vid;

		if (true == bFound)
			break;
	}

	return bFound ? petActor : 0;
}

CNewPetActor* CNewPetSystem::GetByVnum(DWORD vnum) const
{
	CNewPetActor* petActor = 0;

	TNewPetActorMap::const_iterator iter = m_petActorMap.find(vnum);

	if (m_petActorMap.end() != iter)
		petActor = iter->second;

	return petActor;
}

size_t CNewPetSystem::CountSummoned() const
{
	size_t count = 0;

	for (TNewPetActorMap::const_iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;

		if (0 != petActor)
		{
			if (petActor->IsSummoned())
				++count;
		}
	}

	return count;
}

CNewPetActor* CNewPetSystem::GetActivePet()
{
	for (TNewPetActorMap::iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;
		if (petActor != 0)
		{
			if (petActor->IsSummoned()) {
				return petActor;
			}
		}
	}
	return NULL;
}

LPITEM CNewPetSystem::GetItem()
{
	for (TNewPetActorMap::iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;
		if (petActor != 0)
		{
			if (petActor->IsSummoned())
			{
				return petActor->GetSummonItem();
			}
		}
	}
	return NULL;
}

void CNewPetSystem::RefreshBuff()
{
	for (TNewPetActorMap::const_iterator iter = m_petActorMap.begin(); iter != m_petActorMap.end(); ++iter)
	{
		CNewPetActor* petActor = iter->second;

		if (0 != petActor)
		{
			if (petActor->IsSummoned())
			{
				petActor->GiveBuff();
			}
		}
	}
}
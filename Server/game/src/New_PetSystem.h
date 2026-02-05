#ifndef	__HEADER_NEWPET_SYSTEM__
#define	__HEADER_NEWPET_SYSTEM__

class CHARACTER;

struct SNewPetAbility
{
};

class CNewPetActor
{
public:
	enum ENewPetOptions
	{
		EPetOption_Followable		= 1 << 0,
		EPetOption_Mountable		= 1 << 1,
		EPetOption_Summonable		= 1 << 2,
		EPetOption_Combatable		= 1 << 3,
	};


protected:
	friend class CNewPetSystem;

	CNewPetActor(LPCHARACTER owner, DWORD vnum, DWORD options = EPetOption_Followable | EPetOption_Summonable);

	virtual ~CNewPetActor();

	virtual bool	Update(DWORD deltaTime);

protected:
	virtual bool	_UpdateFollowAI();
	virtual bool	_UpdatAloneActionAI(float fMinDist, float fMaxDist);

private:
	bool Follow(float fMinDistance = 50.f);

public:
	LPCHARACTER		GetCharacter()	const					{ return m_pkChar; }
	LPCHARACTER		GetOwner()	const						{ return m_pkOwner; }
	DWORD			GetVID() const							{ return m_dwVID; }
	DWORD			GetVnum() const							{ return m_dwVnum; }

	bool			HasOption(ENewPetOptions option) const		{ return m_dwOptions & option; }

	void			SetName(const std::string& name);
	void			SetLevel(DWORD level);

	DWORD			Summon(LPITEM pSummonItem, bool bSpawnFar = false);
	void			Unsummon();

	bool			IsSummoned() const			{ return 0 != m_pkChar; }
	void			SetSummonItem (LPITEM pItem);
	DWORD			GetSummonItemVID () { return m_dwSummonItemVID; }
	DWORD			GetSummonItemID () { return m_dwSummonItemID; }
	DWORD			GetEvolution() { return m_dwEvolution; }
	DWORD			GetLevel() { return m_dwLevel; }
	void			CheckEvolLevel();
	bool			CanEvolve();
	void			GiveExp(DWORD exp);
	void			SendLevelUpEffect(DWORD amount);
	DWORD			GetExp() { return m_dwExp; }
	void			SetExp(DWORD exp) { m_dwExp = exp; }
	void			SetNextExp(int nextExp);
	int				GetPetType() { return m_dwPetType; }

	void			EvolvePet();

	bool			ResetSkill(int skill);

	int				GetSkillCount() { return m_dwSkillCount; }
	int				GetSkillVnum(BYTE skillIndex) { return m_aPetSkills[skillIndex].vnum; }
	int				GetSkillLevel(BYTE skillIndex) { return m_aPetSkills[skillIndex].level; }
	void			LearnSkill(BYTE skillSlotIndex, int skillVnum);
	void			UpgradeSkill(BYTE skillSlotIndex, int skillVnum);
	bool			IsRevealed() { return m_bRevealed; }
	void			Reveal();

	void			GiveBuff();
	void			ClearBuff();
	LPITEM			GetSummonItem() { return m_pSummonItem; }

private:
	int			m_dwEvolution;
	int			m_dwPetType;
	float		m_fIncrease_hp;
	float		m_fIncrease_def;
	float		m_fIncrease_att;

	TPetSkill	m_aPetSkills[PET_SKILL_MAX];

	float			m_fbonuspet[3];
	DWORD			m_dwSkillCount;
	DWORD			m_dwVnum;
	DWORD			m_dwVID;
	DWORD			m_dwLevel;
	DWORD			m_dwExp;
	DWORD			m_dwOptions;
	DWORD			m_dwLastActionTime;
	DWORD			m_dwSummonItemVID;
	DWORD			m_dwSummonItemID;
	DWORD			m_dwSummonItemVnum;

	DWORD			m_dwduration;
	DWORD			m_dwtduration;
	DWORD			m_dwBirthday;
	bool			m_bRevealed;

	short			m_originalMoveSpeed;

	std::string		m_name;

	LPCHARACTER		m_pkChar;
	LPCHARACTER		m_pkOwner;
	LPITEM			m_pSummonItem;

};

class CNewPetSystem
{
public:
	typedef	boost::unordered_map<DWORD,	CNewPetActor*>		TNewPetActorMap;

public:
	CNewPetSystem(LPCHARACTER owner);
	virtual ~CNewPetSystem();

	CNewPetActor*	GetByVID(DWORD vid) const;
	CNewPetActor*	GetByVnum(DWORD vnum) const;

	bool		Update(DWORD deltaTime);
	void		Destroy();

	size_t		CountSummoned() const;

public:
	void		SetUpdatePeriod(DWORD ms);

	CNewPetActor*	Summon(LPITEM pSummonItem, bool bSpawnFar, DWORD options = CNewPetActor::EPetOption_Followable | CNewPetActor::EPetOption_Summonable);

	void		Unsummon(DWORD mobVnum, bool bDeleteFromList = false);
	void		Unsummon(CNewPetActor* petActor, bool bDeleteFromList = false);

	CNewPetActor*	AddPet(DWORD mobVnum, const char* petName, const SNewPetAbility& ability, DWORD options = CNewPetActor::EPetOption_Followable | CNewPetActor::EPetOption_Summonable | CNewPetActor::EPetOption_Combatable);

	void		DeletePet(DWORD mobVnum);
	void		DeletePet(CNewPetActor* petActor);
	bool		IsActivePet();
	DWORD		GetNewPetITemID();
	void		GiveExp(int iExp);
	int			GetEvolution();
	int			GetLevel();
	int			GetExp();
	int			GetLevelStep();
	bool		CanEvolve();
	void		EvolvePet();
	int			GetPetType();
	LPITEM		GetItem();
	CNewPetActor*	GetActivePet();
	void		RefreshBuff();

private:
	TNewPetActorMap	m_petActorMap;
	LPCHARACTER		m_pkOwner;					///< 펫 시스템의 Owner
	DWORD			m_dwUpdatePeriod;			///< 업데이트 주기 (ms단위)
	DWORD			m_dwLastUpdateTime;
	LPEVENT			m_pkPetSystemUpdateEvent;
};

DWORD GetNextPetExp(DWORD pet_level);

#endif

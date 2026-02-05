#ifndef __INC_GUILD_H
#define __INC_GUILD_H

#include "skill.h"

typedef struct _SQLMsg SQLMsg;

enum EGuildMissionType
{
	GUILD_MISSION_METIN = 0,
	GUILD_MISSION_METIN_ELITE = 1,
	GUILD_MISSION_BOSS = 2,
	GUILD_MISSION_DUNGEON = 3,
	GUILD_MISSION_MINE = 4,
	GUILD_MISSION_FISH = 5,
	GUILD_MISSION_MAX = 6,
};

enum EGuildMissionDiff
{
	GUILD_MISSION_EASY = 0,
	GUILD_MISSION_MEDIUM = 1,
	GUILD_MISSION_HARD = 2,
	GUILD_MISSION_DIFF_MAX
};

typedef struct SGuildMissionTier
{
	uint32_t durationSec;      // secondes (15*60, 30*60, ...)
	uint32_t targetCount;      // 500..15000 etc (uint32_t obligatoire)
	uint32_t rewardGuildCoin;  // 1..3
} TGuildMissionTier;


// Server/game/src/guild.h

struct TGuildMissionActive
{
	bool     active;
	bool     completed;
	bool     rewardClaimed;

	uint8_t  type;
	uint8_t  diff;
	uint8_t  tier;

	uint32_t targetCount;

	// 0 = n'importe quelle cible valide (ex: n'importe quel boss / metin / donjon)
	// sinon = raceNum (mob vnum) ou mapIndex/dungeonId (pour DUNGEON selon ton design)
	uint32_t targetVnum;

	uint32_t startTime;     // epoch seconds
	uint32_t durationSec;   // seconds
	uint32_t endTime;       // epoch seconds

	uint32_t rewardGuildCoin; // nb de coins (peut dépasser 255)
	uint32_t progress;

	int      lastResetDay;  // YYYYMMDD
	uint32_t syncStamp;     // timestamp dernier état reçu/appliqué
};

// Compat: tu utilises déjà ce nom ailleurs
typedef TGuildMissionActive TGuildMissionState;

// ========================================================

enum
{
	GUILD_GRADE_NAME_MAX_LEN = 8,
	GUILD_GRADE_COUNT = 15,
	GUILD_COMMENT_MAX_COUNT = 12,
	GUILD_COMMENT_MAX_LEN = 50,
	GUILD_LEADER_GRADE = 1,
	GUILD_BASE_POWER = 400,
	GUILD_POWER_PER_SKILL_LEVEL = 200,
	GUILD_POWER_PER_LEVEL = 100,
	GUILD_MINIMUM_LEADERSHIP = 40, 
	GUILD_WAR_MIN_MEMBER_COUNT = 8,
	GUILD_LADDER_POINT_PER_LEVEL = 1000,
	GUILD_CREATE_ITEM_VNUM = 70101,
};

struct SGuildMaster
{
	DWORD pid;
};


typedef struct SGuildMember
{
	DWORD pid; // player Å×ÀÌºíÀÇ id; primary key
	BYTE grade; // ±æµå»óÀÇ ÇÃ·¹ÀÌ¾îÀÇ °è±Þ 1 to 15 (1ÀÌ Â¯)
	BYTE is_general;
	BYTE job;
	BYTE level;
	DWORD offer_exp; // °øÇåÇÑ °æÇèÄ¡
	BYTE _dummy;

	std::string name;

	SGuildMember(LPCHARACTER ch, BYTE grade, DWORD offer_exp);
	SGuildMember(DWORD pid, BYTE grade, BYTE is_general, BYTE job, BYTE level, DWORD offer_exp, char* name);

} TGuildMember;

#pragma pack(1)
typedef struct SGuildMemberPacketData
{   
	DWORD pid;
	BYTE grade;
	BYTE is_general;
	BYTE job;
	BYTE level;
	DWORD offer;
	BYTE name_flag;
	char name[CHARACTER_NAME_MAX_LEN+1];
} TGuildMemberPacketData;

typedef struct packet_guild_sub_info
{
	WORD member_count;
	WORD max_member_count;
	DWORD guild_id;
	DWORD master_pid;
	DWORD exp;
	BYTE level;
	char name[GUILD_NAME_MAX_LEN+1];
	DWORD gold;
	BYTE has_land;
} TPacketGCGuildInfo;

typedef struct SGuildGrade
{
	char grade_name[GUILD_GRADE_NAME_MAX_LEN+1]; // 8+1 ±æµåÀå, ±æµå¿ø µîÀÇ ÀÌ¸§
	BYTE auth_flag;
} TGuildGrade;

struct TOneGradeNamePacket
{
	BYTE grade;
	char grade_name[GUILD_GRADE_NAME_MAX_LEN+1];
};

struct TOneGradeAuthPacket
{
	BYTE grade;
	BYTE auth;
};
#pragma pack()

enum
{
	GUILD_AUTH_ADD_MEMBER	= (1 << 0),
	GUILD_AUTH_REMOVE_MEMBER	= (1 << 1),
	GUILD_AUTH_NOTICE		= (1 << 2),
	GUILD_AUTH_USE_SKILL	= (1 << 3),
};

typedef struct SGuildData
{
	DWORD	guild_id;
	DWORD	master_pid;
	DWORD	exp;
	BYTE	level;
	char	name[GUILD_NAME_MAX_LEN+1];

	TGuildGrade	grade_array[GUILD_GRADE_COUNT];

	BYTE	skill_point;
	BYTE	abySkill[GUILD_SKILL_COUNT];

	int		power;
	int		max_power;

	int		ladder_point;

	int		win;
	int		draw;
	int		loss;

	int		gold;
} TGuildData;

struct TGuildCreateParameter
{
	LPCHARACTER master;
	char name[GUILD_NAME_MAX_LEN+1];
};

typedef struct SGuildWar
{
	DWORD war_start_time;
	DWORD score;
	DWORD state;
	BYTE type;
	DWORD map_index;

	SGuildWar(BYTE type)
		: war_start_time(0),
	score(0),
	state(GUILD_WAR_RECV_DECLARE),
	type(type),
	map_index(0)
	{
	}
	bool IsWarBegin() const
	{
		return state == GUILD_WAR_ON_WAR;
	}
} TGuildWar;

class CGuild
{
	public:
		CGuild(TGuildCreateParameter& cp);
		explicit CGuild(DWORD guild_id) { Load(guild_id); }
		~CGuild();

		DWORD		GetID() const	{ return m_data.guild_id; }
		const char*	GetName() const	{ return m_data.name; }
		int		GetSP() const		{ return m_data.power; }
		int		GetMaxSP() { return m_data.max_power; }
		DWORD		GetMasterPID() const	{ return m_data.master_pid; }
		LPCHARACTER	GetMasterCharacter();
		BYTE		GetLevel() const		{ return m_data.level; }

		void		Reset() { m_data.power = m_data.max_power; }

		void		RequestDisband(DWORD pid);
		void		Disband();

		void		RequestAddMember(LPCHARACTER ch, int grade = 15);
		void		AddMember(TPacketDGGuildMember * p);

		bool		RequestRemoveMember(DWORD pid);
		bool		RemoveMember(DWORD pid);

		void		LoginMember(LPCHARACTER ch);
		void		P2PLoginMember(DWORD pid);

		void		LogoutMember(LPCHARACTER ch);
		void		P2PLogoutMember(DWORD pid);

		void		ChangeMemberGrade(DWORD pid, BYTE grade);
		bool		OfferExp(LPCHARACTER ch, int amount);
		void		LevelChange(DWORD pid, BYTE level);
		void		ChangeMemberData(DWORD pid, DWORD offer, BYTE level, BYTE grade);

		void		ChangeGradeName(BYTE grade, const char* grade_name);
		void		ChangeGradeAuth(BYTE grade, BYTE auth);
		void		P2PChangeGrade(BYTE grade);

		bool		ChangeMemberGeneral(DWORD pid, BYTE is_general);

		bool		ChangeMasterTo(DWORD dwPID);

		void		Packet(const void* buf, int size);

		void		SendOnlineRemoveOnePacket(DWORD pid);
		void		SendAllGradePacket(LPCHARACTER ch);
		void		SendListPacket(LPCHARACTER ch);
		void		SendListOneToAll(DWORD pid);
		void		SendListOneToAll(LPCHARACTER ch);
		void		SendLoginPacket(LPCHARACTER ch, LPCHARACTER chLogin);
		void		SendLogoutPacket(LPCHARACTER ch, LPCHARACTER chLogout);
		void		SendLoginPacket(LPCHARACTER ch, DWORD pid);
		void		SendLogoutPacket(LPCHARACTER ch, DWORD pid);
		void		SendGuildInfoPacket(LPCHARACTER ch);
		void		SendGuildDataUpdateToAllMember(SQLMsg* pmsg);

		void		Load(DWORD guild_id);
		void		SaveLevel();
		void		SaveSkill();
		void		SaveMember(DWORD pid);

		int		GetMaxMemberCount(); 
		int		GetMemberCount() { return m_member.size(); }
		int		GetTotalLevel() const;

		// GUILD_MEMBER_COUNT_BONUS
		void		SetMemberCountBonus(int iBonus);
		void		BroadcastMemberCountBonus();
		// END_OF_GUILD_MEMBER_COUNT_BONUS

		int		GetMaxGeneralCount() const	{ return 1 /*+ GetSkillLevel(GUILD_SKILL_DEUNGYONG)/3*/;}
		int		GetGeneralCount() const		{ return m_general_count; }

		TGuildMember*	GetMember(DWORD pid);
		DWORD			GetMemberPID(const std::string& strName);

		bool		HasGradeAuth(int grade, int auth_flag) const	{ return (bool)(m_data.grade_array[grade-1].auth_flag & auth_flag);}

		void		AddComment(LPCHARACTER ch, const std::string& str);
		void		DeleteComment(LPCHARACTER ch, DWORD comment_id);

		void		RefreshComment(LPCHARACTER ch);
		void		RefreshCommentForce(DWORD player_id);

		int			GetSkillLevel(DWORD vnum);
		void		SkillLevelUp(DWORD dwVnum);
		void		UseSkill(DWORD dwVnum, LPCHARACTER ch, DWORD pid);

		void		SendSkillInfoPacket(LPCHARACTER ch) const;
		void		ComputeGuildPoints();

		void		GuildPointChange( BYTE type, int amount, bool save = false );

		//void		GuildUpdateAffect(LPCHARACTER ch);
		//void		GuildRemoveAffect(LPCHARACTER ch);

		void		UpdateSkill(BYTE grade, BYTE* skill_levels);
		void		SendDBSkillUpdate(int amount = 0);

		void		SkillRecharge();
		bool		ChargeSP(LPCHARACTER ch, int iSP);

		void		Chat(const char* c_pszText); 
		void		P2PChat(const char* c_pszText); // ±æµå Ã¤ÆÃ

		void		SkillUsableChange(DWORD dwSkillVnum, bool bUsable);
		void		AdvanceLevel(int iLevel);

		// Guild Money
		void		RequestDepositMoney(LPCHARACTER ch, int iGold);
		void		RequestWithdrawMoney(LPCHARACTER ch, int iGold);

		void		RecvMoneyChange(int iGold);
		void		RecvWithdrawMoneyGive(int iChangeGold); // bGive==1 ÀÌ¸é ±æµåÀå¿¡°Ô ÁÖ´Â °É ½ÃµµÇÏ°í ¼º°ø½ÇÆÐ¸¦ µðºñ¿¡°Ô º¸³½´Ù

		int		GetGuildMoney() const	{ return m_data.gold; }

		// War general
		void		GuildWarPacket(DWORD guild_id, BYTE bWarType, BYTE bWarState);
		void		SendEnemyGuild(LPCHARACTER ch);

		int		GetGuildWarState(DWORD guild_id);
		bool		CanStartWar(BYTE bGuildWarType);
		DWORD		GetWarStartTime(DWORD guild_id);
		bool		UnderWar(DWORD guild_id); // ÀüÀïÁßÀÎ°¡?
		DWORD		UnderAnyWar(BYTE bType = GUILD_WAR_TYPE_MAX_NUM);

		// War map relative
		void		SetGuildWarMapIndex(DWORD dwGuildID, long lMapIndex);
		int			GetGuildWarType(DWORD dwGuildOpponent);
		DWORD		GetGuildWarMapIndex(DWORD dwGuildOpponent);

		// War entry question
		void		GuildWarEntryAsk(DWORD guild_opp);
		void		GuildWarEntryAccept(DWORD guild_opp, LPCHARACTER ch);

		// War state relative
		void		NotifyGuildMaster(const char* msg);
		void		RequestDeclareWar(DWORD guild_id, BYTE type);
		void		RequestRefuseWar(DWORD guild_id); 

		bool		DeclareWar(DWORD guild_id, BYTE type, BYTE state); 
		void		RefuseWar(DWORD guild_id); 
		bool		WaitStartWar(DWORD guild_id); 
		bool		CheckStartWar(DWORD guild_id);	// check if StartWar method fails (call it before StartWar)
		void		StartWar(DWORD guild_id);
		void		RewardWarParticipants(DWORD dwOppGID, bool bIsWinner);
		void		EndWar(DWORD guild_id);
		void		ReserveWar(DWORD guild_id, BYTE type);

		// War points relative
		void		SetWarScoreAgainstTo(DWORD guild_opponent, int newpoint);
		int			GetWarScoreAgainstTo(DWORD guild_opponent);

		int			GetLadderPoint() const	{ return m_data.ladder_point; }
		void		SetLadderPoint(int point);

		void		SetWarData(int iWin, int iDraw, int iLoss) { m_data.win = iWin, m_data.draw = iDraw, m_data.loss = iLoss; }

		void		ChangeLadderPoint(int iChange);

		int			GetGuildWarWinCount() const { return m_data.win; }
		int			GetGuildWarDrawCount() const { return m_data.draw; }
		int			GetGuildWarLossCount() const { return m_data.loss; }

		bool		HasLand();

		// Missions de guilde (nouveau système tiers)

		enum EGuildMissionStartResult
		{
			GMSR_OK = 0,
			GMSR_ERR_NO_STARTER,
			GMSR_ERR_NOT_MASTER,
			GMSR_ERR_ALREADY_ACTIVE,
			GMSR_ERR_ALREADY_COMPLETED_NOT_CLAIMED,
			GMSR_ERR_ALREADY_COMPLETED_CLAIMED,
			GMSR_ERR_INVALID_PARAMS,
			GMSR_ERR_BAD_TIER_DATA,
			GMSR_ERR_BAD_TYPE,
		};

		enum EGuildMissionCancelResult
		{
			GMCR_OK = 0,
			GMCR_ERR_NO_BYWHO,
			GMCR_ERR_NOT_MASTER,
			GMCR_ERR_NOTHING_TO_CANCEL,
		};

		enum EGuildMissionClaimResult
		{
			GMCLR_OK = 0,
			GMCLR_ERR_NO_BYWHO,
			GMCLR_ERR_NOT_MASTER,
			GMCLR_ERR_NOT_COMPLETED,
			GMCLR_ERR_ALREADY_CLAIMED,
			GMCLR_ERR_NO_REWARD,
			GMCLR_ERR_GIVE_FAILED, // inventaire plein / item non donné
		};

		EGuildMissionStartResult  MissionStartEx(uint8_t type, uint8_t diff, uint8_t tier, LPCHARACTER starter);
		EGuildMissionCancelResult MissionCancelEx(LPCHARACTER byWho);
		EGuildMissionClaimResult  MissionClaimEx(LPCHARACTER byWho);

		void MissionOnDungeonClear(uint32_t dwDungeonIdOrMapIndex);
		void MissionOnMine(LPCHARACTER ch);
		void MissionOnFish(LPCHARACTER ch);

		const TGuildMissionActive& GetMission() const { return m_mission; }
		void SendMissionInfoTo(LPCHARACTER ch) const;
		void SendMissionInfoToAll() const;
		void ScheduleMissionInfoSend(LPCHARACTER ch);

	public:
		void MissionOnKill(LPCHARACTER pkKiller, DWORD dwRace, bool bStone, bool bBoss, bool bEliteStone);

		TGuildMissionActive m_mission;
	
	private:
		int  __GetLocalDayYYYYMMDD() const;
		void __MissionDailyResetCheck();
		void __MissionExpireCheck();
		void __MissionMarkCompleted();
		uint32_t m_dwGuildMissionUsedDay;     // YYYYMMDD
		// uint64_t m_qwGuildMissionUsedBits;    // 48 bits (type*diff*tier)
		uint64_t m_qwGuildMissionUsedBitsLo;
		uint64_t m_qwGuildMissionUsedBitsHi;
		uint32_t __GetNextLocalMidnightEpoch() const;
		void __MissionDailyUsedResetCheck(); // reset bits si jour change

		uint32_t m_dwGuildMissionClaimedDay;
		uint32_t m_dwGuildMissionClaimedTypeBits; // bit0..5

	public:
		// GUILD_JOIN_BUG_FIX
		/// character ¿¡°Ô ±æµå°¡ÀÔ ÃÊ´ë¸¦ ÇÑ´Ù.
		/**
		 * @param	pchInviter ÃÊ´ëÇÑ character.
		 * @param	pchInvitee ÃÊ´ëÇÒ character.
		 *
		 * ÃÊ´ëÇÏ°Å³ª ¹ÞÀ»¼ö ¾ø´Â »óÅÂ¶ó¸é ÇØ´çÇÏ´Â Ã¤ÆÃ ¸Þ¼¼Áö¸¦ Àü¼ÛÇÑ´Ù.
		 */
		void		Invite( LPCHARACTER pchInviter, LPCHARACTER pchInvitee );

		/// ±æµåÃÊ´ë¿¡ ´ëÇÑ »ó´ë character ÀÇ ¼ö¶ôÀ» Ã³¸®ÇÑ´Ù.
		/**
		 * @param	pchInvitee ÃÊ´ë¹ÞÀº character
		 *
		 * ±æµå¿¡ °¡ÀÔ°¡´ÉÇÑ »óÅÂ°¡ ¾Æ´Ï¶ó¸é ÇØ´çÇÏ´Â Ã¤ÆÃ ¸Þ¼¼Áö¸¦ Àü¼ÛÇÑ´Ù.
		 */
		void		InviteAccept( LPCHARACTER pchInvitee );

		/// ±æµåÃÊ´ë¿¡ ´ëÇÑ »ó´ë character ÀÇ °ÅºÎ¸¦ Ã³¸®ÇÑ´Ù.
		/**
		 * @param	dwPID ÃÊ´ë¹ÞÀº character ÀÇ PID
		 */
		void		InviteDeny( DWORD dwPID );
		// END_OF_GUILD_JOIN_BUG_FIX

	private:
		void		Initialize();

		TGuildData	m_data;
		int		m_general_count;

		// GUILD_MEMBER_COUNT_BONUS
		int		m_iMemberCountBonus;
		// END_OF_GUILD_MEMBER_COUNT_BONUS

		typedef std::map<DWORD, TGuildMember> TGuildMemberContainer;
		TGuildMemberContainer m_member;

		typedef CHARACTER_SET TGuildMemberOnlineContainer;
		TGuildMemberOnlineContainer m_memberOnline;

		typedef std::set<DWORD>	TGuildMemberP2POnlineContainer;
		TGuildMemberP2POnlineContainer m_memberP2POnline;

		void LoadGuildData(SQLMsg* pmsg);
		void LoadGuildGradeData(SQLMsg* pmsg);
		void LoadGuildMemberData(SQLMsg* pmsg);

		void __P2PUpdateGrade(SQLMsg* pmsg);

		typedef std::map<DWORD, TGuildWar> TEnemyGuildContainer;
		TEnemyGuildContainer m_EnemyGuild;

		std::map<DWORD, DWORD> m_mapGuildWarEndTime;

		bool	abSkillUsable[GUILD_SKILL_COUNT];

		// GUILD_JOIN_BUG_FIX
		/// ±æµå °¡ÀÔÀ» ÇÒ ¼ö ¾øÀ» °æ¿ìÀÇ ¿¡·¯ÄÚµå.
		enum GuildJoinErrCode {
			GERR_NONE			= 0,	///< Ã³¸®¼º°ø
			GERR_WITHDRAWPENALTY,		///< Å»ÅðÈÄ °¡ÀÔ°¡´ÉÇÑ ½Ã°£ÀÌ Áö³ªÁö ¾ÊÀ½
			GERR_COMMISSIONPENALTY,		///< ÇØ»êÈÄ °¡ÀÔ°¡´ÉÇÑ ½Ã°£ÀÌ Áö³ªÁö ¾ÊÀ½
			GERR_ALREADYJOIN,			///< ±æµå°¡ÀÔ ´ë»ó Ä³¸¯ÅÍ°¡ ÀÌ¹Ì ±æµå¿¡ °¡ÀÔÇØ ÀÖÀ½
			GERR_GUILDISFULL,			///< ±æµåÀÎ¿ø Á¦ÇÑ ÃÊ°ú
			GERR_GUILD_IS_IN_WAR,		///< ±æµå°¡ ÇöÀç ÀüÀïÁß
			GERR_INVITE_LIMIT,			///< ±æµå¿ø °¡ÀÔ Á¦ÇÑ »óÅÂ
			GERR_MAX				///< Error code ÃÖ°íÄ¡. ÀÌ ¾Õ¿¡ Error code ¸¦ Ãß°¡ÇÑ´Ù.
		};

		/// ±æµå¿¡ °¡ÀÔ °¡´ÉÇÑ Á¶°ÇÀ» °Ë»çÇÑ´Ù.
		/**
		 * @param [in]	pchInvitee ÃÊ´ë¹Þ´Â character
		 * @return	GuildJoinErrCode
		 */
		GuildJoinErrCode	VerifyGuildJoinableCondition( const LPCHARACTER pchInvitee );

		typedef std::map< DWORD, LPEVENT >	EventMap;
		EventMap	m_GuildInviteEventMap;	///< ±æµå ÃÊÃ» Event map. key: ÃÊ´ë¹ÞÀº Ä³¸¯ÅÍÀÇ PID
		// END_OF_GUILD_JOIN_BUG_FIX
};

#endif

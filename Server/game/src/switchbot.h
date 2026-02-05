#pragma once

#ifdef __ATTR_SWITCH_SYSTEM__
#include "../../common/tables.h"

class SwitchbotHelper
{
public:
	static bool IsValidItem(LPITEM pkItem);
};

class CSwitchbot
{
public:
	CSwitchbot();
	~CSwitchbot();

	void SetTable(TSwitchbotTable table);
	TSwitchbotTable GetTable();

	void SetPlayerId(DWORD player_id);
	DWORD GetPlayerId(DWORD player_id);

	void RegisterItem(WORD wCell, DWORD item_id);
	void UnregisterItem(WORD wCell);
	void SetAttributes(BYTE slot, std::vector<TSwitchbotAttributeAlternativeTable> vec_alternatives);

	void SetActive(BYTE slot, bool active);
	bool IsActive(BYTE slot);
	bool HasActiveSlots();

	void Start();
	void Stop();

	std::vector<DWORD> GetChangeAttrSlots(LPITEM item, LPCHARACTER ch);
	void SwitchItems();
	bool CheckItem(LPITEM pkItem, BYTE slot);
	short GetMaxAttributeValueForCalculation(short value);
	void SendItemUpdate(LPCHARACTER ch, BYTE slot, LPITEM item);

	void SetAllowReSwitch(BYTE slot, bool bAllow);
	bool CanReswitch(BYTE slot) const;
	
	public:
		void SetTryCount(DWORD count) { m_tryCount = count; }

	private:
		DWORD m_tryCount = 150;
		bool m_allowReSwitch[SWITCHBOT_SLOT_COUNT];
	
protected:
	TSwitchbotTable m_table;
};

class CSwitchbotManager : public singleton<CSwitchbotManager>
{
public:
	CSwitchbotManager();
	virtual ~CSwitchbotManager();

	void Initialize();
	void RegisterItem(DWORD player_id, DWORD item_id, WORD wCell);
	void UnregisterItem(DWORD player_id, WORD wCell);
	void Start(DWORD player_id, BYTE slot, std::vector<TSwitchbotAttributeAlternativeTable> vec_alternatives, DWORD tryCount, bool bAllowReSwitch);
	void Stop(DWORD player_id, BYTE slot);

	bool IsActive(DWORD player_id, BYTE slot);

	CSwitchbot* FindSwitchbot(DWORD player_id);

	void P2PSendSwitchbot(DWORD player_id, WORD wTargetPort);
	void P2PReceiveSwitchbot(TSwitchbotTable table);

	void SendItemAttributeInformations(LPCHARACTER ch);
	void SendSwitchbotUpdate(DWORD player_id);

	void EnterGame(LPCHARACTER ch);

protected:
	std::map<DWORD, CSwitchbot*> m_map_Switchbots;
};

#endif
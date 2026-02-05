#include "stdafx.h"

#include "config.h"
#include "questmanager.h"
#include "char.h"

#undef sys_err
#ifndef __WIN32__
#define sys_err(fmt, args...) quest::CQuestManager::instance().QuestError(__FUNCTION__, __LINE__, fmt, ##args)
#else
#define sys_err(fmt, ...) quest::CQuestManager::instance().QuestError(__FUNCTION__, __LINE__, fmt, __VA_ARGS__)
#endif

namespace quest 
{
	int acce_open_refine_window(lua_State* L)
	{
		
		if (!lua_isnumber(L, 1)) 
		{
			return 0;
		}
		
		int type = lua_tonumber(L, 1);
		
		const LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();
		if (NULL == ch)
		{
			sys_err ("NULL POINT ERROR");
			return 0;
		}
		
		ch->SetAcceWindowType(type);
		ch->SetAcceOpen(true);

		return 0;
	}

	void RegisterAcceFunctionTable()
	{
		luaL_reg acce_functions[] = 
		{
			{ "open_refine_window"	, acce_open_refine_window },
			{ NULL					, NULL					}
		};

		CQuestManager::instance().AddLuaFunctionTable("acce", acce_functions);
	}
};

#include "stdafx.h"

#include "utils.h"
#include "char.h"
#include "sectree_manager.h"
#include "config.h"
#include "questmanager.h"

void CEntity::ViewCleanup(
	bool recursive
) {
	ENTITY_MAP::iterator it = m_map_view.begin();

	while (it != m_map_view.end()) {
		LPENTITY entity = it->first;
		++it;
		entity->ViewRemove(this, recursive);
	}

	m_map_view.clear();
}

void CEntity::ViewReencode()
{
	if (m_bIsObserver)
		return;

	EncodeRemovePacket(this);
	EncodeInsertPacket(this);

	ENTITY_MAP::iterator it = m_map_view.begin();

	while (it != m_map_view.end())
	{
		LPENTITY entity = (it++)->first;

		EncodeRemovePacket(entity);
		if (!m_bIsObserver)
			EncodeInsertPacket(entity);

		if (!entity->m_bIsObserver)
			entity->EncodeInsertPacket(this);
	}

}

void CEntity::ViewInsert(LPENTITY entity, bool recursive)
{
	if (this == entity)
		return;

	ENTITY_MAP::iterator it = m_map_view.find(entity);

	if (m_map_view.end() != it)
	{
		it->second = m_iViewAge;
		return;
	}

	if (IsType(ENTITY_CHARACTER) && entity->IsType(ENTITY_CHARACTER))
	{
		LPCHARACTER chMe = (LPCHARACTER) this;
		LPCHARACTER chEnt = (LPCHARACTER) entity;

		if (chMe && chEnt)
		{
			if ((chEnt->IsPet() && chMe->IsHidden(HIDE_PETS)) ||
				(chMe->IsPet() && chEnt->IsHidden(HIDE_PETS)))
				return;
			if ((chEnt->IsMount() && chMe->IsHidden(HIDE_MOUNT)) ||
				(chMe->IsMount() && chEnt->IsHidden(HIDE_MOUNT)))
				return;
			if ((chEnt->IsBuffi() && chMe->IsHidden(HIDE_BUFFI)) ||
				(chMe->IsBuffi() && chEnt->IsHidden(HIDE_BUFFI)))
				return;
		}
	}

	if (IsType(ENTITY_CHARACTER) && entity->IsType(ENTITY_NEWSHOPS))
	{
		LPCHARACTER chMe = (LPCHARACTER) this;
		if (chMe && chMe->IsHidden(HIDE_SHOP))
			return;
	}

	m_map_view.insert(ENTITY_MAP::value_type(entity, m_iViewAge));

	if (!entity->m_bIsObserver)
		entity->EncodeInsertPacket(this);

	if (recursive)
		entity->ViewInsert(this, false);
}

void CEntity::ViewRemove(LPENTITY entity, bool recursive)
{
	ENTITY_MAP::iterator it = m_map_view.find(entity);

	if (it == m_map_view.end())
		return;

	m_map_view.erase(it);

	if (!entity->m_bIsObserver)
		entity->EncodeRemovePacket(this);

	if (recursive)
		entity->ViewRemove(this, false);
}

class CFuncViewInsert
{
	private:
		int dwViewRange;

	public:
		LPENTITY m_me;

		CFuncViewInsert(LPENTITY ent) :
			dwViewRange(VIEW_RANGE + VIEW_BONUS_RANGE),
			m_me(ent)
		{
		}

		void operator () (LPENTITY ent)
		{

#ifdef ENABLE_IKASHOP_RENEWAL
            if (m_me->IsType(ENTITY_NEWSHOPS) && ent->IsType(ENTITY_NEWSHOPS))
            {
                return;
            }

            if (m_me->IsType(ENTITY_ITEM) && ent->IsType(ENTITY_NEWSHOPS))
            {
                return;
            }

            if (m_me->IsType(ENTITY_NEWSHOPS) && ent->IsType(ENTITY_ITEM))
            {
                return;
            }

            if (m_me->IsType(ENTITY_NEWSHOPS) && ent->IsType(ENTITY_CHARACTER) && !ent->GetDesc())
            {
                return;
            }

            if (m_me->IsType(ENTITY_CHARACTER) && !m_me->GetDesc())
            {
                if (ent->IsType(ENTITY_NEWSHOPS))
                {
                    return;
                }

                if (ent->IsType(ENTITY_CHARACTER) && !ent->GetDesc())
                {
                    return;
                }
            }
#endif

			if (!ent->IsType(ENTITY_OBJECT))
				if (DISTANCE_APPROX(ent->GetX() - m_me->GetX(), ent->GetY() - m_me->GetY()) > dwViewRange)
					return;

			m_me->ViewInsert(ent);

			if (ent->IsType(ENTITY_CHARACTER) && m_me->IsType(ENTITY_CHARACTER))
			{
				LPCHARACTER chMe = (LPCHARACTER) m_me;
				LPCHARACTER chEnt = (LPCHARACTER) ent;

				if (chMe->IsPC() && !chEnt->IsPC() && !chEnt->IsWarp() && !chEnt->IsGoto())
					chEnt->StartStateMachine();
			}
		}
};

void CEntity::UpdateSectree()
{
	if (!GetSectree())
	{
		if (IsType(ENTITY_CHARACTER))
		{
			LPCHARACTER tch = (LPCHARACTER) this;
			sys_err("null sectree name: %s %d %d",  tch->GetName(), GetX(), GetY());
		}

		return;
	}

	++m_iViewAge;

	CFuncViewInsert f(this);
	GetSectree()->ForEachAround(f);

	ENTITY_MAP::iterator it, this_it;

	if (IsType(ENTITY_CHARACTER))
	{
		LPCHARACTER chMe = (LPCHARACTER) this;

		if (chMe)
		{
			it = m_map_view.begin();
			while (it != m_map_view.end())
			{
				this_it = it++;
				LPENTITY ent = this_it->first;
				bool bShouldRemove = false;

				if (ent->IsType(ENTITY_CHARACTER))
				{
					LPCHARACTER chEnt = (LPCHARACTER) ent;
					if (chEnt)
					{
						if ((chEnt->IsPet() && chMe->IsHidden(HIDE_PETS)) ||
							(chEnt->IsMount() && chMe->IsHidden(HIDE_MOUNT)) ||
							(chEnt->IsBuffi() && chMe->IsHidden(HIDE_BUFFI)))
						{
							bShouldRemove = true;
						}
					}
				}
				else if (ent->IsType(ENTITY_NEWSHOPS))
				{
					if (chMe->IsHidden(HIDE_SHOP))
						bShouldRemove = true;
				}

				if (bShouldRemove)
				{
					ent->EncodeRemovePacket(this);
					m_map_view.erase(this_it);
					ent->ViewRemove(this, false);
				}
			}
		}
	}

	if (m_bObserverModeChange)
	{
		if (m_bIsObserver)
		{
			it = m_map_view.begin();

			while (it != m_map_view.end())
			{
				this_it = it++;
				if (this_it->second < m_iViewAge)
				{
					LPENTITY ent = this_it->first;

					ent->EncodeRemovePacket(this);
					m_map_view.erase(this_it);

					ent->ViewRemove(this, false);
				}
				else
				{

					LPENTITY ent = this_it->first;

					EncodeRemovePacket(ent);
				}
			}
		}
		else
		{
			it = m_map_view.begin();

			while (it != m_map_view.end())
			{
				this_it = it++;

				if (this_it->second < m_iViewAge)
				{
					LPENTITY ent = this_it->first;

					ent->EncodeRemovePacket(this);
					m_map_view.erase(this_it);

					ent->ViewRemove(this, false);
				}
				else
				{
					LPENTITY ent = this_it->first;
					ent->EncodeInsertPacket(this);
					EncodeInsertPacket(ent);

					ent->ViewInsert(this, true);
				}
			}
		}

		m_bObserverModeChange = false;
	}
	else
	{
		if (!m_bIsObserver)
		{
			it = m_map_view.begin();

			while (it != m_map_view.end())
			{
				this_it = it++;

				if (this_it->second < m_iViewAge)
				{
					LPENTITY ent = this_it->first;

					ent->EncodeRemovePacket(this);
					m_map_view.erase(this_it);

					ent->ViewRemove(this, false);
				}
			}
		}
	}
}

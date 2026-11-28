modded class SCR_ScenarioFrameworkArea
{
	//! Must stay below OMC_DEFERRED_INIT_DELAY_MS in OMC_ScenarioFrameworkSystem, so areas register before the framework starts
	protected static const int OMC_DEFERRED_AREA_INIT_DELAY_MS = 1000;

	protected bool m_bOMC_AreaInitDeferred;

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		// The area starts its ON_INIT layers here, while the world is still loading. On the host those spawns
		// (e.g. trigger entities) become part of the map and clients cannot join, so COOP worlds wait.
		if (OMC_CoopGameModeComponent.GetInstance() && !m_bOMC_AreaInitDeferred)
		{
			m_bOMC_AreaInitDeferred = true;
			GetGame().GetCallqueue().CallLater(EOnInit, OMC_DEFERRED_AREA_INIT_DELAY_MS, false, owner);
			return;
		}

		super.EOnInit(owner);
	}
}

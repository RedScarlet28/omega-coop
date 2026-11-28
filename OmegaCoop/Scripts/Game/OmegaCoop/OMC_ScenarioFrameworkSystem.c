modded class SCR_ScenarioFrameworkSystem
{
	//! Delay before the first Init in COOP worlds, so the host has finished loading and started replication
	protected static const int OMC_DEFERRED_INIT_DELAY_MS = 2000;

	//------------------------------------------------------------------------------------------------
	override bool Init()
	{
		// Entities spawned while the world is still loading are registered on the host as part of the map,
		// but clients never spawn them, so joining fails with "Inconsistent item table".
		// COOP worlds therefore start the framework once loading is over.
		if (m_bIsWorldLoadInit && OMC_CoopGameModeComponent.GetInstance())
		{
			GetGame().GetCallqueue().CallLater(OMC_DeferredInit, OMC_DEFERRED_INIT_DELAY_MS);
			return false;
		}

		return super.Init();
	}

	//------------------------------------------------------------------------------------------------
	protected void OMC_DeferredInit()
	{
		Init();
	}
}

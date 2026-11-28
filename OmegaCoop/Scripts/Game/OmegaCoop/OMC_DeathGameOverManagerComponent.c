modded class SCR_DeathGameOverManagerComponent
{
	//------------------------------------------------------------------------------------------------
	override void OnPlayerKilled(notnull SCR_InstigatorContextData instigatorContextData)
	{
		// COOP missions end on a team wipe instead (OMC_CoopGameModeComponent)
		if (OMC_CoopGameModeComponent.GetInstance())
			return;

		super.OnPlayerKilled(instigatorContextData);
	}
}

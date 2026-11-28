//! Runs its actions only the first time any action with the same key fires in this mission.
//! Use where several spawn points each start the same one-off setup (squad, intro) - in COOP every player
//! deploying would otherwise run it again.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class OMC_ScenarioFrameworkActionOncePerTeam : SCR_ScenarioFrameworkActionBase
{
	[Attribute(desc: "Shared key. Every action with this key runs at most once in total.")]
	string m_sKey;

	[Attribute(desc: "Actions to run the first time.")]
	ref array<ref SCR_ScenarioFrameworkActionBase> m_aActions;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		OMC_CoopGameModeComponent coop = OMC_CoopGameModeComponent.GetInstance();
		if (coop && !coop.ClaimOnce(m_sKey))
			return;

		foreach (SCR_ScenarioFrameworkActionBase action : m_aActions)
		{
			action.OnActivate(object);
		}
	}

	//------------------------------------------------------------------------------------------------
	override array<ref SCR_ScenarioFrameworkActionBase> GetSubActions()
	{
		return m_aActions;
	}
}

//! Living player closest to an entity. Use instead of GetPlayerEntity (which is always the first player)
//! where any member of the team should count, e.g. "player near the objective".
[BaseContainerProps(), SCR_ContainerActionTitle()]
class OMC_ScenarioFrameworkGetClosestPlayer : SCR_ScenarioFrameworkGet
{
	[Attribute(desc: "Closest to what - use getter. Without it, the first living player is returned.")]
	ref SCR_ScenarioFrameworkGet m_Getter;

	//------------------------------------------------------------------------------------------------
	override SCR_ScenarioFrameworkParamBase Get()
	{
		IEntity entityFrom;
		if (m_Getter)
		{
			SCR_ScenarioFrameworkParam<IEntity> entityWrapper = SCR_ScenarioFrameworkParam<IEntity>.Cast(m_Getter.Get());
			if (entityWrapper)
				entityFrom = entityWrapper.GetValue();
		}

		PlayerManager playerManager = GetGame().GetPlayerManager();
		array<int> playerIds = {};
		playerManager.GetPlayers(playerIds);

		IEntity closestEntity;
		float closestDistance = float.MAX;
		foreach (int playerId : playerIds)
		{
			ChimeraCharacter character = ChimeraCharacter.Cast(playerManager.GetPlayerControlledEntity(playerId));
			if (!character)
				continue;

			CharacterControllerComponent controller = character.GetCharacterController();
			if (controller && controller.GetLifeState() == ECharacterLifeState.DEAD)
				continue;

			if (!entityFrom)
				return new SCR_ScenarioFrameworkParam<IEntity>(character);

			float distance = vector.DistanceSq(entityFrom.GetOrigin(), character.GetOrigin());
			if (distance < closestDistance)
			{
				closestEntity = character;
				closestDistance = distance;
			}
		}

		if (!closestEntity)
			return null;

		return new SCR_ScenarioFrameworkParam<IEntity>(closestEntity);
	}
}

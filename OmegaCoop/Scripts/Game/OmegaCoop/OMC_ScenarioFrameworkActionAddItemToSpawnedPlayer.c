//! AddItemToInventory for a spawn point's actions (m_bPassSpawnedEntity 1): without a getter it fills the inventory of the
//! character that just spawned. The base action only accepts a layer there ("is not called from layer").
[BaseContainerProps(), SCR_ContainerActionTitle()]
class OMC_ScenarioFrameworkActionAddItemToSpawnedPlayer : SCR_ScenarioFrameworkActionAddItemToInventory
{
	//------------------------------------------------------------------------------------------------
	override bool ValidateInputEntity(IEntity object, SCR_ScenarioFrameworkGet getter, out IEntity entity)
	{
		if (!getter && ChimeraCharacter.Cast(object))
		{
			entity = object;
			return true;
		}

		return super.ValidateInputEntity(object, getter, entity);
	}
}

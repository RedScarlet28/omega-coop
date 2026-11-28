//! Auto spawn for COOP missions: dead players come back after a delay, next to a living teammate when possible.
[BaseContainerProps(category: "Respawn")]
class OMC_CoopSpawnLogic : SCR_AutoSpawnLogic
{
	[Attribute("20", desc: "Seconds before a dead player respawns.", category: "Respawn")]
	protected float m_fRespawnDelay;

	//------------------------------------------------------------------------------------------------
	override protected void OnPlayerEntityLost_S(int playerId)
	{
		// Not calling super: SCR_AutoSpawnLogic respawns immediately
		OMC_CoopGameModeComponent coop = OMC_CoopGameModeComponent.GetInstance();
		if (coop && coop.IsTeamWiped())
			return;

		GetGame().GetCallqueue().CallLater(DoSpawn_S, m_fRespawnDelay * 1000, false, playerId);
	}

	//------------------------------------------------------------------------------------------------
	override protected void DoSpawn_S(int playerId)
	{
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager.GetPlayerController(playerId))
			return; // disconnected while waiting

		OMC_CoopGameModeComponent coop = OMC_CoopGameModeComponent.GetInstance();
		if (coop && coop.IsTeamWiped())
			return;

		ChimeraCharacter current = ChimeraCharacter.Cast(playerManager.GetPlayerControlledEntity(playerId));
		if (current && current.GetCharacterController() && current.GetCharacterController().GetLifeState() != ECharacterLifeState.DEAD)
			return; // already alive

		array<Faction> factions = {};
		GetGame().GetFactionManager().GetFactionsList(factions);

		Faction targetFaction;
		if (!GetForcedFaction(targetFaction))
			targetFaction = factions.GetRandomElement();

		GetPlayerFactionComponent_S(playerId).RequestFaction(targetFaction);

		SCR_BasePlayerLoadout targetLoadout;
		if (!GetForcedLoadout(targetLoadout))
			targetLoadout = GetGame().GetLoadoutManager().GetRandomFactionLoadout(targetFaction);

		GetPlayerLoadoutComponent_S(playerId).RequestLoadout(targetLoadout);

		Faction faction = GetPlayerFactionComponent_S(playerId).GetAffiliatedFaction();
		SCR_BasePlayerLoadout loadout = GetPlayerLoadoutComponent_S(playerId).GetLoadout();
		if (!faction || !loadout)
		{
			OnPlayerSpawnFailed_S(playerId);
			return;
		}

		SCR_SpawnPoint point = PickSpawnPoint(playerId, faction.GetFactionKey());
		if (!point)
		{
			OnPlayerSpawnFailed_S(playerId);
			return;
		}

		SCR_SpawnPointSpawnData data = new SCR_SpawnPointSpawnData(loadout.GetLoadoutResource(), point.GetRplId());
		if (!GetPlayerRespawnComponent_S(playerId).CanSpawn(data))
		{
			OnPlayerSpawnFailed_S(playerId);
			return;
		}

		GetPlayerRespawnComponent_S(playerId).RequestSpawn(data);
	}

	//------------------------------------------------------------------------------------------------
	//! Living teammates first, mission spawn points otherwise.
	protected SCR_SpawnPoint PickSpawnPoint(int playerId, string factionKey)
	{
		array<SCR_SpawnPoint> teammatePoints = {};
		array<SCR_SpawnPoint> missionPoints = {};
		foreach (SCR_SpawnPoint point : SCR_SpawnPoint.GetSpawnPointsForFaction(factionKey))
		{
			SCR_PlayerSpawnPoint playerPoint = SCR_PlayerSpawnPoint.Cast(point);
			if (!playerPoint)
				missionPoints.Insert(point);
			else if (playerPoint.GetPlayerID() != playerId && playerPoint.IsSpawnPointActive())
				teammatePoints.Insert(point);
		}

		if (!teammatePoints.IsEmpty())
			return teammatePoints.GetRandomElement();

		if (!missionPoints.IsEmpty())
			return missionPoints.GetRandomElement();

		return null;
	}
}

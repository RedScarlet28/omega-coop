[ComponentEditorProps(category: "GameScripted/GameMode", description: "Omega COOP rules: the mission fails only when no player is left alive.")]
class OMC_CoopGameModeComponentClass : SCR_BaseGameModeComponentClass
{
}

//! Replaces the singleplayer "you died, mission over" rule with a team wipe check.
//! Its presence on the game mode also marks the mission as COOP for other OMC scripts.
class OMC_CoopGameModeComponent : SCR_BaseGameModeComponent
{
	[Attribute("3", desc: "Seconds to wait after a death before checking whether the whole team is down.")]
	protected float m_fWipeCheckDelay;

	[Attribute("{F94857313E410E60}UI/layouts/HUD/GameOver/EndScreen/EndScreen_Death.layout", params: "layout")]
	protected ResourceName m_sWipeScreenGameOverOverwrite;

	protected bool m_bTeamWiped;

	protected static OMC_CoopGameModeComponent s_Instance;

	//------------------------------------------------------------------------------------------------
	//! \return COOP component of the current game mode, or null when the mission is not COOP
	static OMC_CoopGameModeComponent GetInstance()
	{
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	bool IsTeamWiped()
	{
		return m_bTeamWiped;
	}

	protected ref set<string> m_aClaimedOnceKeys = new set<string>();

	//------------------------------------------------------------------------------------------------
	//! \return true the first time a key is claimed in this mission, false afterwards
	bool ClaimOnce(string key)
	{
		return m_aClaimedOnceKeys.Insert(key);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when at least one connected player controls a character that is not dead
	bool HasLivingPlayer()
	{
		PlayerManager playerManager = GetGame().GetPlayerManager();
		array<int> playerIds = {};
		playerManager.GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			ChimeraCharacter character = ChimeraCharacter.Cast(playerManager.GetPlayerControlledEntity(playerId));
			if (!character)
				continue;

			CharacterControllerComponent controller = character.GetCharacterController();
			if (controller && controller.GetLifeState() != ECharacterLifeState.DEAD)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPlayerKilled(notnull SCR_InstigatorContextData instigatorContextData)
	{
		if (!GetGameMode().IsMaster() || m_bTeamWiped)
			return;

		GetGame().GetCallqueue().Remove(CheckTeamWipe);
		GetGame().GetCallqueue().CallLater(CheckTeamWipe, m_fWipeCheckDelay * 1000);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckTeamWipe()
	{
		if (m_bTeamWiped || HasLivingPlayer())
			return;

		m_bTeamWiped = true;

		SCR_GameOverScreenManagerComponent gameOverManager = SCR_GameOverScreenManagerComponent.Cast(GetGameMode().FindComponent(SCR_GameOverScreenManagerComponent));
		if (gameOverManager)
			gameOverManager.SetGameOverScreenOverWrite(m_sWipeScreenGameOverOverwrite);

		GetGameMode().EndGameMode(SCR_GameModeEndData.CreateSimple(EGameOverTypes.DEATH_SCREEN_DEFAULT));
	}

	//------------------------------------------------------------------------------------------------
	void OMC_CoopGameModeComponent(IEntityComponentSource src, IEntity ent, IEntity parent)
	{
		s_Instance = this;
	}

	//------------------------------------------------------------------------------------------------
	void ~OMC_CoopGameModeComponent()
	{
		if (s_Instance == this)
			s_Instance = null;
	}
}

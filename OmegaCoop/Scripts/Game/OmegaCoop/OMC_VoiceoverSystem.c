//! COOP voice-over fixes.
//! 1) Omega's VO actions mostly have no player getter (or use GetPlayerEntity = first player only). In multiplayer the
//!    vanilla system then plays the line for nobody. In COOP every line is played for every connected player.
//! 2) VO actions run their follow-up actions (often the mission end) when the voiceover system reports "finished".
//!    That only happens where the sound actually plays, so on a dedicated server, or on a host whose character is dead,
//!    the chain would hang forever. A watchdog on the server reports "finished" after the estimated line duration
//!    when the local playback never did.
modded class SCR_VoiceoverSystem
{
	protected static const float OMC_SECONDS_PER_CHAR = 0.07;
	protected static const float OMC_MIN_LINE_SECONDS = 2.5;
	protected static const float OMC_WATCHDOG_SLACK_SECONDS = 3;
	protected static const int OMC_WATCHDOG_RETRY_MS = 2000;

	protected int m_iOMC_FinishedCount;
	protected int m_iOMC_PlayToken;
	protected ResourceName m_sOMC_EstimateDataName;
	protected ref SCR_VoiceoverData m_OMC_EstimateData;

	//------------------------------------------------------------------------------------------------
	protected bool OMC_IsCoopServer()
	{
		return OMC_CoopGameModeComponent.GetInstance() && RplSession.Mode() != RplMode.None && Replication.IsServer();
	}

	//------------------------------------------------------------------------------------------------
	protected array<int> OMC_AllPlayerIds()
	{
		array<int> playerIds = {};
		GetGame().GetPlayerManager().GetPlayers(playerIds);
		return playerIds;
	}

	//------------------------------------------------------------------------------------------------
	override void PlayLineFor(string lineName, notnull IEntity actor, notnull array<int> targetPlayerIds, bool playImmediately = true)
	{
		if (!OMC_IsCoopServer())
		{
			super.PlayLineFor(lineName, actor, targetPlayerIds, playImmediately);
			return;
		}

		float seconds = OMC_MIN_LINE_SECONDS;
		SCR_VoiceoverData data = OMC_GetData();
		if (data)
		{
			SCR_VoiceoverLineStandalone line = data.GetLineByName(lineName);
			if (line)
				seconds = OMC_EstimateLine(line);
		}

		int finishedBefore = m_iOMC_FinishedCount;
		array<int> playerIds = OMC_AllPlayerIds();
		PrintFormat("[OMC] VO line %1 for %2 player(s), ~%3 s", lineName, playerIds.Count(), seconds);
		super.PlayLineFor(lineName, actor, playerIds, playImmediately);
		OMC_StartWatchdog(finishedBefore, seconds);
	}

	//------------------------------------------------------------------------------------------------
	override void PlaySequenceFor(string sequenceName, notnull array<IEntity> actors, notnull array<int> targetPlayerIds, bool playImmediately = true)
	{
		if (!OMC_IsCoopServer())
		{
			super.PlaySequenceFor(sequenceName, actors, targetPlayerIds, playImmediately);
			return;
		}

		float seconds = OMC_MIN_LINE_SECONDS;
		SCR_VoiceoverData data = OMC_GetData();
		if (data)
		{
			SCR_VoiceoverSequence sequence = data.GetSequenceByName(sequenceName);
			if (sequence)
			{
				array<ref SCR_VoiceoverLine> lines = {};
				sequence.GetLines(lines);
				seconds = 0;
				foreach (SCR_VoiceoverLine line : lines)
				{
					seconds += OMC_EstimateLine(line) + PAUSE_BETWEEN_LINES;
				}
			}
		}

		int finishedBefore = m_iOMC_FinishedCount;
		array<int> playerIds = OMC_AllPlayerIds();
		PrintFormat("[OMC] VO sequence %1 for %2 player(s), ~%3 s", sequenceName, playerIds.Count(), seconds);
		super.PlaySequenceFor(sequenceName, actors, playerIds, playImmediately);
		OMC_StartWatchdog(finishedBefore, seconds);
	}

	//------------------------------------------------------------------------------------------------
	//! Voiceover data for duration estimates. A dedicated server never loads m_Data (SetData skips it), so load it here.
	protected SCR_VoiceoverData OMC_GetData()
	{
		if (m_Data)
			return m_Data;

		if (m_sDataResourceName.IsEmpty())
			return null;

		if (m_sOMC_EstimateDataName != m_sDataResourceName)
		{
			m_sOMC_EstimateDataName = m_sDataResourceName;
			m_OMC_EstimateData = null;
			Resource container = BaseContainerTools.LoadContainer(m_sDataResourceName);
			if (container && container.IsValid())
				m_OMC_EstimateData = SCR_VoiceoverData.Cast(BaseContainerTools.CreateInstanceFromContainer(container.GetResource().ToBaseContainer()));
		}

		return m_OMC_EstimateData;
	}

	//------------------------------------------------------------------------------------------------
	protected float OMC_EstimateLine(notnull SCR_VoiceoverLine line)
	{
		string text = line.GetSubtitleText();
		if (!text.IsEmpty())
			text = WidgetManager.Translate(text);

		float seconds = Math.Max(OMC_MIN_LINE_SECONDS, text.Length() * OMC_SECONDS_PER_CHAR);
		float pause = line.GetPauseBeforeLine();
		if (pause > 0)
			seconds += pause;

		return seconds;
	}

	//------------------------------------------------------------------------------------------------
	protected void OMC_StartWatchdog(int finishedBefore, float seconds)
	{
		m_iOMC_PlayToken++;
		GetGame().GetCallqueue().CallLater(OMC_Watchdog, (seconds + OMC_WATCHDOG_SLACK_SECONDS) * 1000, false, m_iOMC_PlayToken, finishedBefore);
	}

	//------------------------------------------------------------------------------------------------
	protected void OMC_Watchdog(int token, int finishedBefore)
	{
		// A newer line took over, or local playback already reported the end
		if (token != m_iOMC_PlayToken || m_iOMC_FinishedCount != finishedBefore)
			return;

		// Still audibly playing on this machine (long line): check again later.
		// A dedicated server never plays sound, and its system can stay enabled, so it is not asked.
		if (RplSession.Mode() != RplMode.Dedicated && IsPlaying())
		{
			GetGame().GetCallqueue().CallLater(OMC_Watchdog, OMC_WATCHDOG_RETRY_MS, false, token, finishedBefore);
			return;
		}

		Print("[OMC] VO finished by watchdog (no local playback)");
		OnFinished();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnFinished(string eventName = string.Empty, bool hideSubtitles = true)
	{
		m_iOMC_FinishedCount++;
		super.OnFinished(eventName, hideSubtitles);
	}
}

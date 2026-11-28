modded class SCR_DeathScreenUIComponent
{
	//------------------------------------------------------------------------------------------------
	override void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);

		// Restart and Load reload the world only on the machine that presses them; in a networked COOP game the other
		// players are left with a different world and get kicked ("Inconsistent item table"). Only Return to menu stays.
		if (!OMC_CoopGameModeComponent.GetInstance() || !Replication.IsRunning())
			return;

		Widget restartBtn = m_wRoot.FindAnyWidget(m_sRestartButtonName);
		if (restartBtn)
			restartBtn.SetVisible(false);

		Widget loadSaveBtn = m_wRoot.FindAnyWidget(m_sLoadSaveButtonName);
		if (loadSaveBtn)
			loadSaveBtn.SetVisible(false);
	}
}

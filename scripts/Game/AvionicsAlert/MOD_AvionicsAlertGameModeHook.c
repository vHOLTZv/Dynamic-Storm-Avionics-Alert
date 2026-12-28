// ============================================================================
// PT-BR: Hook de auto-registro do MOD_AvionicsVoiceAudioProvider no GameMode.
//        Registra automaticamente o provider de voz no MOD_StormAvionicsAudioBridge
//        em qualquer cliente/local (inclusive JIP) e limpa ao encerrar a missao/mundo.
// EN:    Auto-registration GameMode hook for MOD_AvionicsVoiceAudioProvider.
//        Automatically registers the voice provider in MOD_StormAvionicsAudioBridge
//        on every local/client peer (including JIP) and cleans up on game/world end.
// ============================================================================

modded class SCR_BaseGameMode
{
	protected ref MOD_AvionicsVoiceAudioProvider m_AvionicsVoiceProvider;

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);

		MOD_EnsureAvionicsVoiceProviderRegistered();
	}

	//------------------------------------------------------------------------------------------------
	override void OnGameStart()
	{
		super.OnGameStart();

		MOD_EnsureAvionicsVoiceProviderRegistered();
	}

	//------------------------------------------------------------------------------------------------
	override void OnGameEnd()
	{
		MOD_UnregisterAvionicsVoiceProvider();

		super.OnGameEnd();
	}

	//------------------------------------------------------------------------------------------------
	void ~SCR_BaseGameMode()
	{
		MOD_UnregisterAvionicsVoiceProvider();
	}

	//------------------------------------------------------------------------------------------------
	protected void MOD_EnsureAvionicsVoiceProviderRegistered()
	{
		if (System.IsConsoleApp() || !GetGame() || !GetGame().InPlayMode())
			return;

		if (m_AvionicsVoiceProvider)
		{
			if (MOD_StormAvionicsAudioBridge.GetRegisteredProvider() != m_AvionicsVoiceProvider)
				MOD_StormAvionicsAudioBridge.RegisterProvider(m_AvionicsVoiceProvider);
			return;
		}

		m_AvionicsVoiceProvider = new MOD_AvionicsVoiceAudioProvider();
		MOD_StormAvionicsAudioBridge.RegisterProvider(m_AvionicsVoiceProvider);
	}

	//------------------------------------------------------------------------------------------------
	protected void MOD_UnregisterAvionicsVoiceProvider()
	{
		if (!m_AvionicsVoiceProvider)
			return;

		MOD_StormAvionicsAudioBridge.UnregisterProvider(m_AvionicsVoiceProvider);
		m_AvionicsVoiceProvider.StopAllAlerts();
		m_AvionicsVoiceProvider = null;
	}
}

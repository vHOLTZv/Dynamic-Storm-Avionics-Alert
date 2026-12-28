// ============================================================================
// PT-BR: Provider de audio por voz ("Bitching Betty" EN / "Rita" RI-65 RU)
//        para o addon Dynamic Storm - Avionics Alert v1.0.
//        Conecta-se ao contrato MOD_StormAvionicsAudioProvider do Core.
// EN:    Voice audio provider ("Bitching Betty" EN / "Rita" RI-65 RU)
//        for Dynamic Storm - Avionics Alert v1.0.
//        Implements the Core MOD_StormAvionicsAudioProvider contract.
// ============================================================================

class MOD_AvionicsVoiceAudioProvider : MOD_StormAvionicsAudioProvider
{
	static const ResourceName VOICE_ALERTS_ACP = "{6B34A1C2E7F94D08}Sounds/Avionics/Avionics_VoiceAlerts.acp";

	static const string EVENT_BEEP_RU = "SOUND_AVIONICS_BEEP_RU";
	static const string EVENT_BEEP_EN = "SOUND_AVIONICS_BEEP_EN";

	// PT-BR: Duracao do bipe inicial antes da fala (ms). Encerra explicitamente o handle do bipe
	//        para impedir que Vehicles_Mi-8MT_WarningBeep_LP.wav entre em loop continuo.
	// EN:    Initial beep duration before voice playback (ms). Explicitly terminates the beep handle
	//        so Vehicles_Mi-8MT_WarningBeep_LP.wav never loops continuously.
	protected static const int BEEP_DURATION_MS = 300;

	// PT-BR: Guarda minima anti-sobreposicao (bipe ~300 ms + clipe mais longo + margem).
	//        RU: LowRotor = 2200 ms -> 2600 ms | EN: TerrainPullUp = 1530 ms -> 2000 ms.
	// EN:    Minimum anti-overlap guard (beep ~300 ms + longest clip + margin).
	//        RU: LowRotor = 2200 ms -> 2600 ms | EN: TerrainPullUp = 1530 ms -> 2000 ms.
	protected static const int MIN_ALERT_DURATION_RU_MS = 2600;
	protected static const int MIN_ALERT_DURATION_EN_MS = 2000;

	protected AudioHandle m_BeepHandle = AudioHandle.Invalid;
	protected AudioHandle m_VoiceHandle = AudioHandle.Invalid;

	protected bool m_bVoiceScheduled = false;
	protected string m_sPendingVoiceEvent = string.Empty;
	protected IEntity m_PendingVehicle;
	protected EStormAvionicsAlertType m_ePendingAlertType = EStormAvionicsAlertType.NONE;
	protected bool m_bLoggedAcpWarning = false;

	//------------------------------------------------------------------------------------------------
	void ~MOD_AvionicsVoiceAudioProvider()
	{
		StopAllAlerts();
	}

	//------------------------------------------------------------------------------------------------
	override string GetProviderName()
	{
		return "DynamicStormAvionicsVoiceProvider (EN/RU)";
	}

	//------------------------------------------------------------------------------------------------
	override int GetMinAlertDurationMs(MOD_StormAvionicsAlertContext ctx)
	{
		if (!ctx)
			return MIN_ALERT_DURATION_RU_MS;

		IEntity vehicle = ResolveVehicle(ctx);
		bool useRussian = ShouldUseRussianVoice(vehicle);

		return BEEP_DURATION_MS + GetVoiceClipDurationMs(ctx.m_eAlertType, useRussian);
	}

	//------------------------------------------------------------------------------------------------
	protected int GetVoiceClipDurationMs(EStormAvionicsAlertType alertType, bool useRussian)
	{
		if (useRussian)
		{
			switch (alertType)
			{
				case EStormAvionicsAlertType.TERRAIN_PULL_UP:	return 2054;
				case EStormAvionicsAlertType.SINK_RATE:			return 1840;
				case EStormAvionicsAlertType.OVERSPEED:			return 1681;
				case EStormAvionicsAlertType.MINIMUMS:			return 1679;
				case EStormAvionicsAlertType.LOW_ROTOR:			return 2200;
				case EStormAvionicsAlertType.ENGINE_OVERHEAT:	return 1600;
			}

			return 2200;
		}

		switch (alertType)
		{
			case EStormAvionicsAlertType.TERRAIN_PULL_UP:	return 1530;
			case EStormAvionicsAlertType.SINK_RATE:			return 802;
			case EStormAvionicsAlertType.OVERSPEED:			return 787;
			case EStormAvionicsAlertType.MINIMUMS:			return 753;
			case EStormAvionicsAlertType.LOW_ROTOR:			return 841;
			case EStormAvionicsAlertType.ENGINE_OVERHEAT:	return 1178;
		}

		return 1530;
	}

	//------------------------------------------------------------------------------------------------
	override bool PlayAlert(MOD_StormAvionicsAlertContext ctx)
	{
		if (System.IsConsoleApp() || !ctx || ctx.m_eAlertType == EStormAvionicsAlertType.NONE)
			return false;

		IEntity vehicle = ResolveVehicle(ctx);
		bool useRussian = ShouldUseRussianVoice(vehicle);

		string voiceEvent = ResolveVoiceEventName(ctx.m_eAlertType, useRussian);
		if (voiceEvent.IsEmpty())
			return false;

		string beepEvent = EVENT_BEEP_EN;
		if (useRussian)
			beepEvent = EVENT_BEEP_RU;

		// PT-BR: Encerra qualquer bipe/fala anterior e cancela CallLater pendente antes do novo alerta.
		// EN:    Stops any active beep/voice and cancels pending CallLater before triggering the new alert.
		StopAllAlerts();

		vector soundMat[4];
		BuildAudioTransform(vehicle, soundMat);

		AudioHandle beepHandle = AudioSystem.PlayEvent(VOICE_ALERTS_ACP, beepEvent, soundMat);
		if (beepHandle == AudioHandle.Invalid)
		{
			if (!m_bLoggedAcpWarning)
			{
				m_bLoggedAcpWarning = true;
				Print(string.Format("[AvionicsAlert] AVISO: PlayEvent retornou Invalid para ACP='%1' Event='%2'. Usando fallback do Core.",
					VOICE_ALERTS_ACP, beepEvent), LogLevel.WARNING);
			}
			return false;
		}

		m_BeepHandle = beepHandle;
		m_sPendingVoiceEvent = voiceEvent;
		m_PendingVehicle = vehicle;
		m_ePendingAlertType = ctx.m_eAlertType;

		if (GetGame() && GetGame().GetCallqueue())
		{
			m_bVoiceScheduled = true;
			GetGame().GetCallqueue().CallLater(OnBeepFinishedPlayVoice, BEEP_DURATION_MS, false);
		}
		else
		{
			OnBeepFinishedPlayVoice();
		}

		string langLabel = "EN";
		if (useRussian)
			langLabel = "RU";

		Print(string.Format("[AvionicsAlert] Alerta disparado | Lang=%1 | Alert=%2 | Beep=%3 | Voice=%4",
			langLabel,
			MOD_StormAvionicsAudioBridge.GetAlertTypeLabel(ctx.m_eAlertType),
			beepEvent,
			voiceEvent), LogLevel.NORMAL);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void StopAlert(EStormAvionicsAlertType alertType)
	{
		StopAllAlerts();
	}

	//------------------------------------------------------------------------------------------------
	override void StopAllAlerts()
	{
		if (m_bVoiceScheduled && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(OnBeepFinishedPlayVoice);

		m_bVoiceScheduled = false;

		if (m_BeepHandle != AudioHandle.Invalid)
		{
			AudioSystem.TerminateSound(m_BeepHandle);
			m_BeepHandle = AudioHandle.Invalid;
		}

		if (m_VoiceHandle != AudioHandle.Invalid)
		{
			AudioSystem.TerminateSound(m_VoiceHandle);
			m_VoiceHandle = AudioHandle.Invalid;
		}

		m_sPendingVoiceEvent = string.Empty;
		m_PendingVehicle = null;
		m_ePendingAlertType = EStormAvionicsAlertType.NONE;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnBeepFinishedPlayVoice()
	{
		m_bVoiceScheduled = false;

		// PT-BR: Encerra explicitamente o handle do bipe (obrigatorio para impedir loop do _LP.wav).
		// EN:    Explicitly terminate the beep handle (mandatory to prevent _LP.wav from looping).
		if (m_BeepHandle != AudioHandle.Invalid)
		{
			AudioSystem.TerminateSound(m_BeepHandle);
			m_BeepHandle = AudioHandle.Invalid;
		}

		string voiceEvent = m_sPendingVoiceEvent;
		m_sPendingVoiceEvent = string.Empty;
		m_ePendingAlertType = EStormAvionicsAlertType.NONE;

		if (voiceEvent.IsEmpty() || System.IsConsoleApp())
		{
			m_PendingVehicle = null;
			return;
		}

		// PT-BR: Valida que o jogador local ainda esta vivo e dentro de um helicoptero.
		// EN:    Ensure the local player is still alive and inside a helicopter.
		IEntity currentHelicopter = GetLocalPlayerHelicopterIfAlive();
		if (!currentHelicopter)
		{
			m_PendingVehicle = null;
			return;
		}

		vector soundMat[4];
		BuildAudioTransform(currentHelicopter, soundMat);

		m_VoiceHandle = AudioSystem.PlayEvent(VOICE_ALERTS_ACP, voiceEvent, soundMat);
		m_PendingVehicle = null;
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity ResolveVehicle(MOD_StormAvionicsAlertContext ctx)
	{
		if (ctx && ctx.m_Vehicle)
			return ctx.m_Vehicle;

		IEntity controlled = SCR_PlayerController.GetLocalControlledEntity();
		if (!controlled)
			return null;

		return CompartmentAccessComponent.GetVehicleIn(controlled);
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity GetLocalPlayerHelicopterIfAlive()
	{
		IEntity controlled = SCR_PlayerController.GetLocalControlledEntity();
		if (!controlled)
			return null;

		CharacterControllerComponent charCtrl = CharacterControllerComponent.Cast(controlled.FindComponent(CharacterControllerComponent));
		if (charCtrl && charCtrl.IsDead())
			return null;

		DamageManagerComponent dmgMgr = DamageManagerComponent.Cast(controlled.FindComponent(DamageManagerComponent));
		if (dmgMgr && dmgMgr.IsDestroyed())
			return null;

		IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(controlled);
		if (!vehicle || !IsHelicopter(vehicle))
			return null;

		return vehicle;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsHelicopter(IEntity vehicle)
	{
		if (!vehicle)
			return false;

		return (vehicle.FindComponent(HelicopterControllerComponent) != null
			|| vehicle.FindComponent(VehicleHelicopterSimulation) != null);
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildAudioTransform(IEntity vehicle, out vector soundMat[4])
	{
		Math3D.MatrixIdentity4(soundMat);

		if (vehicle)
		{
			vehicle.GetWorldTransform(soundMat);
		}
		else if (GetGame() && GetGame().GetWorld())
		{
			GetGame().GetWorld().GetCurrentCamera(soundMat);
		}
	}

	//------------------------------------------------------------------------------------------------
	// PT-BR: Resolve o idioma pela faccao nativa do helicoptero:
	//        1) Prioriza GetDefaultAffiliatedFaction() (evita troca por piloto inimigo e garante
	//           que Mi-8 civil CIV fale ingles).
	//        2) Fallback para GetAffiliatedFaction() apenas se a chave default vier vazia.
	//        3) CIV/CIVILIAN -> EN; Russia/FIA/OPFOR -> RU; demais/sem faccao -> EN.
	// EN:    Resolves cockpit language from the helicopter's native faction:
	//        1) Prefers GetDefaultAffiliatedFaction() (prevents enemy pilots from switching
	//           cockpit avionics and ensures civilian CIV Mi-8 helicopters speak English).
	//        2) Falls back to GetAffiliatedFaction() only if the default key is empty.
	//        3) CIV/CIVILIAN -> EN; Russia/FIA/OPFOR -> RU; all others / none -> EN.
	protected bool ShouldUseRussianVoice(IEntity vehicle)
	{
		if (!vehicle)
			return false;

		FactionAffiliationComponent factionComp = FactionAffiliationComponent.Cast(vehicle.FindComponent(FactionAffiliationComponent));
		if (!factionComp)
			return false;

		FactionKey factionKey = string.Empty;
		Faction defaultFaction = factionComp.GetDefaultAffiliatedFaction();
		if (defaultFaction)
			factionKey = defaultFaction.GetFactionKey();

		if (factionKey.IsEmpty())
		{
			Faction currentFaction = factionComp.GetAffiliatedFaction();
			if (currentFaction)
				factionKey = currentFaction.GetFactionKey();
		}

		if (factionKey.IsEmpty())
			return false;

		string keyUpper = factionKey;
		keyUpper.TrimInPlace();
		keyUpper.ToUpper();

		if (keyUpper.IsEmpty())
			return false;

		// PT-BR: Faccoes civis sempre usam ingles (ex.: Mi-8 civil com faccao CIV).
		// EN:    Civilian factions always use English (e.g. civilian Mi-8 with CIV faction).
		if (IsCivilianFactionKey(keyUpper))
			return false;

		return IsRussianFactionKey(keyUpper);
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsCivilianFactionKey(string keyUpper)
	{
		if (keyUpper == "CIV")
			return true;
		if (keyUpper == "CIVILIAN")
			return true;
		if (keyUpper.StartsWith("CIV_"))
			return true;
		if (keyUpper.EndsWith("_CIV"))
			return true;
		if (keyUpper.Contains("_CIV_"))
			return true;

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsRussianFactionKey(string keyUpper)
	{
		// PT-BR: Faccoes russas / sovieticas / FIA / OPFOR usam voz russa ("Rita" RI-65).
		// EN:    Russian / Soviet / FIA / OPFOR factions use Russian voice ("Rita" RI-65).
		array<string> exactKeys = {
			"USSR",
			"FIA",
			"RU",
			"RUS",
			"RUSSIA",
			"AFRF",
			"RHS_AFRF",
			"WCS_RU",
			"OPFOR"
		};

		foreach (string exactKey : exactKeys)
		{
			if (keyUpper == exactKey)
				return true;
		}

		// PT-BR: Prefixos/sufixos delimitados por '_' para evitar falsos positivos em palavras com "RU".
		// EN:    Underscore-delimited prefixes/suffixes to avoid false positives on words containing "RU".
		array<string> tokenKeys = {
			"RU",
			"RUS",
			"USSR",
			"FIA",
			"AFRF",
			"OPFOR"
		};

		foreach (string token : tokenKeys)
		{
			if (keyUpper.StartsWith(token + "_"))
				return true;
			if (keyUpper.EndsWith("_" + token))
				return true;
			if (keyUpper.Contains("_" + token + "_"))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected string ResolveVoiceEventName(EStormAvionicsAlertType alertType, bool useRussian)
	{
		if (useRussian)
		{
			switch (alertType)
			{
				case EStormAvionicsAlertType.TERRAIN_PULL_UP:	return "SOUND_AVIONICS_RU_TERRAIN_PULLUP";
				case EStormAvionicsAlertType.SINK_RATE:			return "SOUND_AVIONICS_RU_SINK_RATE";
				case EStormAvionicsAlertType.OVERSPEED:			return "SOUND_AVIONICS_RU_OVERSPEED";
				case EStormAvionicsAlertType.MINIMUMS:			return "SOUND_AVIONICS_RU_MINIMUMS";
				case EStormAvionicsAlertType.LOW_ROTOR:			return "SOUND_AVIONICS_RU_LOW_ROTOR";
				case EStormAvionicsAlertType.ENGINE_OVERHEAT:	return "SOUND_AVIONICS_RU_ENGINE_OVERHEAT";
			}
		}
		else
		{
			switch (alertType)
			{
				case EStormAvionicsAlertType.TERRAIN_PULL_UP:	return "SOUND_AVIONICS_EN_TERRAIN_PULLUP";
				case EStormAvionicsAlertType.SINK_RATE:			return "SOUND_AVIONICS_EN_SINK_RATE";
				case EStormAvionicsAlertType.OVERSPEED:			return "SOUND_AVIONICS_EN_OVERSPEED";
				case EStormAvionicsAlertType.MINIMUMS:			return "SOUND_AVIONICS_EN_MINIMUMS";
				case EStormAvionicsAlertType.LOW_ROTOR:			return "SOUND_AVIONICS_EN_LOW_ROTOR";
				case EStormAvionicsAlertType.ENGINE_OVERHEAT:	return "SOUND_AVIONICS_EN_ENGINE_OVERHEAT";
			}
		}

		return string.Empty;
	}
}

# 🎙️ Dynamic Storm — Avionics Alert

![Arma Reforger](https://img.shields.io/badge/Arma%20Reforger-Avionics%20Voice%20Pack-blue?style=flat-square)
![Version](https://img.shields.io/badge/Version-v1.0.0-brightgreen?style=flat-square)
![Dependency](https://img.shields.io/badge/Requires-Dynamic%20Storm%20Core%20v1.1.1%2B-orange?style=flat-square)
![Audio](https://img.shields.io/badge/Audio-48kHz%20Mono%2016--bit%20PCM-green?style=flat-square)
![License](https://img.shields.io/badge/License-APL--SA-lightgrey?style=flat-square)

**PT-BR:** Pacote opcional de alertas sonoros de voz bilíngues (**EN "Bitching Betty"** / **RU "Rita" RI-65**) para o sistema de aviônica de helicópteros do **Dynamic Storm - Core** no Arma Reforger. 100% client-side, sem impacto na tabela de replicação (`Rpl`) e restrito a piloto e copiloto via Core.  
**EN:** Optional bilingual helicopter voice warning pack (**EN "Bitching Betty"** / **RU "Rita" RI-65**) for the **Dynamic Storm - Core** avionics system in Arma Reforger. 100% client-side, zero replication (`Rpl`) overhead, and restricted to pilot/co-pilot seats via Core.

---

## ✨ Funcionalidades / Features (`v1.0.0`)

- **Vozes Bilíngues EN / RU para os 6 Alertas / Bilingual EN & RU Voices for All 6 Alerts**
  - `Terrain, pull up.` / `Земля. Тяни вверх.` (`TERRAIN_PULL_UP`)
  - `Sink rate.` / `Скорость снижения.` (`SINK_RATE`)
  - `Overspeed.` / `Предельная скорость.` (`OVERSPEED`)
  - `Minimums.` / `Опасная высота.` (`MINIMUMS`)
  - `Low rotor.` / `Низкие обороты винта.` (`LOW_ROTOR`)
  - `Engine overheat.` / `Перегрев двигателя.` (`ENGINE_OVERHEAT`)
- **Detecção Automática pela Facção Nativa / Automatic Native Faction Detection**
  - Prioriza a facção nativa da aeronave (`GetDefaultAffiliatedFaction()`), evitando troca de idioma por piloto inimigo e garantindo que aeronaves civis (`CIV` / `CIVILIAN`, como Mi-8 civil) falem inglês.
  - **Rússia / FIA / OPFOR** (`USSR`, `FIA`, `RU`, `RUS`, `RUSSIA`, `AFRF`, `RHS_AFRF`, `WCS_RU`, `OPFOR` e prefixos/sufixos seguros) → voz **RU ("Rita" RI-65)** + bipe de cabine do Mi-8.
  - **Ocidentais / Civis / Demais facções** (`US`, `NATO`, `BLUFOR`, `CIV`, etc.) → voz **EN ("Bitching Betty")** + bipe de cabine do UH-1H.
- **Suporte Automático a Mods de Aeronaves / Automatic Modded Aircraft Support**
  - Funciona automaticamente com helicópteros vanilla (`UH-1H`, `Mi-8MT`, `MH-6M`) e mods baseados nos padrões do jogo base (incluindo **WCS** e **RHS**).
- **Sequência Realista de Cockpit / Realistic Cockpit Playback**
  - Bipe curto de atenção (`300 ms`, com encerramento explícito do handle para impedir loop contínuo) seguido da frase de voz tratada com filtro de rádio (`350–3500 Hz`), compressão leve e normalização em `-3 dB`.
- **100% Client-Side & Restrito a Piloto/Copiloto / 100% Client-Side & Pilot/Co-Pilot Only**
  - Auto-registro local no `MOD_StormAvionicsAudioBridge` (compatível com JIP e servidores dedicados); passageiros e gunners não ouvem os alertas.

---

## 📦 Requisitos / Requirements

- **Obrigatório / Required:** [Dynamic Storm - Core (`v1.1.1+`)](https://github.com/vHOLTZv/Dynamic-Storm-Core)

---

## 📂 Estrutura / Structure

```text
Dynamic Storm - Avionics Alert/
├── scripts/
│   └── Game/
│       └── AvionicsAlert/
│           ├── MOD_AvionicsAlertGameModeHook.c
│           └── MOD_AvionicsVoiceAudioProvider.c
└── Sounds/
    └── Avionics/
        ├── Avionics_VoiceAlerts.acp
        ├── EN/Samples/ (6x WAV 48 kHz Mono 16-bit PCM)
        └── RU/Samples/ (7x WAV 48 kHz Mono 16-bit PCM)
```

---

## Licença / License

**PT-BR:**
Licenciado sob a [Arma Public License – Share Alike (APL-SA)](https://www.bohemia.net/community/licenses/arma-public-license-share-alike): qualquer pessoa pode usar este ou qualquer outro módulo do Dynamic Storm para fins não comerciais, desde que dê os devidos créditos e disponibilize sob a mesma licença (APL-SA) qualquer mod derivado que modifique ou reaproveite partes do seu código ou arquivos.

**EN:**
Licensed under the [Arma Public License – Share Alike (APL-SA)](https://www.bohemia.net/community/licenses/arma-public-license-share-alike): anyone may use this or any other Dynamic Storm module for non-commercial purposes, provided proper credit is given and any derivative mod that modifies or reuses parts of its code or files is released under the same license (APL-SA).

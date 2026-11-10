#pragma once

// What the files that make up Scene share: everything they include, and the constants more than
// one of them uses.

#include "Scene.h"
#include "Renderer.h"
#include "PlayerStatus.h"
#include "Profiler.h"
#include "WorldGrid.h"
#include "Random.h"
#include "Tuning.h"
#include "Palette.h"
#include "TextRenderer.h"
#include "Progress.h"
#include <cmath>
#include <string>

#include "TerrainActor.h"
#include "PropsActor.h"
#include "Traces.h"
#include "TracesActor.h"
#include "Props.h"
#include "PlayerActor.h"
#include "MonsterActor.h"
#include "ProjectileActor.h"
#include "ParticleActor.h"
#include "SparkActor.h"
#include "WaystoneActor.h"
#include "SettlementActor.h"
#include "BossActor.h"
#include "KingActor.h"
#include "Bosses.h"
#include "NpcActor.h"
#include "Npcs.h"
#include "Story.h"
#include "Titles.h"
#include "Cutscenes.h"
#include "GodMarkActor.h"
#include "ArenaActor.h"
#include "LandmarkActor.h"
#include "ThroneRoomActor.h"
#include "Quests.h"
#include "KingPieceActor.h"
#include "QueenPieceActor.h"
#include "JsonWriter.h"
#include "Dialogue.h"
#include "Combat.h"

namespace
{
	const float kMinimapSize = 170.f;
	const float kMinimapBorder = 4.f;
	const float kMinimapMargin = 18.f;  // from the window's corner
}

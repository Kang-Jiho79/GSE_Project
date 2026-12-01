#include "stdafx.h"
#include "SceneInternal.h"
#include "EndingReel.h"
#include "ReelActor.h"
#include "Props.h"
#include "Restoration.h"
#include <memory>

// An ending told in the world: its places one after another, each set with
// its people and played over by its cutscene (EndingReel).

bool Scene::StartEnding(int ending, bool seen)
{
	if (EndingReel::Count(ending) == 0)
	{
		return false;
	}
	// The stage is cleared: the story's figures, and whatever was set out.
	m_Events.Leave(m_Graph);
	m_Prologue.Stop();
	RefillAll();
	m_King = nullptr;
	m_Listener = nullptr;
	m_Fade = Fade::None;
	m_Conversation = -1;
	m_BannerTimer = 0.f;

	m_Ended = true;
	m_Staging = true;
	m_ReelEnding = ending;
	m_ReelIndex = 0;
	m_ReelSeen = seen;
	m_ReelRestored = false;
	StageSegment();
	return true;
}

int Scene::TakeReelEnd()
{
	int ending = m_ReelDone;
	m_ReelDone = -1;
	return ending;
}

void Scene::StageSegment()
{
	const EndingReel::Segment& segment = EndingReel::Get(m_ReelEnding, m_ReelIndex);
	// A place off the map has its own map built round him; the world is built
	// again for the next one on it.
	if (Regions::IsOffMap(segment.region))
	{
		BuildIsolated(segment.region);
	}
	else if (!m_InWorld)
	{
		BuildWorld();
	}
	m_Region = segment.region;

	// The middle of the place: before the throne, its square, what stands in
	// it if it has no settlement, or its waystone.
	const Settlement::Layout& settlement = m_Settlements[m_Region];
	if (Regions::IsCastle(m_Region))
	{
		m_ReelCol = settlement.throneCol;
		m_ReelRow = settlement.throneRow;
	}
	else if (settlement.radius > 0.f)
	{
		m_ReelCol = settlement.squareCol;
		m_ReelRow = settlement.squareRow;
	}
	else if (segment.region == Regions::Wreckage)
	{
		LandmarkActor::Spot(segment.region, m_ReelCol, m_ReelRow);
	}
	else
	{
		Regions::Center(segment.region, m_ReelCol, m_ReelRow);
		// Out in the open, down the screen from the waystone, not round it.
		if (!Regions::IsOffMap(segment.region))
		{
			m_ReelCol += Tuning::Cutscene::kStageAside;
			m_ReelRow += Tuning::Cutscene::kStageAside;
		}
	}

	// The last place's people gone, and any who live here: the scene sets its
	// own, clear of the trees, the waystone and the altar.
	m_Graph.ForEach<NpcActor>([](NpcActor& npc)
	{
		npc.Destroy();
	});
	m_Graph.ForEach<ReelActor>([](ReelActor& actor)
	{
		actor.Destroy();
	});
	EndingReel::Clear();
	float waystoneCol, waystoneRow;
	WaystoneTile(waystoneCol, waystoneRow);
	if (!Regions::IsOffMap(m_Region))
	{
		Props::AddClearing(m_ReelCol, m_ReelRow, Tuning::Cutscene::kStageClearing);
		EndingReel::KeepOff(waystoneCol, waystoneRow, 44.f, 96.f);
	}
	if (settlement.hasTemple)
	{
		EndingReel::KeepOff(settlement.altarCol, settlement.altarRow, 56.f, 96.f);
	}

	float playerCol = m_ReelCol + segment.col;
	float playerRow = m_ReelRow + segment.row;
	if (segment.shown && !Regions::IsOffMap(m_Region))
	{
		EndingReel::Claim(playerCol, playerRow);
	}
	else if (segment.shown)
	{
		EndingReel::KeepOff(playerCol, playerRow, 18.f, 46.f);
	}
	float x, y;
	WorldGrid::IsoPosition(playerCol, playerRow, x, y);
	m_Player->Respawn(x, y);
	m_Player->SetHidden(!segment.shown);
	if (segment.stance == EndingReel::Stance::Sitting)
	{
		m_Player->Sit();
	}

	EndingReel::Set(segment.stage, m_Graph, m_Progress, m_ReelCol, m_ReelRow);

	// The gray gone, the land stays as it came back for the rest of the telling.
	if (segment.tide)
	{
		Restoration::Spread(m_ReelCol, m_ReelRow);
	}
	else if (m_ReelRestored)
	{
		Restoration::Whole(m_ReelCol, m_ReelRow);
	}
	else
	{
		Restoration::Off();
	}
	m_ReelRestored = m_ReelRestored || segment.tide;
	if (segment.tide)
	{
		std::unique_ptr<Actor> tide(ReelActor::Tide(Tuning::Cutscene::kTideDelay));
		float tideX, tideY;
		WorldGrid::IsoPosition(m_ReelCol, m_ReelRow, tideX, tideY);
		tide->SetLocalPosition(tideX, tideY);
		m_Graph.Spawn(std::move(tide));
	}

	float anchorX, anchorY;
	WorldGrid::IsoPosition(m_ReelCol, m_ReelRow, anchorX, anchorY);
	// An ending seen before is passed over quickly.
	m_Cutscene.Play(segment.cutscene, anchorX, anchorY, x, y, m_ReelSeen ? Tuning::Cutscene::kSkipSeen : 0.f);
}

void Scene::UpdateReel()
{
	bool skipped = m_Cutscene.WasSkipped();
	if (!skipped && m_Cutscene.IsPlaying())
	{
		return;
	}
	m_ReelIndex++;
	if (!skipped && m_ReelIndex < EndingReel::Count(m_ReelEnding))
	{
		StageSegment();
		return;
	}
	// Told, or passed over: on to its name. The world is built afresh the
	// next time he sets out.
	m_Staging = false;
	m_ReelDone = m_ReelEnding;
	m_Cutscene = Cutscene();
	Restoration::Off();
	m_InWorld = false;
}

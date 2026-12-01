

#include "stdafx.h"
#include "SceneInternal.h"
#include "EndingReel.h"
#include "ReelActor.h"

// Cutscenes and the camera, the specials' cut-ins, and what a shot asks the story to do.

namespace
{
	// A cutscene's spray of light.
	const int kCueSparks = 24;
	const float kCueSparkSpeed = 220.f;
	const float kCueSparkLift = 40.f;
}

void Scene::PlayCutscene(int id)
{
	float col, row, x, y;
	WaystoneTile(col, row);
	WorldGrid::IsoPosition(col, row, x, y);
	PlayCutscene(id, x, y);
}

void Scene::PlayCutscene(int id, float anchorX, float anchorY)
{
	if (m_Fade != Fade::None || m_Cutscene.IsPlaying() || (m_King != nullptr && m_King->IsDueling()))
	{
		return;
	}
	m_Cutscene.Play(id, anchorX, anchorY, m_Player->LocalX(), m_Player->LocalY());
}

bool Scene::BeginLimit(PlayerStatus& status, float aimX, float aimY)
{
	if (!status.IsLimitReady() || status.health <= 0.f || m_Fade != Fade::None || m_Cutscene.IsPlaying()
		|| m_Conversation >= 0)
	{
		return false;
	}

	int id = Cutscenes::LimitLight;
	if (status.form == Form::Dark)
	{
		id = Cutscenes::LimitDark;
	}
	else if (status.form == Form::Ash)
	{
		id = Cutscenes::LimitAsh;
	}

	status.limit = 0.f;
	// The mouse is read against the window; the world may be zoomed.
	status.limitAimX = aimX / m_Zoom;
	status.limitAimY = aimY / m_Zoom;
	m_Cutscene.Play(id, m_Player->LocalX(), m_Player->LocalY(), m_Player->LocalX(), m_Player->LocalY());
	return true;
}

float Scene::Desaturation() const
{
	return m_Cutscene.Gray();
}

bool Scene::IsInCutscene() const
{
	return m_Cutscene.IsPlaying();
}

void Scene::SettleCamera()
{
	// His parent never moves, so where he was placed is where he is - even
	// in a region built this very frame, before anything was traversed.
	if (m_Cutscene.IsPlaying())
	{
		m_CamX = m_Cutscene.CameraX();
		m_CamY = m_Cutscene.CameraY();
		m_Zoom = m_Cutscene.Zoom();
		return;
	}
	m_CamX = m_Player->LocalX();
	m_CamY = m_Player->LocalY();
	// Drawn back in the god's place, so the giant fits on screen.
	m_Zoom = (m_Region == Regions::Realm) ? Tuning::God::kRealmZoom : 1.f;
}

void Scene::PlayCue(int cue, PlayerStatus& status)
{
	switch (cue)
	{
	case Cutscenes::CueTestBurst:
	{
		float col, row, x, y;
		WaystoneTile(col, row);
		WorldGrid::IsoPosition(col, row, x, y);
		SparkActor::Burst(m_Graph, x, y, SparkActor::Style::Light, kCueSparks, kCueSparkSpeed, kCueSparkLift);
		break;
	}
	case Cutscenes::CueGodMark:
	{
		if (m_King != nullptr)
		{
			std::unique_ptr<GodMarkActor> mark(new GodMarkActor(Tuning::Cutscene::kMarkLift, Tuning::Cutscene::kMarkSize));
			mark->SetLocalPosition(m_King->WorldX(), m_King->WorldY());
			m_Graph.Spawn(std::move(mark));
		}
		break;
	}
	case Cutscenes::CueIntervene:
	{
		m_Intervening = true;
		break;
	}
	case Cutscenes::CueLimit:
	{
		status.limitRelease = true;
		break;
	}
	case Cutscenes::CueTransform:
	{
		// The king and queen gone in the white; the board's in their place.
		if (m_King != nullptr)
		{
			m_King->Destroy();
			m_King = nullptr;
		}
		m_AtKing = false;
		m_AtKingToTalk = false;
		m_Graph.ForEach<NpcActor>([&](NpcActor& npc)
		{
			if (npc.Type() == NpcActor::Kind::Queen)
			{
				npc.Destroy();
			}
		});
		m_Listener = nullptr;
		Bosses::Spawn(m_Region, m_Progress, m_Settlements[m_Region], m_Graph);
		break;
	}
	case Cutscenes::CueRestorePair:
	{
		// The pieces gone; the king and queen left fallen where they stood.
		m_Graph.ForEach<KingPieceActor>([&](KingPieceActor& king)
		{
			king.Destroy();
		});
		m_Graph.ForEach<QueenPieceActor>([&](QueenPieceActor& queen)
		{
			queen.Destroy();
		});
		m_King = dynamic_cast<KingActor*>(Bosses::Spawn(m_Region, m_Progress, m_Settlements[m_Region], m_Graph));
		m_AskedKing = AskedKing();
		Npcs::Spawn(m_Region, m_Progress, m_Settlements[m_Region], m_Graph);
		break;
	}
	case Cutscenes::CueCheckmateRise:
	{
		m_Events.RaiseCheckmate(m_Graph, m_Progress, m_Player->WorldX(), m_Player->WorldY());
		break;
	}
	case Cutscenes::CueCheckmateEnd:
	{
		m_Events.EndInCheckmate();
		break;
	}
	case Cutscenes::CueReelStep:
	{
		if (m_Staging)
		{
			EndingReel::Arrive(EndingReel::Get(m_ReelEnding, m_ReelIndex).stage, m_Graph, m_ReelCol, m_ReelRow);
			m_Graph.ForEach<ReelActor>([](ReelActor& actor)
			{
				actor.Step();
			});
		}
		break;
	}
	case Cutscenes::CueReelStroll:
	{
		if (m_Staging)
		{
			const EndingReel::Segment& segment = EndingReel::Get(m_ReelEnding, m_ReelIndex);
			m_Player->Stroll(segment.walkCol, segment.walkRow);
		}
		break;
	}
	case Cutscenes::CueReelFall:
	{
		if (m_Staging)
		{
			m_Player->Fall();
		}
		break;
	}
	case Cutscenes::CueReelVanish:
	{
		if (m_Staging)
		{
			m_Player->SetHidden(true);
		}
		break;
	}
	default:
	{
		break;
	}
	}
}

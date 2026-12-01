

#include "stdafx.h"
#include "SceneInternal.h"
#include "Restoration.h"

// The scene: its accessors, the frame's context, and the update that moves the world on.

// Nothing is built here: the scene is a global, made before main, when
// other files' globals it would touch (the grid's blockers) may not exist
// yet. NewGame or Continue builds the first region.
Scene::Scene(Progress& progress)
	: m_Progress(progress)
{
}

void Scene::SetViewport(int windowSizeX, int windowSizeY)
{
	m_WindowSizeX = windowSizeX;
	m_WindowSizeY = windowSizeY;
}

int Scene::CurrentRegion() const
{
	return m_Region;
}

Regions::Atmosphere Scene::CurrentAtmosphere() const
{
	Regions::Atmosphere air = Regions::AtmosphereOf(m_Region);
	float restored = Restoration::Progress();
	if (restored > 0.f)
	{
		// The land come back: its colour full again, and its air with it.
		const Palette::Color& fog = (Regions::Get(m_Region).style == Regions::Style::Light) ? Palette::kAirLight
			: ((Regions::Get(m_Region).style == Regions::Style::Dark) ? Palette::kAirDark : Palette::kAirBetween);
		air.fog.r += (fog.r - air.fog.r) * restored;
		air.fog.g += (fog.g - air.fog.g) * restored;
		air.fog.b += (fog.b - air.fog.b) * restored;
		air.saturation += (1.15f - air.saturation) * restored;
		air.tint.r += (1.f - air.tint.r) * restored;
		air.tint.g += (1.f - air.tint.g) * restored;
		air.tint.b += (1.f - air.tint.b) * restored;
		air.lightRadius *= 1.f + 0.5f * restored;
		air.fogStart *= 1.f + 0.4f * restored;
		air.fogEnd *= 1.f + 0.4f * restored;
	}
	if (m_Cutscene.IsDawn())
	{
		// Daybreak: farther light, thinner and warmer fog.
		const Palette::Color& dawn = Palette::kEndingTrueDawn;
		air.fog.r += (dawn.r - air.fog.r) * Tuning::Cutscene::kDawnTint;
		air.fog.g += (dawn.g - air.fog.g) * Tuning::Cutscene::kDawnTint;
		air.fog.b += (dawn.b - air.fog.b) * Tuning::Cutscene::kDawnTint;
		air.lightRadius *= Tuning::Cutscene::kDawnReach;
		air.fogStart *= Tuning::Cutscene::kDawnReach;
		air.fogEnd *= Tuning::Cutscene::kDawnReach;
		return air;
	}
	if (restored > 0.f)
	{
		return air;
	}
	if (!m_InWorld || m_Player == nullptr)
	{
		return air;
	}

	// The nearest other place within reach, looked for outward in rings: as
	// he nears it, its air mixes in - half and half right at the border.
	float playerCol, playerRow;
	WorldGrid::InverseIso(m_Player->WorldX(), m_Player->WorldY(), playerCol, playerRow);
	const int kRings = 4;
	const int kSpokes = 8;
	for (int ring = 1; ring <= kRings; ring++)
	{
		float reach = Tuning::Travel::kBlendReach * ring / kRings;
		for (int spoke = 0; spoke < kSpokes; spoke++)
		{
			float angle = spoke * 6.2831853f / kSpokes;
			int col = (int)floorf(playerCol + cosf(angle) * reach + 0.5f);
			int row = (int)floorf(playerRow + sinf(angle) * reach + 0.5f);
			int other = Regions::RegionAt(col, row);
			if (other < 0 || other == m_Region)
			{
				continue;
			}
			const Regions::Atmosphere& next = Regions::AtmosphereOf(other);
			float t = 0.5f * (1.f - reach / (Tuning::Travel::kBlendReach + 1.f));
			air.fog.r += (next.fog.r - air.fog.r) * t;
			air.fog.g += (next.fog.g - air.fog.g) * t;
			air.fog.b += (next.fog.b - air.fog.b) * t;
			air.lightRadius += (next.lightRadius - air.lightRadius) * t;
			air.fogStart += (next.fogStart - air.fogStart) * t;
			air.fogEnd += (next.fogEnd - air.fogEnd) * t;
			air.saturation += (next.saturation - air.saturation) * t;
			air.contrast += (next.contrast - air.contrast) * t;
			air.tint.r += (next.tint.r - air.tint.r) * t;
			air.tint.g += (next.tint.g - air.tint.g) * t;
			air.tint.b += (next.tint.b - air.tint.b) * t;
			return air;
		}
	}
	return air;
}

const bool* Scene::VisitedRegions() const
{
	return m_Progress.visited;
}

void Scene::PlayerTile(float& col, float& row) const
{
	WorldGrid::InverseIso(m_Player->WorldX(), m_Player->WorldY(), col, row);
}

void Scene::MapLocation(int& region, float& col, float& row) const
{
	region = Regions::MapRegion(m_Region);
	if (region == m_Region)
	{
		PlayerTile(col, row);
		return;
	}
	// Inside a castle: at its door, in its capital.
	Settlement::Layout capital = Settlement::Generate(region, 0.f, 0.f);
	float centerCol, centerRow;
	Regions::Center(region, centerCol, centerRow);
	col = centerCol + capital.doorCol;
	row = centerRow + capital.doorRow;
}

int Scene::TakeConversation()
{
	int conversation = m_Conversation;
	m_Conversation = -1;
	return conversation;
}

int Scene::TakeEnding()
{
	return m_Events.TakeEnding();
}

bool Scene::HoldsSave() const
{
	return m_Events.HoldsSave() || m_Cutscene.IsPlaying() || m_Ended;
}

ActorContext Scene::MakeContext(float deltaTime, PlayerStatus& status)
{
	ActorContext ctx;
	ctx.deltaTime = deltaTime;

	// The camera sits exactly on the player, so he is always at the screen
	// origin and a screen offset is already a world offset.
	ctx.playerX = m_Player->WorldX();
	ctx.playerY = m_Player->WorldY();
	ctx.camX = m_CamX + m_Impact.OffsetX();
	ctx.camY = m_CamY + m_Impact.OffsetY();

	// Closed in, the window shows less of the world; drawn back, more - so
	// what is culled and how far the ground is walked follow the zoom.
	ctx.windowSizeX = (int)(m_WindowSizeX / m_Zoom);
	ctx.windowSizeY = (int)(m_WindowSizeY / m_Zoom);
	ctx.status = &status;
	ctx.graph = &m_Graph;
	ctx.impact = &m_Impact;
	ctx.progress = &m_Progress;

	return ctx;
}

void Scene::Update(const InputState& input, float deltaTime, PlayerStatus& status)
{
	UpdateFade(deltaTime, status);

	// A cutscene runs on real time and takes the camera; the cues and the
	// conversation its shots begin are acted on at once.
	m_Cutscene.Update(deltaTime, m_Player->LocalX(), m_Player->LocalY(), input.skip);
	for (int cue = m_Cutscene.TakeCue(); cue != Cutscenes::NoCue; cue = m_Cutscene.TakeCue())
	{
		PlayCue(cue, status);
	}
	// An ending being told: only its camera and its people move.
	if (m_Staging)
	{
		status.GrantInvuln(Tuning::Cutscene::kShield);
		UpdateReel();
		SettleCamera();
		ActorContext staged = MakeContext(deltaTime * m_Cutscene.TimeScale(), status);
		m_Graph.Update(staged);
		SettleCamera();
		return;
	}
	// Under the white, the old battlefield is built and he comes to there.
	if (m_Intervening)
	{
		m_Intervening = false;
		EnterRegion(Regions::Bellum);
		float col, row, x, y;
		WaystoneTile(col, row);
		WorldGrid::IsoPosition(col, row, x, y);
		m_Cutscene.Play(Cutscenes::Intervened, x, y, m_Player->LocalX(), m_Player->LocalY());
	}
	int scripted = m_Cutscene.TakeConversation();
	if (scripted >= 0)
	{
		m_Conversation = scripted;
	}
	if (m_Cutscene.IsPlaying())
	{
		status.GrantInvuln(Tuning::Cutscene::kShield);
	}
	SettleCamera();

	// A hit stop holds the world still while real time - the fades, the
	// shake dying away - carries on. A cutscene may slow or stop it too.
	float worldTime = m_Impact.Advance(deltaTime) * m_Cutscene.TimeScale();
	ActorContext ctx = MakeContext(worldTime, status);

	// Under a fade or a cutscene he gets no say; the rest of the world
	// carries on around him.
	if (m_Fade == Fade::None && !m_Cutscene.IsPlaying())
	{
		ctx.input = input;
		// The mouse is read against the window; the world may be zoomed.
		ctx.input.aimX /= m_Zoom;
		ctx.input.aimY /= m_Zoom;
	}

	{
		ProfileScope scope("update");
		m_Graph.Update(ctx);
	}
	// What he landed this frame fills the special's gauge.
	status.ChargeLimit(Combat::TakeLanded() * Tuning::Limit::kPerDealt);
	// Again now that he has moved, so the frame is drawn with him at its
	// centre rather than where he stood a moment ago.
	SettleCamera();

	float waystoneCol, waystoneRow;
	WaystoneTile(waystoneCol, waystoneRow);
	m_AtWaystone = !Regions::IsOffMap(m_Region) && IsNear(waystoneCol, waystoneRow, Tuning::Travel::kWaystoneReach);
	// In the world: which place he has walked into, and the places near
	// enough to be set out or far enough to be cleared away.
	if (m_InWorld && m_Fade == Fade::None)
	{
		float playerCol, playerRow;
		WorldGrid::InverseIso(m_Player->WorldX(), m_Player->WorldY(), playerCol, playerRow);
		int here = Regions::RegionAt((int)floorf(playerCol + 0.5f), (int)floorf(playerRow + 0.5f));
		if (here >= 0)
		{
			SetCurrent(here);
		}
		UpdatePlaces();
	}
	UpdateSeals();

	const Settlement::Layout& settlement = m_Settlements[m_Region];
	m_AtAltar = settlement.hasTemple
		&& IsNear(settlement.altarCol, settlement.altarRow, Tuning::Travel::kWaystoneReach);

	// A castle's door: in from its capital, or back out.
	m_DoorTarget = -1;
	if (Regions::IsCastle(m_Region))
	{
		float doorCol, doorRow;
		ThroneRoomActor::ExitDoor(doorCol, doorRow);
		if (IsNear(doorCol, doorRow, Tuning::Travel::kWaystoneReach))
		{
			m_DoorTarget = Regions::MapRegion(m_Region);
		}
	}
	else if (settlement.hasCastle && IsNear(settlement.doorCol, settlement.doorRow, Tuning::Travel::kWaystoneReach))
	{
		m_DoorTarget = (m_Region == Regions::Lumen) ? Regions::LumenCastle : Regions::TenebraeCastle;
	}

	// A notice board, where one has requests on it.
	m_AtBoard = false;
	if (Quests::HasBoard(m_Region))
	{
		for (size_t i = 0; i < settlement.buildings.size(); i++)
		{
			const Settlement::Building& building = settlement.buildings[i];
			if (building.type == Settlement::BuildingType::NoticeBoard
				&& IsNear(building.col, building.row, Tuning::Quest::kBoardReach))
			{
				m_AtBoard = true;
			}
		}
	}

	m_AtKing = false;
	if (m_King != nullptr && m_King->CanChallenge())
	{
		float kingCol, kingRow;
		WorldGrid::InverseIso(m_King->WorldX(), m_King->WorldY(), kingCol, kingRow);
		m_AtKing = IsNear(kingCol, kingRow, Tuning::Duel::kReach);
	}
	m_AtKingToTalk = false;
	if (m_King != nullptr && m_King->CanTalk())
	{
		float kingCol, kingRow;
		WorldGrid::InverseIso(m_King->WorldX(), m_King->WorldY(), kingCol, kingRow);
		m_AtKingToTalk = IsNear(kingCol, kingRow, Tuning::Duel::kReach);
	}

	if (m_Prologue.IsActive() && m_Fade == Fade::None)
	{
		int conversation = m_Prologue.Update(ctx.deltaTime, m_Graph, m_Progress, m_Impact, waystoneCol, waystoneRow);
		if (conversation >= 0)
		{
			m_Conversation = conversation;
		}
	}
	if (m_Fade == Fade::None && m_Conversation < 0)
	{
		m_Conversation = m_Events.Update(m_Graph, m_Progress, status, m_Player->WorldX(), m_Player->WorldY());
		int cutscene = m_Events.TakeCutscene();
		if (cutscene >= 0)
		{
			PlayCutscene(cutscene, m_Player->WorldX(), m_Player->WorldY());
		}
	}

	// Having taken up the gray, he holds it - and nothing else.
	if (m_Progress.Has(Story::AcceptAsh))
	{
		status.ashUnlocked = true;
	}
	if (status.ashUnlocked)
	{
		status.form = Form::Ash;
	}
	// Off the board, or with light and dark given up, the balance no longer
	// binds him.
	status.balanceUnbound = Titles::IsUnbound(m_Progress) || status.ashUnlocked;

	// The story moving him on by itself - into the god's place.
	int destination = m_Events.TakeTravel();
	if (destination >= 0)
	{
		BeginTravel(destination);
	}

	// The nearest person within reach, if any - the prologue may just have
	// taken them.
	m_Listener = nullptr;
	float playerCol, playerRow;
	WorldGrid::InverseIso(m_Player->WorldX(), m_Player->WorldY(), playerCol, playerRow);
	float nearest = Tuning::Dialogue::kTalkReach * Tuning::Dialogue::kTalkReach;
	m_Graph.ForEach<NpcActor>([&](NpcActor& npc)
	{
		float col, row;
		WorldGrid::InverseIso(npc.WorldX(), npc.WorldY(), col, row);
		float distance = (col - playerCol) * (col - playerCol) + (row - playerRow) * (row - playerRow);
		if (!npc.IsDestroyed() && npc.Conversation() >= 0 && distance <= nearest)
		{
			nearest = distance;
			m_Listener = &npc;
		}
	});

	// The collusion put to a king - the conversation just over - and before
	// it can answer, the god does: its mark over the king, and the world
	// washing white.
	bool asked = AskedKing();
	if (asked && !m_AskedKing && m_King != nullptr)
	{
		PlayCutscene(Cutscenes::Intervention, m_King->WorldX(), m_King->WorldY());
	}
	m_AskedKing = asked;

	// Back before a king, free of the god - its words just broken off - and
	// the god takes king and queen back as its pieces. Later, the king of
	// the board falls: checkmate. Each waits, if a cut-in is still playing,
	// until it can begin.
	if (PairRisen() && !m_PairRisen && m_King != nullptr)
	{
		PlayCutscene(Cutscenes::Transform, m_King->WorldX(), m_King->WorldY());
		m_PairRisen = m_Cutscene.IsPlaying();
	}
	if (PairBroken() && !m_PairBroken)
	{
		float x = m_Player->WorldX();
		float y = m_Player->WorldY();
		m_Graph.ForEach<KingPieceActor>([&](KingPieceActor& king)
		{
			x = king.WorldX();
			y = king.WorldY();
		});
		PlayCutscene(Cutscenes::Checkmate, x, y);
		m_PairBroken = m_Cutscene.IsPlaying();
	}

	RecordPopulation();
}

void Scene::SetEffectsEnabled(bool enabled)
{
	m_Impact.SetEnabled(enabled);
	SparkActor::SetEnabled(enabled);
}

bool Scene::AreEffectsEnabled() const
{
	return m_Impact.IsEnabled();
}

void Scene::RecordPopulation()
{
	int monsters = 0;
	int projectiles = 0;
	int particles = 0;

	m_Graph.ForEach<MonsterActor>([&](MonsterActor&)
	{
		monsters++;
	});
	m_Graph.ForEach<ProjectileActor>([&](ProjectileActor&)
	{
		projectiles++;
	});
	m_Graph.ForEach<ParticleActor>([&](ParticleActor&)
	{
		particles++;
	});

	Profiler::Get().SetGauge("monsters", monsters);
	Profiler::Get().SetGauge("projectiles", projectiles);
	Profiler::Get().SetGauge("particles", particles);
}

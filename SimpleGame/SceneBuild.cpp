

#include "stdafx.h"
#include "SceneInternal.h"
#include "Restoration.h"

// Building the places he walks in: the one world and the places off it, where he arrives and rests, and starting or continuing a journey.

namespace
{
	// Nothing grows this close to the waystone.
	const float kWaystoneClearing = 4.f;
	// Open ground round where a boss waits, so it has room to fight in.
	const float kArenaClearing = 7.f;
	// The squares laid out along the way into a walled board, past its walls.
	const int kApproachLength = 9;
	// Open ground round what stands in a square with no name.
	const float kLandmarkClearing = 9.f;
	// He arrives this far from the waystone along both axes, and rises this far
	// in front of an altar.
	const float kArrivalOffset = 1.5f;
	const float kAltarOffset = 0.9f;
	// The region's name, shown as he arrives and fading over its last part.
	const float kBannerTime = 2.6f;
}

void Scene::NewGame()
{
	m_Fade = Fade::None;
	m_FadeElapsed = 0.f;
	m_Conversation = -1;
	// A new journey: the world built afresh round the hidden village.
	m_InWorld = false;
	EnterRegion(Regions::Limina);
}

void Scene::Continue(int region)
{
	m_Fade = Fade::None;
	m_FadeElapsed = 0.f;
	m_Conversation = -1;
	m_InWorld = false;
	EnterRegion(region);

	float x, y;
	RestPoint(region, x, y);
	m_Player->Respawn(x, y);
	m_CamX = x;
	m_CamY = y;
	UpdatePlaces();
}

void Scene::WaystoneTile(float& col, float& row) const
{
	Regions::Center(m_Region, col, row);
}

void Scene::ArrivalPoint(int region, float& x, float& y) const
{
	float col, row;
	// Into a castle: just inside its door.
	if (Regions::IsCastle(region))
	{
		ThroneRoomActor::Arrival(col, row);
		WorldGrid::IsoPosition(col, row, x, y);
		return;
	}
	Regions::Center(region, col, row);
	WorldGrid::IsoPosition(col + kArrivalOffset, row + kArrivalOffset, x, y);
}

void Scene::RestPoint(int region, float& x, float& y) const
{
	const Settlement::Layout& settlement = m_Settlements[region];
	if (m_Progress.respawnAtAltar && m_Progress.respawnRegion == region && settlement.hasTemple)
	{
		WorldGrid::IsoPosition(settlement.altarCol + kAltarOffset, settlement.altarRow + kAltarOffset, x, y);
		return;
	}
	ArrivalPoint(region, x, y);
}

void Scene::BuildSettlement(int region, Actor* environment)
{
	m_Settlements[region] = Settlement::Layout();
	const Regions::Info& info = Regions::Get(region);
	if (info.kind != Regions::Kind::Village && info.kind != Regions::Kind::Capital)
	{
		return;
	}

	float centerCol, centerRow;
	Regions::Center(region, centerCol, centerRow);
	Settlement::Layout& settlement = m_Settlements[region];
	settlement = Settlement::Generate(region, centerCol, centerRow);

	for (size_t i = 0; i < settlement.buildings.size(); i++)
	{
		const Settlement::Building& building = settlement.buildings[i];
		if (Settlement::IsSolid(building))
		{
			float half = building.footprint * 0.5f;
			WorldGrid::AddBlocker(building.col - half, building.row - half, building.col + half, building.row + half);
		}
	}

	environment->AddChild(std::unique_ptr<Actor>(
		new SettlementActor(settlement, info.style, info.kind == Regions::Kind::Capital)));
}

void Scene::AddPlayer(float x, float y)
{
	Actor* entities = m_Graph.Root().AddChild(std::unique_ptr<Actor>(new Actor()));
	m_Graph.SetSpawnParent(entities);

	std::unique_ptr<PlayerActor> player(new PlayerActor());
	player->SetLocalPosition(x, y);
	m_Player = player.get();
	entities->AddChild(std::move(player));
}

void Scene::BuildWorld()
{
	WorldGrid::SetMap(Regions::WorldSize(), Regions::WorldSize(), Regions::WorldSeed(), 1);
	int side, cell;
	const std::vector<int>& cells = Regions::RegionCells(side, cell);
	std::vector<int> levels(Regions::Count, 1);
	for (int region = 0; region < Regions::Count; region++)
	{
		levels[region] = Regions::Get(region).terraceLevels;
	}
	WorldGrid::SetZones(cells, side, cell, levels);

	WorldGrid::ClearBlockers();
	m_Graph.Clear();
	m_Events.Leave(m_Graph);
	m_Prologue.Stop();
	m_King = nullptr;
	m_Listener = nullptr;
	m_LiminaSealed = false;
	for (int region = 0; region < Regions::Count; region++)
	{
		m_Active[region] = false;
		m_Arenas[region] = nullptr;
		m_Settlements[region] = Settlement::Layout();
	}

	// Two groups under the root: the ground the world is made of, and the
	// things living on it. Everything spawned later joins the second one.
	// The ground goes in first, so everything laid flat on it - paving, a
	// carpet, the rift's pools - is drawn over it.
	Actor* environment = m_Graph.Root().AddChild(std::unique_ptr<Actor>(new Actor()));
	TerrainActor* terrain = static_cast<TerrainActor*>(environment->AddChild(std::unique_ptr<Actor>(new TerrainActor())));
	Props::Clear();
	Traces::Clear();
	std::vector<std::unique_ptr<ArenaActor>> arenas;

	for (int region = 0; region < Regions::Count; region++)
	{
		if (Regions::IsOffMap(region))
		{
			continue;
		}
		const Regions::Info& info = Regions::Get(region);
		BuildSettlement(region, environment);

		// Nothing wild grows inside a settlement, only round its edges, nor
		// round a waystone or where a boss waits.
		float centerCol, centerRow;
		Regions::Center(region, centerCol, centerRow);
		Props::SetDensity(region, info.propDensity);
		// What is left of light and dark on its ground, leaning as its
		// monsters do; on the battlefields, some of both at once.
		bool battlefield = (info.style == Regions::Style::Mixed || region == Regions::Divisio);
		Traces::SetPlace(region, info.traceDensity, info.lightShare, battlefield ? Tuning::Trace::kMixedShare : 0.f);
		float clearing = (m_Settlements[region].radius > kWaystoneClearing) ? m_Settlements[region].radius : kWaystoneClearing;
		Props::AddClearing(centerCol, centerRow, clearing);
		if (Bosses::HasBoard(region) || region == Regions::Kinera)
		{
			float arenaCol, arenaRow;
			Bosses::Arena(region, arenaCol, arenaRow);
			Props::AddClearing(arenaCol, arenaRow, kArenaClearing);
		}

		// Where one of the god's pieces waits: its board worked into the
		// ground and walled round, and a way in laid in squares too.
		if (Bosses::HasBoard(region))
		{
			int boardCol, boardRow, dirCol, dirRow;
			Bosses::BoardCenter(region, boardCol, boardRow);
			Bosses::Opening(region, dirCol, dirRow);
			int half = Tuning::TaintedPiece::kBoardHalf;
			terrain->AddBoard(boardCol, boardRow, -half, half, -half, half, false);
			int from = Bosses::WallReach();
			int to = from + kApproachLength;
			int fromCol = (dirCol != 0) ? ((dirCol > 0) ? from : -to) : -1;
			int toCol = (dirCol != 0) ? ((dirCol > 0) ? to : -from) : 1;
			int fromRow = (dirRow != 0) ? ((dirRow > 0) ? from : -to) : -1;
			int toRow = (dirRow != 0) ? ((dirRow > 0) ? to : -from) : 1;
			terrain->AddBoard(boardCol, boardRow, fromCol, toCol, fromRow, toRow, false);
			Props::AddClearing(boardCol + dirCol * (from + to) * 0.5f, boardRow + dirRow * (from + to) * 0.5f,
				(float)(to - from) * 0.5f + 2.f);

			std::unique_ptr<ArenaActor> arena(new ArenaActor(region));
			m_Arenas[region] = arena.get();
			arenas.push_back(std::move(arena));
		}

		// What stands in a square with no name of its own.
		if (info.feature != Regions::Feature::None && info.feature != Regions::Feature::Hamlet)
		{
			float spotCol, spotRow;
			LandmarkActor::Spot(region, spotCol, spotRow);
			Props::AddClearing(spotCol, spotRow, kLandmarkClearing);
			environment->AddChild(std::unique_ptr<Actor>(new LandmarkActor(region, info.feature)));
		}
	}
	environment->AddChild(std::unique_ptr<Actor>(new PropsActor()));
	environment->AddChild(std::unique_ptr<Actor>(new TracesActor()));
	for (size_t i = 0; i < arenas.size(); i++)
	{
		environment->AddChild(std::move(arenas[i]));
	}

	float x, y;
	AddPlayer(0.f, 0.f);
	for (int region = 0; region < Regions::Count; region++)
	{
		if (Regions::IsOffMap(region))
		{
			continue;
		}
		float col, row;
		Regions::Center(region, col, row);
		WorldGrid::IsoPosition(col, row, x, y);
		std::unique_ptr<WaystoneActor> waystone(new WaystoneActor());
		waystone->SetLocalPosition(x, y);
		m_Graph.Spawn(std::move(waystone));
		// Not in an ending's scene: it sets its own people.
		if (!m_Staging)
		{
			Npcs::Spawn(region, m_Progress, m_Settlements[region], m_Graph);
		}
	}

	m_InWorld = true;
	m_Region = -1;
}

void Scene::BuildIsolated(int region)
{
	const Regions::Info& info = Regions::Get(region);
	WorldGrid::SetMap(info.size, info.size, Regions::Seed(region), info.terraceLevels);
	WorldGrid::ClearBlockers();
	m_Graph.Clear();
	m_Events.Leave(m_Graph);
	m_Prologue.Stop();
	m_King = nullptr;
	m_Listener = nullptr;
	m_LiminaSealed = false;
	for (int i = 0; i < Regions::Count; i++)
	{
		m_Active[i] = false;
		m_Arenas[i] = nullptr;
		m_Settlements[i] = Settlement::Layout();
	}

	float waystoneCol, waystoneRow;
	Regions::Center(region, waystoneCol, waystoneRow);

	Actor* environment = m_Graph.Root().AddChild(std::unique_ptr<Actor>(new Actor()));
	std::unique_ptr<TerrainActor> terrain(new TerrainActor());
	// The god's place is its board, walled round: nothing past the squares.
	if (region == Regions::Realm)
	{
		int boardCol = (int)waystoneCol;
		int boardRow = (int)waystoneRow;
		terrain->AddBoard(boardCol, boardRow, Tuning::God::kBoardFrom, Tuning::God::kBoardTo,
			Tuning::God::kBoardFrom, Tuning::God::kBoardTo, true);
		float from = Tuning::God::kBoardFrom - 0.5f;
		float to = Tuning::God::kBoardTo + 0.5f;
		float edge = (float)info.size;
		WorldGrid::AddBlocker(-1.f, -1.f, boardCol + from, edge);
		WorldGrid::AddBlocker(boardCol + to, -1.f, edge, edge);
		WorldGrid::AddBlocker(-1.f, -1.f, edge, boardRow + from);
		WorldGrid::AddBlocker(-1.f, boardRow + to, edge, edge);
	}
	// A throne room: its floor a board too, walled round, the throne at its
	// far end.
	if (Regions::IsCastle(region))
	{
		int reach = ThroneRoomActor::FloorReach();
		terrain->AddBoard((int)waystoneCol, (int)waystoneRow, -reach, reach, -reach, reach, true);
	}
	environment->AddChild(std::move(terrain));
	BuildSettlement(region, environment);
	if (Regions::IsCastle(region))
	{
		m_Settlements[region] = ThroneRoomActor::Layout();
		environment->AddChild(std::unique_ptr<Actor>(new ThroneRoomActor(info.style)));
	}
	Props::Clear();
	Props::SetDensity(0, info.propDensity);
	// Off the map there is nothing left lying of either.
	Traces::Clear();
	Props::AddClearing(waystoneCol, waystoneRow, kWaystoneClearing);
	environment->AddChild(std::unique_ptr<Actor>(new PropsActor()));

	float x, y;
	ArrivalPoint(region, x, y);
	AddPlayer(x, y);
	// An ending's scene is set with its own people; nothing else is set out.
	if (!m_Staging)
	{
		SpawnMonsters(region);
	}

	// The king at the carpet's end, and the queen by the throne.
	if (Regions::IsCastle(region) && !m_Staging)
	{
		m_King = dynamic_cast<KingActor*>(Bosses::Spawn(region, m_Progress, m_Settlements[region], m_Graph));
		m_AskedKing = AskedKing();
		Npcs::Spawn(region, m_Progress, m_Settlements[region], m_Graph);
	}

	m_InWorld = false;
	m_Region = region;
	m_Progress.visited[region] = true;
	if (!m_Staging)
	{
		m_Events.Enter(region, m_Progress, m_Settlements[region], m_Graph, waystoneCol, waystoneRow);
	}
	m_BannerTimer = kBannerTime;
	m_PairRisen = PairRisen();
	m_PairBroken = PairBroken();
}

void Scene::EnterRegion(int region)
{
	m_Ended = false;
	m_Staging = false;
	m_ReelDone = -1;
	Restoration::Off();
	m_Cutscene = Cutscene();
	m_Intervening = false;
	m_AtWaystone = false;
	m_AtAltar = false;
	m_AtKing = false;
	m_AtKingToTalk = false;

	float x, y;
	if (Regions::IsOffMap(region))
	{
		BuildIsolated(region);
		ArrivalPoint(region, x, y);
	}
	else
	{
		if (!m_InWorld)
		{
			BuildWorld();
		}
		ArrivalPoint(region, x, y);
		m_Player->Respawn(x, y);
		SetCurrent(region);
		UpdatePlaces();
	}

	// The camera starts on him, even before the first update - the title
	// shows this place behind it without ever running it.
	m_CamX = x;
	m_CamY = y;
	m_Zoom = (region == Regions::Realm) ? Tuning::God::kRealmZoom : 1.f;
}

void Scene::SetCurrent(int region)
{
	if (region == m_Region)
	{
		return;
	}
	m_Events.Leave(m_Graph);
	m_Region = region;
	m_Progress.visited[region] = true;
	m_BannerTimer = kBannerTime;

	float centerCol, centerRow;
	Regions::Center(region, centerCol, centerRow);
	m_Events.Enter(region, m_Progress, m_Settlements[region], m_Graph, centerCol, centerRow);

	// The hidden village's last day, the first time he is there.
	if (region == Regions::Limina && !m_Progress.Has(Story::VillageRaided))
	{
		if (!m_Prologue.IsActive())
		{
			m_Prologue.Begin();
		}
	}
	else
	{
		m_Prologue.Stop();
	}
}

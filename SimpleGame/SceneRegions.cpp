

#include "stdafx.h"
#include "SceneInternal.h"

// Setting out and clearing away each place's monsters and bosses as he comes and goes, and the seals that shut a place in.

namespace
{
	const int kSpawnMargin = 15;
	const int kSpawnTries = 20;
}

void Scene::UpdatePlaces()
{
	if (!m_InWorld)
	{
		return;
	}
	float playerCol, playerRow;
	WorldGrid::InverseIso(m_Player->WorldX(), m_Player->WorldY(), playerCol, playerRow);
	for (int region = 0; region < Regions::Count; region++)
	{
		if (Regions::IsOffMap(region))
		{
			continue;
		}
		float distance = Regions::DistanceOutside(region, playerCol, playerRow);
		if (!m_Active[region] && distance <= Tuning::Travel::kWakeReach)
		{
			Activate(region);
		}
		else if (m_Active[region] && distance > Tuning::Travel::kForgetReach)
		{
			Deactivate(region);
		}
	}
}

void Scene::Activate(int region)
{
	m_Active[region] = true;
	SpawnMonsters(region);
	Npcs::SpawnErrands(region, m_Progress, m_Settlements[region], m_Graph);

	BossActor* boss = Bosses::Spawn(region, m_Progress, m_Settlements[region], m_Graph);
	if (boss != nullptr)
	{
		boss->SetZone(region);
		KingActor* king = dynamic_cast<KingActor*>(boss);
		if (king != nullptr)
		{
			m_King = king;
			m_AskedKing = AskedKing();
		}
	}
}

void Scene::Deactivate(int region)
{
	m_Active[region] = false;
	m_Graph.ForEach<Actor>([&](Actor& actor)
	{
		if (actor.Zone() == region)
		{
			actor.Destroy();
		}
	});
	if (m_King != nullptr && m_King->Zone() == region)
	{
		m_King = nullptr;
		m_AtKing = false;
		m_AtKingToTalk = false;
	}
}

void Scene::RefreshRegion(int region)
{
	// Cleared now, and set out again as soon as he is near enough.
	if (m_InWorld && region >= 0 && m_Active[region])
	{
		Deactivate(region);
	}
}

void Scene::RefillAll()
{
	for (int region = 0; region < Regions::Count; region++)
	{
		if (m_Active[region])
		{
			Deactivate(region);
		}
	}
}

int Scene::AwakeBossRegion()
{
	int found = -1;
	m_Graph.ForEach<BossActor>([&](BossActor& boss)
	{
		if (!boss.IsDestroyed() && boss.IsAwake() && boss.HealthFraction() > 0.f && boss.Zone() >= 0
			&& Bosses::HasBoard(boss.Zone()))
		{
			found = boss.Zone();
		}
	});
	return found;
}

void Scene::UpdateSeals()
{
	if (!m_InWorld)
	{
		return;
	}

	// The hidden village, shut in on every side until the gray is gone.
	bool seal = !m_Progress.Has(Story::VillageRaided);
	if (seal != m_LiminaSealed)
	{
		if (seal)
		{
			float minCol, minRow, maxCol, maxRow;
			Regions::Bounds(Regions::Limina, minCol, minRow, maxCol, maxRow);
			float boxes[4][4] =
			{
				{ minCol - 1.f, minRow - 1.f, maxCol + 1.f, minRow },
				{ minCol - 1.f, maxRow, maxCol + 1.f, maxRow + 1.f },
				{ minCol - 1.f, minRow, minCol, maxRow },
				{ maxCol, minRow, maxCol + 1.f, maxRow },
			};
			for (int i = 0; i < 4; i++)
			{
				for (int j = 0; j < 4; j++)
				{
					m_LiminaSeal[i][j] = boxes[i][j];
				}
				WorldGrid::AddBlocker(boxes[i][0], boxes[i][1], boxes[i][2], boxes[i][3]);
			}
		}
		else
		{
			for (int i = 0; i < 4; i++)
			{
				WorldGrid::RemoveBlocker(m_LiminaSeal[i][0], m_LiminaSeal[i][1], m_LiminaSeal[i][2], m_LiminaSeal[i][3]);
			}
		}
		m_LiminaSealed = seal;
	}

	// A board, shut while its boss is awake and he is on it.
	int awake = AwakeBossRegion();
	float playerCol, playerRow;
	WorldGrid::InverseIso(m_Player->WorldX(), m_Player->WorldY(), playerCol, playerRow);
	for (int region = 0; region < Regions::Count; region++)
	{
		ArenaActor* arena = m_Arenas[region];
		if (arena == nullptr)
		{
			continue;
		}
		bool shut = (awake == region) && arena->IsInside(playerCol, playerRow);
		// Once shut, it stays so while the fight goes on.
		if (!shut && awake == region)
		{
			continue;
		}
		arena->SetSealed(shut);
	}
}

void Scene::SpawnMonsters(int region)
{
	const Regions::Info& info = Regions::Get(region);
	float minCol, minRow, maxCol, maxRow;
	Regions::Bounds(region, minCol, minRow, maxCol, maxRow);
	float margin = (float)kSpawnMargin;
	if (margin > info.size / 6.f)
	{
		margin = info.size / 6.f;
	}

	float waystoneCol, waystoneRow;
	Regions::Center(region, waystoneCol, waystoneRow);
	const Settlement::Layout& settlement = m_Settlements[region];
	bool board = Bosses::HasBoard(region);
	int boardCol = 0;
	int boardRow = 0;
	if (board)
	{
		Bosses::BoardCenter(region, boardCol, boardRow);
	}

	// The side split is exact, so a region's leaning is what the player
	// meets; which of them are mages is left to chance.
	int lightCount = (int)(info.monsterCount * info.lightShare + 0.5f);

	for (int i = 0; i < info.monsterCount; i++)
	{
		// Each side keeps to its own patches of the ground, as long as there
		// are any to be found.
		Alignment alignment = (i < lightCount) ? Alignment::Light : Alignment::Dark;
		int col = 0;
		int row = 0;
		for (int attempt = 0; attempt < kSpawnTries; attempt++)
		{
			col = Random::Range((int)(minCol + margin), (int)(maxCol - margin));
			row = Random::Range((int)(minRow + margin), (int)(maxRow - margin));

			// Not at the waystone, not in a settlement, not in the quiet
			// before a board.
			float dc = col - waystoneCol;
			float dr = row - waystoneRow;
			bool clear = dc * dc + dr * dr >= Tuning::Travel::kSpawnClearance * Tuning::Travel::kSpawnClearance
				&& !WorldGrid::IsBlocked((float)col, (float)row);
			if (clear && settlement.radius > 0.f)
			{
				float sc = col - settlement.squareCol;
				float sr = row - settlement.squareRow;
				clear = sc * sc + sr * sr >= (settlement.radius + 2.f) * (settlement.radius + 2.f);
			}
			if (clear && board)
			{
				float bc = (float)(col - boardCol);
				float br = (float)(row - boardRow);
				clear = bc * bc + br * br >= Tuning::Travel::kArenaQuiet * Tuning::Travel::kArenaQuiet;
			}
			if (clear && attempt < kSpawnTries / 2)
			{
				float lean = Traces::LightLean(col, row);
				clear = (alignment == Alignment::Light) ? lean >= 0.5f : lean <= 0.5f;
			}
			if (clear)
			{
				break;
			}
		}

		MonsterActor::Kind kind = (Random::Unit() < info.mageShare) ? MonsterActor::Kind::Mage : MonsterActor::Kind::Knight;

		std::unique_ptr<MonsterActor> monster(new MonsterActor(kind, alignment));
		float x, y;
		WorldGrid::IsoPosition((float)col, (float)row, x, y);
		monster->SetLocalPosition(x, y);
		monster->SetZone(region);
		m_Graph.Spawn(std::move(monster));
	}
}

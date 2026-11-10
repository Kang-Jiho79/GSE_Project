

#include "stdafx.h"
#include "SceneInternal.h"

// The minimap and the boss bar.

namespace
{
	// The boss bar, low in the middle above the controls line.
	const float kBossBarWidth = 420.f;
	const float kBossBarHeight = 10.f;
	const float kBossBarRise = 80.f; // above the bottom of the window
	const float kMinimapRange = 30.f;   // tiles out from him it shows
	const float kMinimapScale = 4.f;    // pixels across a tile's diamond
	// The main road's next step: its marker on the minimap (kept this far
	// inside its edge when the place is out of reach), and its line under it.
	const float kGoalMarker = 10.f;
	const float kGoalInset = 8.f;
	const int kMinimapCell = 2;         // tiles to one diamond of ground
	const float kMinimapHeightShade = 0.012f; // lighter per pixel of rise
}

void Scene::RenderMinimap(Renderer* renderer)
{
	float right = m_WindowSizeX / 2.f;
	float top = m_WindowSizeY / 2.f;

	// In the top right corner, out of the way of everything else.
	float centerX = right - kMinimapSize / 2.f - kMinimapMargin;
	float centerY = top - kMinimapSize / 2.f - kMinimapMargin;

	renderer->DrawSolidRect(centerX, centerY,
		kMinimapSize + kMinimapBorder * 2.f, kMinimapSize + kMinimapBorder * 2.f,
		Palette::kUiFrame.r, Palette::kUiFrame.g, Palette::kUiFrame.b, 1.f);
	renderer->DrawSolidRect(centerX, centerY, kMinimapSize, kMinimapSize, Palette::kMapWell.r, Palette::kMapWell.g, Palette::kMapWell.b, 1.f);

	renderer->SetClip(centerX - kMinimapSize / 2.f, centerY - kMinimapSize / 2.f, kMinimapSize, kMinimapSize);

	// Turned the way the world is seen on screen, so up on the map is up on
	// the screen: a tile is a little diamond, kMinimapScale across.
	float playerCol, playerRow;
	WorldGrid::InverseIso(m_Player->WorldX(), m_Player->WorldY(), playerCol, playerRow);
	auto toMap = [&](float col, float row, float& x, float& y)
	{
		float dc = col - playerCol;
		float dr = row - playerRow;
		x = centerX + (dc - dr) * kMinimapScale * 0.5f;
		y = centerY - (dc + dr) * kMinimapScale * 0.25f;
	};

	// The ground: a coarse diamond for every few tiles, in the colour of
	// whose land it is, lighter where it stands higher. Cliffs and fog are
	// left dark.
	int cell = kMinimapCell;
	int reach = (int)kMinimapRange / cell + 1;
	int baseCol = (int)floorf(playerCol / cell);
	int baseRow = (int)floorf(playerRow / cell);
	for (int j = baseRow - reach; j <= baseRow + reach; j++)
	{
		for (int i = baseCol - reach; i <= baseCol + reach; i++)
		{
			int col = i * cell + cell / 2;
			int row = j * cell + cell / 2;
			if (col < 0 || row < 0 || col >= WorldGrid::MapCols() || row >= WorldGrid::MapRows())
			{
				continue;
			}
			int zone = WorldGrid::ZoneAt(col, row);
			if (zone < 0)
			{
				continue;
			}
			int region = m_InWorld ? zone : m_Region;
			Palette::Color ground = Palette::kMapMixed;
			switch (Regions::Get(region).style)
			{
			case Regions::Style::Light:
			{
				ground = Palette::kMapLight;
				break;
			}
			case Regions::Style::Dark:
			{
				ground = Palette::kMapDark;
				break;
			}
			case Regions::Style::Ashen:
			{
				ground = Palette::kMapAshen;
				break;
			}
			case Regions::Style::Borderborn:
			{
				ground = Palette::kMapBorder;
				break;
			}
			default:
			{
				break;
			}
			}
			float lift = 1.f + WorldGrid::Elevation(col, row) * kMinimapHeightShade;
			float x, y;
			toMap((float)col, (float)row, x, y);
			renderer->DrawSolidDiamond(x, y, cell * kMinimapScale + 1.f, cell * kMinimapScale * 0.5f + 1.f,
				ground.r * lift, ground.g * lift, ground.b * lift, 1.f);
		}
	}

	// What stands on it: the settlements' buildings, the walled boards, and
	// every waystone and altar.
	for (int region = 0; region < Regions::Count; region++)
	{
		const Settlement::Layout& settlement = m_Settlements[region];
		for (size_t i = 0; i < settlement.buildings.size(); i++)
		{
			const Settlement::Building& building = settlement.buildings[i];
			if (fabsf(building.col - playerCol) > kMinimapRange * 1.5f || fabsf(building.row - playerRow) > kMinimapRange * 1.5f)
			{
				continue;
			}
			float x, y;
			toMap(building.col, building.row, x, y);
			renderer->DrawSolidDiamond(x, y, building.footprint * kMinimapScale, building.footprint * kMinimapScale * 0.5f,
				Palette::kMapBuilding.r, Palette::kMapBuilding.g, Palette::kMapBuilding.b, 1.f);
		}
		if (settlement.hasTemple)
		{
			float x, y;
			toMap(settlement.altarCol, settlement.altarRow, x, y);
			renderer->DrawSolidDiamond(x, y, 7.f, 9.f, Palette::kUiBone.r, Palette::kUiBone.g, Palette::kUiBone.b, 0.9f);
		}
		if (m_Arenas[region] != nullptr)
		{
			int boardCol, boardRow;
			Bosses::BoardCenter(region, boardCol, boardRow);
			float size = (Bosses::WallReach() * 2.f + 1.f) * kMinimapScale;
			float x, y;
			toMap((float)boardCol, (float)boardRow, x, y);
			renderer->DrawSolidDiamond(x, y, size + 4.f, size * 0.5f + 2.f,
				Palette::kMapWall.r, Palette::kMapWall.g, Palette::kMapWall.b, 1.f);
			renderer->DrawSolidDiamond(x, y, size - 2.f, size * 0.5f - 1.f,
				Palette::kMapWell.r, Palette::kMapWell.g, Palette::kMapWell.b, 1.f);
		}
		if (m_InWorld && !Regions::IsOffMap(region))
		{
			float col, row, x, y;
			Regions::Center(region, col, row);
			toMap(col, row, x, y);
			renderer->DrawSolidDiamond(x, y, 9.f, 11.f, Palette::kUiFrame.r, Palette::kUiFrame.g, Palette::kUiFrame.b, 1.f);
			renderer->DrawSolidDiamond(x, y, 6.f, 8.f, Palette::kUiBone.r, Palette::kUiBone.g, Palette::kUiBone.b, 1.f);
		}
	}

	// Who is about: people he can talk to, the gray, and its bosses.
	m_Graph.ForEach<NpcActor>([&](NpcActor& npc)
	{
		if (npc.IsDestroyed() || npc.Conversation() < 0)
		{
			return;
		}
		float col, row, x, y;
		WorldGrid::InverseIso(npc.WorldX(), npc.WorldY(), col, row);
		toMap(col, row, x, y);
		renderer->DrawSolidRect(x, y, 4.f, 4.f, Palette::kMapPerson.r, Palette::kMapPerson.g, Palette::kMapPerson.b, 1.f);
	});

	m_Graph.ForEach<MonsterActor>([&](MonsterActor& monster)
	{
		float col, row, x, y;
		WorldGrid::InverseIso(monster.WorldX(), monster.WorldY(), col, row);
		toMap(col, row, x, y);
		renderer->DrawSolidRect(x, y, 4.f, 4.f, Palette::kMapEnemy.r, Palette::kMapEnemy.g, Palette::kMapEnemy.b, 1.f);
	});

	m_Graph.ForEach<BossActor>([&](BossActor& boss)
	{
		float col, row, x, y;
		WorldGrid::InverseIso(boss.WorldX(), boss.WorldY(), col, row);
		toMap(col, row, x, y);
		renderer->DrawSolidDiamond(x, y, 11.f, 11.f, Palette::kMapEnemy.r, Palette::kMapEnemy.g, Palette::kMapEnemy.b, 1.f);
	});

	renderer->ClearClip();

	// Where the main road leads: on the map if it is in reach, or pinned to
	// its edge in that direction if not.
	if (m_InWorld)
	{
		int targets[2];
		int count = Quests::MainTargets(m_Progress, targets);
		float half = kMinimapSize / 2.f - kGoalInset;
		for (int i = 0; i < count; i++)
		{
			float col, row, x, y;
			Regions::Center(targets[i], col, row);
			toMap(col, row, x, y);
			float dx = x - centerX;
			float dy = y - centerY;
			float outward = (fabsf(dx) > fabsf(dy)) ? fabsf(dx) : fabsf(dy);
			if (outward > half)
			{
				dx *= half / outward;
				dy *= half / outward;
			}
			renderer->DrawSolidDiamond(centerX + dx, centerY + dy, kGoalMarker + 4.f, kGoalMarker + 4.f,
				Palette::kUiInk.r, Palette::kUiInk.g, Palette::kUiInk.b, 1.f);
			renderer->DrawSolidDiamond(centerX + dx, centerY + dy, kGoalMarker, kGoalMarker,
				Palette::kMapGoal.r, Palette::kMapGoal.g, Palette::kMapGoal.b, 1.f);
		}
	}

	// The player is always exactly at the center and always on top.
	renderer->DrawSolidRect(centerX, centerY, 8.f, 8.f, Palette::kMapPlayerRim.r, Palette::kMapPlayerRim.g, Palette::kMapPlayerRim.b, 1.f);
	renderer->DrawSolidRect(centerX, centerY, 6.f, 6.f, Palette::kMapPlayer.r, Palette::kMapPlayer.g, Palette::kMapPlayer.b, 1.f);
}

void Scene::RenderBossBar(Renderer* renderer, TextRenderer* text)
{
	BossActor* awake = nullptr;
	m_Graph.ForEach<BossActor>([&](BossActor& boss)
	{
		if (boss.IsAwake() && !boss.IsDestroyed() && boss.HealthFraction() > 0.f)
		{
			awake = &boss;
		}
	});
	if (awake == nullptr || m_Fade != Fade::None)
	{
		return;
	}

	float barY = -m_WindowSizeY / 2.f + kBossBarRise;
	float fill = kBossBarWidth * awake->HealthFraction();

	renderer->DrawSolidRect(0.f, barY, kBossBarWidth + 6.f, kBossBarHeight + 6.f,
		Palette::kUiFrame.r, Palette::kUiFrame.g, Palette::kUiFrame.b, 1.f);
	renderer->DrawSolidRect(0.f, barY, kBossBarWidth, kBossBarHeight,
		Palette::kUiWell.r, Palette::kUiWell.g, Palette::kUiWell.b, 1.f);
	// Past its time, the bar burns and says so.
	bool furious = awake->FuryLevel() > 0;
	const Palette::Color& barColor = furious ? Palette::kFury : Palette::kHealth;
	if (fill > 0.f)
	{
		renderer->DrawSolidRect(-kBossBarWidth / 2.f + fill / 2.f, barY, fill, kBossBarHeight,
			barColor.r, barColor.g, barColor.b, 1.f);
	}

	std::string name = awake->Name();
	if (awake->Hint() != nullptr)
	{
		name += "  ·  ";
		name += awake->Hint();
	}
	if (furious)
	{
		name += "  ·  광폭";
	}
	text->Draw(TextRenderer::Face::Body, name.c_str(), 0.f, barY + 14.f,
		furious ? Palette::kFury : Palette::kUiBone, 1.f, TextRenderer::Align::Center);
}

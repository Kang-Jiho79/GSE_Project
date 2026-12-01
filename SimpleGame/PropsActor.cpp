#include "stdafx.h"
#include "PropsActor.h"
#include "DrawList.h"
#include "WorldGrid.h"
#include "Props.h"
#include "Models.h"
#include "Regions.h"
#include "Restoration.h"
#include "Tuning.h"
#include <algorithm>
#include <cmath>

namespace
{
	const float kStone = 0.15f;
	const float kWood = 0.125f;

	int ViewRadius(const ActorContext& ctx)
	{
		float uMax = (ctx.windowSizeX / 2.f) / (WorldGrid::kTileWidth / 2.f) + 2.f;
		float vMax = (ctx.windowSizeY / 2.f) / (WorldGrid::kTileHeight / 2.f) + 4.f;
		return (int)std::ceil((uMax + vMax) / 2.f);
	}

	// One tile along the col axis, as a screen offset from a ground point.
	void ColStep(float tiles, float& outX, float& outY)
	{
		outX = tiles * WorldGrid::kTileWidth / 2.f;
		outY = -tiles * WorldGrid::kTileHeight / 2.f;
	}

	void RowStep(float tiles, float& outX, float& outY)
	{
		outX = -tiles * WorldGrid::kTileWidth / 2.f;
		outY = -tiles * WorldGrid::kTileHeight / 2.f;
	}

	// The models standing in for what is drawn by hand below, looked up once.
	// -1 where a model is missing: that thing is drawn the old way.
	struct PropMeshes
	{
		bool looked = false;
		int deadTrees[3] = { -1, -1, -1 };
		int lightTree = -1;
		int darkTree = -1;
		int bigBoulders[2] = { -1, -1 };
		int smallBoulders[2] = { -1, -1 };
		// By the land they stand in - the light's, the dark's, the gray's - and
		// whole or broken.
		int walls[3][2] = { { -1, -1 }, { -1, -1 }, { -1, -1 } };
		int pillars[3][2] = { { -1, -1 }, { -1, -1 }, { -1, -1 } };
		int towers[3][2] = { { -1, -1 }, { -1, -1 }, { -1, -1 } };
		int fallenHouses[2] = { -1, -1 };
		int rubble = -1;
		int fallenColumn = -1;
	};

	const PropMeshes& Meshes()
	{
		static PropMeshes meshes;
		if (!meshes.looked)
		{
			meshes.looked = true;
			meshes.deadTrees[0] = Models::Find("Env_Trees_Dead_A");
			meshes.deadTrees[1] = Models::Find("Env_Trees_Dead_B");
			meshes.deadTrees[2] = Models::Find("Env_Trees_Dead_C");
			meshes.lightTree = Models::Find("Env_Trees_Light_A");
			meshes.darkTree = Models::Find("Env_Trees_Dark_A");
			meshes.bigBoulders[0] = Models::Find("Env_Rocks_Boulder_M_A");
			meshes.bigBoulders[1] = Models::Find("Env_Rocks_Boulder_M_B");
			meshes.smallBoulders[0] = Models::Find("Env_Rocks_Boulder_S_A");
			meshes.smallBoulders[1] = Models::Find("Env_Rocks_Boulder_S_B");

			const char* const lands[3] = { "Light", "Dark", "Ashen" };
			for (int i = 0; i < 3; i++)
			{
				char name[64];
				snprintf(name, sizeof(name), "Env_Wall_Segment_%s", lands[i]);
				meshes.walls[i][0] = Models::Find(name);
				snprintf(name, sizeof(name), "Env_Wall_Broken_%s", lands[i]);
				meshes.walls[i][1] = Models::Find(name);
				snprintf(name, sizeof(name), "Env_Pillar_Standing_%s", lands[i]);
				meshes.pillars[i][0] = Models::Find(name);
				snprintf(name, sizeof(name), "Env_Pillar_Broken_%s", lands[i]);
				meshes.pillars[i][1] = Models::Find(name);
				snprintf(name, sizeof(name), "Env_Tower_%s", lands[i]);
				meshes.towers[i][0] = Models::Find(name);
			}
			meshes.towers[2][1] = Models::Find("Env_Tower_Ashen_Ruined");
			meshes.fallenHouses[0] = Models::Find("Env_House_Ruin_A");
			meshes.fallenHouses[1] = Models::Find("Env_House_Ruin_B");
			meshes.rubble = Models::Find("Env_Ruins_Rubble_Pile");
			meshes.fallenColumn = Models::Find("Env_Ruins_Column_Fallen");
		}
		return meshes;
	}

	// Which way a prop's model is turned: a few steps round, by its variant.
	float PropYaw(int variant)
	{
		return variant * 0.785398f;
	}

	// 0 the light's land, 1 the dark's, 2 anyone else's: the gray's.
	int LandAt(int col, int row)
	{
		// Come back from the gray, it is whoever's it has come back to.
		if (Restoration::Amount(col, row) > 0.5f)
		{
			return Restoration::IsLight(col, row) ? 0 : 1;
		}
		int zone = WorldGrid::ZoneAt(col, row);
		if (zone < 0 || zone >= Regions::Count)
		{
			return 2;
		}
		Regions::Style style = Regions::Get(zone).style;
		return (style == Regions::Style::Light) ? 0 : ((style == Regions::Style::Dark) ? 1 : 2);
	}

	// What stands on a tile, as a model, or false if it has none (or the
	// model is missing): then it is drawn by hand.
	bool DrawPropModel(DrawList& out, Props::Kind kind, int col, int row, int variant, float worldX, float worldY,
		float x, float groundY, float depth)
	{
		const PropMeshes& meshes = Meshes();
		int land = LandAt(col, row);
		int mesh = -1;
		float scale = 1.f;
		float yaw = PropYaw(variant);
		float shadowWidth = 24.f;
		switch (kind)
		{
		case Props::Kind::Wall:
		{
			mesh = meshes.walls[land][(variant % 3 == 0) ? 1 : 0];
			scale = Tuning::Model::kWallScale;
			// Along the column axis or the row axis, as the wall is in the grid.
			yaw = (variant % 2 == 0) ? 0.f : 1.5707963f;
			shadowWidth = 44.f;
			break;
		}
		case Props::Kind::Pillar:
		{
			mesh = meshes.pillars[land][variant % 2];
			scale = Tuning::Model::kPillarScale;
			shadowWidth = 24.f;
			break;
		}
		case Props::Kind::Tower:
		{
			mesh = (land == 2 && variant % 2 == 1) ? meshes.towers[2][1] : meshes.towers[land][0];
			scale = Tuning::Model::kTowerScale;
			shadowWidth = 34.f;
			break;
		}
		case Props::Kind::House:
		{
			mesh = meshes.fallenHouses[variant % 2];
			scale = Tuning::Model::kRuinHouseScale;
			shadowWidth = 56.f;
			break;
		}
		case Props::Kind::Rubble:
		{
			bool column = (variant % 4 == 0);
			mesh = column ? meshes.fallenColumn : meshes.rubble;
			scale = column ? Tuning::Model::kFallenColumnScale : Tuning::Model::kRubbleScale;
			shadowWidth = column ? 40.f : 26.f;
			break;
		}
		default:
		{
			return false;
		}
		}
		if (mesh < 0)
		{
			return false;
		}
		out.SetGround(true);
		out.AddShadow(depth, x, groundY, shadowWidth, shadowWidth * 0.5f);
		out.SetGround(false);
		out.AddMesh(mesh, worldX, worldY, x, groundY, yaw, scale);
		return true;
	}

	// A tree's model by the land it grows in: the light's and the dark's own
	// where they hold the land, bare and dead everywhere else.
	int TreeMesh(int col, int row, int variant)
	{
		const PropMeshes& meshes = Meshes();
		// Living again where the land has come back.
		if (Restoration::Amount(col, row) > 0.5f)
		{
			int living = Restoration::IsLight(col, row) ? meshes.lightTree : meshes.darkTree;
			if (living >= 0)
			{
				return living;
			}
		}
		int zone = WorldGrid::ZoneAt(col, row);
		if (zone >= 0 && zone < Regions::Count)
		{
			Regions::Style style = Regions::Get(zone).style;
			if (style == Regions::Style::Light && meshes.lightTree >= 0 && variant % 2 == 0)
			{
				return meshes.lightTree;
			}
			if (style == Regions::Style::Dark && meshes.darkTree >= 0 && variant % 2 == 0)
			{
				return meshes.darkTree;
			}
		}
		return meshes.deadTrees[variant % 3];
	}
}

void PropsActor::OnDraw(DrawList& out, const ActorContext& ctx) const
{
	int centerCol, centerRow;
	WorldGrid::WorldToTile(ctx.camX, ctx.camY, centerCol, centerRow);

	int radius = ViewRadius(ctx);
	int colMin = std::max(0, centerCol - radius);
	int colMax = std::min(WorldGrid::MapCols() - 1, centerCol + radius);
	int rowMin = std::max(0, centerRow - radius);
	int rowMax = std::min(WorldGrid::MapRows() - 1, centerRow + radius);

	for (int row = rowMin; row <= rowMax; row++)
	{
		for (int col = colMin; col <= colMax; col++)
		{
			int variant;
			float shadeGrain;
			Props::Kind kind = Props::At(col, row, variant, shadeGrain);
			if (kind == Props::Kind::None)
			{
				continue;
			}

			float worldX, worldY;
			WorldGrid::IsoPosition((float)col, (float)row, worldX, worldY);

			float x, y;
			ctx.ToScreen(worldX, worldY, x, y);

			if (!ctx.IsOnScreen(x, y, WorldGrid::kTileWidth * 1.5f, WorldGrid::kTileHeight * 6.f))
			{
				continue;
			}

			float groundY = y + WorldGrid::Elevation(col, row);
			float depth = (float)(col + row);
			float shade = kStone + shadeGrain;

			if (DrawPropModel(out, kind, col, row, variant, worldX, worldY, x, groundY, depth))
			{
				continue;
			}

			switch (kind)
			{
			case Props::Kind::Tree:
			{
				int mesh = TreeMesh(col, row, variant);
				if (mesh >= 0)
				{
					// Its shadow laid with the ground, under the model.
					out.SetGround(true);
					out.AddShadow(depth, x, groundY, 30.f, 15.f);
					out.SetGround(false);
					out.AddMesh(mesh, worldX, worldY, x, groundY, PropYaw(variant), Tuning::Model::kTreeScale);
				}
				else
				{
					DrawTree(out, depth, x, groundY, variant, kWood + shadeGrain);
				}
				break;
			}
			case Props::Kind::Wall:
			{
				DrawWall(out, depth, x, groundY, variant, shade);
				break;
			}
			case Props::Kind::Pillar:
			{
				DrawPillar(out, depth, x, groundY, variant, shade);
				break;
			}
			case Props::Kind::Tower:
			{
				DrawTower(out, depth, x, groundY, variant, shade);
				break;
			}
			case Props::Kind::House:
			{
				DrawHouse(out, depth, x, groundY, variant, shade);
				break;
			}
			case Props::Kind::Boulder:
			{
				// The big ones - those that stand in the way - and the small.
				const PropMeshes& meshes = Meshes();
				bool big = (variant % 2) == 0;
				int mesh = big ? meshes.bigBoulders[(variant / 2) % 2] : meshes.smallBoulders[(variant / 2) % 2];
				if (mesh >= 0)
				{
					out.SetGround(true);
					out.AddShadow(depth, x, groundY, big ? 34.f : 22.f, big ? 17.f : 11.f);
					out.SetGround(false);
					out.AddMesh(mesh, worldX, worldY, x, groundY, PropYaw(variant),
						big ? Tuning::Model::kBigBoulderScale : Tuning::Model::kSmallBoulderScale);
				}
				else
				{
					DrawBoulder(out, depth, x, groundY, variant, shade);
				}
				break;
			}
			default:
			{
				DrawRubble(out, depth, x, groundY, variant, shade);
				break;
			}
			}
		}
	}
}

void PropsActor::DrawTree(DrawList& out, float depth, float x, float groundY, int variant, float shade) const
{
	// Bare: a trunk that narrows as it rises, leaning off true, with a few
	// stiff branches tapering off it and nothing on them.
	float trunkHeight = 26.f + (variant % 3) * 7.f;
	float lean = ((variant % 2) == 0) ? 1.f : -1.f;
	float sway = 1.5f + (variant % 3);

	out.AddShadow(depth, x, groundY, 14.f, 7.f);

	// Two stacked segments so the trunk bends part-way up rather than being
	// one straight post.
	float midHeight = trunkHeight * 0.55f;
	out.AddTaperedBox(depth, x, groundY, 0.11f, 0.11f, midHeight,
		0.78f, sway * lean * 0.4f, 0.f, shade, shade, shade);
	out.AddTaperedBox(depth + 0.01f, x + sway * lean * 0.4f, groundY + midHeight, 0.086f, 0.086f,
		trunkHeight - midHeight, 0.6f, sway * lean * 0.6f, 0.f, shade, shade, shade);

	float crownX = x + sway * lean;
	float crown = groundY + trunkHeight;

	// Branches: thin, tapering to nothing, thrown out at different heights.
	out.AddTaperedBox(depth + 0.02f, crownX + 4.f * lean, crown - 7.f, 0.055f, 0.055f, 11.f,
		0.25f, 5.f * lean, 1.f, shade * 0.96f, shade * 0.96f, shade * 0.96f);
	out.AddTaperedBox(depth + 0.02f, crownX - 3.f * lean, crown - 11.f, 0.05f, 0.05f, 9.f,
		0.25f, -4.5f * lean, 0.f, shade * 0.96f, shade * 0.96f, shade * 0.96f);
	out.AddTaperedBox(depth + 0.03f, crownX, crown - 1.f, 0.045f, 0.045f, 8.f,
		0.2f, 1.5f * lean, 0.f, shade * 0.92f, shade * 0.92f, shade * 0.92f);

	if (variant >= 4)
	{
		out.AddTaperedBox(depth + 0.02f, crownX - 6.f * lean, crown - 16.f, 0.045f, 0.045f, 7.f,
			0.25f, -4.f * lean, 0.f, shade * 0.96f, shade * 0.96f, shade * 0.96f);
	}
}

void PropsActor::DrawBoulder(DrawList& out, float depth, float x, float groundY, int variant, float shade) const
{
	// Rounded by stacking three slabs that each pull in from the one below, so
	// the silhouette curves instead of stepping.
	out.AddShadow(depth, x, groundY, 30.f, 15.f);

	out.AddTaperedBox(depth, x, groundY, 0.46f, 0.36f, 6.f, 0.86f, 1.f, 0.f, shade, shade, shade);
	out.AddTaperedBox(depth + 0.01f, x + 1.f, groundY + 6.f, 0.40f, 0.31f, 6.f,
		0.74f, 1.5f, 0.f, shade * 1.04f, shade * 1.04f, shade * 1.04f);
	out.AddTaperedBox(depth + 0.02f, x + 2.5f, groundY + 12.f, 0.30f, 0.23f, 5.f,
		0.5f, 1.f, 0.f, shade * 1.08f, shade * 1.08f, shade * 1.08f);

	if ((variant % 2) == 0)
	{
		out.AddTaperedBox(depth + 0.01f, x - 11.f, groundY - 1.f, 0.2f, 0.17f, 5.f,
			0.6f, -1.f, 0.f, shade * 0.95f, shade * 0.95f, shade * 0.95f);
	}
}

void PropsActor::DrawRubble(DrawList& out, float depth, float x, float groundY, int variant, float shade) const
{
	// Broken stone: each piece leans a different way, none of them square.
	out.AddShadow(depth, x, groundY, 22.f, 11.f);

	out.AddTaperedBox(depth, x - 4.f, groundY, 0.22f, 0.18f, 5.f,
		0.72f, -1.5f, 0.f, shade, shade, shade);
	out.AddTaperedBox(depth + 0.01f, x + 6.f, groundY + 1.f, 0.13f, 0.12f, 8.f + (variant % 3) * 2.f,
		0.55f, 2.f, 0.f, shade * 1.04f, shade * 1.04f, shade * 1.04f);
}

void PropsActor::DrawPillar(DrawList& out, float depth, float x, float groundY, int variant, float shade) const
{
	bool broken = (variant % 2) == 1;
	float height = broken ? 22.f : 38.f;

	out.AddShadow(depth, x, groundY, 20.f, 10.f);

	// Slightly narrower at the top and leaning off plumb - nothing here has
	// stood straight in a long time.
	float lean = ((variant % 4) < 2) ? 1.5f : -1.5f;
	out.AddTaperedBox(depth, x, groundY, 0.2f, 0.2f, height, 0.85f, lean, 0.f, shade, shade, shade);

	if (!broken)
	{
		out.AddTaperedBox(depth + 0.01f, x + lean, groundY + height, 0.26f, 0.26f, 4.f,
			0.88f, 0.f, 0.f, shade * 1.05f, shade * 1.05f, shade * 1.05f);
		return;
	}

	// The top lies where it fell, along the col axis in front of the stump.
	float dx, dy;
	ColStep(0.55f, dx, dy);
	out.AddBox(depth + 0.3f, x + dx, groundY + dy, 0.6f, 0.16f, 8.f, shade * 0.97f, shade * 0.97f, shade * 0.97f);
}

void PropsActor::DrawWall(DrawList& out, float depth, float x, float groundY, int variant, float shade) const
{
	bool alongCol = (variant % 2) == 0;
	float footCols = alongCol ? 1.4f : 0.22f;
	float footRows = alongCol ? 0.22f : 1.4f;

	out.AddShadow(depth, x, groundY, alongCol ? 52.f : 30.f, alongCol ? 26.f : 15.f);
	out.AddBox(depth, x, groundY, footCols, footRows, 20.f, shade, shade, shade);

	// Two teeth left on top of what used to be a battlement.
	float dx, dy;
	if (alongCol)
	{
		ColStep(0.4f, dx, dy);
	}
	else
	{
		RowStep(0.4f, dx, dy);
	}
	out.AddBox(depth + 0.01f, x + dx, groundY + dy + 20.f, 0.16f, 0.16f, 6.f, shade * 1.04f, shade * 1.04f, shade * 1.04f);
	out.AddBox(depth + 0.01f, x - dx, groundY - dy + 20.f, 0.16f, 0.16f, 6.f, shade * 1.04f, shade * 1.04f, shade * 1.04f);
}

void PropsActor::DrawTower(DrawList& out, float depth, float x, float groundY, int variant, float shade) const
{
	out.AddShadow(depth, x, groundY, 60.f, 30.f);

	// Tapering slightly toward the top is what reads as a tower rather than a
	// crate: it gives the silhouette a batter, the way real stonework is laid.
	out.AddTaperedBox(depth, x, groundY, 0.9f, 0.9f, 40.f, 0.82f, 0.f, 0.f, shade, shade, shade);

	// The top storey has fallen partly away, so what is left sits off-center.
	float topShift = ((variant % 2) == 0) ? 4.f : -4.f;
	out.AddTaperedBox(depth + 0.01f, x + topShift, groundY + 40.f, 0.58f, 0.58f, 10.f,
		0.8f, topShift * 0.3f, 0.f, shade * 1.03f, shade * 1.03f, shade * 1.03f);

	// A doorway, dark, on the face that catches the light.
	out.AddRect(depth + 0.02f, x + 10.f, groundY + 6.f, 6.f, 12.f, 0.06f, 0.055f, 0.07f, 1.f);
}

void PropsActor::DrawHouse(DrawList& out, float depth, float x, float groundY, int variant, float shade) const
{
	// Two walls still meeting at their corner, everything else gone.
	float colX, colY;
	ColStep(0.55f, colX, colY);
	float rowX, rowY;
	RowStep(0.55f, rowX, rowY);

	out.AddShadow(depth, x, groundY, 56.f, 28.f);
	out.AddBox(depth + 0.3f, x + colX, groundY + colY, 1.1f, 0.22f, 18.f, shade, shade, shade);
	out.AddBox(depth + 0.3f, x + rowX, groundY + rowY, 0.22f, 1.1f, 18.f, shade, shade, shade);

	// Whatever furniture was inside, reduced to a lump on the floor.
	if ((variant % 2) == 0)
	{
		out.AddBox(depth + 0.1f, x - 2.f, groundY - 4.f, 0.2f, 0.2f, 6.f, shade * 0.95f, shade * 0.95f, shade * 0.95f);
	}
}

#include "stdafx.h"
#include "SettlementActor.h"
#include "DrawList.h"
#include "WorldGrid.h"
#include "Models.h"
#include "Palette.h"
#include "Tuning.h"
#include <cmath>

// A settlement's buildings, altar and notice board drawn as models, each
// fitted to the ground its building already takes - so what blocks the way
// and what is seen to block it stay one. Each returns false if its model is
// not there, and the hand-drawn shapes are used instead.

namespace
{
	const float kHalfPi = 1.5707963f;

	struct Meshes
	{
		bool looked = false;
		int houseLight = -1;
		int houseDark = -1;
		int houseBorder = -1;
		int houseRuin[2] = { -1, -1 };
		int templeLight = -1;
		int templeDark = -1;
		int templeRuined = -1;
		int greatLight = -1;
		int greatDark = -1;
		int altar = -1;
		int altarMark = -1;
		int altarLarge = -1;
		int altarMarkLarge = -1;
		int board = -1;
	};

	const Meshes& Get()
	{
		static Meshes meshes;
		if (!meshes.looked)
		{
			meshes.looked = true;
			meshes.houseLight = Models::Find("Env_House_Light_A");
			meshes.houseDark = Models::Find("Env_House_Dark_A");
			meshes.houseBorder = Models::Find("Env_House_Border_A");
			meshes.houseRuin[0] = Models::Find("Env_House_Ruin_A");
			meshes.houseRuin[1] = Models::Find("Env_House_Ruin_B");
			meshes.templeLight = Models::Find("Env_Temple_Light");
			meshes.templeDark = Models::Find("Env_Temple_Dark");
			meshes.templeRuined = Models::Find("Env_Temple_Ruined");
			meshes.greatLight = Models::Find("Env_Temple_Great_Light");
			meshes.greatDark = Models::Find("Env_Temple_Great_Dark");
			meshes.altar = Models::Find("Env_Altar_Altar");
			meshes.altarMark = Models::Find("Env_Altar_Mark");
			meshes.altarLarge = Models::Find("Env_Altar_Altar_Large");
			meshes.altarMarkLarge = Models::Find("Env_Altar_Mark_Large");
			meshes.board = Models::Find("Env_Props_NoticeBoard");
		}
		return meshes;
	}

	// The patch of shade a building casts, laid with the ground.
	void Shadow(DrawList& out, float depth, float x, float groundY, float footprint)
	{
		out.SetGround(true);
		out.AddShadow(depth - 0.01f, x, groundY, footprint * WorldGrid::kTileWidth * 0.9f,
			footprint * WorldGrid::kTileHeight * 0.9f);
		out.SetGround(false);
	}
}

bool SettlementActor::DrawHouseModel(DrawList& out, float x, float groundY, const Settlement::Building& building) const
{
	const Meshes& meshes = Get();
	int mesh = meshes.houseBorder;
	switch (m_Style)
	{
	case Regions::Style::Light:
	{
		mesh = meshes.houseLight;
		break;
	}
	case Regions::Style::Dark:
	{
		mesh = meshes.houseDark;
		break;
	}
	case Regions::Style::Ashen:
	{
		mesh = meshes.houseRuin[building.variant % 2];
		break;
	}
	default:
	{
		break;
	}
	}
	if (mesh < 0)
	{
		return false;
	}

	float worldX, worldY;
	WorldGrid::IsoPosition(building.col, building.row, worldX, worldY);
	Shadow(out, building.col + building.row, x, groundY, building.footprint);
	// The door on one visible face or the other, house by house.
	float yaw = (building.variant % 2 == 0) ? kHalfPi : 0.f;
	out.AddMesh(mesh, worldX, worldY, x, groundY, yaw, Models::FitScale(mesh, building.footprint) * Tuning::Model::kHouseFit);
	return true;
}

bool SettlementActor::DrawTempleModel(DrawList& out, float x, float groundY, const Settlement::Building& building) const
{
	const Meshes& meshes = Get();
	int mesh = meshes.templeRuined;
	switch (m_Style)
	{
	case Regions::Style::Light:
	{
		mesh = m_Capital ? meshes.greatLight : meshes.templeLight;
		break;
	}
	case Regions::Style::Dark:
	{
		mesh = m_Capital ? meshes.greatDark : meshes.templeDark;
		break;
	}
	case Regions::Style::Mixed:
	{
		mesh = (building.variant % 2 == 0) ? meshes.templeLight : meshes.templeDark;
		break;
	}
	default:
	{
		break;
	}
	}
	if (mesh < 0)
	{
		return false;
	}

	float worldX, worldY;
	WorldGrid::IsoPosition(building.col, building.row, worldX, worldY);
	Shadow(out, building.col + building.row, x, groundY, building.footprint);
	out.AddMesh(mesh, worldX, worldY, x, groundY, kHalfPi, Models::FitScale(mesh, building.footprint) * Tuning::Model::kTempleFit);
	return true;
}

bool SettlementActor::DrawBoardModel(DrawList& out, float x, float groundY, const Settlement::Building& building) const
{
	int mesh = Get().board;
	if (mesh < 0)
	{
		return false;
	}
	float worldX, worldY;
	WorldGrid::IsoPosition(building.col, building.row, worldX, worldY);
	Shadow(out, building.col + building.row, x, groundY, 0.8f);
	out.AddMesh(mesh, worldX, worldY, x, groundY, 0.f, Tuning::Model::kBoardScale);
	return true;
}

bool SettlementActor::DrawAltarModel(DrawList& out, float worldX, float worldY, float x, float groundY, float bob) const
{
	const Meshes& meshes = Get();
	int altar = m_Capital ? meshes.altarLarge : meshes.altar;
	int mark = m_Capital ? meshes.altarMarkLarge : meshes.altarMark;
	if (altar < 0)
	{
		return false;
	}

	float col, row;
	WorldGrid::InverseIso(worldX, worldY, col, row);
	float scale = Tuning::Model::kAltarScale;
	Shadow(out, col + row, x, groundY, 1.4f * scale * 2.f);
	out.AddMesh(altar, worldX, worldY, x, groundY, 0.f, scale);
	// The same pale mark hangs over every altar, in every land.
	if (mark >= 0)
	{
		out.AddMesh(mark, worldX, worldY, x, groundY + bob, m_Time * 0.8f, scale);
	}
	return true;
}

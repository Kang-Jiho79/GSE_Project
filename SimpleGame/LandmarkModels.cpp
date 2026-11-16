#include "stdafx.h"
#include "LandmarkActor.h"
#include "DrawList.h"
#include "WorldGrid.h"
#include "Models.h"
#include "Tuning.h"
#include <cmath>

// What stands in a square with no name, as models. Each feature draws its
// pieces where the hand-drawn version stood, and the collision laid out for
// it (a fallen king, a hideout) is what they are sized to. Returns false if
// a model is missing, and the feature is drawn by hand instead.

namespace
{
	const float kPi = 3.14159265f;
	const float kHalfPi = 1.5707963f;

	struct Meshes
	{
		bool looked = false;
		int campfire = -1;
		int tent = -1;
		int fallenKing = -1;
		int sword[2] = { -1, -1 };   // light, dark
		int banner = -1;
		int shield = -1;
		int riftPit = -1;
		int brokenPillar = -1;
		int hideoutMound = -1;
		int pilgrimStone = -1;
		int bench = -1;
		int flag[2] = { -1, -1 };    // light, dark
	};

	const Meshes& Get()
	{
		static Meshes meshes;
		if (!meshes.looked)
		{
			meshes.looked = true;
			meshes.campfire = Models::Find("Env_Props_Campfire");
			meshes.tent = Models::Find("Env_Props_Tent");
			meshes.fallenKing = Models::Find("Env_Landmark_FallenKing");
			meshes.sword[0] = Models::Find("Env_Landmark_BrokenSword_Light");
			meshes.sword[1] = Models::Find("Env_Landmark_BrokenSword_Dark");
			meshes.banner = Models::Find("Env_Landmark_BrokenBanner");
			meshes.shield = Models::Find("Env_Landmark_BrokenShield");
			meshes.riftPit = Models::Find("Env_Landmark_RiftPit");
			meshes.brokenPillar = Models::Find("Env_Pillar_Broken_Ashen");
			meshes.hideoutMound = Models::Find("Env_Landmark_HideoutMound");
			meshes.pilgrimStone = Models::Find("Env_Landmark_PilgrimStone");
			meshes.bench = Models::Find("Env_Props_Bench");
			meshes.flag[0] = Models::Find("Env_Props_FlagPole_Light");
			meshes.flag[1] = Models::Find("Env_Props_FlagPole_Dark");
		}
		return meshes;
	}

	// A steady pseudo-random number for a piece, 0..1 (as the hand-drawn
	// wreckage rolls its own).
	float Roll(int piece, int salt)
	{
		unsigned int h = (unsigned int)(piece * 2654435761u + salt * 40503u + 977u);
		h = (h ^ (h >> 13)) * 1274126177u;
		return ((h ^ (h >> 16)) % 1000) / 1000.f;
	}
}

bool LandmarkActor::PlaceMesh(DrawList& out, const ActorContext& ctx, int mesh, float dc, float dr, float yaw,
	float scale, float shadow) const
{
	float x, y, depth;
	if (!Place(ctx, dc, dr, x, y, depth))
	{
		return false;
	}
	float worldX, worldY;
	WorldGrid::IsoPosition(m_Col + dc, m_Row + dr, worldX, worldY);
	if (shadow > 0.f)
	{
		out.SetGround(true);
		out.AddShadow(depth - 0.01f, x, y, shadow, shadow * 0.5f);
		out.SetGround(false);
	}
	out.AddMesh(mesh, worldX, worldY, x, y, yaw, scale);
	return true;
}

bool LandmarkActor::DrawModels(DrawList& out, const ActorContext& ctx) const
{
	const Meshes& meshes = Get();
	switch (m_Feature)
	{
	case Regions::Feature::Camp:
	{
		if (meshes.campfire < 0 || meshes.tent < 0)
		{
			return false;
		}
		// The fire keeps its glow and its flicker; the stones and flames are the model's.
		float x, y, depth;
		if (Place(ctx, 0.f, 0.f, x, y, depth))
		{
			float flicker = 0.85f + 0.15f * sinf(m_Time * 9.f) * sinf(m_Time * 5.3f);
			out.AddGlow(depth - 0.02f, x, y, 70.f * flicker, 1.f, 0.5f, 0.15f, 0.7f);
		}
		PlaceMesh(out, ctx, meshes.campfire, 0.f, 0.f, 0.f, Tuning::Model::kCampScale, 0.f);
		PlaceMesh(out, ctx, meshes.tent, -2.5f, -1.f, kHalfPi, Tuning::Model::kCampScale, 60.f);
		PlaceMesh(out, ctx, meshes.tent, 1.5f, -3.f, 0.f, Tuning::Model::kCampScale, 60.f);
		return true;
	}
	case Regions::Feature::FallenKing:
	{
		if (meshes.fallenKing < 0)
		{
			return false;
		}
		// Lying along the column axis, as the collision does.
		PlaceMesh(out, ctx, meshes.fallenKing, 0.f, 0.f, kHalfPi, Tuning::Model::kFallenKingScale, 90.f);
		return true;
	}
	case Regions::Feature::Wreckage:
	{
		if (meshes.sword[0] < 0 || meshes.banner < 0 || meshes.shield < 0)
		{
			return false;
		}
		for (int i = 0; i < 16; i++)
		{
			float angle = Roll(i, 1) * 2.f * kPi;
			float reach = 7.f * sqrtf(Roll(i, 2));
			int mesh = meshes.shield;
			if (i % 3 == 0)
			{
				mesh = meshes.banner;
			}
			else if (i % 3 == 1)
			{
				mesh = meshes.sword[i % 2];
			}
			PlaceMesh(out, ctx, mesh, cosf(angle) * reach, sinf(angle) * reach, Roll(i, 3) * 2.f * kPi,
				Tuning::Model::kWreckScale, 0.f);
		}
		return true;
	}
	case Regions::Feature::Rift:
	{
		if (meshes.riftPit < 0)
		{
			return false;
		}
		// The pit at its middle; the gray's pools round it are still drawn
		// by hand, so the rising gray stays.
		PlaceMesh(out, ctx, meshes.riftPit, 0.f, 0.f, 0.f, Tuning::Model::kRiftScale, 0.f);
		DrawRift(out, ctx);
		return true;
	}
	case Regions::Feature::RuinedAltar:
	{
		if (meshes.brokenPillar < 0)
		{
			return false;
		}
		// Broken pillars in a ring where the colonnade stood, no two as tall.
		for (int i = 0; i < 6; i++)
		{
			float a = i * kPi / 3.f + 0.3f;
			PlaceMesh(out, ctx, meshes.brokenPillar, cosf(a) * 4.5f, sinf(a) * 4.5f, Roll(i, 8) * 2.f * kPi,
				Tuning::Model::kRuinPillarScale * (0.7f + Roll(i, 7) * 0.6f), 26.f);
		}
		return true;
	}
	case Regions::Feature::Hideout:
	{
		if (meshes.hideoutMound < 0)
		{
			return false;
		}
		PlaceMesh(out, ctx, meshes.hideoutMound, 0.f, 0.f, 0.f, Tuning::Model::kHideoutScale, 90.f);
		return true;
	}
	case Regions::Feature::PilgrimRest:
	{
		if (meshes.pilgrimStone < 0 || meshes.bench < 0 || meshes.flag[0] < 0 || meshes.flag[1] < 0)
		{
			return false;
		}
		// Two benches well apart, each under its own side's banner, and the
		// shrine stone between them.
		for (int side = 0; side < 2; side++)
		{
			float dc = (side == 0) ? -3.5f : 3.5f;
			PlaceMesh(out, ctx, meshes.bench, dc, 0.f, kHalfPi, Tuning::Model::kPilgrimScale, 36.f);
			PlaceMesh(out, ctx, meshes.flag[side], dc, -1.6f, 0.f, Tuning::Model::kPilgrimScale, 0.f);
		}
		PlaceMesh(out, ctx, meshes.pilgrimStone, 0.f, -2.5f, 0.f, Tuning::Model::kPilgrimScale, 30.f);
		return true;
	}
	default:
	{
		return false;
	}
	}
}

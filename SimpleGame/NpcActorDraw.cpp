#include "stdafx.h"
#include "NpcActor.h"
#include "DrawList.h"
#include "WorldGrid.h"
#include "Models.h"
#include "NpcLooks.h"
#include "BossRig.h"
#include "Palette.h"
#include "Tuning.h"
#include <cmath>

// A person, or something left lying to be read, drawn as a model. A person
// is one mesh put together at start (NpcLooks): turned toward whoever comes
// near, and rising and sinking a little as he breathes.

namespace
{
	struct ThingMeshes
	{
		bool looked = false;
		int sign = -1;
		int note = -1;
		int lantern = -1;
	};

	const ThingMeshes& Things()
	{
		static ThingMeshes meshes;
		if (!meshes.looked)
		{
			meshes.looked = true;
			meshes.sign = Models::Find("Env_Props_Signpost");
			meshes.note = Models::Find("Env_Props_NoteStone");
			meshes.lantern = Models::Find("Env_Props_LostLantern");
		}
		return meshes;
	}

	// The patch of shade under him, laid with the ground.
	void Shade(DrawList& out, float depth, float x, float groundY, float width)
	{
		out.SetGround(true);
		out.AddShadow(depth - 0.01f, x, groundY, width, width * 0.5f);
		out.SetGround(false);
	}
}

bool NpcActor::DrawModel(DrawList& out, float depth, float x, float groundY) const
{
	if (IsReadable())
	{
		const ThingMeshes& things = Things();
		int mesh = (m_Kind == Kind::Sign) ? things.sign : ((m_Kind == Kind::Note) ? things.note : things.lantern);
		if (mesh < 0)
		{
			return false;
		}
		Shade(out, depth, x, groundY, 22.f);
		out.AddMesh(mesh, WorldX(), WorldY(), x, groundY, 0.f, Tuning::Model::kThingScale);
		return true;
	}

	// Kinis, met on the road, is the same figure he is when he fights.
	if (m_Kind == Kind::Kinis && BossRig::Ready(BossRig::Kinis))
	{
		BossRig::Pose pose;
		pose.x = x;
		pose.groundY = groundY;
		pose.depth = depth;
		pose.worldX = WorldX();
		pose.worldY = WorldY();
		pose.faceCol = sinf(m_Yaw);
		pose.faceRow = cosf(m_Yaw);
		pose.time = m_Time;
		out.AddGlow(depth - 0.02f, x, groundY, 60.f, Palette::kAshVeil.r, Palette::kAshVeil.g, Palette::kAshVeil.b, 0.5f);
		return BossRig::Draw(out, BossRig::Kinis, pose);
	}

	// Sunk to the floor in her gown: drawn by hand.
	int mesh = NpcLooks::Mesh(m_Look);
	if (mesh < 0 || m_Fallen)
	{
		return false;
	}

	float scale = NpcLooks::Height(m_Look) * Tuning::Model::kNpcScale;
	float breathe = sinf(m_Time * ((m_Kind == Kind::Kinis) ? 1.1f : 1.7f)) * Tuning::Model::kNpcBreathPixels;

	// The gray's pool about his feet, as he is drawn by hand.
	if (m_Kind == Kind::Kinis)
	{
		out.AddGlow(depth - 0.02f, x, groundY, 60.f, Palette::kAshVeil.r, Palette::kAshVeil.g, Palette::kAshVeil.b, 0.5f);
	}
	Shade(out, depth, x, groundY, 26.f * scale);
	out.SetFigure(true);
	out.AddMesh(mesh, WorldX(), WorldY(), x, groundY + breathe, m_Yaw, scale);
	out.SetFigure(false);
	return true;
}

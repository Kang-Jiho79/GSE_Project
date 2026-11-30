#include "stdafx.h"
#include "BossModel.h"
#include "DrawList.h"
#include "Models.h"
#include "Tuning.h"
#include <cstdio>

namespace
{
	const char* const kNames[BossModel::PieceCount] =
	{
		"TaintedPawn", "TaintedBishop", "TaintedRook",
		"LightKing", "LightQueen", "DarkKing", "DarkQueen",
		"GodRook", "GodKnight",
	};
	const char* const kBodyNames[BossModel::kBodyParts] = { "Pedestal", "Column", "Collar", "Head" };

	int FindPart(const char* piece, const char* part)
	{
		char name[96];
		snprintf(name, sizeof(name), "Boss_%s_%s", piece, part);
		return Models::Find(name);
	}
}

const BossModel::Meshes* BossModel::Get(Piece piece)
{
	static Meshes meshes[PieceCount];
	static bool looked[PieceCount] = {};
	static bool ready[PieceCount] = {};
	if (piece <= None || piece >= PieceCount || !Models::IsLoaded())
	{
		return nullptr;
	}
	if (!looked[piece])
	{
		looked[piece] = true;
		Meshes& m = meshes[piece];
		const char* name = kNames[piece];
		bool all = true;
		for (int i = 0; i < kBodyParts; i++)
		{
			m.body[i] = FindPart(name, kBodyNames[i]);
			all = all && (m.body[i] >= 0);
		}
		for (int i = 0; i < kCrackMeshes; i++)
		{
			char part[16];
			snprintf(part, sizeof(part), "Crack%d", i + 1);
			m.cracks[i] = FindPart(name, part);
		}
		m.ash = FindPart(name, "Ash");
		m.shards = FindPart(name, "Shards");
		m.crown = FindPart(name, "Crown");
		m.slit = FindPart(name, (piece == TaintedRook) ? "Slits" : "Slit");
		m.band = FindPart(name, "Band");
		m.trim = FindPart(name, "Trim");
		m.wardRing = FindPart(name, "WardRing");
		m.guard = FindPart(name, "Guard");
		m.seams = FindPart(name, "Seams");
		m.mark = FindPart(name, "Mark");
		ready[piece] = all;
	}
	return ready[piece] ? &meshes[piece] : nullptr;
}

void BossModel::Set(DrawList& out, int mesh, const Pose& pose, float turn, float glow, const Palette::Color* tint)
{
	out.AddMesh(mesh, pose.worldX, pose.worldY, pose.x, pose.groundY + pose.raise, pose.yaw + turn, pose.scale, glow,
		tint, pose.pitch, pose.roll, pose.raise / Tuning::Model::kPixelsPerMetreUp);
}

float BossModel::FacingYaw(float facing)
{
	// Down and to the right on screen, or down and to the left: a profile
	// shows, and its front.
	return (facing > 0.f) ? 1.25f : 0.3f;
}

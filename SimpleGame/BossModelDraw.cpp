#include "stdafx.h"
#include "TaintedPieceActor.h"
#include "KingPieceActor.h"
#include "GodPieceActor.h"
#include "PawnSoldierActor.h"
#include "ArenaStoneActor.h"
#include "BossModel.h"
#include "DrawList.h"
#include "Models.h"
#include "WorldGrid.h"
#include "Tuning.h"
#include <cmath>

// The boss pieces, the pawn soldiers and the rook's stones as models. Each
// returns false if its model is not there, and is drawn by hand instead.

namespace
{
	// Half a pedestal across, in metres: how far a toppling piece is raised so
	// that its foot's edge rests on the board instead of going through it.
	const float kFootReach = 0.8f;
	// How fast a tainted piece's shards drift round it, and the mark over a god
	// piece turns (radians a second).
	const float kShardTurn = 0.4f;
	const float kMarkTurn = 1.2f;
	// Turns a gold ward into a violet one: the dark's colour over the gold the
	// models are painted.
	const Palette::Color kVioletWard = { 0.58f, 0.40f, 2.6f };

	struct StoneMeshes
	{
		bool looked = false;
		int soldier = -1;
		int soldierCrack = -1;
		int pillar = -1;
		int broken = -1;
		int wall = -1;
	};

	const StoneMeshes& Stones()
	{
		static StoneMeshes meshes;
		if (!meshes.looked)
		{
			meshes.looked = true;
			meshes.soldier = Models::Find("Boss_PawnSoldier_Body");
			meshes.soldierCrack = Models::Find("Boss_PawnSoldier_Crack");
			meshes.pillar = Models::Find("Boss_Stone_Pillar");
			meshes.broken = Models::Find("Boss_Stone_PillarBroken");
			meshes.wall = Models::Find("Boss_Stone_Wall");
		}
		return meshes;
	}

	BossModel::Pose Standing(const Actor& actor, float x, float groundY)
	{
		BossModel::Pose pose;
		pose.worldX = actor.WorldX();
		pose.worldY = actor.WorldY();
		pose.x = x;
		pose.groundY = groundY;
		return pose;
	}
}

bool TaintedPieceActor::DrawModel(DrawList& out, float x, float groundY, int cracks, float pulse) const
{
	const BossModel::Meshes* meshes = BossModel::Get(ModelPiece());
	if (meshes == nullptr)
	{
		return false;
	}

	BossModel::Pose pose = Standing(*this, x, groundY);
	pose.scale = ModelScale() * Tuning::Model::kBossScale;
	float facing = m_Fallen ? m_FallFacing : Facing();
	pose.yaw = BossModel::FacingYaw(facing);
	pose.raise = Lift();
	if (m_Fallen)
	{
		// Tipped over toward the side of the screen it fell to, then rolled on.
		float angle, roll;
		Topple(angle, roll);
		float across = (cosf(pose.yaw) + sinf(pose.yaw)) * 0.7071f;
		float forward = (sinf(pose.yaw) - cosf(pose.yaw)) * 0.7071f;
		pose.roll = angle * facing * across;
		pose.pitch = angle * facing * forward;
		pose.raise += kFootReach * pose.scale * sinf(angle) * Tuning::Model::kPixelsPerMetreUp;
		pose.x += facing * roll;
	}

	for (int i = 0; i < BossModel::kBodyParts; i++)
	{
		BossModel::Set(out, meshes->body[i], pose);
	}
	BossModel::Set(out, meshes->band, pose);
	BossModel::Set(out, meshes->trim, pose);
	BossModel::Set(out, meshes->ash, pose);
	if (m_Fallen)
	{
		return true;
	}

	BossModel::Set(out, meshes->slit, pose);
	if (ModelCrowned())
	{
		BossModel::Set(out, meshes->crown, pose);
	}
	// The cracks, more of them the more it has been hurt; a whole piece has none.
	if (!m_Whole)
	{
		Palette::Color beat = { pulse, pulse, pulse };
		for (int i = 0; i < cracks && i < BossModel::kCrackMeshes; i++)
		{
			BossModel::Set(out, meshes->cracks[i], pose, 0.f, pulse, &beat);
		}
		BossModel::Set(out, meshes->shards, pose, Time() * kShardTurn);
	}
	return true;
}

bool KingPieceActor::DrawWardModel(DrawList& out, float x, float groundY) const
{
	const BossModel::Meshes* meshes = BossModel::Get(ModelPiece());
	if (meshes == nullptr || meshes->wardRing < 0)
	{
		return false;
	}
	BossModel::Pose pose = Standing(*this, x, groundY);
	pose.scale = Tuning::Model::kBossScale;
	pose.yaw = BossModel::FacingYaw(Facing());
	float glow = m_Light ? 1.f : 0.3f;
	BossModel::Set(out, meshes->wardRing, pose, 0.f, glow);
	if (m_Guarded)
	{
		BossModel::Set(out, meshes->guard, pose, Time() * kShardTurn, glow);
	}
	return true;
}

bool GodPieceActor::DrawModel(DrawList& out, float x, float groundY, Alignment ward) const
{
	const BossModel::Meshes* meshes = BossModel::Get((m_Kind == Kind::Rook) ? BossModel::GodRook : BossModel::GodKnight);
	if (meshes == nullptr)
	{
		return false;
	}
	bool light = (ward == Alignment::Light);
	const Palette::Color* tint = light ? nullptr : &kVioletWard;
	float glow = light ? 1.f : 0.3f;

	BossModel::Pose pose = Standing(*this, x, groundY);
	pose.scale = Tuning::Model::kBossScale;
	pose.yaw = BossModel::FacingYaw(Facing());

	// Its ward stays on the ground while it leaps.
	BossModel::Set(out, meshes->wardRing, pose, 0.f, glow, tint);

	out.SetFigure(true);
	if (HitFlash() > 0.f)
	{
		out.SetFlash(HitFlash() * 0.75f);
	}
	pose.raise = m_Lift;
	for (int i = 0; i < BossModel::kBodyParts; i++)
	{
		BossModel::Set(out, meshes->body[i], pose);
	}
	BossModel::Set(out, meshes->seams, pose, 0.f, glow, tint);
	out.SetFlash(0.f);
	out.SetFigure(false);
	BossModel::Set(out, meshes->mark, pose, Time() * kMarkTurn);
	return true;
}

bool PawnSoldierActor::DrawModel(DrawList& out, float x, float groundY, float bob) const
{
	const StoneMeshes& meshes = Stones();
	if (meshes.soldier < 0)
	{
		return false;
	}
	BossModel::Pose pose = Standing(*this, x, groundY);
	pose.scale = Tuning::Model::kBossScale;
	pose.raise = bob;

	out.SetFigure(true);
	if (m_HitFlash > 0.f)
	{
		out.SetFlash(m_HitFlash * 0.75f);
	}
	BossModel::Set(out, meshes.soldier, pose);
	BossModel::Set(out, meshes.soldierCrack, pose);
	out.SetFlash(0.f);
	out.SetFigure(false);
	return true;
}

bool ArenaStoneActor::DrawModel(DrawList& out, float x, float groundY, float standing) const
{
	const StoneMeshes& meshes = Stones();
	int mesh = m_Pillar ? (m_Broken ? meshes.broken : meshes.pillar) : meshes.wall;
	if (mesh < 0)
	{
		return false;
	}
	BossModel::Pose pose = Standing(*this, x, groundY);
	pose.scale = Tuning::Model::kBossScale;
	if (!m_Pillar)
	{
		// Pushing up out of the board and sinking back: what is under it is hidden.
		float min[3], max[3];
		Models::Bounds(mesh, min, max);
		pose.raise = -(1.f - standing) * max[1] * pose.scale * Tuning::Model::kPixelsPerMetreUp;
	}
	BossModel::Set(out, mesh, pose);
	return true;
}

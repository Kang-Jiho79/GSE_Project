#include "stdafx.h"
#include "HeroModel.h"
#include "Models.h"
#include "Palette.h"
#include "PlayerActorInternal.h"

// The hero as a model: each part set at its joint and tipped about it - legs
// and arms swinging with his stride, his upper body leaning and folding about
// the hip, the cloak trailing, his right hand carrying his form's weapon.
// Everything that was pixels of lean and reach in the hand-drawn version is
// turned into angles here.

namespace
{
	const float kPi = 3.14159265f;
	const float kHalfPi = 1.5707963f;
	// How fast the light's shards turn about his hand.
	const float kShardRate = 3.2f;

	struct V
	{
		float x, y, z;
	};

	// Where a point goes when tipped as the shader tips a model: pitch about
	// X (the top forward), then roll about Z (the top toward +X).
	V Tip(float pitch, float roll, const V& v)
	{
		float cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
		float y = v.y * cp - v.z * sp;
		float z = v.y * sp + v.z * cp;
		return { v.x * cr + y * sr, -v.x * sr + y * cr, z };
	}
}

bool PlayerActor::DrawModel(DrawList& out, const ActorContext& ctx, float x, float groundY, float depth,
	const BodyPose& pose) const
{
	if (!HeroModel::Ready())
	{
		return false;
	}

	namespace M = Tuning::Model;
	float scale = M::kHeroScale;

	// Which way he faces on the ground: his heading on screen, taken down onto it.
	float dirCol, dirRow;
	WorldGrid::InverseIso(cosf(m_Heading), sinf(m_Heading), dirCol, dirRow);
	float yaw = atan2f(dirCol, dirRow);
	float cy = cosf(yaw);
	float sy = sinf(yaw);

	float col0, row0;
	WorldGrid::InverseIso(WorldX(), WorldY(), col0, row0);

	// A part (or the weapon) set down at a point on his body, metres from his
	// feet, tipped about it. Returns where that point is on screen.
	auto place = [&](int mesh, const V& at, float pitch, float roll, float yawTurn, const Palette::Color* tint,
		float& screenX, float& screenY)
	{
		float mx = at.x * scale, my = at.y * scale, mz = at.z * scale;
		float dc = (mx * cy + mz * sy) / M::kMetresPerTile;
		float dr = (-mx * sy + mz * cy) / M::kMetresPerTile;
		float worldX, worldY;
		WorldGrid::IsoPosition(col0 + dc, row0 + dr, worldX, worldY);
		screenX = x + (dc - dr) * WorldGrid::kTileWidth * 0.5f;
		screenY = groundY - (dc + dr) * WorldGrid::kTileHeight * 0.5f + my * M::kPixelsPerMetreUp;
		out.AddMesh(mesh, worldX, worldY, screenX, screenY, yaw + yawTurn, scale, 1.f, tint, pitch, roll, my);
	};

	// His upper body leans about the hip: the pixels of lean it had, on
	// screen, become a lean along the way he faces and one across it; folding
	// down (a roll, a fall) tips it forward and sinks it.
	const float kLeanHeight = 1.1f;
	float leanTiles = pose.lean / WorldGrid::kTileWidth;
	float leanCol = leanTiles * M::kMetresPerTile;
	float leanRow = -leanTiles * M::kMetresPerTile;
	float forward = leanCol * sy + leanRow * cy;
	float across = leanCol * cy - leanRow * sy;
	float fold = 1.f - pose.squash;
	float upPitch = atanf(forward / kLeanHeight) + fold * M::kFoldPitch;
	float upRoll = atanf(across / kLeanHeight);
	float drop = fold * M::kFoldDrop;
	float rise = pose.bob / M::kPixelsPerMetreUp - drop;

	V hip;
	HeroModel::Joint(HeroModel::Torso, hip.x, hip.y, hip.z);
	// A joint of the upper body, carried with it as it leans.
	auto upper = [&](HeroModel::Part part)
	{
		V joint;
		HeroModel::Joint(part, joint.x, joint.y, joint.z);
		V offset = Tip(upPitch, upRoll, { joint.x - hip.x, joint.y - hip.y, joint.z - hip.z });
		return V{ hip.x + offset.x, hip.y + offset.y + rise, hip.z + offset.z };
	};

	float sx, sy2;
	float stride = pose.swing / kStrideSwing;

	// Legs stay planted and swing from the hip.
	{
		V joint;
		HeroModel::Joint(HeroModel::LegL, joint.x, joint.y, joint.z);
		place(HeroModel::Mesh(HeroModel::LegL), joint, -stride * M::kLegSwing, 0.f, 0.f, nullptr, sx, sy2);
		HeroModel::Joint(HeroModel::LegR, joint.x, joint.y, joint.z);
		place(HeroModel::Mesh(HeroModel::LegR), joint, stride * M::kLegSwing, 0.f, 0.f, nullptr, sx, sy2);
	}

	// The body, hood and scarf lean together.
	place(HeroModel::Mesh(HeroModel::Torso), upper(HeroModel::Torso), upPitch, upRoll, 0.f, nullptr, sx, sy2);
	place(HeroModel::Mesh(HeroModel::Scarf), upper(HeroModel::Scarf), upPitch, upRoll, 0.f, nullptr, sx, sy2);
	place(HeroModel::Mesh(HeroModel::Hood), upper(HeroModel::Hood), upPitch, upRoll, 0.f, nullptr, sx, sy2);

	// The cloak trails behind as he walks and stirs a little when he stands;
	// the two halves of its hem are as bright as the power that leads.
	float cloakTrail = m_Moving ? (M::kCloakTrail + sinf(m_WalkPhase * 2.f) * M::kCloakFlutter)
		: sinf(m_Time * 1.3f) * 0.03f;
	float lightStrength = Clamp(0.5f + ctx.status->BalanceRatio() * 0.5f, 0.f, 1.f);
	float darkStrength = 1.f - lightStrength;
	float hemAsh = ctx.status->ashUnlocked ? 1.f : ctx.status->WarningLevel();
	float darkBright = (0.4f + 0.8f * darkStrength) * (1.f - 0.6f * hemAsh);
	float lightBright = (0.4f + 0.8f * lightStrength) * (1.f - 0.6f * hemAsh);
	Palette::Color darkTint = { darkBright, darkBright, darkBright };
	Palette::Color lightTint = { lightBright, lightBright, lightBright };
	place(HeroModel::Mesh(HeroModel::Cloak), upper(HeroModel::Cloak), upPitch + cloakTrail, upRoll, 0.f, nullptr, sx, sy2);
	place(HeroModel::Mesh(HeroModel::HemDark), upper(HeroModel::HemDark), upPitch + cloakTrail, upRoll, 0.f, &darkTint,
		sx, sy2);
	place(HeroModel::Mesh(HeroModel::HemLight), upper(HeroModel::HemLight), upPitch + cloakTrail, upRoll, 0.f, &lightTint,
		sx, sy2);

	// Arms: swinging against the legs, or thrown out as he fights - the
	// farther the hand was reached, the higher the arm is lifted.
	float rightReach = sqrtf(pose.rightReachX * pose.rightReachX + pose.rightReachY * pose.rightReachY);
	float leftReach = sqrtf(pose.leftReachX * pose.leftReachX + pose.leftReachY * pose.leftReachY);
	float rightArmPitch = upPitch + stride * M::kArmSwing - rightReach * M::kArmReach;
	float leftArmPitch = upPitch - stride * M::kArmSwing - leftReach * M::kArmReach;
	if (m_DarkMoves.IsPlanting())
	{
		// Both hands down on the sword driven into the ground.
		rightArmPitch = upPitch - 0.9f;
		leftArmPitch = upPitch - 0.9f;
	}
	float rightArmRoll = upRoll - M::kArmHang;
	float leftArmRoll = upRoll + M::kArmHang;
	place(HeroModel::Mesh(HeroModel::ArmL), upper(HeroModel::ArmL), leftArmPitch, leftArmRoll, 0.f, nullptr, sx, sy2);
	V shoulder = upper(HeroModel::ArmR);
	place(HeroModel::Mesh(HeroModel::ArmR), shoulder, rightArmPitch, rightArmRoll, 0.f, nullptr, sx, sy2);

	// His right hand, and what his form puts in it.
	V grip;
	HeroModel::Grip(grip.x, grip.y, grip.z);
	V handOffset = Tip(rightArmPitch, rightArmRoll, grip);
	V hand = { shoulder.x + handOffset.x, shoulder.y + handOffset.y, shoulder.z + handOffset.z };

	int form = (int)ctx.status->form;
	float weaponPitch = 0.3f;
	float weaponRoll = 0.f;
	float weaponTurn = 0.f;

	float ease = 1.f - (1.f - pose.act) * (1.f - pose.act) * (1.f - pose.act);
	bool acting = (m_Action != Action::None && ctx.status->health > 0.f);
	switch (ctx.status->form)
	{
	case Form::Light:
	{
		// Shards and an orb turning about the hand.
		weaponPitch = 0.f;
		weaponTurn = m_Time * kShardRate;
		break;
	}
	case Form::Dark:
	{
		weaponPitch = 0.35f;
		if (m_DarkMoves.IsPlanting())
		{
			weaponPitch = kPi * 0.95f;
		}
		else if (acting)
		{
			// The blade laid out along the cut: from one side of where he aimed
			// to the other, the last cut coming down from overhead.
			if (m_Action == Action::Slash)
			{
				weaponPitch = kHalfPi;
				weaponTurn = m_SlashSide * (1.1f - 2.2f * ease);
			}
			else if (m_Action == Action::Sweep)
			{
				weaponPitch = kHalfPi;
				weaponTurn = m_SlashSide * (1.9f - 3.8f * ease);
			}
			else if (m_Action == Action::Finisher)
			{
				weaponPitch = -0.3f + (kHalfPi + 0.3f) * ease;
			}
			else if (m_Action == Action::Thrust)
			{
				weaponPitch = kHalfPi;
			}
		}
		break;
	}
	default:
	{
		weaponPitch = 0.25f;
		if (acting)
		{
			if (m_Action == Action::Slash)
			{
				weaponPitch = kHalfPi;
				weaponTurn = m_SlashSide * (1.3f - 2.6f * ease);
			}
			else if (m_Action == Action::Sweep)
			{
				weaponPitch = kHalfPi;
				weaponTurn = m_SlashSide * (2.f - 4.f * ease);
			}
			else if (m_Action == Action::Finisher)
			{
				weaponPitch = -0.3f + (kHalfPi + 0.3f) * ease;
			}
			else if (m_Action == Action::Thrust)
			{
				weaponPitch = kHalfPi;
			}
			else if (m_Action == Action::Spin)
			{
				weaponPitch = kHalfPi;
				weaponTurn = m_SlashSide * kTwoPi * ease;
			}
			else if (m_Action == Action::Guard)
			{
				// Held across him.
				weaponPitch = 0.3f;
				weaponRoll = (m_ActionX >= 0.f) ? -1.2f : 1.2f;
			}
		}
		break;
	}
	}

	float handX, handY;
	place(HeroModel::Weapon(form), hand, weaponPitch, weaponRoll, weaponTurn, nullptr, handX, handY);

	// The light flares in the hand as it is thrown.
	if (ctx.status->form == Form::Light
		&& (m_Action == Action::Cast || m_Action == Action::Beam || m_Action == Action::Call))
	{
		float goldR, goldG, goldB;
		AlignmentColor::Core(Alignment::Light, goldR, goldG, goldB);
		float flare = (m_Action == Action::Cast) ? pose.swell : pose.hold;
		out.SetFigure(false);
		out.SetGlow(1.f);
		out.AddGlow(depth + 0.06f, handX, handY, 18.f * flare, goldR, goldG, goldB, flare);
		out.SetGlow(0.f);
		out.SetFigure(true);
	}
	return true;
}

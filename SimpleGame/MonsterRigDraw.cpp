#include "stdafx.h"
#include "MonsterRig.h"
#include "DrawList.h"
#include "WorldGrid.h"
#include "Alignment.h"
#include "Tuning.h"
#include <cmath>

// A monster's body posed: legs swinging with its gait, its upper body tipped
// into its blows, arms and weapons turned through the windup and the strike.
// What each kind does matches its hand-drawn body.

namespace
{
	using MonsterRig::Point;
	using MonsterModels::Pose;

	float Lerp(float from, float to, float t)
	{
		return from + (to - from) * t;
	}

	float Smooth(float t)
	{
		return t * t * (3.f - 2.f * t);
	}

	// Where a point goes when tipped as the shader tips a model: pitch about
	// X (the top forward), then roll about Z (the top toward +X).
	Point Tip(float pitch, float roll, const Point& v)
	{
		float cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
		float y = v.y * cp - v.z * sp;
		float z = v.y * sp + v.z * cp;
		return { v.x * cr + y * sr, -v.x * sr + y * cr, z };
	}

	// One body being set down this frame.
	struct Body
	{
		DrawList& out;
		const Pose& pose;
		MonsterRig::Kind kind;
		float yaw;
		float col, row;   // the tile under it
		float rise = 0.f; // metres its upper body is lifted: bobbing, floating
		float pitch = 0.f; // its upper body's tip forward

		Body(DrawList& list, const Pose& p, MonsterRig::Kind k)
			: out(list)
			, pose(p)
			, kind(k)
		{
			yaw = atan2f(p.faceCol, p.faceRow);
			WorldGrid::InverseIso(p.worldX, p.worldY, col, row);
		}

		// Where a point on the body is on screen, and the ground under it.
		void Project(const Point& at, float& worldX, float& worldY, float& screenX, float& screenY) const
		{
			float scale = Tuning::Model::kMonsterScale;
			float mx = at.x * scale, my = at.y * scale, mz = at.z * scale;
			float dc = (mx * cosf(yaw) + mz * sinf(yaw)) / Tuning::Model::kMetresPerTile;
			float dr = (-mx * sinf(yaw) + mz * cosf(yaw)) / Tuning::Model::kMetresPerTile;
			WorldGrid::IsoPosition(col + dc, row + dr, worldX, worldY);
			screenX = pose.x + (dc - dr) * WorldGrid::kTileWidth * 0.5f;
			screenY = pose.groundY - (dc + dr) * WorldGrid::kTileHeight * 0.5f + my * Tuning::Model::kPixelsPerMetreUp;
		}

		void Set(MonsterRig::Part part, const Point& at, float tipPitch, float tipRoll = 0.f, float turn = 0.f,
			float size = 1.f)
		{
			float worldX, worldY, screenX, screenY;
			Project(at, worldX, worldY, screenX, screenY);
			out.AddMesh(MonsterRig::Mesh(kind, part), worldX, worldY, screenX, screenY, yaw + turn,
				Tuning::Model::kMonsterScale * size, 1.f, nullptr, tipPitch, tipRoll,
				at.y * Tuning::Model::kMonsterScale);
		}

		// A point of the upper body, carried with it as it tips about the hip.
		Point Upper(const Point& point) const
		{
			Point hip = MonsterRig::Joint(kind, MonsterRig::Torso);
			Point offset = Tip(pitch, 0.f, { point.x - hip.x, point.y - hip.y, point.z - hip.z });
			return { hip.x + offset.x, hip.y + offset.y + rise, hip.z + offset.z };
		}

		// A part of the upper body at its own joint.
		void SetUpper(MonsterRig::Part part, float tipPitch)
		{
			Set(part, Upper(MonsterRig::Joint(kind, part)), tipPitch);
		}

		// Where a hand is with its arm turned by this much.
		Point Hand(bool left, float armPitch) const
		{
			Point joint = MonsterRig::Joint(kind, left ? MonsterRig::ArmL : MonsterRig::ArmR);
			Point grip = MonsterRig::Grip(kind, left);
			Point shoulder = Upper(joint);
			Point offset = Tip(armPitch, 0.f, { grip.x - joint.x, grip.y - joint.y, grip.z - joint.z });
			return { shoulder.x + offset.x, shoulder.y + offset.y, shoulder.z + offset.z };
		}

		void Shade(float width)
		{
			out.SetGround(true);
			out.AddShadow(pose.depth, pose.x, pose.groundY, width, width * 0.5f);
			out.SetGround(false);
		}

		// The light a mage gathers at a point on its body.
		void Gather(const Point& at, Alignment alignment, float charge, float base, float grow)
		{
			float worldX, worldY, screenX, screenY;
			Project(at, worldX, worldY, screenX, screenY);
			float r, g, b;
			AlignmentColor::Glow(alignment, r, g, b);
			out.SetFigure(false);
			out.AddGlow(pose.depth + 0.06f, screenX, screenY, base + grow * charge, r, g, b, 0.3f + 0.6f * charge);
			out.SetFigure(true);
		}
	};

	void Legs(Body& body, float swing)
	{
		body.Set(MonsterRig::LegR, MonsterRig::Joint(body.kind, MonsterRig::LegR), swing);
		body.Set(MonsterRig::LegL, MonsterRig::Joint(body.kind, MonsterRig::LegL), -swing);
	}

	void PoseLightKnight(Body& body)
	{
		const Pose& pose = body.pose;
		float step = pose.moving ? sinf(pose.gait) : 0.f;
		body.rise = pose.moving ? fabsf(step) * 0.04f : sinf(pose.time * 2.f) * 0.012f;
		// Rocks back while gathering the blow, then throws its weight into it.
		body.pitch = -pose.windup * 0.15f + pose.strike * 0.3f;

		body.Shade(34.f);
		body.out.SetFigure(true);
		Legs(body, step * 0.45f);
		body.SetUpper(MonsterRig::Torso, body.pitch);
		body.SetUpper(MonsterRig::Head, body.pitch);

		// The sword arm: raised high and back to gather, brought down forward.
		float arm = body.pitch - step * 0.2f;
		float blade = 2.f;
		if (pose.windup > 0.f)
		{
			arm = Lerp(arm, -3.2f, Smooth(pose.windup));
			blade = Lerp(blade, -0.7f, Smooth(pose.windup));
		}
		else if (pose.strike > 0.f)
		{
			arm = Lerp(arm, -0.9f, pose.strike);
			blade = Lerp(blade, 1.9f, pose.strike);
		}
		body.SetUpper(MonsterRig::ArmR, arm);
		body.Set(MonsterRig::WeaponR, body.Hand(false, arm), blade);

		// The shield, held upright toward what it fights.
		body.SetUpper(MonsterRig::ArmL, body.pitch - 0.2f);
		body.SetUpper(MonsterRig::Shield, body.pitch);

		// The halo it still wears, turning slowly over its helm.
		body.Set(MonsterRig::Halo, body.Upper(MonsterRig::Joint(body.kind, MonsterRig::Halo)), 0.f, 0.f,
			pose.time * 0.5f);
	}

	void PoseDarkKnight(Body& body)
	{
		const Pose& pose = body.pose;
		float step = pose.moving ? sinf(pose.gait * 1.2f) : 0.f;
		body.rise = pose.moving ? fabsf(step) * 0.05f : sinf(pose.time * 3.f) * 0.015f;
		// Always hunched; more while gathering, flat out in a charge.
		body.pitch = pose.windup * 0.15f + pose.strike * 0.25f + (pose.charging ? 0.5f : 0.f);

		body.Shade(36.f);
		body.out.SetFigure(true);
		Legs(body, step * 0.5f);
		body.SetUpper(MonsterRig::Torso, body.pitch);
		body.SetUpper(MonsterRig::Head, body.pitch);

		// Two blades: trailing low behind at rest, swept up and back while it
		// gathers, carved forward as the blow lands, dragged behind in a charge.
		for (int side = 0; side < 2; side++)
		{
			bool left = (side == 1);
			float arm = body.pitch + step * (left ? 0.25f : -0.25f);
			float blade = -2.f;
			if (pose.charging)
			{
				arm = body.pitch + 0.9f;
				blade = -1.8f;
			}
			else if (pose.windup > 0.f)
			{
				arm = Lerp(arm, 0.9f, Smooth(pose.windup));
				blade = Lerp(blade, -0.4f, Smooth(pose.windup));
			}
			else if (pose.strike > 0.f)
			{
				arm = Lerp(arm, -1.4f, pose.strike);
				blade = Lerp(blade, 1.7f, pose.strike);
			}
			body.SetUpper(left ? MonsterRig::ArmL : MonsterRig::ArmR, arm);
			body.Set(left ? MonsterRig::WeaponL : MonsterRig::WeaponR, body.Hand(left, arm), blade);
		}
	}

	void PoseLightMage(Body& body, float charge)
	{
		const Pose& pose = body.pose;
		// It glides rather than walks; the robe hides any stride.
		float glide = pose.moving ? fabsf(sinf(pose.gait)) * 0.03f : sinf(pose.time * 1.6f) * 0.015f;
		body.rise = glide;
		body.pitch = pose.windup * 0.1f + pose.strike * 0.15f;

		body.Shade(26.f);
		body.out.SetFigure(true);
		body.Set(MonsterRig::Robe, MonsterRig::Joint(body.kind, MonsterRig::Robe), 0.f);
		body.SetUpper(MonsterRig::Torso, body.pitch);
		body.SetUpper(MonsterRig::Head, body.pitch);

		float arm = body.pitch - pose.windup * 0.3f;
		body.SetUpper(MonsterRig::ArmR, arm);
		body.SetUpper(MonsterRig::ArmL, body.pitch - pose.windup * 1.f - pose.strike * 0.6f);

		// While it chants the staff tips forward and the orb at its head
		// swells with light.
		float staff = Smooth(pose.windup) * 0.45f + pose.strike * 0.35f;
		Point hand = body.Hand(false, arm);
		body.Set(MonsterRig::WeaponR, hand, staff);
		Point head = Tip(staff, 0.f, { 0.f, 1.32f, 0.f });
		body.Gather({ hand.x + head.x, hand.y + head.y, hand.z + head.z }, Alignment::Light, charge, 10.f, 14.f);
	}

	void PoseDarkMage(Body& body, float charge)
	{
		const Pose& pose = body.pose;
		// It hangs off the ground, drifting, its hem trailing.
		body.rise = sinf(pose.time * 2.2f) * 0.08f;
		body.pitch = pose.windup * 0.12f + pose.strike * 0.12f;

		// A smaller, fainter shadow, since it is not standing on it.
		body.Shade(22.f);
		body.out.SetFigure(true);
		body.SetUpper(MonsterRig::Hem, sinf(pose.time * 3.1f) * 0.12f);
		body.SetUpper(MonsterRig::Robe, body.pitch);
		body.SetUpper(MonsterRig::Torso, body.pitch);
		body.SetUpper(MonsterRig::Head, body.pitch);
		float arm = body.pitch - pose.windup * 0.25f;
		body.SetUpper(MonsterRig::ArmR, arm);
		body.SetUpper(MonsterRig::ArmL, arm);

		// The orb between its hands: a faint ember, swelling with the spell.
		Point orb = body.Upper(MonsterRig::Joint(body.kind, MonsterRig::WeaponR));
		body.Set(MonsterRig::WeaponR, orb, 0.f, 0.f, pose.time * 1.5f, 1.f + charge * 0.9f);
		body.Gather(orb, Alignment::Dark, charge, 10.f, 16.f);
	}
}

bool MonsterRig::Draw(DrawList& out, Kind kind, const MonsterModels::Pose& pose)
{
	if (!Ready(kind))
	{
		return false;
	}

	Body body(out, pose, kind);
	float charge = pose.windup + pose.strike;
	charge = (charge > 1.f) ? 1.f : charge;
	switch (kind)
	{
	case MonsterRig::LightKnight:
	{
		PoseLightKnight(body);
		break;
	}
	case MonsterRig::DarkKnight:
	{
		PoseDarkKnight(body);
		break;
	}
	case MonsterRig::LightMage:
	{
		PoseLightMage(body, charge);
		break;
	}
	default:
	{
		PoseDarkMage(body, charge);
		break;
	}
	}
	out.SetFigure(false);
	return true;
}

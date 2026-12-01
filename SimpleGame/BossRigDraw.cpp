#include "stdafx.h"
#include "BossRig.h"
#include "DrawList.h"
#include "Models.h"
#include "WorldGrid.h"
#include "Alignment.h"
#include "Palette.h"
#include "Tuning.h"
#include <cmath>

// The bosses posed: what their hand-drawn bodies did with pixels, done with
// angles at their joints. Pitch tips a part's top forward, so an arm hanging
// from its shoulder is raised forward by a negative pitch.

namespace
{
	using BossRig::Move;
	using BossRig::Point;
	using BossRig::Pose;

	const float kHalfPi = 1.5707963f;
	// How far a king sinks onto one knee, and Kinis as he falls (metres).
	const float kKingKneel = 0.4f;
	const float kKinisKneel = 0.45f;

	float Lerp(float from, float to, float t)
	{
		return from + (to - from) * t;
	}

	float Smooth(float t)
	{
		return t * t * (3.f - 2.f * t);
	}

	// Where a point goes when tipped as the shader tips a model.
	Point Tip(float pitch, float roll, const Point& v)
	{
		float cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
		float y = v.y * cp - v.z * sp;
		float z = v.y * sp + v.z * cp;
		return { v.x * cr + y * sr, -v.x * sr + y * cr, z };
	}

	Point Add(const Point& a, const Point& b)
	{
		return { a.x + b.x, a.y + b.y, a.z + b.z };
	}

	Point Subtract(const Point& a, const Point& b)
	{
		return { a.x - b.x, a.y - b.y, a.z - b.z };
	}

	struct Meshes
	{
		bool looked = false;
		int lamp = -1;
		int snare = -1;
		int shadeBody = -1;
		int shadeEyes = -1;
		int shadeBlade = -1;
	};

	const Meshes& Props()
	{
		static Meshes meshes;
		if (!meshes.looked)
		{
			meshes.looked = true;
			meshes.lamp = Models::Find("Boss_WitnessLamp");
			meshes.snare = Models::Find("Boss_Snare");
			meshes.shadeBody = Models::Find("Boss_Shade_Body");
			meshes.shadeEyes = Models::Find("Boss_Shade_Eyes");
			meshes.shadeBlade = Models::Find("Boss_Shade_Blade");
		}
		return meshes;
	}

	// Something being set down this frame.
	struct Body
	{
		DrawList& out;
		const Pose& pose;
		BossRig::Kind kind = BossRig::Lucius;
		float scale;
		float yaw;
		float col, row;
		float pitch = 0.f; // the upper body's tip forward, about the hip
		float roll = 0.f;
		float drop = 0.f;  // metres the upper body is let down
		float rise = 0.f;  // and lifted: breathing, walking

		Body(DrawList& list, const Pose& p)
			: out(list)
			, pose(p)
		{
			scale = p.scale * Tuning::Model::kBossScale;
			yaw = atan2f(p.faceCol, p.faceRow);
			WorldGrid::InverseIso(p.worldX, p.worldY, col, row);
		}

		void Project(const Point& at, float& worldX, float& worldY, float& screenX, float& screenY) const
		{
			float mx = at.x * scale, my = at.y * scale, mz = at.z * scale;
			float dc = (mx * cosf(yaw) + mz * sinf(yaw)) / Tuning::Model::kMetresPerTile;
			float dr = (-mx * sinf(yaw) + mz * cosf(yaw)) / Tuning::Model::kMetresPerTile;
			WorldGrid::IsoPosition(col + dc, row + dr, worldX, worldY);
			screenX = pose.x + (dc - dr) * WorldGrid::kTileWidth * 0.5f;
			screenY = pose.groundY - (dc + dr) * WorldGrid::kTileHeight * 0.5f + my * Tuning::Model::kPixelsPerMetreUp;
		}

		void SetMesh(int mesh, const Point& at, float tipPitch = 0.f, float tipRoll = 0.f, float turn = 0.f,
			float size = 1.f, float glow = 1.f, const Palette::Color* tint = nullptr) const
		{
			float worldX, worldY, screenX, screenY;
			Project(at, worldX, worldY, screenX, screenY);
			out.AddMesh(mesh, worldX, worldY, screenX, screenY, yaw + turn, scale * size, glow, tint, tipPitch, tipRoll,
				at.y * scale);
		}

		void Set(BossRig::Part part, const Point& at, float tipPitch = 0.f, float tipRoll = 0.f, float turn = 0.f,
			float size = 1.f, float glow = 1.f, const Palette::Color* tint = nullptr) const
		{
			SetMesh(BossRig::Mesh(kind, part), at, tipPitch, tipRoll, turn, size, glow, tint);
		}

		Point JointOf(BossRig::Part part) const
		{
			return BossRig::Joint(kind, part);
		}

		// A point of the upper body, carried with it as it tips about the hip.
		Point Upper(const Point& point) const
		{
			Point hip = JointOf(BossRig::Torso);
			Point moved = Add(hip, Tip(pitch, roll, Subtract(point, hip)));
			moved.y += rise - drop;
			return moved;
		}

		void SetUpper(BossRig::Part part, float tipPitch, float tipRoll = 0.f) const
		{
			Set(part, Upper(JointOf(part)), tipPitch, tipRoll);
		}

		// The right hand, with its arm turned by this much.
		Point Hand(float armPitch) const
		{
			Point joint = JointOf(BossRig::ArmR);
			return Add(Upper(joint), Tip(armPitch, 0.f, Subtract(BossRig::Grip(kind), joint)));
		}

		void Shade(float width) const
		{
			out.SetGround(true);
			out.AddShadow(pose.depth, pose.x, pose.groundY, width, width * 0.5f);
			out.SetGround(false);
		}

		// The light gathered at a point on it.
		void Gather(const Point& at, float r, float g, float b, float radius, float strength) const
		{
			float worldX, worldY, screenX, screenY;
			Project(at, worldX, worldY, screenX, screenY);
			out.SetFigure(false);
			out.SetGlow(1.f);
			out.AddGlow(pose.depth + 0.1f, screenX, screenY, radius, r, g, b, strength);
			out.SetGlow(0.f);
			out.SetFigure(true);
		}

		// One leg: its thigh from the hip, its shin from wherever the knee is.
		void Leg(BossRig::Part thigh, BossRig::Part shin, float thighPitch, float shinPitch) const
		{
			Point hip = JointOf(thigh);
			Point knee = Subtract(JointOf(shin), hip);
			hip.y -= drop;
			Set(thigh, hip, thighPitch);
			Set(shin, Add(hip, Tip(thighPitch, 0.f, knee)), shinPitch);
		}

		// A king's two legs: striding, bent as he crouches, and down on one
		// knee as he yields - the left knee to the floor, the right foot set
		// forward.
		void KingLegs(float crouch) const
		{
			float step = pose.moving ? sinf(pose.gait) * 0.4f : 0.f;
			float bend = crouch * 1.6f;
			float k = Smooth(pose.kneel);
			Leg(BossRig::ThighR, BossRig::ShinR, Lerp(step - bend, -1.3f, k), Lerp(step * 0.5f + bend, 0.f, k));
			Leg(BossRig::ThighL, BossRig::ShinL, Lerp(-step - bend, 0.1f, k), Lerp(-step * 0.5f + bend, 1.5f, k));
		}
	};

	void PoseLucius(Body& body)
	{
		const Pose& pose = body.pose;
		float step = pose.moving ? sinf(pose.gait) : 0.f;
		float w = Smooth(pose.windup);
		body.rise = pose.moving ? fabsf(step) * 0.05f : sinf(pose.time * 1.8f) * 0.02f;
		body.pitch = -pose.windup * 0.12f + pose.strike * 0.2f;
		if (pose.reeling)
		{
			body.pitch = -0.25f + sinf(pose.time * 18.f) * 0.06f;
		}
		body.drop = pose.kneel * kKingKneel;

		if (pose.shadow)
		{
			body.Shade(48.f);
		}
		body.out.SetFigure(true);
		body.KingLegs(0.f);

		// The skirt of plates and the mantle, then the breastplate and its sun.
		body.Set(BossRig::Skirt, body.Upper(body.JointOf(BossRig::Skirt)), body.pitch * 0.4f);
		float trail = (pose.moving ? 0.18f + sinf(pose.gait * 2.f) * 0.05f : 0.f) + pose.kneel * 0.35f;
		body.SetUpper(BossRig::Mantle, body.pitch + trail);
		body.SetUpper(BossRig::Torso, body.pitch);
		body.SetUpper(BossRig::Sun, body.pitch);
		// The head bowed when he kneels.
		float bow = body.pitch + pose.kneel * 0.35f;
		body.SetUpper(BossRig::Head, bow);
		body.SetUpper(BossRig::Crown, bow);
		body.Set(BossRig::Halo, body.Upper(body.JointOf(BossRig::Halo)), 0.f, 0.f, pose.time * 0.4f);

		// The spear: upright at his side, drawn back to throw, raised for
		// judgment, planted as he kneels.
		float arm = body.pitch - 0.15f - step * 0.15f;
		float spear = 0.f;
		if (pose.kneel > 0.f)
		{
			arm = -0.5f * pose.kneel;
		}
		else if (pose.move == Move::Volley)
		{
			arm = Lerp(arm, 0.9f, w);
			spear = Lerp(0.f, kHalfPi, w);
		}
		else if (pose.move == Move::Throwing)
		{
			arm = -1.4f;
			spear = 1.35f;
		}
		else if (pose.move == Move::Judgment)
		{
			arm = Lerp(arm, -2.9f, w);
		}
		else if (pose.move == Move::Greet)
		{
			arm = Lerp(arm, -1.35f, w);
		}
		body.SetUpper(BossRig::ArmR, arm);
		body.SetUpper(BossRig::ArmL, body.pitch + step * 0.2f);
		if (pose.move != Move::Greet)
		{
			body.Set(BossRig::Weapon, body.Hand(arm), spear);
		}
	}

	void PoseNoctis(Body& body)
	{
		const Pose& pose = body.pose;
		float step = pose.moving ? sinf(pose.gait) : 0.f;
		float w = Smooth(pose.windup);
		bool lunging = (pose.move == Move::Lunging);
		float crouch = lunging ? 0.2f : ((pose.move == Move::Counter) ? 0.12f : 0.f);
		body.rise = pose.moving ? fabsf(step) * 0.04f : sinf(pose.time * 1.4f) * 0.018f;
		body.pitch = (lunging ? 0.35f : 0.f) - pose.windup * 0.1f + pose.strike * 0.2f;
		body.drop = crouch + pose.kneel * kKingKneel;

		if (pose.shadow)
		{
			body.Shade(44.f);
		}
		body.out.SetFigure(true);
		body.KingLegs(crouch);

		float trail = (pose.moving || lunging ? 0.22f + sinf(pose.gait * 2.f) * 0.06f : 0.f) + pose.kneel * 0.35f;
		body.SetUpper(BossRig::Mantle, body.pitch + trail);
		body.SetUpper(BossRig::Torso, body.pitch);
		float bow = body.pitch + pose.kneel * 0.35f;
		body.SetUpper(BossRig::Head, bow);
		body.SetUpper(BossRig::Crown, bow);

		// The curved blade: low at his side, drawn back to cut, level across
		// him in the stance, swept through after a blow, laid on the floor
		// before him as he kneels.
		float arm = body.pitch - 0.1f - step * 0.15f;
		float blade = 2.1f;
		float across = 0.f;
		if (pose.kneel > 0.f)
		{
			arm = -0.9f * pose.kneel;
			blade = Lerp(blade, kHalfPi, pose.kneel);
		}
		else if (pose.move == Move::Counter)
		{
			arm = -0.9f;
			blade = 0.f;
			across = -kHalfPi;
		}
		else if (pose.move == Move::Cut || (lunging && pose.windup > 0.f))
		{
			arm = Lerp(arm, 0.9f, w);
			blade = Lerp(blade, -0.5f, w);
		}
		else if (pose.strike > 0.f)
		{
			arm = Lerp(arm, -1.4f, pose.strike);
			blade = Lerp(blade, 1.7f, pose.strike);
		}
		if (pose.move == Move::Greet)
		{
			arm = Lerp(-0.1f, -1.35f, w);
		}
		body.SetUpper(BossRig::ArmR, arm);
		if (pose.move != Move::Greet)
		{
			body.Set(BossRig::Weapon, body.Hand(arm), blade, across);
		}

		// The off hand, raised and cupping a darkness while he works something.
		bool casting = (pose.move == Move::Casting);
		float offArm = casting ? Lerp(0.f, -2.4f, w) : body.pitch + step * 0.2f;
		body.SetUpper(BossRig::ArmL, offArm);
		if (casting)
		{
			Point orb = body.Upper(body.JointOf(BossRig::Orb));
			body.Set(BossRig::Orb, orb, 0.f, 0.f, pose.time * 2.f, 0.5f + pose.windup);
			float r, g, b;
			AlignmentColor::Glow(Alignment::Dark, r, g, b);
			body.Gather(orb, r, g, b, 24.f * pose.windup, pose.windup);
		}
	}

	void PoseKinis(Body& body)
	{
		const Pose& pose = body.pose;
		float k = pose.kneel;
		float w = Smooth(pose.windup);
		body.rise = sinf(pose.time * 1.1f) * 0.02f;
		body.pitch = -pose.windup * 0.15f + pose.strike * 0.3f + k * 0.2f;
		body.roll = pose.moving ? sinf(pose.time * 6.f) * 0.04f : sinf(pose.time * 0.7f) * 0.025f;
		body.drop = k * kKinisKneel;
		// Eyes and cracks dim as he falls.
		float dim = 1.f - k * 0.6f;
		float swell = (pose.move == Move::Ring) ? pose.windup * 0.25f : 0.f;

		if (pose.shadow)
		{
			body.Shade(36.f);
		}
		body.out.SetFigure(true);
		body.Set(BossRig::Pool, body.JointOf(BossRig::Pool), 0.f, 0.f, 0.f, 1.f + swell);
		body.Set(BossRig::Hem, body.JointOf(BossRig::Hem), 0.f, 0.f, 0.f, 1.f + swell);
		body.SetUpper(BossRig::Robe, body.pitch * 0.4f, body.roll);
		float beat = (0.8f + 0.2f * sinf(pose.time * 2.3f)) * dim + pose.windup * 0.4f;
		Palette::Color cracks = { beat, beat, beat };
		body.Set(BossRig::Cracks, body.Upper(body.JointOf(BossRig::Cracks)), body.pitch * 0.4f, body.roll, 0.f, 1.f,
			beat, &cracks);
		body.SetUpper(BossRig::Torso, body.pitch, body.roll);
		float shade = 1.f - k * 0.3f;
		Palette::Color head = { shade, shade, shade };
		body.Set(BossRig::Head, body.Upper(body.JointOf(BossRig::Head)), body.pitch + k * 0.35f, body.roll, 0.f, 1.f,
			dim, &head);

		bool lance = (pose.move == Move::Lance);
		float offArm = lance ? Lerp(0.f, -2.6f, w) : body.pitch;
		body.SetUpper(BossRig::ArmL, offArm);

		// A blade of the gray: held low, drawn back and swept across to cleave.
		bool fallen = (k > 0.f);
		float arm = body.pitch - 0.15f;
		float blade = 2.1f;
		float turn = 0.f;
		if (pose.move == Move::Cleave && pose.windup > 0.f)
		{
			arm = Lerp(arm, 0.9f, w);
			blade = Lerp(blade, -0.5f, w);
			turn = 0.8f * w;
		}
		else if (pose.move == Move::Cleave && pose.strike > 0.f)
		{
			arm = -1.2f;
			blade = kHalfPi;
			turn = Lerp(-1.f, 0.8f, pose.strike);
		}
		body.SetUpper(BossRig::ArmR, arm);
		if (fallen)
		{
			return;
		}
		body.Set(BossRig::Weapon, body.Hand(arm), blade, 0.f, turn);
		// The ring behind his head turning, and the shards drifting round him.
		body.Set(BossRig::Ring, body.Upper(body.JointOf(BossRig::Ring)), body.pitch, pose.time * 0.4f);
		body.Set(BossRig::Shards, body.JointOf(BossRig::Shards), 0.f, 0.f, pose.time * 0.5f);

		if (lance)
		{
			Point orb = body.Upper(body.JointOf(BossRig::Orb));
			body.Set(BossRig::Orb, orb, 0.f, 0.f, pose.time * 2.f, 0.4f + pose.windup);
			body.Gather(orb, Palette::kLightGlow.r, Palette::kLightGlow.g, Palette::kLightGlow.b,
				26.f * pose.windup, pose.windup);
		}
	}
}

void BossRig::FaceToward(Pose& pose, float targetX, float targetY)
{
	float dc, dr;
	WorldGrid::InverseIso(targetX - pose.worldX, targetY - pose.worldY, dc, dr);
	if (dc * dc + dr * dr > 0.0001f)
	{
		pose.faceCol = dc;
		pose.faceRow = dr;
	}
}

bool BossRig::Draw(DrawList& out, Kind kind, const Pose& pose)
{
	if (!Ready(kind))
	{
		return false;
	}
	Body body(out, pose);
	body.kind = kind;
	switch (kind)
	{
	case BossRig::Lucius:
	{
		PoseLucius(body);
		break;
	}
	case BossRig::Noctis:
	{
		PoseNoctis(body);
		break;
	}
	default:
	{
		PoseKinis(body);
		break;
	}
	}
	out.SetFigure(false);
	return true;
}

bool BossRig::DrawLamp(DrawList& out, const Pose& pose, float fade)
{
	int mesh = Props().lamp;
	if (mesh < 0)
	{
		return false;
	}
	Body body(out, pose);
	// Its model hangs at its height already; it bobs a little, turning.
	Palette::Color dim = { 0.35f + 0.65f * fade, 0.35f + 0.65f * fade, 0.35f + 0.65f * fade };
	body.SetMesh(mesh, { 0.f, sinf(pose.time * 2.f) * 0.05f, 0.f }, 0.f, 0.f, pose.time * 0.6f, 1.f, fade, &dim);
	return true;
}

bool BossRig::DrawSnare(DrawList& out, const Pose& pose, float risen)
{
	int mesh = Props().snare;
	if (mesh < 0)
	{
		return false;
	}
	float min[3], max[3];
	Models::Bounds(mesh, min, max);
	Body body(out, pose);
	// Pushed up from under the floor: what is still below it is not drawn.
	body.SetMesh(mesh, { 0.f, -(1.f - risen) * max[1], 0.f });
	return true;
}

bool BossRig::DrawShade(DrawList& out, const Pose& pose, float risen)
{
	const Meshes& meshes = Props();
	if (meshes.shadeBody < 0)
	{
		return false;
	}
	float min[3], max[3];
	Models::Bounds(meshes.shadeBody, min, max);
	Body body(out, pose);
	float sunk = -(1.f - risen) * max[1];
	float bob = pose.moving ? fabsf(sinf(pose.gait)) * 0.04f : 0.f;
	float lean = 0.1f - pose.windup * 0.25f;

	out.SetFigure(true);
	body.SetMesh(meshes.shadeBody, { 0.f, sunk + bob, 0.f }, lean);
	float flicker = 0.85f + 0.15f * sinf(pose.time * 23.f);
	body.SetMesh(meshes.shadeEyes, { 0.f, sunk + bob, 0.f }, lean, 0.f, 0.f, 1.f, flicker);
	// The curved blade at its side, drawn back to cut. Its hand's place is
	// the models' ("HandGrip" of the shade).
	float w = Smooth(pose.windup);
	body.SetMesh(meshes.shadeBlade, { 0.42f, 0.74f + sunk + bob + 0.4f * w, 0.12f - 0.4f * w }, Lerp(2.f, -0.6f, w));
	out.SetFigure(false);
	return true;
}

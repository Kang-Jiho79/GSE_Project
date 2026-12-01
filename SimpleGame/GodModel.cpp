#include "stdafx.h"
#include "GodModel.h"
#include "DrawList.h"
#include "Models.h"
#include "WorldGrid.h"
#include "Palette.h"
#include "Tuning.h"
#include <cmath>
#include <cstdio>

namespace
{
	// It faces down the screen, over its board.
	const float kYaw = 0.7853982f;
	// From Assets/Models/BossParts.json ("joints", "boneLengths"), metres.
	const float kHeadJoint = 7.1f;
	const float kMarkUp = 0.85f;     // the mark, from the head's joint
	const float kMarkOut = 1.18f;
	const float kShoulderOut = 2.85f;
	const float kShoulderUp = 5.05f;
	const float kWristInHand = 1.66f;
	const float kUpperArm = 2.583f;
	const float kForearm = 2.768f;
	// How far an elbow bends out, up and back from the line of its arm.
	const float kElbowOut = 1.4f;
	const float kElbowUp = 0.8f;
	const float kElbowBack = -0.6f;
	// How far it tips forward bowed or fallen, and its head further.
	const float kBowPitch = 0.35f;
	const float kHeadBow = 0.8f;
	const float kHeadRestsAt = 0.2f; // metres over the board, bowed
	const float kMarkSpin = 0.6f;
	const float kAuraSpin = 0.3f;
	const float kBodyShine = 0.08f;
	const float kCoreHang = 1.47f;
	const float kCoreBob = 0.1f;

	// Turn the models' gold ward into the dark's violet or the god's white.
	const Palette::Color kVioletWard = { 0.58f, 0.40f, 2.6f };
	const Palette::Color kWhiteWard = { 1.0f, 1.18f, 2.86f };

	struct V
	{
		float x, y, z;
	};

	V Add(const V& a, const V& b)
	{
		return { a.x + b.x, a.y + b.y, a.z + b.z };
	}

	V Mix(const V& a, const V& b, float t)
	{
		return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t };
	}

	// Where a point goes when tipped forward as the shader tips a model.
	V Pitched(float pitch, const V& v)
	{
		float c = cosf(pitch), s = sinf(pitch);
		return { v.x, v.y * c - v.z * s, v.y * s + v.z * c };
	}

	const Palette::Color* WardTint(Alignment ward)
	{
		if (ward == Alignment::Light)
		{
			return nullptr;
		}
		return (ward == Alignment::Dark) ? &kVioletWard : &kWhiteWard;
	}

	struct Meshes
	{
		int torso = -1;
		int muscles = -1;
		int head = -1;
		int mark = -1;
		int upper[2] = { -1, -1 };   // left, right
		int fore[2] = { -1, -1 };
		int hand[2] = { -1, -1 };
		int aura = -1;
		int plinth = -1;
		int ring = -1;
		int shard = -1;
		int heart = -1;
		int loneMark = -1;
		bool god = false;
		bool core = false;
	};

	Meshes s_Meshes;
}

void GodModel::Build()
{
	Meshes& m = s_Meshes;
	m.torso = Models::Find("Boss_God_Torso");
	m.muscles = Models::Find("Boss_God_Muscles");
	m.head = Models::Rebase("Boss_God_Head", "Boss_God_Head_Joint", 0.f, kHeadJoint, 0.f);
	m.mark = Models::Find("Boss_God_Mark");
	const char* const sides[2] = { "L", "R" };
	bool arms = true;
	for (int i = 0; i < 2; i++)
	{
		char name[64];
		snprintf(name, sizeof(name), "Boss_God_UpperArm%s", sides[i]);
		m.upper[i] = Models::Find(name);
		snprintf(name, sizeof(name), "Boss_God_Forearm%s", sides[i]);
		m.fore[i] = Models::Find(name);
		snprintf(name, sizeof(name), "Boss_God_Hand%s", sides[i]);
		m.hand[i] = Models::Find(name);
		arms = arms && m.upper[i] >= 0 && m.fore[i] >= 0 && m.hand[i] >= 0;
	}
	m.aura = Models::Find("Boss_God_WardAura");
	m.plinth = Models::Find("Boss_WardCore_Plinth");
	m.ring = Models::Find("Boss_WardCore_Ring");
	m.shard = Models::Find("Boss_WardCore_Shard");
	m.heart = Models::Find("Boss_WardCore_Heart");
	m.loneMark = Models::Find("Boss_GodMark");
	m.god = arms && m.torso >= 0 && m.muscles >= 0 && m.head >= 0 && m.mark >= 0;
	m.core = m.plinth >= 0 && m.ring >= 0 && m.shard >= 0 && m.heart >= 0;
	Models::Commit();
}

bool GodModel::Draw(DrawList& out, const Pose& pose)
{
	const Meshes& m = s_Meshes;
	if (!m.god)
	{
		return false;
	}

	float scale = Tuning::Model::kGodScale;
	float handScale = Tuning::Model::kGodHandScale;
	float c = cosf(kYaw), s = sinf(kYaw);
	float col, row;
	WorldGrid::InverseIso(pose.worldX, pose.worldY, col, row);

	// One mesh set down at a point of the god's body (metres from its origin).
	auto set = [&](int mesh, const V& at, float pitch, float roll, float turn, float size, float stretch,
		float glow, const Palette::Color* tint)
	{
		float mx = at.x * scale, my = at.y * scale, mz = at.z * scale;
		float dc = (mx * c + mz * s) / Tuning::Model::kMetresPerTile;
		float dr = (-mx * s + mz * c) / Tuning::Model::kMetresPerTile;
		float worldX, worldY;
		WorldGrid::IsoPosition(col + dc, row + dr, worldX, worldY);
		float screenX = pose.x + (dc - dr) * WorldGrid::kTileWidth * 0.5f;
		float screenY = pose.groundY - (dc + dr) * WorldGrid::kTileHeight * 0.5f + my * Tuning::Model::kPixelsPerMetreUp;
		out.AddMesh(mesh, worldX, worldY, screenX, screenY, kYaw + turn, scale * size, glow, tint, pitch, roll, my,
			stretch);
	};
	// Where on the body a spot of the board is, this many metres up.
	auto local = [&](float worldX, float worldY, float up)
	{
		float atCol, atRow;
		WorldGrid::InverseIso(worldX, worldY, atCol, atRow);
		float dc = (atCol - col) * Tuning::Model::kMetresPerTile / scale;
		float dr = (atRow - row) * Tuning::Model::kMetresPerTile / scale;
		return V{ dc * c - dr * s, up / scale, dc * s + dr * c };
	};
	// A bone modelled hanging straight down from its joint, aimed from one
	// point to another and drawn out to reach it.
	auto bone = [&](int mesh, const V& from, const V& to, float length)
	{
		V d = { to.x - from.x, to.y - from.y, to.z - from.z };
		float reach = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
		if (reach < 0.001f)
		{
			return;
		}
		float forward = -d.z / reach;
		forward = (forward > 1.f) ? 1.f : ((forward < -1.f) ? -1.f : forward);
		set(mesh, from, asinf(forward), atan2f(-d.x, -d.y), 0.f, 1.f, reach / length, 1.f, nullptr);
	};

	float slump = (pose.fall > pose.bow) ? pose.fall : pose.bow;
	float torsoPitch = slump * kBowPitch;

	out.SetFigure(true);
	out.SetGlow(kBodyShine);
	set(m.torso, { 0.f, 0.f, 0.f }, torsoPitch, 0.f, 0.f, 1.f, 1.f, 1.f, nullptr);
	set(m.muscles, { 0.f, 0.f, 0.f }, torsoPitch, 0.f, 0.f, 1.f, 1.f, 1.f, nullptr);

	// The head over its shoulders while it stands, down at the board's corner
	// when it bows.
	V standing = Pitched(torsoPitch, { 0.f, kHeadJoint, 0.f });
	V bowed = local(pose.faceWorldX, pose.faceWorldY, kHeadRestsAt);
	V head = Mix(standing, bowed, pose.bow);
	float headPitch = torsoPitch + pose.bow * kHeadBow;
	set(m.head, head, headPitch, 0.f, 0.f, 1.f, 1.f, 1.f, nullptr);

	// The arms, from its shoulders to wherever its hands are.
	for (int i = 0; i < kHands; i++)
	{
		const Hand& hand = pose.hands[i];
		float side = (i == 0) ? -1.f : 1.f;
		V shoulder = Pitched(torsoPitch, { side * kShoulderOut, kShoulderUp, 0.f });
		V palm = local(hand.worldX, hand.worldY, hand.lift / Tuning::Model::kPixelsPerMetreUp);
		V wrist = Add(palm, { 0.f, kWristInHand * handScale, 0.f });
		V elbow = Add(Mix(shoulder, wrist, 0.5f), { side * kElbowOut, kElbowUp, kElbowBack });
		bone(m.upper[i], shoulder, elbow, kUpperArm);
		bone(m.fore[i], elbow, wrist, kForearm);

		// Its shadow grows sharper as the hand comes down.
		out.SetGlow(0.f);
		out.SetGround(true);
		float width = (45.f + 20.f * hand.closeness) * handScale;
		out.AddShadow(pose.depth, hand.x, hand.groundY, width, width * 0.5f);
		out.SetGround(false);
		out.SetGlow(kBodyShine);
		set(m.hand[i], palm, 0.f, 0.f, 0.f, handScale, 1.f, 1.f, nullptr);
	}
	out.SetGlow(0.f);
	out.SetFigure(false);

	// Where its face should be, the altars' mark, turning - guttering as the
	// ward turns over, and going out as it falls.
	float shine = pose.flicker * (1.f - pose.fall);
	if (shine > 0.02f)
	{
		V mark = Add(head, Pitched(headPitch, { 0.f, kMarkUp, kMarkOut }));
		Palette::Color dim = { shine, shine, shine };
		set(m.mark, mark, 0.f, 0.f, pose.time * kMarkSpin, 1.6f, 1.f, shine, &dim);
	}
	if (pose.wardUp && pose.fall <= 0.f && pose.flicker > 0.35f)
	{
		set(m.aura, { 0.f, 0.f, 0.f }, 0.f, 0.f, pose.time * kAuraSpin, 1.f, 1.f, 1.f, WardTint(pose.ward));
	}
	return true;
}

bool GodModel::DrawCore(DrawList& out, float worldX, float worldY, float x, float groundY, Alignment ward, float time,
	float glance)
{
	const Meshes& m = s_Meshes;
	if (!m.core)
	{
		return false;
	}
	const Palette::Color* tint = WardTint(ward);
	float glow = (ward == Alignment::Dark) ? 0.3f : 1.f;
	float scale = Tuning::Model::kBossScale;
	float hang = kCoreHang * scale + sinf(time * 2.f) * kCoreBob;
	float shardY = groundY + hang * Tuning::Model::kPixelsPerMetreUp;

	out.AddMesh(m.plinth, worldX, worldY, x, groundY, 0.f, scale);
	out.AddMesh(m.ring, worldX, worldY, x, groundY, 0.f, scale, glow, tint);
	out.SetFlash(glance * 0.6f);
	out.AddMesh(m.shard, worldX, worldY, x, shardY, time * 1.8f, scale, glow, tint, 0.f, 0.f, hang);
	out.AddMesh(m.heart, worldX, worldY, x, shardY, -time * 1.2f, scale, 1.f, nullptr, 0.f, 0.f, hang);
	out.SetFlash(0.f);
	return true;
}

bool GodModel::DrawMark(DrawList& out, float worldX, float worldY, float x, float groundY, float lift, float height,
	float spin, float alpha)
{
	int mesh = s_Meshes.loneMark;
	if (mesh < 0)
	{
		return false;
	}
	if (alpha <= 0.f || height <= 0.f)
	{
		return true;
	}
	// The model is a metre tall.
	float scale = height / Tuning::Model::kPixelsPerMetreUp;
	Palette::Color dim = { alpha, alpha, alpha };
	out.AddMesh(mesh, worldX, worldY, x, groundY + lift, spin, scale, alpha, &dim, 0.f, 0.f,
		lift / Tuning::Model::kPixelsPerMetreUp);
	return true;
}

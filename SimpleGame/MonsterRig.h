#pragma once

#include "MonsterModels.h"

class DrawList;

// The common monsters as jointed models (Assets/Models/Monster): each part
// with its origin at its joint, weapons at the grip, posed from the same
// MonsterModels::Pose the hand-drawn bodies use. If a kind's models are
// missing it is drawn by hand.
namespace MonsterRig
{
	enum Kind
	{
		LightKnight, DarkKnight, LightMage, DarkMage,
		KindCount
	};

	// Makes the parts. After Models::Load, before the renderer.
	void Build();
	// Draws that kind's body (MonsterRigDraw.cpp); false if it has no model.
	bool Draw(DrawList& out, Kind kind, const MonsterModels::Pose& pose);

	// What a body is made of. A kind has only some of these.
	enum Part
	{
		LegR, LegL, Torso, Head, ArmR, ArmL,
		WeaponR,  // sword, blade, staff, or the dark mage's orb
		WeaponL,  // the dark knight's second blade
		Shield, Halo,
		Robe,     // the light mage's robe, the dark mage's cloak
		Hem,
		PartCount
	};

	// A point on a body, in metres from the ground between its feet (+X its
	// right, +Y up, +Z the way it faces).
	struct Point
	{
		float x, y, z;
	};

	bool Ready(Kind kind);
	// A part's mesh, or -1, and the joint it is placed and turned at.
	int Mesh(Kind kind, Part part);
	Point Joint(Kind kind, Part part);
	// Where a hand holds, standing at rest: the right, or the left.
	Point Grip(Kind kind, bool left);
}

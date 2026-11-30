#include "stdafx.h"
#include "MonsterRig.h"
#include "Models.h"
#include <cstdio>

namespace
{
	// A part by its object name, the joint it turns at, and whether its mesh
	// is laid out on the body (so its origin must be moved to the joint) or
	// already has its origin there, as a weapon has at its grip.
	struct PartSource
	{
		const char* name;
		MonsterRig::Point joint;
		bool onBody;
	};

	const PartSource kNone = { nullptr, { 0.f, 0.f, 0.f }, false };

	// From Assets/Models/MonsterParts.json ("joints", "anchors"), each row in
	// the order of MonsterRig::Part.
	const PartSource kSources[MonsterRig::KindCount][MonsterRig::PartCount] =
	{
		{ // light knight
			{ "Monster_LightKnight_LegR", { 0.14f, 0.66f, 0.f }, true },
			{ "Monster_LightKnight_LegL", { -0.14f, 0.66f, 0.f }, true },
			{ "Monster_LightKnight_Torso", { 0.f, 0.62f, 0.f }, true },
			{ "Monster_LightKnight_Head", { 0.f, 1.46f, 0.f }, true },
			{ "Monster_LightKnight_ArmR", { 0.4f, 1.38f, 0.f }, true },
			{ "Monster_LightKnight_ArmL", { -0.4f, 1.38f, 0.f }, true },
			{ "Monster_LightKnight_Sword", { 0.f, 0.f, 0.f }, false },
			kNone,
			{ "Monster_LightKnight_Shield", { -0.4f, 1.38f, 0.f }, true },
			{ "Monster_LightKnight_Halo", { 0.f, 2.16f, 0.f }, true },
			kNone,
			kNone,
		},
		{ // dark knight
			{ "Monster_DarkKnight_LegR", { 0.17f, 0.68f, 0.f }, true },
			{ "Monster_DarkKnight_LegL", { -0.17f, 0.68f, 0.f }, true },
			{ "Monster_DarkKnight_Torso", { 0.f, 0.66f, 0.f }, true },
			{ "Monster_DarkKnight_Head", { 0.f, 1.2f, 0.3f }, true },
			{ "Monster_DarkKnight_ArmR", { 0.42f, 1.2f, 0.06f }, true },
			{ "Monster_DarkKnight_ArmL", { -0.42f, 1.2f, 0.06f }, true },
			{ "Monster_DarkKnight_BladeR", { 0.f, 0.f, 0.f }, false },
			{ "Monster_DarkKnight_BladeL", { 0.f, 0.f, 0.f }, false },
			kNone,
			kNone,
			kNone,
			kNone,
		},
		{ // light mage
			kNone,
			kNone,
			{ "Monster_LightMage_Torso", { 0.f, 1.f, 0.f }, true },
			{ "Monster_LightMage_Head", { 0.f, 1.52f, 0.f }, true },
			{ "Monster_LightMage_ArmR", { 0.38f, 1.42f, 0.f }, true },
			{ "Monster_LightMage_ArmL", { -0.38f, 1.42f, 0.f }, true },
			{ "Monster_LightMage_Staff", { 0.f, 0.f, 0.f }, false },
			kNone,
			kNone,
			kNone,
			{ "Monster_LightMage_Robe", { 0.f, 0.f, 0.f }, false },
			kNone,
		},
		{ // dark mage
			kNone,
			kNone,
			{ "Monster_DarkMage_Torso", { 0.f, 1.3f, 0.f }, true },
			{ "Monster_DarkMage_Head", { 0.f, 1.68f, 0.f }, true },
			{ "Monster_DarkMage_ArmR", { 0.24f, 1.66f, 0.f }, true },
			{ "Monster_DarkMage_ArmL", { -0.24f, 1.66f, 0.f }, true },
			{ "Monster_DarkMage_Orb", { 0.f, 1.38f, 0.56f }, false },
			kNone,
			kNone,
			kNone,
			{ "Monster_DarkMage_Cloak", { 0.f, 1.3f, 0.f }, true },
			{ "Monster_DarkMage_Hem", { 0.f, 0.9f, 0.f }, true },
		},
	};

	// The right hand's grip, and the left's.
	const MonsterRig::Point kGrips[MonsterRig::KindCount][2] =
	{
		{ { 0.4f, 0.62f, 0.05f }, { -0.4f, 0.62f, 0.05f } },
		{ { 0.38f, 0.56f, 0.34f }, { -0.38f, 0.56f, 0.34f } },
		{ { 0.32f, 0.94f, 0.26f }, { -0.32f, 0.94f, 0.26f } },
		{ { 0.f, 1.38f, 0.56f }, { 0.f, 1.38f, 0.56f } },
	};

	int s_Meshes[MonsterRig::KindCount][MonsterRig::PartCount];
	bool s_Ready[MonsterRig::KindCount] = {};
}

void MonsterRig::Build()
{
	for (int kind = 0; kind < KindCount; kind++)
	{
		bool all = true;
		for (int part = 0; part < PartCount; part++)
		{
			const PartSource& source = kSources[kind][part];
			s_Meshes[kind][part] = -1;
			if (source.name == nullptr)
			{
				continue;
			}
			if (source.onBody)
			{
				char name[96];
				snprintf(name, sizeof(name), "%s_Joint", source.name);
				s_Meshes[kind][part] = Models::Rebase(source.name, name, source.joint.x, source.joint.y, source.joint.z);
			}
			else
			{
				s_Meshes[kind][part] = Models::Find(source.name);
			}
			all = all && (s_Meshes[kind][part] >= 0);
		}
		s_Ready[kind] = all;
	}
	Models::Commit();
}

bool MonsterRig::Ready(Kind kind)
{
	return s_Ready[kind];
}

int MonsterRig::Mesh(Kind kind, Part part)
{
	return s_Ready[kind] ? s_Meshes[kind][part] : -1;
}

MonsterRig::Point MonsterRig::Joint(Kind kind, Part part)
{
	return kSources[kind][part].joint;
}

MonsterRig::Point MonsterRig::Grip(Kind kind, bool left)
{
	return kGrips[kind][left ? 1 : 0];
}

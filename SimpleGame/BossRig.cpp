#include "stdafx.h"
#include "BossRig.h"
#include "Models.h"
#include <cstdio>

namespace
{
	// A part: the name it has in the models after "Boss_<who>_", the joint it
	// turns at, and whether its mesh is laid out on the body (so its origin
	// must be moved to the joint) or already has its origin there.
	struct PartSource
	{
		const char* name;
		BossRig::Point joint;
		bool onBody;
	};

	const PartSource kNone = { nullptr, { 0.f, 0.f, 0.f }, false };
	const char* const kWho[BossRig::KindCount] = { "Lucius", "Noctis", "Kinis" };

	// From Assets/Models/BossParts.json ("joints", "anchors"), each row in the
	// order of BossRig::Part.
	const PartSource kSources[BossRig::KindCount][BossRig::PartCount] =
	{
		{ // Lucius
			{ "ThighR", { 0.17f, 0.94f, 0.f }, true },
			{ "ThighL", { -0.17f, 0.94f, 0.f }, true },
			{ "ShinR", { 0.17f, 0.5f, 0.f }, true },
			{ "ShinL", { -0.17f, 0.5f, 0.f }, true },
			{ "Skirt", { 0.f, 1.06f, 0.f }, true },
			{ "Torso", { 0.f, 1.06f, 0.f }, true },
			{ "Sun", { 0.f, 1.5f, 0.27f }, true },
			{ "ArmR", { 0.5f, 1.66f, 0.f }, true },
			{ "ArmL", { -0.5f, 1.66f, 0.f }, true },
			{ "Head", { 0.f, 1.84f, 0.f }, true },
			{ "Crown", { 0.f, 1.84f, 0.f }, true },
			{ "Halo", { 0.f, 2.56f, 0.f }, true },
			{ "Mantle", { 0.f, 1.7f, -0.26f }, true },
			{ "Spear", { 0.f, 0.f, 0.f }, false },
			kNone,
			kNone, kNone, kNone, kNone, kNone, kNone,
		},
		{ // Noctis
			{ "ThighR", { 0.13f, 0.88f, 0.f }, true },
			{ "ThighL", { -0.13f, 0.88f, 0.f }, true },
			{ "ShinR", { 0.24f, 0.5f, 0.13f }, true },
			{ "ShinL", { -0.24f, 0.5f, 0.13f }, true },
			kNone,
			{ "Torso", { 0.f, 0.86f, 0.f }, true },
			kNone,
			{ "ArmR", { 0.44f, 1.46f, 0.f }, true },
			{ "ArmL", { -0.44f, 1.46f, 0.f }, true },
			{ "Head", { 0.f, 1.62f, 0.f }, true },
			{ "Crown", { 0.f, 1.62f, 0.f }, true },
			kNone,
			{ "Mantle", { 0.f, 1.55f, -0.22f }, true },
			{ "Blade", { 0.f, 0.f, 0.f }, false },
			{ "CastOrb", { -0.62f, 1.6f, 0.1f }, false },
			kNone, kNone, kNone, kNone, kNone, kNone,
		},
		{ // Kinis
			kNone, kNone, kNone, kNone, kNone,
			{ "Torso", { 0.f, 1.16f, 0.f }, true },
			kNone,
			{ "ArmR", { 0.38f, 1.62f, 0.f }, true },
			{ "ArmL", { -0.38f, 1.62f, 0.f }, true },
			{ "Head", { 0.f, 1.76f, 0.f }, true },
			kNone, kNone, kNone,
			{ "Blade", { 0.f, 0.f, 0.f }, false },
			{ "LanceOrb", { -0.72f, 2.02f, 0.12f }, false },
			{ "Robe", { 0.f, 1.16f, 0.f }, true },
			{ "Hem", { 0.f, 0.f, 0.f }, false },
			{ "Cracks", { 0.f, 1.16f, 0.f }, true },
			{ "Ring", { 0.f, 2.11f, -0.3f }, true },
			{ "Shards", { 0.f, 0.f, 0.f }, false },
			{ "Pool", { 0.f, 0.f, 0.f }, false },
		},
	};

	const BossRig::Point kGrips[BossRig::KindCount] =
	{
		{ 0.5f, 0.89f, 0.04f },
		{ 0.5f, 0.76f, 0.15f },
		{ 0.565f, 0.9f, 0.2f },
	};

	int s_Meshes[BossRig::KindCount][BossRig::PartCount];
	bool s_Ready[BossRig::KindCount] = {};
}

void BossRig::Build()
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
			char name[96];
			snprintf(name, sizeof(name), "Boss_%s_%s", kWho[kind], source.name);
			if (source.onBody)
			{
				char joined[112];
				snprintf(joined, sizeof(joined), "%s_Joint", name);
				s_Meshes[kind][part] = Models::Rebase(name, joined, source.joint.x, source.joint.y, source.joint.z);
			}
			else
			{
				s_Meshes[kind][part] = Models::Find(name);
			}
			all = all && (s_Meshes[kind][part] >= 0);
		}
		s_Ready[kind] = all;
	}
	Models::Commit();
}

bool BossRig::Ready(Kind kind)
{
	return s_Ready[kind];
}

int BossRig::Mesh(Kind kind, Part part)
{
	return s_Ready[kind] ? s_Meshes[kind][part] : -1;
}

BossRig::Point BossRig::Joint(Kind kind, Part part)
{
	return kSources[kind][part].joint;
}

BossRig::Point BossRig::Grip(Kind kind)
{
	return kGrips[kind];
}

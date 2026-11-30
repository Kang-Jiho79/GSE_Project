#include "stdafx.h"
#include "HeroModel.h"
#include "Models.h"
#include <cstdio>

namespace
{
	// From Assets/Models/HeroParts.json ("joints").
	const char* const kNames[HeroModel::PartCount] =
	{
		"Hero_Hood", "Hero_Scarf", "Hero_Torso", "Hero_Cloak", "Hero_CloakHemDark", "Hero_CloakHemLight",
		"Hero_ArmL", "Hero_ArmR", "Hero_LegL", "Hero_LegR",
	};
	const float kJoints[HeroModel::PartCount][3] =
	{
		{ 0.f, 1.14f, 0.f },
		{ 0.f, 1.12f, -0.05f },
		{ 0.f, 0.6f, 0.f },
		{ 0.f, 1.12f, -0.12f },
		{ 0.f, 1.12f, -0.12f },
		{ 0.f, 1.12f, -0.12f },
		{ -0.26f, 1.1f, 0.f },
		{ 0.26f, 1.1f, 0.f },
		{ -0.1f, 0.62f, 0.f },
		{ 0.1f, 0.62f, 0.f },
	};
	const float kHandGrip[3] = { 0.26f, 0.54f, 0.02f };
	const char* const kWeapons[3] = { "Hero_Light_Weapon", "Hero_Dark_Weapon", "Hero_Ash_Weapon" };

	int s_Parts[HeroModel::PartCount];
	int s_Weapons[3];
	bool s_Ready = false;
}

void HeroModel::Build()
{
	s_Ready = false;
	bool all = true;
	for (int i = 0; i < PartCount; i++)
	{
		char name[64];
		snprintf(name, sizeof(name), "%s_Joint", kNames[i]);
		s_Parts[i] = Models::Rebase(kNames[i], name, kJoints[i][0], kJoints[i][1], kJoints[i][2]);
		all = all && (s_Parts[i] >= 0);
	}
	for (int i = 0; i < 3; i++)
	{
		s_Weapons[i] = Models::Find(kWeapons[i]);
		all = all && (s_Weapons[i] >= 0);
	}
	Models::Commit();
	s_Ready = all;
}

bool HeroModel::Ready()
{
	return s_Ready;
}

int HeroModel::Mesh(Part part)
{
	return s_Ready ? s_Parts[part] : -1;
}

void HeroModel::Joint(Part part, float& x, float& y, float& z)
{
	x = kJoints[part][0];
	y = kJoints[part][1];
	z = kJoints[part][2];
}

int HeroModel::Weapon(int form)
{
	return (s_Ready && form >= 0 && form < 3) ? s_Weapons[form] : -1;
}

void HeroModel::Grip(float& x, float& y, float& z)
{
	// Relative to his right arm's joint.
	x = kHandGrip[0] - kJoints[ArmR][0];
	y = kHandGrip[1] - kJoints[ArmR][1];
	z = kHandGrip[2] - kJoints[ArmR][2];
}

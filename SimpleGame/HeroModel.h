#pragma once

// The hero as a model (Assets/Models/Hero): his parts, each with its origin
// at its joint so it swings from there, and the weapon of each form with its
// origin at the grip. If the models are missing there are none, and he is
// drawn by hand.
namespace HeroModel
{
	enum Part
	{
		Hood, Scarf, Torso, Cloak, HemDark, HemLight, ArmL, ArmR, LegL, LegR,
		PartCount
	};

	// Makes the parts. After Models::Load, before the renderer.
	void Build();
	bool Ready();

	int Mesh(Part part);
	// Where the part's joint is on his body, in metres from the ground point
	// between his feet (+X his right, +Y up, +Z the way he faces).
	void Joint(Part part, float& x, float& y, float& z);
	// His form's weapon (0 light, 1 dark, 2 gray) - or -1.
	int Weapon(int form);
	// Where the weapon is held, from his right arm's joint.
	void Grip(float& x, float& y, float& z);
}

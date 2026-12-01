#pragma once

class DrawList;

// The person-shaped bosses - Lucius, Noctis and Kinis - as jointed models
// (Assets/Models/Boss), and what Noctis's and Lucius's moves leave on the
// floor: the witness's lamp, the snare, the shade. Parts have their origin at
// their joint, weapons at the grip. Each returns false if its models are
// missing, and the thing is drawn by hand.
namespace BossRig
{
	enum Kind
	{
		Lucius, Noctis, Kinis,
		KindCount
	};

	// What a boss is doing with itself, as far as the look of it goes.
	enum class Move
	{
		Rest,
		Volley,    // Lucius: the spear drawn back level as it gathers
		Throwing,  // Lucius: wave after wave
		Judgment,  // Lucius: the spear raised to the sky
		Counter,   // Noctis: the blade held level across him, crouched
		Cut,       // Noctis: drawn back to cut
		Lunging,   // Noctis: low and forward, across the ground
		Casting,   // Noctis: the off hand raised, a darkness in it
		Cleave,    // Kinis: drawn back, then swept across
		Lance,     // Kinis: the other hand raised and burning
		Ring,      // Kinis: the gray swelling round him
		Greet,     // a king: weapon put away, his right hand held out
	};

	struct Pose
	{
		float x = 0.f;        // feet on screen
		float groundY = 0.f;
		float depth = 0.f;
		float worldX = 0.f;
		float worldY = 0.f;
		float faceCol = 1.f;  // the way it faces on the ground
		float faceRow = 1.f;
		float gait = 0.f;
		bool moving = false;
		float time = 0.f;
		float windup = 0.f;   // 0..1 while gathering
		float strike = 0.f;   // 1 as a blow lands, easing to 0
		float kneel = 0.f;    // 0..1 down on one knee, yielded or fallen
		bool reeling = false;
		bool shadow = true;   // none under a likeness
		float scale = 1.f;    // next to the model's own size
		Move move = Move::Rest;
	};

	// Makes the parts. After Models::Load, before the renderer.
	void Build();
	bool Ready(Kind kind);
	// The way to face from a spot toward another, both in world pixels.
	void FaceToward(Pose& pose, float targetX, float targetY);

	bool Draw(DrawList& out, Kind kind, const Pose& pose);
	// A witness's lamp, fading as it goes out (1 lit).
	bool DrawLamp(DrawList& out, const Pose& pose, float fade);
	// A snare's thorns, this far up out of the floor (0..1).
	bool DrawSnare(DrawList& out, const Pose& pose, float risen);
	// A shade, this far risen (0..1).
	bool DrawShade(DrawList& out, const Pose& pose, float risen);

	// A part of a boss, and a point on it (metres from the ground between its
	// feet: +X its right, +Y up, +Z the way it faces). For the drawing.
	enum Part
	{
		ThighR, ThighL, ShinR, ShinL, Skirt, Torso, Sun, ArmR, ArmL, Head, Crown, Halo, Mantle,
		Weapon, Orb,
		Robe, Hem, Cracks, Ring, Shards, Pool,
		PartCount
	};
	struct Point
	{
		float x, y, z;
	};
	// A part's mesh, or -1 if that boss has no such part.
	int Mesh(Kind kind, Part part);
	// Where it is placed and turned.
	Point Joint(Kind kind, Part part);
	// Where its right hand holds, standing at rest.
	Point Grip(Kind kind);
}

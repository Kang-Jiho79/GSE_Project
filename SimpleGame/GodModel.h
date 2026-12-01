#pragma once

#include "Alignment.h"

class DrawList;

// The god as a model (Assets/Models/Boss): the giant rising past the corner
// of its board, its arms reaching from its shoulders to wherever its hands
// are, the mark where its face should be; and the cores of its ward. Each
// returns false if the models are missing, and the thing is drawn by hand.
namespace GodModel
{
	const int kHands = 2;

	struct Hand
	{
		float worldX = 0.f;  // the ground under it
		float worldY = 0.f;
		float x = 0.f;       // and that on screen
		float groundY = 0.f;
		float lift = 0.f;    // pixels it floats above it
		float closeness = 1.f; // 1 down on the board, 0 raised
	};

	struct Pose
	{
		float worldX = 0.f;  // where the god stands
		float worldY = 0.f;
		float x = 0.f;
		float groundY = 0.f;
		float depth = 0.f;
		float faceWorldX = 0.f; // where its bowed face meets the board
		float faceWorldY = 0.f;
		float bow = 0.f;     // 0 standing, 1 bowed to the board
		float fall = 0.f;    // 0..1 slumping, beaten
		float time = 0.f;
		float flicker = 1.f; // as the ward turns over
		bool wardUp = false;
		Alignment ward = Alignment::Light;
		Hand hands[kHands];  // 0 on the left of the screen, 1 on the right
	};

	// Makes the parts. After Models::Load, before the renderer.
	void Build();
	bool Draw(DrawList& out, const Pose& pose);
	// A core of its ward: x, groundY its square on screen; glance 0..1 as a
	// blow glances off it.
	bool DrawCore(DrawList& out, float worldX, float worldY, float x, float groundY, Alignment ward, float time,
		float glance);
	// The mark alone, `height` pixels tall with its middle `lift` pixels above
	// the ground at groundY, fading toward alpha 0.
	bool DrawMark(DrawList& out, float worldX, float worldY, float x, float groundY, float lift, float height,
		float spin, float alpha);
}

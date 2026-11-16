#pragma once

// Helpers the files that make up PlayerActor share.

#include "PlayerActor.h"
#include "DrawList.h"
#include "PlayerStatus.h"
#include "WorldGrid.h"
#include "Tuning.h"
#include "SparkActor.h"
#include "SceneGraph.h"
#include "AfterimageActor.h"
#include "BurstActor.h"
#include "Combat.h"
#include "Growth.h"
#include <cmath>

namespace
{
	// The roll: he folds down to this fraction of his height at its middle and
	// pitches his upper body this many pixels toward where he is going.
	const float kRollSquash = 0.45f;
	const float kRollLean = 7.f;
	// Light thrown off at either end of a blink, or as a shadow dash sets off.
	const int kBlinkSparks = 10;
	const float kBlinkSparkSpeed = 160.f;
	const float kBlinkSparkLift = 20.f;
	// A puff of dust kicked up as the roll starts.
	const int kRollDust = 8;
	const float kRollDustSpeed = 60.f;
	const float kRollDustLift = 2.f;

	// The gray's scythe: a haft from below his hand up past it, and the blade
	// curling off its head. Flashed along in this many pieces.
	const float kHaftLength = 30.f;
	const float kHaftBack = 8.f;
	const float kHaftWidth = 2.f;
	const int kScytheSegments = 5;
	const float kScytheSegment = 5.5f;
	const float kScytheWidth = 4.5f;
	const float kScytheCurl = 1.2f;     // radians the blade bends back along its length
	const int kFlashSteps = 8;

	// How fast he turns to face the cursor.
	const float kTurnRate = 14.f;       // radians per second
	const float kTwoPi = 6.2831853f;

	// Radians of walk cycle per tile walked. One full stride every ~1.2 tiles.
	const float kStrideRate = 5.2f;
	const float kStrideSwing = 3.5f;  // how far a leg swings on screen, in pixels
	const float kStrideLift = 2.5f;   // how high the trailing foot comes up
	const float kWalkBob = 1.8f;
	const float kBreathBob = 0.7f;
	const float kBreathRate = 2.4f;

	float Clamp(float value, float low, float high)
	{
		if (value < low)
		{
			return low;
		}
		if (value > high)
		{
			return high;
		}
		return value;
	}
}

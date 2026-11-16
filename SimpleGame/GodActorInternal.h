#pragma once

// Helpers the files that make up GodActor share.

#include "GodActor.h"
#include "GodMarkActor.h"
#include "WardCoreActor.h"
#include "EnemyProjectileActor.h"
#include "CurseFieldActor.h"
#include "SparkActor.h"
#include "SceneGraph.h"
#include "DrawList.h"
#include "WorldGrid.h"
#include "Combat.h"
#include "Impact.h"
#include "Palette.h"
#include "Random.h"
#include "Tuning.h"
#include <cmath>
#include <cstdlib>

namespace
{
	const float kPi = 3.14159265f;
	const float kDegToRad = kPi / 180.f;

	const float kStrikeShowTime = 0.3f;
	const float kFallTime = 1.2f;

	// The hands: either side of the far corner, swaying, and how high they
	// float, and how quickly they move to where they are going.
	const float kHandSway = 0.6f;
	const float kHandSwayRate = 0.6f;
	const float kHandRestLift = 70.f;
	const float kHandRaisedLift = 120.f;
	const float kHandSweepLift = 16.f;
	const float kHandChase = 6.f;      // share of the way per second
	const float kSweepTravel = 9.f;    // tiles a sweeping hand carries on after striking
	const float kHandRest[2][2] = { { -4.5f, 0.5f }, { 0.5f, -4.5f } }; // tiles from the centre
}

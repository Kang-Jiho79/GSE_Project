#pragma once

// Helpers the files that make up KinisActor share.

#include "KinisActor.h"
#include "EnemyProjectileActor.h"
#include "SceneGraph.h"
#include "DrawList.h"
#include "WorldGrid.h"
#include "Combat.h"
#include "Impact.h"
#include "Palette.h"
#include "Tuning.h"
#include <cmath>

namespace
{
	const float kPi = 3.14159265f;
	const float kDegToRad = kPi / 180.f;

	const float kStrikeShowTime = 0.25f;
	const float kKneelTime = 0.8f;
}

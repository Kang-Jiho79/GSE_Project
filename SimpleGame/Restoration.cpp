#include "stdafx.h"
#include "Restoration.h"
#include "Regions.h"
#include "WorldGrid.h"
#include "Tuning.h"
#include <cmath>

namespace
{
	enum class State
	{
		Off,
		Spreading,
		Whole,
	};

	State s_State = State::Off;
	float s_Col = 0.f;
	float s_Row = 0.f;
	float s_Reach = 0.f;
	// How many tiles the edge takes to go from gray to colour.
	const float kSoftEdge = 1.5f;
}

void Restoration::Off()
{
	s_State = State::Off;
	s_Reach = 0.f;
}

void Restoration::Spread(float col, float row)
{
	s_State = State::Spreading;
	s_Col = col;
	s_Row = row;
	s_Reach = 0.f;
}

void Restoration::Whole(float col, float row)
{
	s_State = State::Whole;
	s_Col = col;
	s_Row = row;
}

void Restoration::SetReach(float tiles)
{
	s_Reach = tiles;
}

float Restoration::Amount(int col, int row)
{
	if (s_State == State::Off)
	{
		return 0.f;
	}
	if (s_State == State::Whole)
	{
		return 1.f;
	}
	float dc = col - s_Col;
	float dr = row - s_Row;
	float amount = (s_Reach - sqrtf(dc * dc + dr * dr)) / kSoftEdge;
	return (amount < 0.f) ? 0.f : ((amount > 1.f) ? 1.f : amount);
}

bool Restoration::IsLight(int col, int row)
{
	int zone = WorldGrid::ZoneAt(col, row);
	if (zone >= 0 && zone < Regions::Count)
	{
		Regions::Style style = Regions::Get(zone).style;
		if (style == Regions::Style::Light || style == Regions::Style::Dark)
		{
			return style == Regions::Style::Light;
		}
	}
	// Between the two: parted down the middle of the screen.
	return (col - row) - (s_Col - s_Row) < 0.f;
}

float Restoration::Progress()
{
	if (s_State == State::Off)
	{
		return 0.f;
	}
	if (s_State == State::Whole)
	{
		return 1.f;
	}
	// Its air has turned by the time the colour fills the screen.
	float progress = s_Reach / Tuning::Cutscene::kRestoreScreen;
	return (progress > 1.f) ? 1.f : progress;
}

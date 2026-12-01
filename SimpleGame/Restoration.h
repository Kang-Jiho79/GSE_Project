#pragma once

// The land coming back to itself in an ending where the gray is gone: gold
// where the light holds it, violet where the dark does, and where neither does
// - the lands between - parted down the middle of the scene, light on the left
// and dark on the right. It spreads out from a spot, or lies over everything
// once it has. The ground and what grows on it ask here; nothing else is
// changed.
namespace Restoration
{
	// The gray as it was.
	void Off();
	// Spreading from col,row, from nothing; or over everything, parted there.
	void Spread(float col, float row);
	void Whole(float col, float row);
	// How far the spreading has reached, in tiles.
	void SetReach(float tiles);

	// How far a tile has come back, 0..1.
	float Amount(int col, int row);
	// Which it comes back as: the light's land, or the dark's.
	bool IsLight(int col, int row);
	// How far along the whole scene is, 0..1, for its air.
	float Progress();
}

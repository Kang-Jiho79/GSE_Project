#pragma once

class SceneGraph;
struct Progress;

// An ending told in the world: one place after another, each with what it
// needs standing in it and a cutscene (Cutscenes.cpp) over them. Which
// places, in what order, and what stands where is here; the scene moves the
// camera and the player from one to the next (SceneEnding.cpp).
namespace EndingReel
{
	// How he holds himself in a segment.
	enum class Stance
	{
		Standing,
		Sitting,
	};

	struct Segment
	{
		int region;     // Regions::Id
		int cutscene;   // Cutscenes::Id
		int stage;      // what stands there (Stage)
		bool shown;     // whether he is seen in it
		float col, row; // where he starts, tiles from the place's middle
		// The way he walks once the cutscene bids him (tiles, 0,0: not at all).
		float walkCol, walkRow;
		Stance stance;
		bool tide;            // the gray drawing back off the land here
	};

	enum Stage
	{
		Empty,
		LiminaMorning,  // the elder and the child come home
		LumenCrowd,     // the capital's people gathered in its square
		TenebraeCrowd,
		Battlefield,    // a soldier of each side, face to face; more arrive
		BesideKinis,    // Kinis standing beside him
		FallenThrone,   // the king of light on his knee, his queen sunk, the mark over him
		Hunters,        // soldiers of both sides closing round him
		TakenBoard,     // pawns on the god's board, and the hand for one
		CheckedBoard,   // the kings and queens left standing, round him
		LumenRestored,  // Lucius standing, Solena by him, an envoy setting out
		TenebraeRestored,
		Neighbours,     // two neighbours of Treuga, face to face
		Home,           // a house built again among the graves
		LumenTurning,   // the capital's people, taken by the gray
		TenebraeTurning,
		FallenGod,      // the god slumped past its board, which comes apart
		Meeting,        // the two kings walking to each other
	};

	// How many places an ending is told in, and each.
	int Count(int ending);
	const Segment& Get(int ending, int index);

	// Before a place is set: forgets who stood where in the last one.
	void Clear();
	// A spot no one should be set on or over - the waystone, an altar -
	// reaching this far either side and up from it, in pixels.
	void KeepOff(float col, float row, float halfWidth, float height);
	// Moves col,row to the nearest spot where someone can stand without
	// overlapping what is there, and keeps it for him.
	void Claim(float& col, float& row);

	// Sets a stage down round the tile col,row. progress: what he did, which
	// decides whose pieces are left standing.
	void Set(int stage, SceneGraph& graph, const Progress& progress, float col, float row);
	// Those who arrive partway through its cutscene.
	void Arrive(int stage, SceneGraph& graph, float col, float row);
}

#pragma once

#include "Palette.h"

class DrawList;

// The god's pieces as models (Assets/Models/Boss): which meshes each is made
// of, and setting them down. Every part of a piece shares its origin, the
// middle of its foot, so a whole piece is posed - lifted, tipped over - as
// one. If a piece's models are missing it is drawn by hand.
namespace BossModel
{
	enum Piece
	{
		None = -1,
		TaintedPawn, TaintedBishop, TaintedRook,
		LightKing, LightQueen, DarkKing, DarkQueen,
		GodRook, GodKnight,
		PieceCount
	};

	const int kBodyParts = 4;
	const int kCrackMeshes = 8;

	// A part a piece does not have is -1.
	struct Meshes
	{
		int body[kBodyParts];     // pedestal, column, collar, head
		int cracks[kCrackMeshes]; // in the order they show
		int ash, shards;          // the gray about a tainted piece
		int crown;                // a promoted pawn's
		int slit;                 // a bishop's or rook's light through it
		int band, trim;           // a king's or queen's colour
		int wardRing, guard;      // a king's ring and his queen's guard; a god piece's ring
		int seams, mark;          // a god piece's lit seams, the mark over it
	};

	// That piece's meshes, or nullptr if it has no model.
	const Meshes* Get(Piece piece);

	// Where and how a piece stands this frame.
	struct Pose
	{
		float worldX = 0.f;
		float worldY = 0.f;
		float x = 0.f;       // its foot on screen
		float groundY = 0.f;
		float yaw = 0.f;
		float scale = 1.f;
		float raise = 0.f;   // pixels off the ground (below it: sunk, and hidden)
		float pitch = 0.f;
		float roll = 0.f;
	};

	// One of its meshes, turned further by `turn`.
	void Set(DrawList& out, int mesh, const Pose& pose, float turn = 0.f, float glow = 1.f,
		const Palette::Color* tint = nullptr);
	// The way a piece is turned to look left or right on screen (-1 or +1).
	float FacingYaw(float facing);
}

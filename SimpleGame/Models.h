#pragma once

#include "Dependencies\glew.h"

// The low-poly models made by Tools/ModelGen (Assets/Models): read once at
// start from their OBJ files and Materials.mtl, every mesh put into one GPU
// vertex buffer, and looked up by the name of its OBJ object.
//
// Models are in metres, Y up, +Z forward. A vertex carries its position, its
// face's normal, its material's colour and how much that material glows.
//
// If the files cannot be found, nothing is loaded and every lookup fails -
// whoever asked draws itself the old way instead.
namespace Models
{
	// Floats per vertex: position (3), normal (3), colour (3), glow (1).
	const int kVertexFloats = 10;

	// Looks for Assets/Models from the working directory and up from it.
	// Needs a live GL context. Returns whether anything was loaded.
	bool Load();
	void Unload();
	bool IsLoaded();

	// A mesh's id by its object name, or -1 if there is none.
	int Find(const char* name);

	// Where a mesh's triangles lie in the shared buffer.
	int First(int mesh);
	int Count(int mesh);
	// Its bounds, in metres.
	void Bounds(int mesh, float min[3], float max[3]);
	// The scale that makes its longer side along the ground this many tiles
	// across, for fitting a model to the footprint something already has.
	float FitScale(int mesh, float tiles);

	GLuint VertexBuffer();

	// The paint a person's mesh is made with: what the npc_* materials
	// (their cloth, skin, hair...) are coloured, in this order. A slot not
	// set keeps the colour Materials.mtl gives it.
	enum NpcSlot
	{
		SlotMain, SlotUnder, SlotTrim, SlotMetal, SlotLeather, SlotAccent, SlotSkin, SlotHair, SlotEye, SlotWood,
		NpcSlotCount
	};
	struct Paint
	{
		bool set[NpcSlotCount] = {};
		float color[NpcSlotCount][3] = {};
	};

	// One new mesh out of the named meshes put together, their npc_* materials
	// repainted. Returns its id, or -1. Call Commit when all are made.
	int Compose(const char* name, const char* const* parts, int partCount, const Paint& paint);
	// A copy of a mesh with its origin moved to this point (metres), named
	// newName: a limb whose origin is its joint, so that it swings from
	// there. Returns its id, or -1. Call Commit when all are made.
	int Rebase(const char* name, const char* newName, float x, float y, float z);
	// Sends what Compose and Rebase made to the GPU.
	void Commit();
}

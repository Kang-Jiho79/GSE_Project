#pragma once

// How each person looks as a model: the pieces he is put together from
// (body, hair, clothes, a hat, a staff...) and the colours they are painted,
// from Assets/Models/NpcPresets.json. Each is made into one mesh at start,
// so a person is one model to draw.
//
// A look is asked for by its id ("priest_alba"); if the models are missing,
// or there is no such look, there is none, and the person is drawn by hand.
namespace NpcLooks
{
	// Makes every look's mesh. After Models::Load, before the renderer.
	void Build();

	// A look's index by its id, or -1.
	int Find(const char* id);
	// Its mesh id, to draw, and how tall he stands next to a grown man
	// (a child 0.62, an elder 0.95).
	int Mesh(int look);
	float Height(int look);
}

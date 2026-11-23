#include "stdafx.h"
#include "NpcLooks.h"
#include "Models.h"
#include <cstdio>
#include <cstring>

namespace
{
	struct Look
	{
		const char* id;
		const char* const* parts;
		int partCount;
		int cloth;   // which land's cloth
		int skin;
		int hair;
		float height;
		int mesh;    // made by Build
	};

#include "NpcLooks.Table.inc"

	const int kLookCount = (int)(sizeof(kLooks) / sizeof(kLooks[0]));
	Look s_Looks[kLookCount];
	bool s_Made = false;
}

void NpcLooks::Build()
{
	for (int i = 0; i < kLookCount; i++)
	{
		s_Looks[i] = kLooks[i];

		Models::Paint paint;
		// The cloth's six colours, in the order the models name them.
		const Models::NpcSlot cloth[6] =
		{
			Models::SlotMain, Models::SlotUnder, Models::SlotTrim, Models::SlotMetal, Models::SlotLeather,
			Models::SlotAccent,
		};
		for (int k = 0; k < 6; k++)
		{
			paint.set[cloth[k]] = true;
			for (int c = 0; c < 3; c++)
			{
				paint.color[cloth[k]][c] = kClothColors[s_Looks[i].cloth][k][c];
			}
		}
		paint.set[Models::SlotSkin] = true;
		paint.set[Models::SlotHair] = true;
		for (int c = 0; c < 3; c++)
		{
			paint.color[Models::SlotSkin][c] = kSkinColors[s_Looks[i].skin][c];
			paint.color[Models::SlotHair][c] = kHairColors[s_Looks[i].hair][c];
		}

		char name[96];
		snprintf(name, sizeof(name), "Npc_%s", s_Looks[i].id);
		s_Looks[i].mesh = Models::Compose(name, s_Looks[i].parts, s_Looks[i].partCount, paint);
	}
	Models::Commit();
	s_Made = true;
}

int NpcLooks::Find(const char* id)
{
	if (!s_Made || id == nullptr)
	{
		return -1;
	}
	for (int i = 0; i < kLookCount; i++)
	{
		if (strcmp(s_Looks[i].id, id) == 0)
		{
			return (s_Looks[i].mesh >= 0) ? i : -1;
		}
	}
	return -1;
}

int NpcLooks::Mesh(int look)
{
	return (look >= 0 && look < kLookCount) ? s_Looks[look].mesh : -1;
}

float NpcLooks::Height(int look)
{
	return (look >= 0 && look < kLookCount) ? s_Looks[look].height : 1.f;
}

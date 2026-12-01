#include "stdafx.h"
#include "NpcActor.h"
#include "DrawList.h"
#include "WorldGrid.h"
#include "Alignment.h"
#include "Palette.h"
#include "Random.h"
#include "MonsterActor.h"
#include "SceneGraph.h"
#include "Dialogue.h"
#include "Progress.h"
#include "Quests.h"
#include "Tuning.h"
#include "NpcLooks.h"
#include <cmath>

namespace
{
	// He is noticed from this far off, in tiles.
	const float kNoticeRange = 4.f;

	const float kChildScale = 0.68f;
	const float kElderStoop = 4.f;

	const Palette::Color& ClothFor(Regions::Style style)
	{
		switch (style)
		{
		case Regions::Style::Light:
		{
			return Palette::kClothLight;
		}
		case Regions::Style::Dark:
		{
			return Palette::kClothDark;
		}
		case Regions::Style::Borderborn:
		{
			return Palette::kClothBorderborn;
		}
		default:
		{
			return Palette::kClothAshen;
		}
		}
	}
}

namespace
{
	// Who he is as a model when nobody says: by his kind, and for a grown
	// man by his people.
	const char* DefaultLook(NpcActor::Kind kind, Regions::Style style)
	{
		bool light = (style != Regions::Style::Dark);
		switch (kind)
		{
		case NpcActor::Kind::Kinis:
		{
			return "kinis";
		}
		case NpcActor::Kind::Queen:
		{
			return light ? "queen_solena" : "queen_nocta";
		}
		case NpcActor::Kind::Priest:
		{
			return light ? "priest_light_hamlet" : "priest_dark_hamlet";
		}
		case NpcActor::Kind::Merchant:
		{
			return "merchant";
		}
		case NpcActor::Kind::Child:
		{
			return "limina_child";
		}
		case NpcActor::Kind::Elder:
		{
			return "limina_elder";
		}
		case NpcActor::Kind::Adult:
		{
			switch (style)
			{
			case Regions::Style::Light:
			{
				return "treuga_light_neighbour";
			}
			case Regions::Style::Dark:
			{
				return "treuga_dark_neighbour";
			}
			case Regions::Style::Ashen:
			{
				return "refugee_widow";
			}
			case Regions::Style::Mixed:
			{
				return "treuga_guide";
			}
			default:
			{
				return "wayfarer";
			}
			}
		}
		default:
		{
			return nullptr;
		}
		}
	}
}

NpcActor::NpcActor(Kind kind, Regions::Style style, int conversation)
	: m_Kind(kind)
	, m_Style(style)
	, m_Conversation(conversation)
{
	m_Time = Random::Unit() * 10.f;
	m_Look = NpcLooks::Find(DefaultLook(kind, style));
}

void NpcActor::Hold(float yaw)
{
	m_Held = true;
	m_Yaw = yaw;
}

void NpcActor::March(float x, float y, float seconds)
{
	m_Held = true;
	m_MarchFromX = LocalX();
	m_MarchFromY = LocalY();
	m_MarchToX = x;
	m_MarchToY = y;
	m_MarchSeconds = seconds;
	m_MarchTime = 0.f;
	float dc, dr;
	WorldGrid::InverseIso(x - m_MarchFromX, y - m_MarchFromY, dc, dr);
	m_Yaw = atan2f(dc, dr);
}

void NpcActor::SetLook(const char* id)
{
	int look = NpcLooks::Find(id);
	if (look >= 0)
	{
		m_Look = look;
	}
}

int NpcActor::Conversation() const
{
	return m_Conversation;
}

void NpcActor::SetConversation(int conversation)
{
	m_Conversation = conversation;
}

void NpcActor::SetFallen(bool fallen)
{
	m_Fallen = fallen;
}

NpcActor::Kind NpcActor::Type() const
{
	return m_Kind;
}

Regions::Style NpcActor::Dress() const
{
	return m_Style;
}

bool NpcActor::IsReadable() const
{
	return m_Kind == Kind::Sign || m_Kind == Kind::Note || m_Kind == Kind::Lantern;
}

void NpcActor::OnUpdate(const ActorContext& ctx)
{
	m_Time += ctx.deltaTime;

	if (m_MarchSeconds > 0.f && m_MarchTime < m_MarchSeconds)
	{
		m_MarchTime += ctx.deltaTime;
		float t = (m_MarchTime < m_MarchSeconds) ? m_MarchTime / m_MarchSeconds : 1.f;
		SetLocalPosition(m_MarchFromX + (m_MarchToX - m_MarchFromX) * t,
			m_MarchFromY + (m_MarchToY - m_MarchFromY) * t);
	}

	// A lost lantern is gone once it has been found.
	if (m_Kind == Kind::Lantern && ctx.progress != nullptr
		&& Quests::StageOf(*ctx.progress, Quests::LostLantern) != Quests::Active)
	{
		Destroy();
		return;
	}
	// The peddler begs while any of the gray is still near him.
	if (m_Kind == Kind::Merchant)
	{
		bool besieged = false;
		float reach = Tuning::Quest::kBesiegeReach;
		ctx.graph->ForEach<MonsterActor>([&](MonsterActor& monster)
		{
			float col, row, monsterCol, monsterRow;
			WorldGrid::InverseIso(WorldX(), WorldY(), col, row);
			WorldGrid::InverseIso(monster.WorldX(), monster.WorldY(), monsterCol, monsterRow);
			float dc = monsterCol - col;
			float dr = monsterRow - row;
			if (!monster.IsDestroyed() && dc * dc + dr * dr <= reach * reach)
			{
				besieged = true;
			}
		});
		m_Conversation = besieged ? Dialogue::MerchantBesieged : Dialogue::MerchantSaved;
	}

	float col, row, playerCol, playerRow;
	WorldGrid::InverseIso(WorldX(), WorldY(), col, row);
	WorldGrid::InverseIso(ctx.playerX, ctx.playerY, playerCol, playerRow);
	float dc = playerCol - col;
	float dr = playerRow - row;
	if (dc * dc + dr * dr <= kNoticeRange * kNoticeRange && fabsf(ctx.playerX - WorldX()) > 1.f)
	{
		m_Facing = (ctx.playerX < WorldX()) ? -1.f : 1.f;
	}
	// The model turns toward him by the shorter way, at its own speed.
	if (!m_Held && dc * dc + dr * dr <= kNoticeRange * kNoticeRange && dc * dc + dr * dr > 0.01f)
	{
		const float kPi = 3.14159265f;
		float turn = atan2f(dc, dr) - m_Yaw;
		while (turn > kPi)
		{
			turn -= 2.f * kPi;
		}
		while (turn < -kPi)
		{
			turn += 2.f * kPi;
		}
		float step = Tuning::Model::kNpcTurnSpeed * ctx.deltaTime;
		m_Yaw += (turn > step) ? step : ((turn < -step) ? -step : turn);
	}
}

void NpcActor::OnDraw(DrawList& out, const ActorContext& ctx) const
{
	float x, y;
	ctx.ToScreen(WorldX(), WorldY(), x, y);
	if (!ctx.IsOnScreen(x, y, 40.f, 80.f))
	{
		return;
	}

	float groundY = y + WorldGrid::GroundHeightAt(WorldX(), WorldY());
	float depth = WorldGrid::TileDepth(WorldX(), WorldY()) + 0.6f;

	if (DrawModel(out, depth, x, groundY))
	{
		return;
	}
	if (m_Kind == Kind::Kinis)
	{
		DrawKinis(out, depth, x, groundY);
		return;
	}
	if (IsReadable())
	{
		DrawThing(out, depth - 0.5f, x, groundY);
		return;
	}

	float s = (m_Kind == Kind::Child) ? kChildScale : 1.f;
	float f = m_Facing;
	float breathe = sinf(m_Time * 1.7f) * 0.5f;
	float stoop = (m_Kind == Kind::Elder) ? f * kElderStoop : 0.f;

	const Palette::Color& cloth = ClothFor(m_Style);
	const Palette::Color& robe = (m_Style == Regions::Style::Dark) ? Palette::kRobeDark : Palette::kRobeLight;
	const Palette::Color& skin = Palette::kSkin;

	out.AddShadow(depth - 0.01f, x, groundY, 26.f * s, 13.f * s);
	out.SetFigure(true);

	float shoulderY;
	if (m_Kind == Kind::Queen)
	{
		// A long gown to the floor, its hem spread wide, in her land's
		// colours - pale and gold, or near-black and violet.
		// Fallen, she has sunk to the floor in it.
		const float kGownHeight = m_Fallen ? 20.f : 36.f;
		bool light = (m_Style != Regions::Style::Dark);
		const Palette::Color& gown = light ? Palette::kRobeLight : Palette::kRobeDark;
		out.AddTaperedBox(depth, x, groundY, 0.38f, 0.32f, kGownHeight + breathe, 0.45f, 0.f, 0.f,
			gown.r, gown.g, gown.b);
		shoulderY = groundY + kGownHeight + breathe;
		float tr, tg, tb;
		AlignmentColor::Core(light ? Alignment::Light : Alignment::Dark, tr, tg, tb);
		out.AddRect(depth + 0.01f, x, groundY + kGownHeight * 0.55f, 10.f, 2.f, tr, tg, tb, 1.f);
	}
	else if (m_Kind == Kind::Priest)
	{
		// One long robe to the ground, widening toward the hem.
		const float kRobeHeight = 34.f;
		out.AddTaperedBox(depth, x, groundY, 0.32f, 0.26f, kRobeHeight + breathe, 0.55f, 0.f, 0.f,
			robe.r, robe.g, robe.b);
		shoulderY = groundY + kRobeHeight + breathe;

		// The mark of the one his side keeps - the light's shines, the dark's
		// does not.
		bool light = (m_Style != Regions::Style::Dark);
		float mr, mg, mb;
		AlignmentColor::Core(light ? Alignment::Light : Alignment::Dark, mr, mg, mb);
		out.SetGlow(light ? 0.5f : 0.f);
		out.AddDiamond(depth + 0.01f, x + f * 2.f, groundY + kRobeHeight * 0.62f, 6.f, 8.f, mr, mg, mb, 1.f);
		out.SetGlow(0.f);
	}
	else
	{
		// Legs, then a plain tunic.
		const float kLegHeight = 13.f;
		out.AddTaperedBox(depth, x - 4.f * s, groundY, 0.12f * s, 0.12f * s, kLegHeight * s, 0.9f, 0.f, 0.f,
			cloth.r * 0.7f, cloth.g * 0.7f, cloth.b * 0.7f);
		out.AddTaperedBox(depth, x + 4.f * s, groundY, 0.12f * s, 0.12f * s, kLegHeight * s, 0.9f, 0.f, 0.f,
			cloth.r * 0.7f, cloth.g * 0.7f, cloth.b * 0.7f);

		const float kTorsoHeight = 18.f;
		float torsoBase = groundY + kLegHeight * s + breathe;
		out.AddTaperedBox(depth + 0.01f, x, torsoBase, 0.26f * s, 0.22f * s, kTorsoHeight * s, 0.85f, stoop, 0.f,
			cloth.r, cloth.g, cloth.b);
		shoulderY = torsoBase + kTorsoHeight * s;
	}

	// Arms hanging at the sides.
	for (int side = -1; side <= 1; side += 2)
	{
		out.AddTaperedBox(depth + ((side == (int)f) ? 0.02f : 0.005f), x + side * 9.f * s + stoop, shoulderY - 15.f * s,
			0.08f * s, 0.08f * s, 14.f * s, 1.2f, 0.f, 0.f, skin.r * 0.9f, skin.g * 0.9f, skin.b * 0.9f);
	}

	// The head, bowed a little on the old, and hair or a hood over it.
	float headX = x + f * 1.f + stoop * 1.4f;
	float headBase = shoulderY - (m_Kind == Kind::Elder ? 2.f : 0.f);
	out.AddTaperedBox(depth + 0.03f, headX, headBase, 0.18f * s, 0.18f * s, 10.f * s, 0.9f, 0.f, 0.f,
		skin.r, skin.g, skin.b);
	const Palette::Color& hair = (m_Kind == Kind::Priest) ? robe : cloth;
	float hairShade = (m_Kind == Kind::Elder) ? 1.6f : 0.6f;
	out.AddTaperedBox(depth + 0.035f, headX - f * 1.f, headBase + 6.f * s, 0.2f * s, 0.2f * s, 5.f * s, 0.7f, 0.f, 0.f,
		hair.r * hairShade, hair.g * hairShade, hair.b * hairShade);
	out.AddRect(depth + 0.04f, headX + f * 3.f * s, headBase + 5.f * s, 1.5f, 1.5f, Palette::kOutline.r, Palette::kOutline.g, Palette::kOutline.b, 1.f);

	// A queen: long hair down her back, and a crown in her land's colour.
	if (m_Kind == Kind::Queen)
	{
		bool light = (m_Style != Regions::Style::Dark);
		const Palette::Color& gown = light ? Palette::kRobeLight : Palette::kRobeDark;
		out.AddTaperedBox(depth + 0.025f, headX - f * 2.5f, headBase - 12.f, 0.16f, 0.12f, 20.f, 1.f, 0.f, 0.f,
			gown.r * 0.5f, gown.g * 0.5f, gown.b * 0.5f);
		float tr, tg, tb;
		AlignmentColor::Core(light ? Alignment::Light : Alignment::Dark, tr, tg, tb);
		out.SetGlow(light ? 0.6f : 0.f);
		for (int i = -1; i <= 1; i++)
		{
			out.AddTaperedBox(depth + 0.045f, headX + i * 3.f, headBase + 10.f, 0.04f, 0.04f, (i == 0) ? 6.f : 4.f, 0.2f,
				0.f, 0.f, tr, tg, tb);
		}
		out.SetGlow(0.f);
	}

	// A peddler: a great pack on his back, half pale and half dark.
	if (m_Kind == Kind::Merchant)
	{
		float packX = x - f * 8.f;
		out.AddBox(depth - 0.02f, packX, shoulderY - 20.f, 0.3f, 0.26f, 18.f,
			Palette::kClothLight.r, Palette::kClothLight.g, Palette::kClothLight.b);
		out.AddBox(depth - 0.015f, packX, shoulderY - 2.f, 0.26f, 0.22f, 8.f,
			Palette::kClothDark.r, Palette::kClothDark.g, Palette::kClothDark.b);
	}
}

void NpcActor::DrawThing(DrawList& out, float depth, float x, float groundY) const
{
	// Something lying where it was left, its depth that of the ground it is on.
	switch (m_Kind)
	{
	case Kind::Sign:
	{
		// A post leaning a little, an arm across its top.
		out.AddShadow(depth - 0.01f, x, groundY, 18.f, 9.f);
		out.AddTaperedBox(depth, x, groundY, 0.12f, 0.12f, 30.f, 1.f, 3.f, 0.f, 0.36f, 0.27f, 0.18f);
		out.AddBox(depth + 0.01f, x + 4.f, groundY + 24.f, 0.5f, 0.08f, 6.f, 0.44f, 0.34f, 0.22f);
		break;
	}
	case Kind::Note:
	{
		// A low stone with words cut into its face.
		out.AddShadow(depth - 0.01f, x, groundY, 22.f, 11.f);
		out.AddTaperedBox(depth, x, groundY, 0.45f, 0.25f, 12.f, 0.85f, 0.f, 0.f, 0.40f, 0.40f, 0.42f);
		out.AddRect(depth + 0.01f, x, groundY + 7.f, 10.f, 1.5f, 0.16f, 0.16f, 0.18f, 1.f);
		out.AddRect(depth + 0.01f, x, groundY + 4.f, 8.f, 1.5f, 0.16f, 0.16f, 0.18f, 1.f);
		break;
	}
	case Kind::Lantern:
	{
		// Unlit, with a faint glint so it can be found.
		float glint = 0.5f + 0.5f * sinf(m_Time * 3.f);
		out.AddShadow(depth - 0.01f, x, groundY, 14.f, 7.f);
		out.AddBox(depth, x, groundY, 0.2f, 0.2f, 10.f, 0.16f, 0.13f, 0.20f);
		out.AddTaperedBox(depth + 0.01f, x, groundY + 10.f, 0.22f, 0.22f, 4.f, 0.3f, 0.f, 0.f, 0.10f, 0.08f, 0.12f);
		out.SetGlow(0.3f * glint);
		out.AddRect(depth + 0.02f, x, groundY + 5.f, 3.f, 4.f, 0.58f, 0.40f, 0.88f, 1.f);
		out.SetGlow(0.f);
		break;
	}
	default:
	{
		break;
	}
	}
}

void NpcActor::DrawKinis(DrawList& out, float depth, float x, float groundY) const
{
	// Tall and gray from hood to hem, the gray pooling round his feet - and
	// through the cracks in him, both powers he once held, still there.
	const Palette::Color& ash = Palette::kAsh;
	float f = m_Facing;
	float breathe = sinf(m_Time * 1.1f) * 0.6f;
	float sway = sinf(m_Time * 0.7f) * 1.5f;

	out.AddGlow(depth - 0.02f, x, groundY, 60.f, Palette::kAshVeil.r, Palette::kAshVeil.g, Palette::kAshVeil.b, 0.5f);
	out.AddShadow(depth - 0.01f, x, groundY, 30.f, 15.f);
	out.SetFigure(true);

	const float kRobeHeight = 42.f;
	out.AddTaperedBox(depth, x, groundY, 0.36f, 0.3f, kRobeHeight + breathe, 0.5f, sway, 0.f,
		ash.r * 0.55f, ash.g * 0.55f, ash.b * 0.57f);
	float shoulderY = groundY + kRobeHeight + breathe;

	// The hood, drawn low, the face in it all shadow but the eyes.
	float headX = x + f * 1.5f + sway;
	out.AddTaperedBox(depth + 0.03f, headX, shoulderY - 2.f, 0.24f, 0.24f, 15.f, 0.55f, 0.f, 0.f,
		ash.r * 0.45f, ash.g * 0.45f, ash.b * 0.47f);
	out.AddRect(depth + 0.035f, headX + f * 3.f, shoulderY + 4.f, 7.f, 6.f, Palette::kShade.r, Palette::kShade.g, Palette::kShade.b, 1.f);

	// One eye gold, one violet: the darkest light and the brightest dark.
	float lr, lg, lb, dr, dg, db;
	AlignmentColor::Core(Alignment::Light, lr, lg, lb);
	AlignmentColor::Core(Alignment::Dark, dr, dg, db);
	out.SetGlow(0.7f);
	out.AddRect(depth + 0.04f, headX + f * 1.5f, shoulderY + 5.f, 1.6f, 1.6f, lr, lg, lb, 1.f);
	out.SetGlow(0.f);
	out.AddRect(depth + 0.04f, headX + f * 4.5f, shoulderY + 5.f, 1.6f, 1.6f, dr, dg, db, 1.f);

	// The cracks down the robe, one of each.
	float pulse = 0.7f + 0.3f * sinf(m_Time * 2.3f);
	out.SetGlow(0.6f * pulse);
	out.AddRect(depth + 0.02f, x - 5.f + sway * 0.6f, groundY + 20.f, 1.6f, 12.f, lr * pulse, lg * pulse, lb * pulse, 1.f);
	out.SetGlow(0.f);
	out.AddRect(depth + 0.02f, x + 6.f + sway * 0.6f, groundY + 14.f, 1.6f, 10.f, dr * pulse, dg * pulse, db * pulse, 1.f);
}

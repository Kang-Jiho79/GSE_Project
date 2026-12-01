#include "stdafx.h"
#include "ReelActor.h"
#include "DrawList.h"
#include "WorldGrid.h"
#include "Models.h"
#include "GodModel.h"
#include "NpcLooks.h"
#include "MonsterModels.h"
#include "Palette.h"
#include "Tuning.h"
#include "Restoration.h"
#include <cmath>

namespace
{
	const float kPi = 3.14159265f;
	const float kFaceCamera = 0.7853982f;
	// A piece taking a square: how long it is about it, and how high it hops.
	const float kMoveTime = 1.1f;
	const float kMoveHop = 18.f;
	// A king walking to meet the other, and then holding out his hand.
	const float kWalkTime = 3.2f;
	const float kGreetTime = 1.f;
	// The hand: down from this high (pixels), resting on the piece, and up
	// again, higher still, with it.
	const float kHandFrom = 300.f;
	const float kHandTouch = 24.f;   // the piece's head, where its fingers close
	const float kHandAway = 420.f;
	const float kHandDown = 1.4f;    // seconds
	const float kHandHold = 0.6f;
	const float kHandUp = 1.8f;
	// The gray taking someone: how long it climbs over him, and how long the
	// flash as the monster stands up out of it.
	const float kTurnTime = 1.4f;
	const float kTurnFlash = 0.4f;
	// The gray lifting: how far it reaches (tiles), how fast its edge moves
	// outward, and the motes rising off it.
	const float kTideReach = 22.f;
	const float kTideSpeed = 5.f;    // tiles a second
	const float kTideAlpha = 0.22f;
	const int kTideMotes = 70;
	// The god slumping.
	const float kGodFallTime = 3.5f;
	// The board coming apart: its squares go over this long, each dropping
	// away this far (pixels) in this long.
	const float kShatterSpan = 6.f;
	const float kShardDrop = 260.f;
	const float kShardTime = 1.3f;
	// How near his path (rows either side of it, from this column on) is left.
	const int kPathFrom = 2;

	float Clamp01(float t)
	{
		return (t < 0.f) ? 0.f : ((t > 1.f) ? 1.f : t);
	}

	float Smooth(float t)
	{
		t = Clamp01(t);
		return t * t * (3.f - 2.f * t);
	}

	// A steady pseudo-random number for a piece, 0..1.
	float Roll(int a, int b)
	{
		unsigned int h = ((unsigned int)a * 73856093u ^ (unsigned int)b * 19349663u) + 977u;
		h = (h ^ (h >> 13)) * 1274126177u;
		return ((h ^ (h >> 16)) % 1000) / 1000.f;
	}

	void Shade(DrawList& out, float depth, float x, float groundY, float width)
	{
		out.SetGround(true);
		out.AddShadow(depth - 0.01f, x, groundY, width, width * 0.5f);
		out.SetGround(false);
	}
}

ReelActor::ReelActor(Kind kind)
	: m_Kind(kind)
{
}

ReelActor* ReelActor::Prop(const char* mesh, float yaw, float scale)
{
	ReelActor* actor = new ReelActor(Kind::Prop);
	actor->m_Mesh = Models::Find(mesh);
	actor->m_Yaw = yaw;
	actor->m_Scale = scale;
	return actor;
}

ReelActor* ReelActor::Piece(BossModel::Piece piece, float facing)
{
	ReelActor* actor = new ReelActor(Kind::Piece);
	actor->m_Piece = piece;
	actor->m_Facing = facing;
	return actor;
}

ReelActor* ReelActor::King(BossRig::Kind kind, float kneel)
{
	ReelActor* actor = new ReelActor(Kind::King);
	actor->m_Rig = kind;
	actor->m_Kneel = kneel;
	return actor;
}

void ReelActor::MoveAtStep(int step, float toX, float toY)
{
	m_ActStep = step;
	m_ToX = toX;
	m_ToY = toY;
}

void ReelActor::Greet(float faceX, float faceY)
{
	m_Greets = true;
	m_FaceX = faceX;
	m_FaceY = faceY;
}

ReelActor* ReelActor::Mark()
{
	return new ReelActor(Kind::Mark);
}

ReelActor* ReelActor::Pawn()
{
	ReelActor* actor = new ReelActor(Kind::Pawn);
	actor->m_Mesh = Models::Find("Boss_PawnSoldier_Body");
	return actor;
}

ReelActor* ReelActor::Hand(int step)
{
	ReelActor* actor = new ReelActor(Kind::Hand);
	actor->m_ActStep = step;
	actor->m_Mesh = Models::Find("Boss_God_HandR");
	actor->m_Carried = Models::Find("Boss_PawnSoldier_Body");
	return actor;
}

ReelActor* ReelActor::Turning(const char* look, MonsterRig::Kind becomes, float delay)
{
	ReelActor* actor = new ReelActor(Kind::Turning);
	actor->m_Look = NpcLooks::Find(look);
	actor->m_Monster = becomes;
	actor->m_Delay = delay;
	actor->m_ActStep = 1;
	return actor;
}

ReelActor* ReelActor::Tide(float delay)
{
	ReelActor* actor = new ReelActor(Kind::Tide);
	actor->m_Delay = delay;
	return actor;
}

ReelActor* ReelActor::God(float faceX, float faceY, float leftX, float leftY, float rightX, float rightY)
{
	ReelActor* actor = new ReelActor(Kind::God);
	actor->m_FaceX = faceX;
	actor->m_FaceY = faceY;
	actor->m_HandX[0] = leftX;
	actor->m_HandY[0] = leftY;
	actor->m_HandX[1] = rightX;
	actor->m_HandY[1] = rightY;
	return actor;
}

ReelActor* ReelActor::Shatter(int step)
{
	ReelActor* actor = new ReelActor(Kind::Shatter);
	actor->m_ActStep = step;
	return actor;
}

void ReelActor::Step()
{
	m_Step++;
	if (m_Step == m_ActStep)
	{
		m_Acting = true;
		m_ActTime = 0.f;
		m_FromX = LocalX();
		m_FromY = LocalY();
	}
}

void ReelActor::OnUpdate(const ActorContext& ctx)
{
	m_Time += ctx.deltaTime;
	// The land comes back as far as the edge of the lifting gray has gone.
	if (m_Kind == Kind::Tide)
	{
		float edge = (m_Time - m_Delay) * kTideSpeed;
		Restoration::SetReach((edge < 0.f) ? 0.f : edge);
	}
	if (!m_Acting)
	{
		return;
	}
	m_ActTime += ctx.deltaTime;
	if (m_Kind == Kind::Piece || m_Kind == Kind::King)
	{
		float t = Smooth(m_ActTime / ((m_Kind == Kind::King) ? kWalkTime : kMoveTime));
		SetLocalPosition(m_FromX + (m_ToX - m_FromX) * t, m_FromY + (m_ToY - m_FromY) * t);
	}
}

void ReelActor::OnDraw(DrawList& out, const ActorContext& ctx) const
{
	// These cover far more ground than the spot they stand on.
	if (m_Kind == Kind::Shatter)
	{
		DrawShatter(out, ctx);
		return;
	}
	float x, y;
	ctx.ToScreen(WorldX(), WorldY(), x, y);
	float groundY = y + WorldGrid::GroundHeightAt(WorldX(), WorldY());
	float depth = WorldGrid::TileDepth(WorldX(), WorldY()) + 0.6f;
	if (m_Kind == Kind::Tide)
	{
		DrawTide(out, x, groundY);
		return;
	}
	if (m_Kind == Kind::God)
	{
		DrawGod(out, ctx, depth, x, groundY);
		return;
	}
	if (!ctx.IsOnScreen(x, y, 200.f, kHandAway + 200.f))
	{
		return;
	}

	switch (m_Kind)
	{
	case Kind::Prop:
	{
		Shade(out, depth, x, groundY, 50.f * m_Scale);
		out.AddMesh(m_Mesh, WorldX(), WorldY(), x, groundY, m_Yaw, m_Scale);
		break;
	}
	case Kind::Piece:
	{
		const BossModel::Meshes* meshes = BossModel::Get(m_Piece);
		if (meshes == nullptr)
		{
			break;
		}
		BossModel::Pose pose;
		pose.worldX = WorldX();
		pose.worldY = WorldY();
		pose.x = x;
		pose.groundY = groundY;
		pose.scale = Tuning::Model::kBossScale;
		pose.yaw = BossModel::FacingYaw(m_Facing);
		if (m_Acting && m_ActTime < kMoveTime)
		{
			pose.raise = sinf(m_ActTime / kMoveTime * kPi) * kMoveHop;
		}
		Shade(out, depth, x, groundY, 76.f);
		out.SetFigure(true);
		for (int i = 0; i < BossModel::kBodyParts; i++)
		{
			BossModel::Set(out, meshes->body[i], pose);
		}
		BossModel::Set(out, meshes->band, pose);
		BossModel::Set(out, meshes->trim, pose);
		out.SetFigure(false);
		break;
	}
	case Kind::King:
	{
		DrawKing(out, depth, x, groundY);
		break;
	}
	case Kind::Mark:
	{
		GodModel::DrawMark(out, WorldX(), WorldY(), x, groundY, Tuning::Cutscene::kMarkLift,
			Tuning::Cutscene::kMarkSize, m_Time * 1.2f, 1.f);
		break;
	}
	case Kind::Pawn:
	{
		Shade(out, depth, x, groundY, 34.f);
		out.SetFigure(true);
		out.AddMesh(m_Mesh, WorldX(), WorldY(), x, groundY, 0.f, Tuning::Model::kBossScale);
		out.SetFigure(false);
		break;
	}
	case Kind::Hand:
	{
		DrawHand(out, x, groundY);
		break;
	}
	case Kind::Turning:
	{
		DrawTurning(out, depth, x, groundY);
		break;
	}
	default:
	{
		break;
	}
	}
}

void ReelActor::DrawKing(DrawList& out, float depth, float x, float groundY) const
{
	BossRig::Pose pose;
	pose.x = x;
	pose.groundY = groundY;
	pose.depth = depth;
	pose.worldX = WorldX();
	pose.worldY = WorldY();
	pose.time = m_Time;
	pose.kneel = m_Kneel;
	if (m_Greets)
	{
		BossRig::FaceToward(pose, m_FaceX, m_FaceY);
	}
	if (m_Acting && m_ActTime < kWalkTime)
	{
		pose.moving = true;
		pose.gait = m_ActTime * 5.f;
	}
	else if (m_Acting && m_Greets)
	{
		pose.move = BossRig::Move::Greet;
		pose.windup = Clamp01((m_ActTime - kWalkTime) / kGreetTime);
	}
	BossRig::Draw(out, m_Rig, pose);
}

void ReelActor::DrawHand(DrawList& out, float x, float groundY) const
{
	if (!m_Acting || m_ActTime >= kHandDown + kHandHold + kHandUp)
	{
		return;
	}
	float lift = kHandTouch;
	float carried = 0.f; // how far the piece has been taken up
	if (m_ActTime < kHandDown)
	{
		lift = kHandFrom + (kHandTouch - kHandFrom) * Smooth(m_ActTime / kHandDown);
	}
	else if (m_ActTime > kHandDown + kHandHold)
	{
		carried = (kHandAway - kHandTouch) * Smooth((m_ActTime - kHandDown - kHandHold) / kHandUp);
		lift = kHandTouch + carried;
	}
	out.SetFigure(true);
	out.AddMesh(m_Carried, WorldX(), WorldY(), x, groundY + carried, 0.f, Tuning::Model::kBossScale, 1.f, nullptr,
		0.f, 0.f, carried / Tuning::Model::kPixelsPerMetreUp);
	out.AddMesh(m_Mesh, WorldX(), WorldY(), x, groundY + lift, kFaceCamera,
		Tuning::Model::kGodScale * Tuning::Cutscene::kReelHandScale, 1.f, nullptr, 0.f, 0.f,
		lift / Tuning::Model::kPixelsPerMetreUp);
	out.SetFigure(false);
}

void ReelActor::DrawTurning(DrawList& out, float depth, float x, float groundY) const
{
	float since = m_Acting ? m_ActTime - m_Delay : -1.f;
	const Palette::Color& veil = Palette::kAshVeil;
	if (since < kTurnTime)
	{
		// Still himself: the gray climbing him, his colour going under it, and
		// toward the end a shudder.
		float taken = Clamp01(since / kTurnTime);
		float shudder = (taken > 0.5f) ? sinf(m_Time * 45.f) * 2.f * taken : 0.f;
		if (taken > 0.f)
		{
			out.AddGlow(depth - 0.02f, x, groundY + 6.f + 30.f * taken, 26.f + 34.f * taken, veil.r, veil.g, veil.b,
				0.9f * taken);
		}
		float shade = 1.f - 0.65f * taken;
		Palette::Color tint = { shade, shade, shade };
		float scale = NpcLooks::Height(m_Look) * Tuning::Model::kNpcScale;
		Shade(out, depth, x, groundY, 26.f);
		out.SetFigure(true);
		out.AddMesh(NpcLooks::Mesh(m_Look), WorldX(), WorldY(), x + shudder, groundY, kFaceCamera, scale, 1.f, &tint);
		out.SetFigure(false);
		return;
	}

	// One of the gray's, now.
	float risen = since - kTurnTime;
	out.AddGlow(depth - 0.02f, x, groundY + 10.f, 40.f, veil.r, veil.g, veil.b, 0.5f);
	MonsterModels::Pose pose;
	pose.x = x;
	pose.groundY = groundY;
	pose.depth = depth;
	pose.worldX = WorldX();
	pose.worldY = WorldY();
	pose.faceCol = 1.f;
	pose.faceRow = 1.f;
	pose.time = m_Time;
	if (risen < kTurnFlash)
	{
		out.SetFlash(1.f - risen / kTurnFlash);
	}
	MonsterRig::Draw(out, m_Monster, pose);
	out.SetFlash(0.f);
}

void ReelActor::DrawTide(DrawList& out, float x, float groundY) const
{
	// The edge of the colour coming back, spreading from the middle.
	float edge = (m_Time - m_Delay) * kTideSpeed;
	edge = (edge < 0.f) ? 0.f : edge;
	if (edge >= kTideReach)
	{
		return;
	}
	const Palette::Color& veil = Palette::kAshVeil;
	const Palette::Color& ash = Palette::kAsh;
	out.SetGround(true);
	out.AddGroundArc(WorldX(), WorldY(), x, groundY, edge, kTideReach, 0.f, 2.f * kPi, 48, veil.r, veil.g, veil.b,
		kTideAlpha);
	if (edge > 0.f)
	{
		out.SetGlow(0.6f);
		float inner = (edge > 0.35f) ? edge - 0.35f : 0.f;
		out.AddGroundArc(WorldX(), WorldY(), x, groundY, inner, edge + 0.15f, 0.f, 2.f * kPi, 48, 1.f, 0.97f,
			0.9f, 0.5f * (1.f - edge / kTideReach));
		out.SetGlow(0.f);
	}
	out.SetGround(false);

	// The gray coming loose in motes as the edge passes, rising and gone.
	for (int i = 0; i < kTideMotes; i++)
	{
		float angle = Roll(i, 1) * 2.f * kPi;
		float reach = 1.f + Roll(i, 2) * (kTideReach * 0.6f);
		float since = (edge - reach) / kTideSpeed;
		float life = 1.6f + Roll(i, 3);
		if (since < 0.f || since > life)
		{
			continue;
		}
		float col = cosf(angle) * reach;
		float row = sinf(angle) * reach;
		float moteX = x + (col - row) * WorldGrid::kTileWidth * 0.5f;
		float moteY = groundY - (col + row) * WorldGrid::kTileHeight * 0.5f + since * 60.f;
		float fade = 1.f - since / life;
		out.AddDiamond(WorldGrid::TileDepth(WorldX(), WorldY()) + col + row + 0.7f, moteX, moteY, 4.f, 8.f, ash.r,
			ash.g, ash.b, fade);
	}
}

void ReelActor::DrawGod(DrawList& out, const ActorContext& ctx, float depth, float x, float groundY) const
{
	float fall = Smooth(m_Time / kGodFallTime);
	GodModel::Pose pose;
	pose.worldX = WorldX();
	pose.worldY = WorldY();
	pose.x = x;
	pose.groundY = groundY;
	pose.depth = depth;
	pose.faceWorldX = m_FaceX;
	pose.faceWorldY = m_FaceY;
	pose.bow = 0.3f + 0.7f * fall;
	pose.fall = fall;
	pose.time = m_Time;
	pose.flicker = 0.5f + 0.5f * sinf(m_Time * 23.f);
	for (int i = 0; i < GodModel::kHands; i++)
	{
		GodModel::Hand& hand = pose.hands[i];
		hand.worldX = m_HandX[i];
		hand.worldY = m_HandY[i];
		ctx.ToScreen(hand.worldX, hand.worldY, hand.x, hand.groundY);
		hand.lift = 60.f * (1.f - fall);
		hand.closeness = fall;
	}
	GodModel::Draw(out, pose);
}

void ReelActor::DrawShatter(DrawList& out, const ActorContext& ctx) const
{
	if (!m_Acting)
	{
		return;
	}
	float centerCol, centerRow;
	WorldGrid::InverseIso(WorldX(), WorldY(), centerCol, centerRow);
	const Palette::Color& dark = Palette::kVoid;
	int from = Tuning::God::kBoardFrom;
	int to = Tuning::God::kBoardTo;
	for (int row = from; row <= to; row++)
	{
		for (int col = from; col <= to; col++)
		{
			if (row >= -1 && row <= 1 && col >= kPathFrom)
			{
				continue;
			}
			// Some early, some late: the whole board over the span.
			float since = m_ActTime - Roll(col, row) * kShatterSpan;
			if (since < 0.f)
			{
				continue;
			}
			float worldX, worldY, x, y;
			WorldGrid::IsoPosition(centerCol + col, centerRow + row, worldX, worldY);
			ctx.ToScreen(worldX, worldY, x, y);
			if (!ctx.IsOnScreen(x, y, 80.f, kShardDrop + 80.f))
			{
				continue;
			}
			// The hole it leaves...
			out.SetGround(true);
			out.AddDiamond(0.f, x, y, WorldGrid::kTileWidth + 1.f, WorldGrid::kTileHeight + 1.f, dark.r, dark.g,
				dark.b, 1.f);
			out.SetGround(false);
			// ...and the square itself, dropping away into the dark.
			if (since < kShardTime)
			{
				float t = since / kShardTime;
				float shade = (((col + row) % 2 + 2) % 2 == 0) ? 0.75f : 0.2f;
				float size = 1.f - 0.5f * t;
				out.AddDiamond(centerCol + col + centerRow + row + 0.2f, x, y - kShardDrop * t * t,
					WorldGrid::kTileWidth * size, WorldGrid::kTileHeight * size, shade, shade, shade, 1.f - t);
			}
		}
	}
}

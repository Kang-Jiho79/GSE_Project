#include "stdafx.h"
#include "GodActor.h"
#include "GodMarkActor.h"
#include "WardCoreActor.h"
#include "EnemyProjectileActor.h"
#include "CurseFieldActor.h"
#include "SparkActor.h"
#include "SceneGraph.h"
#include "DrawList.h"
#include "WorldGrid.h"
#include "Combat.h"
#include "Impact.h"
#include "Palette.h"
#include "Random.h"
#include "Tuning.h"
#include <cmath>
#include <cstdlib>
#include "GodActorInternal.h"
#include "GodModel.h"

// How the god is drawn: the giant, its hands, the mark on its face, and the ground it is about to strike.

namespace
{
	// The giant: a body rising from beyond the board's far corner, sunk a
	// little below it, its top dropping forward as it bows; shoulders, a
	// head, and the mark turning where its face should be.
	const float kTorsoSink = 30.f;
	const float kTorsoHeight = 210.f;
	const float kTorsoCols = 3.2f;
	const float kTorsoRows = 2.f;
	const float kTorsoFlare = 1.3f;
	const float kBowDrop = 70.f;        // pixels its shoulders come down, bowed
	const float kShoulderSpan = 62.f;   // pixels either side, where the arms hang from
	const float kHeadHeight = 64.f;
	const float kHeadFoot = 1.3f;
	const float kMarkSize = 30.f;
	const float kMarkSpin = 0.6f;       // radians a second
	const float kArmShoulder = 22.f;    // pixels wide at the shoulder
	const float kArmWrist = 12.f;
	const float kBodyShine = 0.08f;
	const float kWardAura = 140.f;

	const float kTelegraphLift = 2.f;
	const float kTelegraphBase = 0.14f;
	const float kTelegraphFill = 0.26f;
	const float kTelegraphEdge = 0.5f;
	const float kTelegraphEdgeWidth = 0.08f;
	const int kTelegraphSegments = 24;
	const float kVolleyLineLength = 10.f;
	const float kVolleyLineWidth = 0.3f;

	float Smooth(float t)
	{
		return t * t * (3.f - 2.f * t);
	}
}

void GodActor::DrawTelegraph(DrawList& out, const ActorContext& ctx) const
{
	float progress = m_StateTime / m_Windup;
	if (progress > 1.f)
	{
		progress = 1.f;
	}
	float r, g, b;
	AlignmentColor::Warning(WardAlignment(), Palette::kWarningWash, r, g, b);

	float targetX, targetY, screenX, screenY;
	WorldGrid::IsoPosition(m_TargetCol, m_TargetRow, targetX, targetY);
	ctx.ToScreen(targetX, targetY, screenX, screenY);
	screenY += WorldGrid::GroundHeightAt(targetX, targetY) + kTelegraphLift;

	float faceX, faceY, faceScreenX, faceScreenY;
	FacePoint(faceX, faceY);
	ctx.ToScreen(faceX, faceY, faceScreenX, faceScreenY);
	faceScreenY += WorldGrid::GroundHeightAt(faceX, faceY) + kTelegraphLift;

	switch (m_Blow)
	{
	case Blow::Place:
	case Blow::Mire:
	{
		float radius = (m_Blow == Blow::Place) ? Tuning::God::kPlaceRadius : Tuning::God::kMireSpread;
		out.AddGroundArc(targetX, targetY, screenX, screenY, 0.f, radius, 0.f, 2.f * kPi, kTelegraphSegments,
			r, g, b, kTelegraphBase);
		out.AddGroundArc(targetX, targetY, screenX, screenY, 0.f, radius * progress, 0.f, 2.f * kPi, kTelegraphSegments,
			r, g, b, kTelegraphFill);
		out.AddGroundArc(targetX, targetY, screenX, screenY, radius - kTelegraphEdgeWidth, radius, 0.f, 2.f * kPi,
			kTelegraphSegments, r, g, b, kTelegraphEdge);
		break;
	}
	case Blow::Sweep:
	{
		float length = Tuning::God::kSweepLength;
		float half = length * 0.5f;
		float startX, startY, startScreenX, startScreenY;
		WorldGrid::IsoPosition(m_TargetCol - m_SweepCol * half, m_TargetRow - m_SweepRow * half, startX, startY);
		ctx.ToScreen(startX, startY, startScreenX, startScreenY);
		startScreenY += WorldGrid::GroundHeightAt(startX, startY) + kTelegraphLift;
		out.AddGroundStrip(startX, startY, startScreenX, startScreenY, m_SweepCol, m_SweepRow, 0.f, length,
			Tuning::God::kSweepWidth, r, g, b, kTelegraphBase);
		out.AddGroundStrip(startX, startY, startScreenX, startScreenY, m_SweepCol, m_SweepRow, 0.f, length * progress,
			Tuning::God::kSweepWidth, r, g, b, kTelegraphFill);
		break;
	}
	case Blow::Volley:
	{
		// Thin lines from its face along each shot's way.
		float faceCol, faceRow;
		WorldGrid::InverseIso(faceX, faceY, faceCol, faceRow);
		float center = atan2f(m_TargetRow - faceRow, m_TargetCol - faceCol);
		int count = Tuning::God::kVolleyCount;
		float spread = Tuning::God::kVolleySpread * kDegToRad;
		for (int i = 0; i < count; i++)
		{
			float angle = center - spread * 0.5f + spread * i / (count - 1);
			out.AddGroundStrip(faceX, faceY, faceScreenX, faceScreenY, cosf(angle), sinf(angle), 0.f,
				kVolleyLineLength * progress, kVolleyLineWidth, r, g, b, kTelegraphFill);
		}
		break;
	}
	case Blow::Board:
	{
		int radius = Tuning::God::kBoardRadius;
		float alpha = kTelegraphBase + kTelegraphFill * progress;
		for (int row = m_BoardRow - radius; row <= m_BoardRow + radius; row++)
		{
			for (int col = m_BoardCol - radius; col <= m_BoardCol + radius; col++)
			{
				if (((col + row) % 2 + 2) % 2 != m_BoardParity)
				{
					continue;
				}
				float worldX, worldY, squareX, squareY;
				WorldGrid::IsoPosition((float)col, (float)row, worldX, worldY);
				ctx.ToScreen(worldX, worldY, squareX, squareY);
				out.AddDiamond((float)(col + row) + 0.03f, squareX, squareY + WorldGrid::GroundHeightAt(worldX, worldY),
					WorldGrid::kTileWidth - 6.f, WorldGrid::kTileHeight - 3.f, r, g, b, alpha);
			}
		}
		break;
	}
	default:
	{
		// The ring: gathering round its face.
		float radius = 0.5f + progress * 2.f;
		out.AddGroundArc(faceX, faceY, faceScreenX, faceScreenY, radius - 0.15f, radius, 0.f, 2.f * kPi,
			kTelegraphSegments, r, g, b, 0.45f * progress);
		break;
	}
	}
}

void GodActor::DrawHand(DrawList& out, const ActorContext& ctx, int hand) const
{
	float worldX, worldY, x, y;
	WorldGrid::IsoPosition(m_HandCol[hand], m_HandRow[hand], worldX, worldY);
	ctx.ToScreen(worldX, worldY, x, y);
	if (!ctx.IsOnScreen(x, y, 80.f, 200.f))
	{
		return;
	}

	float groundY = y + WorldGrid::GroundHeightAt(worldX, worldY);
	float depth = WorldGrid::TileDepth(worldX, worldY) + 0.6f;
	float lift = m_HandLift[hand];
	const Palette::Color& skin = Palette::kGodHand;

	// Its shadow grows sharper as it comes down.
	float closeness = 1.f - lift / kHandRaisedLift;
	out.AddShadow(depth - 0.01f, x, groundY, 40.f + 20.f * closeness, 20.f + 10.f * closeness);

	// A palm turned down, four long fingers and a thumb hanging from it.
	out.SetFigure(true);
	out.SetGlow(kBodyShine);
	float palmY = groundY + lift + 14.f;
	float side = (hand == 0) ? -1.f : 1.f;
	out.AddTaperedBox(depth, x, palmY, 0.5f, 0.32f, 14.f, 0.85f, 0.f, 0.f, skin.r, skin.g, skin.b);
	for (int i = 0; i < 4; i++)
	{
		float fingerX = x + (i - 1.5f) * 6.f;
		out.AddTaperedBox(depth + 0.005f, fingerX, palmY - 13.f, 0.07f, 0.07f, 14.f, 0.6f, 0.f, 0.f,
			skin.r * 0.95f, skin.g * 0.95f, skin.b * 0.95f);
	}
	out.AddTaperedBox(depth + 0.005f, x + side * 15.f, palmY - 4.f, 0.07f, 0.07f, 10.f, 0.6f, side * 3.f, 0.f,
		skin.r * 0.95f, skin.g * 0.95f, skin.b * 0.95f);
	out.SetGlow(0.f);
	out.SetFigure(false);
}

void GodActor::DrawBody(DrawList& out, const ActorContext& ctx) const
{
	float x, y;
	ctx.ToScreen(WorldX(), WorldY(), x, y);
	float groundY = y + WorldGrid::GroundHeightAt(WorldX(), WorldY());
	float depth = WorldGrid::TileDepth(WorldX(), WorldY()) + 0.6f;

	float faceX, faceY, faceScreenX, faceScreenY;
	FacePoint(faceX, faceY);
	ctx.ToScreen(faceX, faceY, faceScreenX, faceScreenY);
	faceScreenY += WorldGrid::GroundHeightAt(faceX, faceY);
	float faceDepth = WorldGrid::TileDepth(faceX, faceY) + 0.7f;

	float bow = Smooth(m_Bow);
	float fall = m_Fallen ? ((m_FallenTime < kFallTime) ? m_FallenTime / kFallTime : 1.f) : 0.f;
	bool shifting = (m_State == State::Shift) && !m_Fallen;
	float flicker = shifting ? 0.5f + 0.5f * sinf(m_Clock * 30.f) : 1.f;
	const Palette::Color& body = Palette::kGodHand;

	// The power of its ward, hanging about it while the ward stands.
	if (m_WardUp && !m_Fallen)
	{
		float glowR, glowG, glowB;
		AlignmentColor::Glow(WardAlignment(), glowR, glowG, glowB);
		out.AddGlow(depth - 0.01f, x, groundY + kTorsoHeight * 0.6f, kWardAura, glowR, glowG, glowB, 0.6f * flicker);
	}

	// The torso, flaring to the shoulders, its top coming forward and down
	// as it bows.
	out.SetFigure(true);
	out.SetGlow(kBodyShine);
	float base = groundY - kTorsoSink;
	float drop = bow * kBowDrop;
	out.AddTaperedBox(depth, x, base, kTorsoCols, kTorsoRows, kTorsoHeight, kTorsoFlare, 0.f, -drop,
		body.r * 0.92f, body.g * 0.92f, body.b * 0.95f);
	float shoulderY = base + kTorsoHeight - drop;
	out.AddTaperedBox(depth + 0.01f, x, shoulderY - 16.f, kTorsoCols * 1.4f, kTorsoRows * 1.1f, 22.f, 0.7f, 0.f, 0.f,
		body.r, body.g, body.b);

	// The arms, down from its shoulders to its hands on the board - over
	// the squares between, under the hands themselves.
	for (int hand = 0; hand < kHands; hand++)
	{
		float handX, handY, handDepth;
		HandScreen(ctx, hand, handX, handY, handDepth);
		float shoulderX = x + ((hand == 0) ? -kShoulderSpan : kShoulderSpan);
		float wristY = handY + 26.f;
		float dx = handX - shoulderX;
		float dy = wristY - shoulderY;
		float length = sqrtf(dx * dx + dy * dy);
		if (length < 0.001f)
		{
			continue;
		}
		float sideX = -dy / length * 0.5f;
		float sideY = dx / length * 0.5f;
		float arm[8] =
		{
			shoulderX - sideX * kArmShoulder, shoulderY - sideY * kArmShoulder,
			handX - sideX * kArmWrist, wristY - sideY * kArmWrist,
			handX + sideX * kArmWrist, wristY + sideY * kArmWrist,
			shoulderX + sideX * kArmShoulder, shoulderY + sideY * kArmShoulder,
		};
		out.AddCorners(handDepth - 0.02f, arm, body.r * 0.85f, body.g * 0.85f, body.b * 0.88f, 1.f);
	}

	// The head: over its shoulders while it stands, down at the board's
	// corner when it bows.
	float headBase = shoulderY + 6.f + (faceScreenY + 6.f - shoulderY - 6.f) * bow;
	float headX = x + (faceScreenX - x) * bow;
	float headDepth = depth + 0.02f + (faceDepth - depth - 0.02f) * bow;
	out.AddTaperedBox(headDepth, headX, headBase, kHeadFoot, kHeadFoot, kHeadHeight, 0.85f, 0.f, 0.f,
		body.r, body.g, body.b);
	out.SetGlow(0.f);
	out.SetFigure(false);

	// Where its face should be, the altars' mark, turning - guttering as
	// the ward turns over, and going out as it falls.
	GodMarkActor::DrawMark(out, headDepth + 0.01f, headX, headBase + kHeadHeight * 0.55f, kMarkSize,
		m_Clock * kMarkSpin, flicker * (1.f - fall));
}

bool GodActor::DrawModel(DrawList& out, const ActorContext& ctx) const
{
	GodModel::Pose pose;
	pose.worldX = WorldX();
	pose.worldY = WorldY();
	ctx.ToScreen(WorldX(), WorldY(), pose.x, pose.groundY);
	pose.groundY += WorldGrid::GroundHeightAt(WorldX(), WorldY());
	pose.depth = WorldGrid::TileDepth(WorldX(), WorldY()) + 0.6f;
	FacePoint(pose.faceWorldX, pose.faceWorldY);
	pose.bow = Smooth(m_Bow);
	pose.fall = m_Fallen ? ((m_FallenTime < kFallTime) ? m_FallenTime / kFallTime : 1.f) : 0.f;
	pose.time = m_Clock;
	bool shifting = (m_State == State::Shift) && !m_Fallen;
	pose.flicker = shifting ? 0.5f + 0.5f * sinf(m_Clock * 30.f) : 1.f;
	pose.wardUp = m_WardUp;
	pose.ward = WardAlignment();
	for (int i = 0; i < kHands; i++)
	{
		GodModel::Hand& hand = pose.hands[i];
		WorldGrid::IsoPosition(m_HandCol[i], m_HandRow[i], hand.worldX, hand.worldY);
		ctx.ToScreen(hand.worldX, hand.worldY, hand.x, hand.groundY);
		hand.groundY += WorldGrid::GroundHeightAt(hand.worldX, hand.worldY);
		hand.lift = m_HandLift[i];
		hand.closeness = 1.f - m_HandLift[i] / kHandRaisedLift;
	}

	if (!GodModel::Draw(out, pose))
	{
		return false;
	}
	// The power of its ward, hanging about it while the ward stands.
	if (m_WardUp && !m_Fallen)
	{
		float r, g, b;
		AlignmentColor::Glow(WardAlignment(), r, g, b);
		out.AddGlow(pose.depth - 0.01f, pose.x, pose.groundY + kTorsoHeight * 0.6f, kWardAura, r, g, b,
			0.6f * pose.flicker);
	}
	return true;
}

void GodActor::OnDraw(DrawList& out, const ActorContext& ctx) const
{
	float x, y;
	ctx.ToScreen(WorldX(), WorldY(), x, y);
	float groundY = y + WorldGrid::GroundHeightAt(WorldX(), WorldY());
	float depth = WorldGrid::TileDepth(WorldX(), WorldY()) + 0.6f;

	if (m_Provoked && !m_Fallen && IsAwake() && m_State == State::Windup && !IsGapOpen())
	{
		DrawTelegraph(out, ctx);
	}

	if (HitFlash() > 0.f)
	{
		out.SetFlash(HitFlash() * 0.5f);
	}
	DrawFury(out, depth - 0.005f, x, groundY, 110.f);
	if (DrawModel(out, ctx))
	{
		out.SetFlash(0.f);
		return;
	}
	DrawBody(out, ctx);
	out.SetFlash(0.f);

	for (int hand = 0; hand < kHands; hand++)
	{
		DrawHand(out, ctx, hand);
	}
}

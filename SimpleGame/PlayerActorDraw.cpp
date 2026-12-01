#include "stdafx.h"
#include "PlayerActor.h"
#include "DrawList.h"
#include "PlayerStatus.h"
#include "WorldGrid.h"
#include "Tuning.h"
#include "SparkActor.h"
#include "SceneGraph.h"
#include "AfterimageActor.h"
#include "BurstActor.h"
#include "Combat.h"
#include "Growth.h"
#include <cmath>
#include "PlayerActorInternal.h"

// How he is drawn: his body, cloak and hood, what his form puts in his hand, and the light round him.

namespace
{
	const float kGlowRadius = 46.f;
	// How much of his glow is gone by the time the gray reaches the allowance.
	const float kAshGlowLoss = 0.7f;

	// Dashing: pitched forward this far, a little crouched.
	const float kLungeLean = 9.f;
	const float kLungeSquash = 0.88f;

	// The sword in the ground: crouched over it.
	const float kPlantSquash = 0.82f;
	// Sitting, in an ending's last scene.
	const float kSitSquash = 0.7f;

	// Arms as limbs from shoulder to hand, wide at the shoulder.
	const float kShoulderWidth = 5.f;
	const float kWristWidth = 3.5f;
	const float kSwingBladeLength = 26.f;
	const float kPi = 3.14159265f;

	// Fallen: slumped this far down and hunched toward the side he faces.
	const float kFallSquash = 0.4f;
	const float kFallLean = 4.f;

	// The cloak down his back: how far its hem trails behind him while he
	// walks, and how much it swings with each stride.
	const float kCloakTrail = 4.f;
	const float kCloakFlutter = 1.5f;
	// How wide it is seen flat on, and how deep the coloured band at its hem.
	const float kCloakBreadth = 22.f;
	const float kCloakHem = 3.5f;

	// The aura of the form he is in: a wide haze round him and a brighter
	// core at his chest, a ring turning on the ground at his feet, and wisps
	// streaming up off him and fading as they go.
	const float kAuraRadius = 58.f;
	const float kAuraStrength = 0.6f;
	const float kAuraCoreRadius = 26.f;
	const float kAuraCoreStrength = 0.55f;
	const float kAuraPulseRate = 3.f;
	// How much each form's aura shines under bloom: light blazes, the dark
	// and the gray only smoulder.
	const float kAuraShineLight = 0.8f;
	const float kAuraShineDark = 0.35f;
	const float kAuraShineAsh = 0.3f;
	// Under the dark form's violet, a shroud that darkens the ground first.
	const float kShroudScale = 1.3f;
	const float kShroudStrength = 0.55f;
	const int kRingArcs = 3;
	const float kRingInner = 0.5f;  // tiles
	const float kRingOuter = 0.62f;
	const float kRingSpan = 1.4f;   // radians each arc covers
	const float kRingSpin = 1.6f;   // radians per second
	const float kRingAlpha = 0.65f;
	const int kAuraWisps = 12;
	const float kWispRate = 0.85f;  // rises per second
	const float kWispRise = 64.f;   // pixels
	const float kWispSpread = 15.f; // pixels either side
	const float kWispAlpha = 0.95f;

	// Light form: shards circling the hand. Dark form: a blade of shadow.
	const int kShards = 3;
	const float kShardOrbit = 7.f;
	const float kShardRate = 3.2f;
	const float kBladeLength = 22.f;
	const float kBladeWidth = 3.4f;

	const float kLegsHeight = 12.f;
	const float kTorsoHeight = 18.f;
	const float kArmHeight = 15.f;
	const float kHeadHeight = 11.f;

	// A straight piece of him between two points on screen, from one width to
	// another - an arm.
	void Limb(DrawList& out, float depth, float x0, float y0, float x1, float y1, float width0, float width1,
		const Palette::Color& c)
	{
		float dx = x1 - x0;
		float dy = y1 - y0;
		float length = sqrtf(dx * dx + dy * dy);
		if (length < 0.001f)
		{
			return;
		}
		float sideX = -dy / length * 0.5f;
		float sideY = dx / length * 0.5f;
		float corners[8] =
		{
			x0 - sideX * width0, y0 - sideY * width0,
			x1 - sideX * width1, y1 - sideY * width1,
			x1 + sideX * width1, y1 + sideY * width1,
			x0 + sideX * width0, y0 + sideY * width0,
		};
		out.AddCorners(depth, corners, c.r, c.g, c.b, 1.f);
	}

	// A straight blade from the hand, held point-down and forward, narrowing
	// to the tip.
	void HeldBlade(DrawList& out, float depth, float handX, float handY, float facing, float length, float width,
		const Palette::Color& c, float& tipX, float& tipY)
	{
		tipX = handX + facing * length * 0.45f;
		tipY = handY - length * 0.9f;
		float dirX = tipX - handX;
		float dirY = tipY - handY;
		float span = sqrtf(dirX * dirX + dirY * dirY);
		float sideX = -dirY / span * width * 0.5f;
		float sideY = dirX / span * width * 0.5f;
		float corners[8] =
		{
			handX - sideX, handY - sideY,
			tipX - sideX * 0.2f, tipY - sideY * 0.2f,
			tipX + sideX * 0.2f, tipY + sideY * 0.2f,
			handX + sideX, handY + sideY,
		};
		out.AddCorners(depth, corners, c.r, c.g, c.b, 1.f);
	}

	// The gray's scythe from the hand, its haft along an angle on screen and
	// its blade curling off the head to one side (curl: +1 or -1).
	void Scythe(DrawList& out, float depth, float handX, float handY, float angle, float curl, float alpha)
	{
		float dirX = cosf(angle);
		float dirY = sinf(angle) * 0.75f;
		float headX = handX + dirX * kHaftLength;
		float headY = handY + dirY * kHaftLength;
		Limb(out, depth, handX - dirX * kHaftBack, handY - dirY * kHaftBack, headX, headY, kHaftWidth, kHaftWidth,
			Palette::kShade);

		float r, g, b;
		AlignmentColor::Core(Alignment::Ashen, r, g, b);
		float x = headX;
		float y = headY;
		for (int i = 0; i < kScytheSegments; i++)
		{
			float t0 = i / (float)kScytheSegments;
			float t1 = (i + 1) / (float)kScytheSegments;
			float a = angle + curl * (kPi * 0.5f + kScytheCurl * t0);
			float nextX = x + cosf(a) * kScytheSegment;
			float nextY = y + sinf(a) * kScytheSegment * 0.75f;
			float w0 = kScytheWidth * (1.f - t0 * 0.85f);
			float w1 = kScytheWidth * (1.f - t1 * 0.85f);
			// The blade's back toward the haft's foot, its edge away.
			float sideX = -sinf(a) * curl;
			float sideY = cosf(a) * curl * 0.75f;
			float corners[8] =
			{
				x, y,
				nextX, nextY,
				nextX + sideX * w1, nextY + sideY * w1,
				x + sideX * w0, y + sideY * w0,
			};
			out.AddCorners(depth + 0.001f, corners, r, g, b, alpha);
			float edge[8] =
			{
				x, y,
				nextX, nextY,
				nextX + sideX * 0.8f, nextY + sideY * 0.8f,
				x + sideX * 0.8f, y + sideY * 0.8f,
			};
			out.SetGlow(0.6f);
			out.AddCorners(depth + 0.002f, edge, 1.f, 1.f, 1.f, alpha * 0.9f);
			out.SetGlow(0.f);
			x = nextX;
			y = nextY;
		}
	}

	// Drains a colour toward a flat gray of the same brightness - how the
	// gray shows on him as his balance goes.
	void Ashen(float amount, float& r, float& g, float& b)
	{
		float gray = (r + g + b) / 3.f;
		r += (gray - r) * amount;
		g += (gray - g) * amount;
		b += (gray - b) * amount;
	}
}

void PlayerActor::OnDraw(DrawList& out, const ActorContext& ctx) const
{
	if (m_Hidden)
	{
		return;
	}
	float x, y;
	ctx.ToScreen(WorldX(), WorldY(), x, y);

	float groundY = y + m_GroundHeight;
	float depth = WorldGrid::TileDepth(WorldX(), WorldY()) + 0.6f;

	// The two halves of the vessel spill onto the ground as their own light, so
	// how full each side is can be read without looking at the HUD.
	float lightGlowR, lightGlowG, lightGlowB;
	AlignmentColor::Glow(Alignment::Light, lightGlowR, lightGlowG, lightGlowB);
	// As the gray creeps in, the powers he carries gutter out.
	float ash = ctx.status->WarningLevel();
	float glowStrength = 1.f - ash * kAshGlowLoss;
	// With the gray taken up, light and dark are gone from him altogether.
	float vesselGlow = ctx.status->ashUnlocked ? 0.f : glowStrength;

	out.AddGlow(depth - 0.02f, x, groundY, kGlowRadius, lightGlowR, lightGlowG, lightGlowB,
		ctx.status->light / ctx.status->capacity * vesselGlow);

	float darkGlowR, darkGlowG, darkGlowB;
	AlignmentColor::Glow(Alignment::Dark, darkGlowR, darkGlowG, darkGlowB);
	out.AddGlow(depth - 0.02f, x, groundY, kGlowRadius, darkGlowR, darkGlowG, darkGlowB,
		ctx.status->dark / ctx.status->capacity * vesselGlow);

	// The aura of his form: gold that blazes, violet that smoulders over a
	// darkened ground, or the gray's dull haze - fading as the gray creeps in.
	Alignment formPower = FormAlignment(ctx.status->form);
	float auraR, auraG, auraB, hazeR, hazeG, hazeB;
	AlignmentColor::Core(formPower, auraR, auraG, auraB);
	AlignmentColor::Glow(formPower, hazeR, hazeG, hazeB);
	float auraPulse = (0.8f + 0.2f * sinf(m_Time * kAuraPulseRate)) * glowStrength;
	float shine = kAuraShineAsh;
	if (formPower == Alignment::Light)
	{
		shine = kAuraShineLight;
	}
	else if (formPower == Alignment::Dark)
	{
		shine = kAuraShineDark;
		out.AddGlow(depth - 0.017f, x, groundY + 10.f, kAuraRadius * kShroudScale,
			Palette::kOutline.r, Palette::kOutline.g, Palette::kOutline.b, kShroudStrength * glowStrength);
	}

	out.SetGlow(shine);
	out.AddGlow(depth - 0.015f, x, groundY + 18.f, kAuraRadius, hazeR, hazeG, hazeB, kAuraStrength * auraPulse);
	out.AddGlow(depth - 0.014f, x, groundY + 24.f, kAuraCoreRadius, auraR, auraG, auraB, kAuraCoreStrength * auraPulse);
	for (int i = 0; i < kRingArcs; i++)
	{
		float from = m_Time * kRingSpin + i * 2.f * kPi / kRingArcs;
		out.AddGroundArc(WorldX(), WorldY(), x, groundY, kRingInner, kRingOuter, from, from + kRingSpan, 6,
			auraR, auraG, auraB, kRingAlpha * auraPulse);
	}
	for (int i = 0; i < kAuraWisps; i++)
	{
		float rise = fmodf(m_Time * kWispRate + i / (float)kAuraWisps, 1.f);
		float wispX = x + sinf(i * 2.4f + m_Time * 1.7f) * kWispSpread * (1.f - rise * 0.4f);
		float wispY = groundY + 2.f + rise * kWispRise;
		float fade = (1.f - rise) * Clamp(rise * 4.f, 0.f, 1.f) * kWispAlpha * glowStrength;
		float front = (i % 2 == 0) ? 0.06f : -0.005f;
		float size = (i % 3 == 0) ? 1.5f : 1.f;
		out.AddDiamond(depth + front, wispX, wispY, 3.f * size, 7.f * size, auraR, auraG, auraB, fade);
	}
	out.SetGlow(0.f);

	// Laid with the ground, so a model standing on it is never under it.
	out.SetGround(true);
	out.AddShadow(depth - 0.01f, x, groundY, 26.f, 13.f);
	out.SetGround(false);

	// Everything from here to the effects is his body.
	out.SetFigure(true);

	// Walking: legs scissor, the trailing foot lifts, and the body bobs with
	// each stride. Standing: only a slow breath.
	float swing = 0.f;
	float leftLift = 0.f;
	float rightLift = 0.f;
	float bob = sinf(m_Time * kBreathRate) * kBreathBob;
	if (m_Moving)
	{
		float phase = sinf(m_WalkPhase);
		swing = phase * kStrideSwing;
		leftLift = (phase > 0.f) ? phase * kStrideLift : 0.f;
		rightLift = (phase < 0.f) ? -phase * kStrideLift : 0.f;
		bob = fabsf(phase) * kWalkBob;
	}

	// Rolling: folds down and pitches toward where he is going, deepest at the
	// middle of the roll. The legs stay planted; everything above them leans.
	float squash = 1.f;
	float lean = 0.f;
	if (m_DodgeTimer > 0.f)
	{
		float progress = 1.f - m_DodgeTimer / Tuning::Dodge::kDuration;
		float fold = sinf(progress * 3.14159265f);

		float dirX, dirY;
		WorldGrid::IsoPosition(m_DodgeDirCol, m_DodgeDirRow, dirX, dirY);
		float dirLength = sqrtf(dirX * dirX + dirY * dirY);

		squash = 1.f - kRollSquash * fold;
		lean = (dirX / dirLength) * kRollLean * fold;
		swing = 0.f;
		leftLift = 0.f;
		rightLift = 0.f;
		bob = 0.f;
	}

	if (m_LungeTimer > 0.f)
	{
		float dirX, dirY;
		WorldGrid::IsoPosition(m_LungeDirCol, m_LungeDirRow, dirX, dirY);
		float dirLength = sqrtf(dirX * dirX + dirY * dirY);

		squash = kLungeSquash;
		lean = (dirX / dirLength) * kLungeLean;
		swing = 0.f;
		leftLift = 0.f;
		rightLift = 0.f;
		bob = 0.f;
	}

	if (m_DarkMoves.IsPlanting())
	{
		squash = kPlantSquash;
		swing = 0.f;
		leftLift = 0.f;
		rightLift = 0.f;
		bob = 0.f;
	}

	if (m_Stance == Stance::Sitting)
	{
		squash = kSitSquash;
		swing = 0.f;
		leftLift = 0.f;
		rightLift = 0.f;
	}

	if (ctx.status->health <= 0.f || m_Stance == Stance::Fallen)
	{
		squash = 1.f - kFallSquash;
		lean = m_Facing * kFallLean;
		swing = 0.f;
		leftLift = 0.f;
		rightLift = 0.f;
		bob = 0.f;
	}

	// Which way he looks: side runs from -1 (screen left) to 1 (right),
	// toward from -1 (his back to us) to 1 (facing us).
	float side = cosf(m_Heading);
	float toward = -sinf(m_Heading);
	float upperX = x + lean;

	// The move he is making: how far through it (0..1), and a swell that
	// rises and falls over it. Each throws his weight, and his hands, its
	// own way - toward where he aimed it.
	float act = 0.f;
	float swell = 0.f;
	float hold = 0.f; // up fast, held, down fast
	float hop = 0.f;
	float rightReachX = 0.f;
	float rightReachY = 0.f;
	float leftReachX = 0.f;
	float leftReachY = 0.f;
	if (m_Action != Action::None && ctx.status->health > 0.f)
	{
		act = 1.f - m_ActionTimer / m_ActionLength;
		swell = sinf(act * kPi);
		hold = Clamp(act * 5.f, 0.f, 1.f) * Clamp((1.f - act) * 5.f, 0.f, 1.f);
		float aimX = m_ActionX;
		float aimY = m_ActionY;
		switch (m_Action)
		{
		case Action::Cast:
		{
			// Out and back: thrown forward, then the recoil.
			lean += aimX * 3.f * sinf(act * kPi * 2.f);
			rightReachX = aimX * 11.f * swell;
			rightReachY = aimY * 6.f * swell + 7.f * swell;
			break;
		}
		case Action::Beam:
		{
			lean -= aimX * 4.f * hold;
			rightReachX = aimX * 12.f * hold;
			rightReachY = aimY * 6.f * hold + 8.f * hold;
			leftReachX = rightReachX;
			leftReachY = rightReachY;
			break;
		}
		case Action::Call:
		{
			squash *= 1.f + 0.06f * hold;
			rightReachX = aimX * 3.f * hold;
			rightReachY = 30.f * hold;
			break;
		}
		case Action::Slash:
		{
			lean += aimX * 5.f * swell;
			rightReachX = aimX * 7.f * swell;
			rightReachY = aimY * 4.f * swell + 6.f * swell;
			break;
		}
		case Action::Sweep:
		{
			// The whole body turns into it, low.
			lean += aimX * 3.f * swell + m_SlashSide * 4.f * sinf(act * kPi * 2.f);
			squash *= 1.f - 0.07f * swell;
			rightReachX = aimX * 9.f * swell - m_SlashSide * 6.f * (1.f - act * 2.f) * swell;
			rightReachY = aimY * 4.f * swell + 4.f * swell;
			leftReachX = -aimX * 5.f * swell;
			leftReachY = 5.f * swell;
			break;
		}
		case Action::Finisher:
		{
			lean += aimX * 7.f * swell;
			hop = 8.f * swell;
			rightReachX = aimX * 8.f * swell;
			rightReachY = 14.f * (1.f - act) * swell;
			break;
		}
		case Action::Thrust:
		{
			lean += aimX * 6.f * swell;
			rightReachX = aimX * 12.f * swell;
			rightReachY = aimY * 6.f * swell + 7.f * swell;
			break;
		}
		case Action::Spin:
		{
			// The hand carried all the way round him with the blade.
			float round = atan2f(aimY, aimX) + m_SlashSide * kTwoPi * act;
			squash *= 1.f - 0.06f * swell;
			rightReachX = cosf(round) * 9.f * swell;
			rightReachY = sinf(round) * 4.f * swell + 5.f * swell;
			break;
		}
		case Action::Guard:
		{
			// Both hands up on the haft, held across him.
			squash *= 1.f - 0.06f * hold;
			lean -= aimX * 2.f * hold;
			rightReachX = aimX * 5.f * hold;
			rightReachY = 11.f * hold;
			leftReachX = aimX * 1.f * hold;
			leftReachY = 11.f * hold;
			break;
		}
		default:
		{
			// Flung wide as the power turns over in him.
			squash *= 1.f - 0.08f * swell;
			rightReachX = -toward * 9.f * swell;
			rightReachY = 10.f * swell;
			leftReachX = toward * 9.f * swell;
			leftReachY = 10.f * swell;
			break;
		}
		}
		upperX = x + lean;
	}
	groundY += hop;

	// As a model, if he has one: it takes the place of everything drawn by
	// hand from here down to his weapon.
	{
		BodyPose pose;
		pose.squash = squash;
		pose.lean = lean;
		pose.bob = bob;
		pose.swing = swing;
		pose.rightReachX = rightReachX;
		pose.rightReachY = rightReachY;
		pose.leftReachX = leftReachX;
		pose.leftReachY = leftReachY;
		pose.act = act;
		pose.swell = swell;
		pose.hold = hold;
		if (DrawModel(out, ctx, x, groundY, depth, pose))
		{
			out.SetFigure(false);
			m_LightMoves.Draw(out, *this, x, groundY);
			m_DarkMoves.Draw(out, *this, x, groundY);
			m_AshMoves.Draw(out, *this, x, groundY);
			return;
		}
	}

	float legsHeight = kLegsHeight * squash;
	float torsoHeight = kTorsoHeight * squash;
	float armHeight = kArmHeight * squash;
	float headHeight = kHeadHeight * (1.f - (1.f - squash) * 0.3f);

	const Palette::Color& cloak = Palette::kCloak;
	const Palette::Color& cloakShade = Palette::kCloakShade;
	const Palette::Color& trousers = Palette::kTrousers;
	const Palette::Color& boot = Palette::kBoot;
	const Palette::Color& skin = Palette::kSkin;

	// Boots and legs.
	float leftX = x - 4.f + swing;
	float rightX = x + 4.f - swing;
	out.AddTaperedBox(depth, leftX, groundY + leftLift, 0.14f, 0.14f, 3.f, 0.8f, 0.f, 0.f, boot.r, boot.g, boot.b);
	out.AddTaperedBox(depth, rightX, groundY + rightLift, 0.14f, 0.14f, 3.f, 0.8f, 0.f, 0.f, boot.r, boot.g, boot.b);
	out.AddTaperedBox(depth + 0.005f, leftX, groundY + leftLift + 3.f, 0.12f, 0.12f, legsHeight - 3.f,
		0.85f, -swing * 0.25f, 0.f, trousers.r, trousers.g, trousers.b);
	out.AddTaperedBox(depth + 0.005f, rightX, groundY + rightLift + 3.f, 0.12f, 0.12f, legsHeight - 3.f,
		0.85f, swing * 0.25f, 0.f, trousers.r, trousers.g, trousers.b);

	// A tunic over his body, flaring to the shoulders, and a belt.
	const Palette::Color& tunic = Palette::kTunic;
	float torsoBase = groundY + legsHeight + bob;
	float shoulderY = torsoBase + torsoHeight * 0.82f;
	out.AddTaperedBox(depth + 0.01f, upperX, torsoBase, 0.24f, 0.22f, torsoHeight, 1.25f, lean * 0.6f, 0.f,
		tunic.r, tunic.g, tunic.b);
	out.AddTaperedBox(depth + 0.012f, upperX + lean * 0.1f, torsoBase + 2.f, 0.25f, 0.23f, 2.5f, 1.f, 0.f, 0.f,
		boot.r, boot.g, boot.b);

	// The cloak hangs from his shoulders down his back: seen whole when his
	// back is to us, only at its edges behind him when he faces us, and as a
	// narrow fall down his back when he is side-on. Its hem trails behind him
	// as he walks and swings with each stride.
	float trail = m_Moving ? -m_StrideX * kCloakTrail : 0.f;
	float flutter = m_Moving ? sinf(m_WalkPhase * 2.f) * kCloakFlutter : sinf(m_Time * 1.3f) * 0.4f;
	float hemY = groundY + 3.f + bob * 0.5f - (m_Moving ? m_StrideY * 1.5f : 0.f);
	float breadth = kCloakBreadth * (0.4f + 0.6f * fabsf(toward));
	float topX = upperX - side * 3.f + lean * 0.6f;
	float hemX = upperX - side * 5.f + trail + flutter;
	float topHalf = breadth * 0.42f;
	float hemHalf = breadth * 0.5f;
	bool backToUs = (toward < 0.f);
	float cloakDepth = depth + (backToUs ? 0.028f : 0.002f);
	const Palette::Color& cloakFace = backToUs ? cloak : cloakShade;
	float cloakCorners[8] =
	{
		topX - topHalf, shoulderY,
		hemX - hemHalf, hemY,
		hemX + hemHalf, hemY,
		topX + topHalf, shoulderY,
	};
	out.AddCorners(cloakDepth, cloakCorners, cloakFace.r, cloakFace.g, cloakFace.b, 1.f);

	// The hem carries both powers, dark on the left and light on the right
	// as in the vessel. Leaning toward a side brightens it and drains the
	// other toward gray.
	float lightStrength = Clamp(0.5f + ctx.status->BalanceRatio() * 0.5f, 0.f, 1.f);
	float darkStrength = 1.f - lightStrength;
	float darkFaceR = 0.18f + 0.22f * darkStrength;
	float darkFaceG = 0.16f + 0.10f * darkStrength;
	float darkFaceB = 0.22f + 0.46f * darkStrength;
	float lightFaceR = 0.24f + 0.66f * lightStrength;
	float lightFaceG = 0.21f + 0.48f * lightStrength;
	float lightFaceB = 0.18f + 0.10f * lightStrength;
	float hemAsh = ctx.status->ashUnlocked ? 1.f : ash;
	Ashen(hemAsh, darkFaceR, darkFaceG, darkFaceB);
	Ashen(hemAsh, lightFaceR, lightFaceG, lightFaceB);
	float hemBand = kCloakHem;
	float bandHalf = hemHalf - (hemHalf - topHalf) * hemBand / (shoulderY - hemY);
	float darkHem[8] =
	{
		hemX - bandHalf, hemY + hemBand,
		hemX - hemHalf, hemY,
		hemX, hemY,
		hemX, hemY + hemBand,
	};
	float lightHem[8] =
	{
		hemX, hemY + hemBand,
		hemX, hemY,
		hemX + hemHalf, hemY,
		hemX + bandHalf, hemY + hemBand,
	};
	out.AddCorners(cloakDepth + 0.0005f, darkHem, darkFaceR, darkFaceG, darkFaceB, 1.f);
	out.AddCorners(cloakDepth + 0.0005f, lightHem, lightFaceR, lightFaceG, lightFaceB, 1.f);

	// Where it is gathered over the shoulders.
	out.AddTaperedBox(depth + 0.015f, upperX + lean * 0.3f, shoulderY - 5.f, 0.27f, 0.25f, 6.f, 0.75f, 0.f, 0.f,
		cloakShade.r, cloakShade.g, cloakShade.b);

	// Arms from the shoulders to the hands: hanging and swinging along the
	// way he faces at rest, thrown out, up or across as he fights. His right
	// hand holds his form's weapon; each arm is in front of the cloak or
	// behind it depending on which way he has turned.
	float armBase = shoulderY - armHeight;
	float shoulderTop = shoulderY - 1.f;
	float rightShoulderX = upperX - toward * 7.f;
	float leftShoulderX = upperX + toward * 7.f;
	float rightHandX = upperX - toward * 10.f + side * swing * 0.8f + rightReachX;
	float leftHandX = upperX + toward * 10.f - side * swing * 0.8f + leftReachX;
	float rightHandY = armBase + rightReachY;
	float leftHandY = armBase + leftReachY;
	float rightDepth = (side > -0.05f) ? 0.022f : 0.004f;
	float leftDepth = (side < 0.05f) ? 0.022f : 0.004f;
	const Palette::Color& rightSleeve = (rightDepth > 0.01f) ? cloak : cloakShade;
	const Palette::Color& leftSleeve = (leftDepth > 0.01f) ? cloak : cloakShade;
	Limb(out, depth + rightDepth, rightShoulderX, shoulderTop, rightHandX, rightHandY, kShoulderWidth, kWristWidth, rightSleeve);
	Limb(out, depth + leftDepth, leftShoulderX, shoulderTop, leftHandX, leftHandY, kShoulderWidth, kWristWidth, leftSleeve);
	out.AddRect(depth + rightDepth + 0.003f, rightHandX, rightHandY - 1.f, 3.2f, 3.2f, skin.r, skin.g, skin.b, 1.f);
	out.AddRect(depth + leftDepth + 0.003f, leftHandX, leftHandY - 1.f, 3.f, 3.f, skin.r * 0.9f, skin.g * 0.9f, skin.b * 0.9f, 1.f);
	float frontHandX = rightHandX;
	float weaponDepth = rightDepth + 0.02f;

	// The hood: drawn down low, peaked at the back. Facing us, the face inside
	// it is all shadow but two eyes - one gold, one violet; turned side-on the
	// eyes crowd to the front of it; turned away, there is only the hood.
	float headBase = shoulderY - 1.f;
	float headX = upperX + lean * 0.6f + side;
	out.AddTaperedBox(depth + 0.03f, headX, headBase, 0.24f, 0.24f, headHeight + 3.f, 0.6f, -side * 1.5f, 0.f,
		cloak.r * 1.05f, cloak.g * 1.05f, cloak.b * 1.05f);
	out.AddTaperedBox(depth + 0.032f, headX - side * 3.f, headBase + headHeight + 1.f + Clamp(-toward, 0.f, 1.f), 0.08f, 0.08f,
		4.f, 0.3f, -side * 3.f, 0.f, cloak.r * 1.05f, cloak.g * 1.05f, cloak.b * 1.05f);

	float goldR, goldG, goldB, violetR, violetG, violetB;
	AlignmentColor::Core(Alignment::Light, goldR, goldG, goldB);
	AlignmentColor::Core(Alignment::Dark, violetR, violetG, violetB);

	float faceShown = Clamp((toward + 0.3f) / 0.5f, 0.f, 1.f);
	if (faceShown > 0.f)
	{
		float faceX = headX + side * 3.f;
		float faceY = headBase + headHeight * 0.45f;
		float faceWidth = 4.f + 3.f * Clamp(toward, 0.f, 1.f);
		out.AddRect(depth + 0.04f, faceX, faceY, faceWidth, 7.f,
			Palette::kHoodShadow.r, Palette::kHoodShadow.g, Palette::kHoodShadow.b, faceShown);

		// His right eye is the gold one: on our left when he faces us.
		float eyeGap = 1.8f * Clamp(toward, 0.25f, 1.f);
		float rightEyeX = faceX - eyeGap * (toward >= 0.f ? 1.f : -1.f) + side * 0.8f;
		float leftEyeX = faceX + eyeGap * (toward >= 0.f ? 1.f : -1.f) + side * 0.8f;
		out.SetGlow(0.8f * glowStrength * faceShown);
		out.AddRect(depth + 0.05f, rightEyeX, faceY + 0.5f, 1.6f, 1.6f, goldR, goldG, goldB, faceShown);
		out.SetGlow(0.f);
		out.AddRect(depth + 0.05f, leftEyeX, faceY + 0.5f, 1.6f, 1.6f, violetR, violetG, violetB, faceShown);
	}

	// What his form puts in his hand: shards of light circling it, a blade
	// of shadow, or a knot of the gray.
	float handY = rightHandY - 1.5f;
	switch (ctx.status->form)
	{
	case Form::Light:
	{
		out.SetFigure(false);
		out.SetGlow(1.f);
		if (m_Action == Action::Cast || m_Action == Action::Beam || m_Action == Action::Call)
		{
			float flare = (m_Action == Action::Cast) ? swell : hold;
			out.AddGlow(depth + weaponDepth + 0.04f, frontHandX, handY, 18.f * flare, goldR, goldG, goldB, flare);
			if (m_Action == Action::Beam)
			{
				out.AddGlow(depth + leftDepth + 0.04f, leftHandX, leftHandY - 1.5f, 14.f * flare, goldR, goldG, goldB, flare);
			}
		}
		for (int i = 0; i < kShards; i++)
		{
			float angle = m_Time * kShardRate + i * 2.f * 3.14159265f / kShards;
			float shardX = frontHandX + cosf(angle) * kShardOrbit;
			float shardY = handY + sinf(angle) * kShardOrbit * 0.45f + 2.f;
			float front = (sinf(angle) < 0.f) ? weaponDepth + 0.02f : weaponDepth - 0.03f;
			out.AddDiamond(depth + front, shardX, shardY, 3.f, 6.f, goldR, goldG, goldB, 0.95f * glowStrength);
		}
		out.SetGlow(0.f);
		out.SetFigure(true);
		break;
	}
	case Form::Dark:
	{
		float tipX, tipY;
		if (m_DarkMoves.IsPlanting())
		{
			// Driven point-down into the ground in front of him, both hands on it.
			float plantX = upperX + side * 6.f;
			float plant[8] =
			{
				plantX - 1.7f, handY,
				plantX, groundY - 3.f,
				plantX, groundY - 3.f,
				plantX + 1.7f, handY,
			};
			out.AddCorners(depth + 0.03f, plant, Palette::kShade.r, Palette::kShade.g, Palette::kShade.b, 1.f);
			float plantEdge[8] =
			{
				plantX + 0.3f, handY,
				plantX, groundY - 3.f,
				plantX, groundY - 3.f,
				plantX + 1.2f, handY,
			};
			out.AddCorners(depth + 0.031f, plantEdge, violetR, violetG, violetB, 0.9f);
			break;
		}
		bool swinging = (m_Action == Action::Slash || m_Action == Action::Sweep || m_Action == Action::Finisher
			|| m_Action == Action::Thrust);
		if (swinging)
		{
			// From one side of the aim across to the other, eased hard into
			// the end of the stroke; the last cut comes down from overhead;
			// a thrust goes straight out. Two fading copies trail the blade.
			float aim = atan2f(m_ActionY, m_ActionX);
			float ease = 1.f - (1.f - act) * (1.f - act) * (1.f - act);
			float angle = aim;
			if (m_Action == Action::Slash)
			{
				angle = aim + m_SlashSide * (1.1f - 2.2f * ease);
			}
			else if (m_Action == Action::Sweep)
			{
				angle = aim + m_SlashSide * (1.9f - 3.8f * ease);
			}
			else if (m_Action == Action::Finisher)
			{
				angle = (kPi * 0.5f + 0.3f) + (aim - kPi * 0.5f - 0.3f) * ease;
			}
			for (int ghost = 2; ghost >= 0; ghost--)
			{
				bool cutting = (m_Action == Action::Slash || m_Action == Action::Sweep);
				float back = ghost * ((m_Action == Action::Sweep) ? 0.32f : 0.22f) * (cutting ? m_SlashSide : -1.f);
				float a = angle + ((m_Action == Action::Thrust) ? 0.f : back);
				float bladeTipX = frontHandX + cosf(a) * kSwingBladeLength;
				float bladeTipY = handY + sinf(a) * kSwingBladeLength * 0.75f;
				const Palette::Color& bladeColor = (ghost == 0) ? Palette::kShade : Palette::kCloakShade;
				float alpha = (ghost == 0) ? 1.f : 0.35f / ghost;
				float sideX = -sinf(a) * kBladeWidth * 0.5f;
				float sideY = cosf(a) * kBladeWidth * 0.5f;
				float swingCorners[8] =
				{
					frontHandX - sideX, handY - sideY,
					bladeTipX, bladeTipY,
					bladeTipX, bladeTipY,
					frontHandX + sideX, handY + sideY,
				};
				out.AddCorners(depth + weaponDepth - ghost * 0.001f, swingCorners, bladeColor.r, bladeColor.g, bladeColor.b, alpha);
				if (ghost == 0)
				{
					float edgeCorners[8] =
					{
						frontHandX + sideX * 0.2f, handY + sideY * 0.2f,
						bladeTipX, bladeTipY,
						bladeTipX, bladeTipY,
						frontHandX + sideX, handY + sideY,
					};
					out.AddCorners(depth + weaponDepth + 0.001f, edgeCorners, violetR, violetG, violetB, 0.95f);
				}
			}
			break;
		}
		HeldBlade(out, depth + weaponDepth, frontHandX, handY, side, kBladeLength, kBladeWidth, Palette::kShade, tipX, tipY);
		// The edge, a thin line of violet down its length.
		float edge = (side >= 0.f) ? 1.f : -1.f;
		float corners[8] =
		{
			frontHandX + edge * 0.6f, handY,
			tipX + edge * 0.3f, tipY,
			tipX + edge * 0.9f, tipY + 0.5f,
			frontHandX + edge * 1.4f, handY,
		};
		out.AddCorners(depth + weaponDepth + 0.001f, corners, violetR, violetG, violetB, 0.9f);
		break;
	}
	default:
	{
		// The gray's scythe. Swung, it follows the cut with two fading
		// copies behind it; held across him for a parry; otherwise carried
		// upright, the blade forward.
		float aim = atan2f(m_ActionY, m_ActionX);
		float ease = 1.f - (1.f - act) * (1.f - act) * (1.f - act);
		bool swinging = (m_Action == Action::Slash || m_Action == Action::Sweep || m_Action == Action::Finisher
			|| m_Action == Action::Thrust || m_Action == Action::Spin);
		if (swinging)
		{
			float angle = aim;
			float trailing = m_SlashSide;
			if (m_Action == Action::Slash)
			{
				angle = aim + m_SlashSide * (1.3f - 2.6f * ease);
			}
			else if (m_Action == Action::Sweep)
			{
				angle = aim + m_SlashSide * (2.f - 4.f * ease);
			}
			else if (m_Action == Action::Finisher)
			{
				angle = (kPi * 0.5f + 0.4f) + (aim - kPi * 0.5f - 0.4f) * ease;
				trailing = -1.f;
			}
			else if (m_Action == Action::Spin)
			{
				angle = aim + m_SlashSide * kTwoPi * ease;
				trailing = -m_SlashSide;
			}
			for (int ghost = 2; ghost >= 0; ghost--)
			{
				float back = (m_Action == Action::Thrust) ? 0.f : ghost * 0.3f * trailing;
				float alpha = (ghost == 0) ? 1.f : 0.35f / ghost;
				Scythe(out, depth + weaponDepth - ghost * 0.003f, frontHandX, handY, angle + back,
					-m_SlashSide, alpha);
			}
		}
		else if (m_Action == Action::Guard)
		{
			float across = (m_ActionX >= 0.f) ? 0.35f : kPi - 0.35f;
			Scythe(out, depth + weaponDepth, frontHandX, handY, across, (m_ActionX >= 0.f) ? 1.f : -1.f, 1.f);
		}
		else
		{
			Scythe(out, depth + weaponDepth, frontHandX, handY, kPi * 0.5f - side * 0.35f,
				(side >= 0.f) ? -1.f : 1.f, 1.f);
		}
		break;
	}
	}

	out.SetFigure(false);
	m_LightMoves.Draw(out, *this, x, groundY);
	m_DarkMoves.Draw(out, *this, x, groundY);
	m_AshMoves.Draw(out, *this, x, groundY);
}

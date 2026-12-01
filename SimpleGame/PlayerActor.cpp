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

namespace
{
	// How long each move his body makes lasts.
	const float kCastTime = 0.18f;
	const float kBeamTime = 0.4f;
	const float kCallTime = 0.45f;
	const float kSlashTime = 0.18f;
	const float kSweepTime = 0.26f;
	const float kFinisherTime = 0.3f;
	const float kThrustTime = 0.22f;
	const float kSpinTime = 0.3f;
	const float kSwapTime = 0.3f;

	// Fast enough that a single terrace is cleared in a stride, slow enough to
	// read as climbing rather than snapping.
	const float kClimbRate = 14.f;

	// Look direction only flips once the cursor is clearly to one side, so it
	// does not flicker while aiming straight up or down.
	const float kFacingDeadZone = 16.f;

	float ActionLength(PlayerActor::Action action)
	{
		switch (action)
		{
		case PlayerActor::Action::Cast:
		{
			return kCastTime;
		}
		case PlayerActor::Action::Beam:
		{
			return kBeamTime;
		}
		case PlayerActor::Action::Call:
		{
			return kCallTime;
		}
		case PlayerActor::Action::Slash:
		{
			return kSlashTime;
		}
		case PlayerActor::Action::Sweep:
		{
			return kSweepTime;
		}
		case PlayerActor::Action::Finisher:
		{
			return kFinisherTime;
		}
		case PlayerActor::Action::Thrust:
		{
			return kThrustTime;
		}
		case PlayerActor::Action::Spin:
		{
			return kSpinTime;
		}
		case PlayerActor::Action::Guard:
		{
			return Tuning::AshForm::kParryWindow;
		}
		default:
		{
			return kSwapTime;
		}
		}
	}

	// Screen directions converted onto the grid axes, so one key walks straight
	// along a screen axis and two adjacent keys blend into a screen diagonal.
	// Normalized, so holding two directions is a diagonal, not a sprint.
	bool MoveDirection(const InputState& input, float& outCol, float& outRow)
	{
		float col = input.moveRight - input.moveUp;
		float row = -input.moveRight - input.moveUp;

		float length = sqrtf(col * col + row * row);
		if (length < 0.001f)
		{
			return false;
		}

		outCol = col / length;
		outRow = row / length;
		return true;
	}
}

void PlayerActor::Respawn(float x, float y)
{
	SetLocalPosition(x, y);

	// Snap to the new ground instead of climbing to it from where he fell.
	m_GroundInitialized = false;

	m_DodgeTimer = 0.f;
	m_DodgeCooldown = 0.f;
	m_LungeTimer = 0.f;
	m_Action = Action::None;
	m_ActionTimer = 0.f;
	m_Stance = Stance::Free;
	m_Hidden = false;
	m_Moving = false;
	m_LightMoves = LightFormMoves();
	m_DarkMoves = DarkFormMoves();
	m_AshMoves = AshFormMoves();
}

void PlayerActor::SettleForm(PlayerStatus& status, Form form)
{
	if (status.form == form)
	{
		return;
	}
	MovesFor(status.form).Interrupt();
	status.form = form;
}

void PlayerActor::Lunge(float dirCol, float dirRow, float tiles, float seconds, bool trail)
{
	m_LungeDirCol = dirCol;
	m_LungeDirRow = dirRow;
	m_LungeSpeed = tiles / seconds;
	m_LungeTimer = seconds;
	m_LungeTrail = trail;
}

void PlayerActor::Flash(float dirCol, float dirRow, float tiles)
{
	float step = tiles / kFlashSteps;
	for (int i = 0; i < kFlashSteps; i++)
	{
		StepOnGrid(dirCol, dirRow, step);
	}
}

void PlayerActor::Act(Action action, float aimX, float aimY)
{
	float length = sqrtf(aimX * aimX + aimY * aimY);
	if (length > 0.001f)
	{
		m_ActionX = aimX / length;
		m_ActionY = aimY / length;
		m_Heading = atan2f(m_ActionY, m_ActionX);
		if (m_Heading < 0.f)
		{
			m_Heading += kTwoPi;
		}
	}
	m_Action = action;
	m_ActionLength = ActionLength(action);
	m_ActionTimer = m_ActionLength;
	// The quick cut always goes one way and the sweep the other.
	if (action == Action::Slash)
	{
		m_SlashSide = 1.f;
	}
	else if (action == Action::Sweep)
	{
		m_SlashSide = -1.f;
	}
}

bool PlayerActor::IsTravelling() const
{
	return m_DodgeTimer > 0.f || m_LungeTimer > 0.f;
}

void PlayerActor::Stroll(float dirCol, float dirRow)
{
	float length = sqrtf(dirCol * dirCol + dirRow * dirRow);
	if (length < 0.001f)
	{
		return;
	}
	m_Stance = Stance::Strolling;
	m_StrollCol = dirCol / length;
	m_StrollRow = dirRow / length;
	float screenX, screenY;
	WorldGrid::IsoPosition(m_StrollCol, m_StrollRow, screenX, screenY);
	m_Heading = atan2f(screenY, screenX);
	m_Facing = (screenX < 0.f) ? -1.f : 1.f;
	m_StrideX = cosf(m_Heading);
	m_StrideY = sinf(m_Heading);
}

void PlayerActor::Perform(const ActorContext& ctx)
{
	m_Moving = (m_Stance == Stance::Strolling);
	if (m_Moving)
	{
		// Straight on, through whatever is there - off the edge of the board.
		float tiles = Tuning::Cutscene::kStrollSpeed * ctx.deltaTime;
		float col, row, x, y;
		WorldGrid::InverseIso(LocalX(), LocalY(), col, row);
		WorldGrid::IsoPosition(col + m_StrollCol * tiles, row + m_StrollRow * tiles, x, y);
		SetLocalPosition(x, y);
		m_WalkPhase += tiles * kStrideRate;
	}
	m_GroundHeight = WorldGrid::GroundHeightAt(WorldX(), WorldY());
	m_GroundInitialized = true;
}

void PlayerActor::OnUpdate(const ActorContext& ctx)
{
	ctx.status->Tick(ctx.deltaTime);
	m_Time += ctx.deltaTime;

	if (m_Stance != Stance::Free)
	{
		Perform(ctx);
		return;
	}

	if (m_DodgeCooldown > 0.f)
	{
		m_DodgeCooldown -= ctx.deltaTime;
	}
	// With only the gray left, right click is its dash cut instead.
	if (ctx.status->ashUnlocked)
	{
		if (ctx.input.dodge && !IsTravelling())
		{
			m_AshMoves.DashCut(ctx, *this);
		}
	}
	else if (ctx.input.dodge && !IsTravelling() && m_DodgeCooldown <= 0.f)
	{
		StartDodge(ctx);
	}

	m_Moving = false;
	if (m_DodgeTimer > 0.f)
	{
		Roll(ctx);
	}
	else if (m_LungeTimer > 0.f)
	{
		LungeStep(ctx);
	}
	else if (!m_DarkMoves.IsPlanting() && !m_DarkMoves.IsHolding())
	{
		Move(ctx);
	}

	float ground = WorldGrid::GroundHeightAt(WorldX(), WorldY());
	if (!m_GroundInitialized)
	{
		m_GroundHeight = ground;
		m_GroundInitialized = true;
	}
	else
	{
		m_GroundHeight = WorldGrid::SmoothApproach(m_GroundHeight, ground, kClimbRate, ctx.deltaTime);
	}

	if (ctx.input.aimX > kFacingDeadZone)
	{
		m_Facing = 1.f;
	}
	else if (ctx.input.aimX < -kFacingDeadZone)
	{
		m_Facing = -1.f;
	}

	// Mid-roll or mid-dash he faces where he is going, not where the cursor is.
	if (IsTravelling())
	{
		float dirCol = (m_DodgeTimer > 0.f) ? m_DodgeDirCol : m_LungeDirCol;
		float dirRow = (m_DodgeTimer > 0.f) ? m_DodgeDirRow : m_LungeDirRow;

		float screenX, screenY;
		WorldGrid::IsoPosition(dirCol, dirRow, screenX, screenY);
		if (fabsf(screenX) > 0.01f)
		{
			m_Facing = (screenX > 0.f) ? 1.f : -1.f;
		}
	}

	// He turns toward the cursor - or where he is going, mid-roll or
	// mid-dash - rather than snapping round; with his sword in the ground
	// he holds still.
	float wantX = ctx.input.aimX;
	float wantY = ctx.input.aimY;
	if (IsTravelling())
	{
		float dirCol = (m_DodgeTimer > 0.f) ? m_DodgeDirCol : m_LungeDirCol;
		float dirRow = (m_DodgeTimer > 0.f) ? m_DodgeDirRow : m_LungeDirRow;
		WorldGrid::IsoPosition(dirCol, dirRow, wantX, wantY);
		wantX *= 100.f;
		wantY *= 100.f;
	}
	if (!m_DarkMoves.IsPlanting() && wantX * wantX + wantY * wantY > kFacingDeadZone * kFacingDeadZone)
	{
		float turn = atan2f(wantY, wantX) - m_Heading;
		while (turn > kTwoPi * 0.5f)
		{
			turn -= kTwoPi;
		}
		while (turn < -kTwoPi * 0.5f)
		{
			turn += kTwoPi;
		}
		float most = kTurnRate * ctx.deltaTime;
		m_Heading += Clamp(turn, -most, most);
	}
	m_Heading = fmodf(m_Heading + kTwoPi, kTwoPi);

	if (m_ActionTimer > 0.f)
	{
		m_ActionTimer -= ctx.deltaTime;
		if (m_ActionTimer <= 0.f)
		{
			m_Action = Action::None;
		}
	}

	m_LightMoves.Update(ctx, *this);
	m_DarkMoves.Update(ctx, *this);
	m_AshMoves.Update(ctx, *this);

	// The cut-in over: the form's special goes off, toward where he aimed.
	if (ctx.status->limitRelease)
	{
		ctx.status->limitRelease = false;
		MovesFor(ctx.status->form).Limit(ctx, *this, ctx.status->limitAimX, ctx.status->limitAimY);
	}

	// And Space its parry: there is nothing left to switch to.
	if (ctx.input.switchForm && ctx.status->ashUnlocked)
	{
		m_AshMoves.Parry(ctx, *this);
	}
	else if (ctx.input.switchForm)
	{
		Form leaving = ctx.status->form;
		if (ctx.status->TrySwitchForm())
		{
			MovesFor(leaving).Interrupt();
			// The burst as he turns over is learned, not born with.
			if (Growth::Has(*ctx.status, Tuning::Growth::kSwap))
			{
				MovesFor(ctx.status->form).Enter(ctx, *this);
			}
		}
	}

	// Nothing is thrown or swung mid-roll or mid-dash.
	if (!IsTravelling())
	{
		FormMoves& moves = MovesFor(ctx.status->form);
		if (ctx.input.attack)
		{
			moves.Attack(ctx, *this);
		}
		if (ctx.input.skill)
		{
			moves.Skill(ctx, *this);
		}
		if (ctx.input.special)
		{
			moves.Special(ctx, *this);
		}
	}
}

FormMoves& PlayerActor::MovesFor(Form form)
{
	switch (form)
	{
	case Form::Light:
	{
		return m_LightMoves;
	}
	case Form::Dark:
	{
		return m_DarkMoves;
	}
	default:
	{
		return m_AshMoves;
	}
	}
}

void PlayerActor::Move(const ActorContext& ctx)
{
	float dirCol, dirRow;
	if (ctx.status->rootTimer > 0.f || !MoveDirection(ctx.input, dirCol, dirRow))
	{
		return;
	}

	// Stepped in tiles rather than pixels, so he covers the same ground per
	// second in every direction instead of appearing to sprint north.
	float speed = Tuning::Player::kMoveSpeed;
	if (ctx.input.run)
	{
		speed *= Tuning::Player::kRunMultiplier;
	}
	float step = speed * ctx.deltaTime;

	StepOnGrid(dirCol, dirRow, step);

	m_Moving = true;
	m_WalkPhase += step * kStrideRate;

	float strideX, strideY;
	WorldGrid::IsoPosition(dirCol, dirRow, strideX, strideY);
	float strideLength = sqrtf(strideX * strideX + strideY * strideY);
	if (strideLength > 0.001f)
	{
		m_StrideX = strideX / strideLength;
		m_StrideY = strideY / strideLength;
	}
}

void PlayerActor::StartDodge(const ActorContext& ctx)
{
	// Rolls the way he is walking; standing still, toward the cursor; with the
	// cursor on top of him, the way he is facing.
	if (!MoveDirection(ctx.input, m_DodgeDirCol, m_DodgeDirRow)
		&& !WorldGrid::ScreenToGroundDirection(ctx.input.aimX, ctx.input.aimY, m_DodgeDirCol, m_DodgeDirRow))
	{
		WorldGrid::ScreenToGroundDirection(m_Facing, 0.f, m_DodgeDirCol, m_DodgeDirRow);
	}

	// From the first upgrade, each form dodges its own way; the gray, and
	// anyone before then, rolls.
	m_DodgeCooldown = Tuning::Dodge::kCooldown;
	if (Growth::Has(*ctx.status, Tuning::Growth::kFormDodge) && ctx.status->form == Form::Light)
	{
		Blink(ctx);
		return;
	}
	if (Growth::Has(*ctx.status, Tuning::Growth::kFormDodge) && ctx.status->form == Form::Dark)
	{
		ShadowDash(ctx);
		return;
	}

	SparkActor::Burst(*ctx.graph, WorldX(), WorldY(), SparkActor::Style::Dust,
		kRollDust, kRollDustSpeed, kRollDustLift);

	m_DodgeTimer = Tuning::Dodge::kDuration;
	ctx.status->GrantInvuln(Tuning::Dodge::kInvulnDuration);
}

void PlayerActor::Blink(const ActorContext& ctx)
{
	float fromX = WorldX();
	float fromY = WorldY();

	// His outline left where he was, and light at both ends.
	std::unique_ptr<AfterimageActor> echo(new AfterimageActor(Alignment::Light, cosf(m_Heading)));
	echo->SetLocalPosition(fromX, fromY);
	ctx.graph->Spawn(std::move(echo));
	SparkActor::Burst(*ctx.graph, fromX, fromY, SparkActor::Style::Light, kBlinkSparks, kBlinkSparkSpeed, kBlinkSparkLift);

	// Checked in pieces, so a wall stops him at it rather than past it.
	float step = Tuning::Dodge::kBlinkDistance / Tuning::Dodge::kBlinkSteps;
	for (int i = 0; i < Tuning::Dodge::kBlinkSteps; i++)
	{
		StepOnGrid(m_DodgeDirCol, m_DodgeDirRow, step);
	}
	SparkActor::Burst(*ctx.graph, LocalX(), LocalY(), SparkActor::Style::Light, kBlinkSparks, kBlinkSparkSpeed, kBlinkSparkLift);
	ctx.status->GrantInvuln(Tuning::Dodge::kBlinkInvuln);

	// Grown stronger, where he was bursts.
	if (Growth::Has(*ctx.status, Tuning::Growth::kDodgeII))
	{
		Combat::HitRadius(*ctx.graph, fromX, fromY, Tuning::Dodge::kBlinkBurstRadius, Combat::BlinkBurstDamage(*ctx.status), 0.f);
		std::unique_ptr<BurstActor> burst(new BurstActor(Alignment::Light, Tuning::Dodge::kBlinkBurstRadius, false));
		burst->SetLocalPosition(fromX, fromY);
		ctx.graph->Spawn(std::move(burst));
	}
}

void PlayerActor::ShadowDash(const ActorContext& ctx)
{
	SparkActor::Burst(*ctx.graph, WorldX(), WorldY(), SparkActor::Style::Dark, kBlinkSparks, kBlinkSparkSpeed, kBlinkSparkLift);

	// Grown stronger, everything along the way is cut - and a share of it
	// drunk, as from any dark blow in reach.
	if (Growth::Has(*ctx.status, Tuning::Growth::kDodgeII))
	{
		float landed = Combat::HitLine(*ctx.graph, WorldX(), WorldY(), m_DodgeDirCol, m_DodgeDirRow,
			Tuning::Dodge::kShadowDashDistance, Tuning::Dodge::kShadowDashWidth, Combat::ShadowDashDamage(*ctx.status), false);
		ctx.status->Heal(Combat::Lifesteal(*ctx.status, landed));
	}

	Lunge(m_DodgeDirCol, m_DodgeDirRow, Tuning::Dodge::kShadowDashDistance, Tuning::Dodge::kShadowDashTime);
	ctx.status->GrantInvuln(Tuning::Dodge::kShadowDashTime + Tuning::Dodge::kBlinkInvuln);
}

void PlayerActor::Roll(const ActorContext& ctx)
{
	// The last frame only covers what is left, so every roll travels exactly
	// the same distance whatever the frame rate.
	float time = (ctx.deltaTime < m_DodgeTimer) ? ctx.deltaTime : m_DodgeTimer;
	float speed = Tuning::Dodge::kDistance / Tuning::Dodge::kDuration;

	StepOnGrid(m_DodgeDirCol, m_DodgeDirRow, speed * time);

	m_DodgeTimer -= ctx.deltaTime;
}

void PlayerActor::LungeStep(const ActorContext& ctx)
{
	// Like the roll, the last frame covers only what is left.
	float time = (ctx.deltaTime < m_LungeTimer) ? ctx.deltaTime : m_LungeTimer;

	StepOnGrid(m_LungeDirCol, m_LungeDirRow, m_LungeSpeed * time);

	// His shadow left behind along the way.
	m_AfterimageTimer -= ctx.deltaTime;
	if (m_LungeTrail && m_AfterimageTimer <= 0.f)
	{
		std::unique_ptr<AfterimageActor> shadow(new AfterimageActor(Alignment::Dark, cosf(m_Heading)));
		shadow->SetLocalPosition(WorldX(), WorldY());
		ctx.graph->Spawn(std::move(shadow));
		m_AfterimageTimer = Tuning::DarkForm::kAfterimageGap;
	}

	m_LungeTimer -= ctx.deltaTime;
}

void PlayerActor::StepOnGrid(float dirCol, float dirRow, float tiles)
{
	float col, row;
	WorldGrid::InverseIso(LocalX(), LocalY(), col, row);

	WorldGrid::Move(col, row, dirCol * tiles, dirRow * tiles);

	float x, y;
	WorldGrid::IsoPosition(col, row, x, y);
	SetLocalPosition(x, y);
}

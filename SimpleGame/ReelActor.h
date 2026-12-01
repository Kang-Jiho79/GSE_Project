#pragma once

#include "Actor.h"
#include "BossModel.h"
#include "BossRig.h"
#include "MonsterRig.h"

// Something standing in an ending's scene that nobody plays: a thing set
// down, a piece of the god's board, a king, the pale mark, a hand come down to
// take a piece away, the gray lifting off the land or taking someone, the god
// fallen and its board coming apart. Some act once the cutscene reaches their
// step. They are only ever seen - nothing meets them.
class ReelActor : public Actor
{
public:
	// A model set down: its mesh by name, turned and sized.
	static ReelActor* Prop(const char* mesh, float yaw, float scale);
	// A king or queen of the board; and, at its step, one square on toward
	// toX,toY.
	static ReelActor* Piece(BossModel::Piece piece, float facing);
	// A king, standing or down on his knee. At its step (MoveAtStep) he walks
	// to the point and holds out his hand to whoever is faceX,faceY.
	static ReelActor* King(BossRig::Kind kind, float kneel);
	void MoveAtStep(int step, float toX, float toY);
	void Greet(float faceX, float faceY);
	// The pale mark, hanging over this spot.
	static ReelActor* Mark();
	// A pawn standing on the board.
	static ReelActor* Pawn();
	// The god's hand: unseen until its step, then down, taking the pawn
	// under it, and away.
	static ReelActor* Hand(int step);
	// Someone (an NpcLooks id) the gray takes: at the step, after delay
	// seconds, it climbs over him and he rises as one of its monsters.
	static ReelActor* Turning(const char* look, MonsterRig::Kind becomes, float delay);
	// The gray lying over the land round this spot, drawing back from it
	// outward after delay seconds.
	static ReelActor* Tide(float delay);
	// The god beaten, slumping past the corner of its board toward faceX,
	// faceY, its hands lying on the squares at the two points.
	static ReelActor* God(float faceX, float faceY, float leftX, float leftY, float rightX, float rightY);
	// The board, centred here, coming apart square by square at its step - all
	// but the path he walks off along.
	static ReelActor* Shatter(int step);

	// The cutscene has reached its next step.
	void Step();

protected:
	void OnUpdate(const ActorContext& ctx) override;
	void OnDraw(DrawList& out, const ActorContext& ctx) const override;

private:
	enum class Kind
	{
		Prop,
		Piece,
		King,
		Mark,
		Pawn,
		Hand,
		Turning,
		Tide,
		God,
		Shatter,
	};

	explicit ReelActor(Kind kind);

	void DrawKing(DrawList& out, float depth, float x, float groundY) const;
	void DrawHand(DrawList& out, float x, float groundY) const;
	void DrawTurning(DrawList& out, float depth, float x, float groundY) const;
	void DrawTide(DrawList& out, float x, float groundY) const;
	void DrawGod(DrawList& out, const ActorContext& ctx, float depth, float x, float groundY) const;
	void DrawShatter(DrawList& out, const ActorContext& ctx) const;

	Kind m_Kind;
	int m_Mesh = -1;
	int m_Carried = -1; // the pawn a hand takes
	BossModel::Piece m_Piece = BossModel::None;
	BossRig::Kind m_Rig = BossRig::Lucius;
	MonsterRig::Kind m_Monster = MonsterRig::LightKnight;
	int m_Look = -1;
	float m_Yaw = 0.f;
	float m_Scale = 1.f;
	float m_Facing = 1.f;
	float m_Kneel = 0.f;
	float m_Delay = 0.f;

	float m_Time = 0.f;
	int m_Step = 0;
	// The step it acts at (0: never), and how long since it began.
	int m_ActStep = 0;
	bool m_Acting = false;
	float m_ActTime = 0.f;
	float m_FromX = 0.f;
	float m_FromY = 0.f;
	float m_ToX = 0.f;
	float m_ToY = 0.f;
	// Whom a king greets; where the god's face and hands go.
	bool m_Greets = false;
	float m_FaceX = 0.f;
	float m_FaceY = 0.f;
	float m_HandX[2] = {};
	float m_HandY[2] = {};
};

#include "stdafx.h"
#include "EndingReel.h"
#include "Cutscenes.h"
#include "Dialogue.h"
#include "Regions.h"
#include "Progress.h"
#include "Story.h"
#include "NpcActor.h"
#include "ReelActor.h"
#include "SceneGraph.h"
#include "WorldGrid.h"
#include "MonsterRig.h"
#include "Tuning.h"
#include <cmath>
#include <cstdlib>
#include <memory>
#include <vector>

namespace
{
	using EndingReel::Segment;
	using EndingReel::Stance;

	// Ways to face, in radians: out of the screen, and along the columns.
	const float kFaceCamera = 0.7853982f;
	const float kFaceRight = 1.5707963f;
	const float kFaceLeft = -1.5707963f;

	const Segment kSavior[] =
	{
		// region           cutscene                       stage                      shown  col  row  walk      stance            tide
		{ Regions::Kinera,   Cutscenes::EndSaviorKinera,   EndingReel::Empty,         true,  0.f, 2.f, 0.f, 0.f, Stance::Standing, true },
		{ Regions::Limina,   Cutscenes::EndSaviorLimina,   EndingReel::LiminaMorning, false, 0.f, 0.f, 0.f, 0.f, Stance::Standing, true },
		{ Regions::Lumen,    Cutscenes::EndSaviorLumen,    EndingReel::LumenCrowd,    false, 0.f, 0.f, 0.f, 0.f, Stance::Standing, true },
		{ Regions::Tenebrae, Cutscenes::EndSaviorTenebrae, EndingReel::TenebraeCrowd, false, 0.f, 0.f, 0.f, 0.f, Stance::Standing, true },
		{ Regions::Wreckage, Cutscenes::EndSaviorWar,      EndingReel::Battlefield,   false, 0.f, 0.f, 0.f, 0.f, Stance::Standing, false },
	};

	const Segment kAsh[] =
	{
		{ Regions::Kinera,   Cutscenes::EndAshKinera,   EndingReel::BesideKinis,   true,  -0.8f, 2.f, 0.f, 0.f, Stance::Standing, false },
		{ Regions::Lumen,    Cutscenes::EndAshLumen,    EndingReel::LumenTurning,   false, 0.f, 0.f, 0.f, 0.f, Stance::Standing, false },
		{ Regions::Tenebrae, Cutscenes::EndAshTenebrae, EndingReel::TenebraeTurning,false, 0.f, 0.f, 0.f, 0.f, Stance::Standing, false },
		{ Regions::Limina,   Cutscenes::EndAshLimina,   EndingReel::Empty,         false, 0.f, 0.f, 0.f, 0.f, Stance::Standing, false },
		{ Regions::Bellum,   Cutscenes::EndAshBellum,   EndingReel::Empty,         true,  0.f, 0.f, 0.f, 0.f, Stance::Standing, false },
	};

	const Segment kScheme[] =
	{
		{ Regions::Kinera,     Cutscenes::EndSchemeKinera, EndingReel::Empty,        true,  0.f, 2.f, 1.f, 0.3f, Stance::Standing, true },
		{ Regions::LumenCastle, Cutscenes::EndSchemeThrone, EndingReel::FallenThrone, false, 0.f, 6.f, 0.f, 0.f, Stance::Standing, false },
		{ Regions::Bellum,     Cutscenes::EndSchemeHunt,   EndingReel::Hunters,      true,  0.f, 0.f, 0.f, 0.f, Stance::Standing, false },
		{ Regions::Realm,      Cutscenes::EndSchemeBoard,  EndingReel::TakenBoard,   false, 0.f, 3.f, 0.f, 0.f, Stance::Standing, false },
	};

	const Segment kCheckmate[] =
	{
		{ Regions::Realm, Cutscenes::EndCheckmateBoard, EndingReel::CheckedBoard, true, 0.f, 0.f, 0.f, 0.f, Stance::Standing, false },
	};

	const Segment kTrue[] =
	{
		{ Regions::Realm,          Cutscenes::EndTrueRealm,    EndingReel::FallenGod,        true,  3.f, 0.f, 1.f, 0.f, Stance::Standing, false },
		{ Regions::Kinera,         Cutscenes::EndTrueLand,     EndingReel::Empty,            false, 0.f, 0.f, 0.f, 0.f, Stance::Standing, true },
		{ Regions::LumenCastle,    Cutscenes::EndTrueLumen,    EndingReel::LumenRestored,    false, 0.f, 6.f, 0.f, 0.f, Stance::Standing, false },
		{ Regions::TenebraeCastle, Cutscenes::EndTrueTenebrae, EndingReel::TenebraeRestored, false, 0.f, 6.f, 0.f, 0.f, Stance::Standing, false },
		{ Regions::Bellum,         Cutscenes::EndTrueMeeting,  EndingReel::Meeting,          false, 0.f, 0.f, 0.f, 0.f, Stance::Standing, false },
		{ Regions::Treuga,         Cutscenes::EndTrueTreuga,   EndingReel::Neighbours,       false, 0.f, 0.f, 0.f, 0.f, Stance::Standing, false },
		{ Regions::LiminaWoods,    Cutscenes::EndTrueHome,     EndingReel::Home,             true,  0.6f, 1.8f, 0.f, 0.f, Stance::Sitting, false },
	};

	struct Reel
	{
		const Segment* segments;
		int count;
	};

	template <int N>
	Reel Of(const Segment (&segments)[N])
	{
		return { segments, N };
	}

	Reel ReelOf(int ending)
	{
		switch (ending)
		{
		case Dialogue::Savior:
		{
			return Of(kSavior);
		}
		case Dialogue::Ash:
		{
			return Of(kAsh);
		}
		case Dialogue::Scheme:
		{
			return Of(kScheme);
		}
		case Dialogue::Checkmate:
		{
			return Of(kCheckmate);
		}
		case Dialogue::True:
		{
			return Of(kTrue);
		}
		default:
		{
			return { nullptr, 0 };
		}
		}
	}

	// Someone standing where he is put, facing the way he is told.
	struct Extra
	{
		const char* look;
		float col, row; // tiles from the stage's middle
		float yaw;
	};

	const Extra kMorning[] =
	{
		{ "limina_elder", -1.2f, 0.4f, kFaceCamera },
		{ "limina_child", 0.8f, 1.2f, kFaceCamera },
	};

	const Extra kLumen[] =
	{
		{ "citizen_lumen", -3.f, -0.5f, kFaceCamera },
		{ "priest_lumen", -1.4f, -1.6f, kFaceCamera },
		{ "rumor_lucius_alba", -1.6f, 1.2f, kFaceCamera },
		{ "rumor_lucius_aura", 0.4f, 0.2f, kFaceCamera },
		{ "hamlet_mother", 1.8f, -1.2f, kFaceCamera },
		{ "pilgrim_candida", 2.2f, 1.4f, kFaceCamera },
	};

	const Extra kTenebrae[] =
	{
		{ "citizen_tenebrae", -3.f, -0.5f, kFaceCamera },
		{ "priest_tenebrae", -1.4f, -1.6f, kFaceCamera },
		{ "rumor_noctis_umbra", -1.6f, 1.2f, kFaceCamera },
		{ "rumor_noctis_crypta", 0.4f, 0.2f, kFaceCamera },
		{ "hamlet_smith", 1.8f, -1.2f, kFaceCamera },
		{ "pilgrim_obscura", 2.2f, 1.4f, kFaceCamera },
	};

	// The first two soldiers, and those who come up behind them.
	const Extra kFront[] =
	{
		{ "citizen_lumen", -1.8f, 0.f, kFaceRight },
		{ "rumor_noctis_umbra", 1.8f, 0.f, kFaceLeft },
	};
	const Extra kRanks[] =
	{
		{ "citizen_lumen", -3.4f, -1.6f, kFaceRight },
		{ "citizen_lumen", -3.4f, 1.6f, kFaceRight },
		{ "citizen_lumen", -5.f, -0.4f, kFaceRight },
		{ "citizen_lumen", -5.f, 2.6f, kFaceRight },
		{ "rumor_noctis_umbra", 3.4f, -1.6f, kFaceLeft },
		{ "rumor_noctis_umbra", 3.4f, 1.6f, kFaceLeft },
		{ "rumor_noctis_umbra", 5.f, -2.6f, kFaceLeft },
		{ "rumor_noctis_umbra", 5.f, 0.4f, kFaceLeft },
	};

	const Extra kKinisThere[] =
	{
		{ "kinis", 0.8f, 2.f, kFaceCamera },
	};

	// Where each hunter ends, round him; they start this many times as far out.
	const Extra kHunters[] =
	{
		{ "citizen_lumen", -2.6f, 0.f, 0.f },
		{ "citizen_lumen", -1.8f, -1.8f, 0.f },
		{ "citizen_lumen", -1.8f, 1.8f, 0.f },
		{ "citizen_lumen", 0.f, -2.6f, 0.f },
		{ "rumor_noctis_umbra", 2.6f, 0.f, 0.f },
		{ "rumor_noctis_umbra", 1.8f, -1.8f, 0.f },
		{ "rumor_noctis_umbra", 1.8f, 1.8f, 0.f },
		{ "rumor_noctis_umbra", 0.f, 2.6f, 0.f },
	};
	const float kHuntFrom = 3.6f;
	const float kHuntSeconds = 8.f;

	const Extra kTreugaPair[] =
	{
		{ "treuga_light_neighbour", -0.9f, 0.f, kFaceRight },
		{ "treuga_dark_neighbour", 0.9f, 0.f, kFaceLeft },
	};

	// Pawns standing about the board, clear of the middle where one is taken.
	const float kPawns[][2] =
	{
		{ -3.f, -1.f }, { -1.f, -3.f }, { 2.f, -2.f }, { 3.f, 1.f }, { 1.f, 3.f }, { -2.f, 2.f },
	};

	// What takes up room on the screen where it is: someone standing, or a
	// thing no one should be drawn over.
	struct Taken
	{
		float x, y;           // its foot, in world pixels
		float halfWidth;
		float height;
	};
	std::vector<Taken> s_Taken;
	// A person: this wide either side, and this tall.
	const float kPersonHalf = 18.f;
	const float kPersonHeight = 46.f;
	// How far round the wanted spot to look, in half-tile rings.
	const int kLookRings = 14;

	bool IsFree(float col, float row)
	{
		const float kRoom = 0.5f;
		if (WorldGrid::IsBlocked(col, row) || WorldGrid::IsBlocked(col - kRoom, row)
			|| WorldGrid::IsBlocked(col + kRoom, row) || WorldGrid::IsBlocked(col, row - kRoom)
			|| WorldGrid::IsBlocked(col, row + kRoom))
		{
			return false;
		}
		float x, y;
		WorldGrid::IsoPosition(col, row, x, y);
		for (size_t i = 0; i < s_Taken.size(); i++)
		{
			// Their shapes on the screen must not meet: side by side, or one
			// wholly above the other.
			const Taken& other = s_Taken[i];
			bool beside = fabsf(x - other.x) >= kPersonHalf + other.halfWidth;
			bool clear = (y >= other.y + other.height) || (other.y >= y + kPersonHeight);
			if (!beside && !clear)
			{
				return false;
			}
		}
		return true;
	}

	NpcActor* Person(SceneGraph& graph, const char* look, float col, float row, float yaw,
		NpcActor::Kind kind = NpcActor::Kind::Adult, Regions::Style style = Regions::Style::Mixed)
	{
		std::unique_ptr<NpcActor> person(new NpcActor(kind, style, -1));
		person->SetLook(look);
		person->Hold(yaw);
		EndingReel::Claim(col, row);
		float x, y;
		WorldGrid::IsoPosition(col, row, x, y);
		person->SetLocalPosition(x, y);
		NpcActor* placed = person.get();
		graph.Spawn(std::move(person));
		return placed;
	}

	template <int N>
	void People(SceneGraph& graph, const Extra (&extras)[N], float col, float row,
		NpcActor::Kind kind = NpcActor::Kind::Adult)
	{
		for (int i = 0; i < N; i++)
		{
			Person(graph, extras[i].look, col + extras[i].col, row + extras[i].row, extras[i].yaw, kind);
		}
	}

	ReelActor* Put(SceneGraph& graph, ReelActor* actor, float col, float row)
	{
		float x, y;
		WorldGrid::IsoPosition(col, row, x, y);
		actor->SetLocalPosition(x, y);
		graph.Spawn(std::unique_ptr<Actor>(actor));
		return actor;
	}

	// A king and queen of the board either side of him, and the square each
	// takes toward him.
	// Those the gray takes, one after another.
	template <int N>
	void Turn(SceneGraph& graph, const Extra (&extras)[N], bool light, float col, float row)
	{
		for (int i = 0; i < N; i++)
		{
			float atCol = col + extras[i].col;
			float atRow = row + extras[i].row;
			EndingReel::Claim(atCol, atRow);
			bool mage = (i % 3 == 1);
			MonsterRig::Kind becomes = light ? (mage ? MonsterRig::LightMage : MonsterRig::LightKnight)
				: (mage ? MonsterRig::DarkMage : MonsterRig::DarkKnight);
			Put(graph, ReelActor::Turning(extras[i].look, becomes, 0.3f + 0.6f * i), atCol, atRow);
		}
	}

	void Pair(SceneGraph& graph, bool light, float col, float row)
	{
		float side = light ? -1.f : 1.f;
		ReelActor* king = Put(graph, ReelActor::Piece(light ? BossModel::LightKing : BossModel::DarkKing, -side),
			col + side * 4.f, row);
		float x, y;
		WorldGrid::IsoPosition(col + side * 2.6f, row, x, y);
		king->MoveAtStep(1, x, y);
		ReelActor* queen = Put(graph, ReelActor::Piece(light ? BossModel::LightQueen : BossModel::DarkQueen, side),
			col, row + side * 4.f);
		WorldGrid::IsoPosition(col, row + side * 2.8f, x, y);
		queen->MoveAtStep(1, x, y);
	}
}

int EndingReel::Count(int ending)
{
	return ReelOf(ending).count;
}

const EndingReel::Segment& EndingReel::Get(int ending, int index)
{
	return ReelOf(ending).segments[index];
}

void EndingReel::Clear()
{
	s_Taken.clear();
}

void EndingReel::KeepOff(float col, float row, float halfWidth, float height)
{
	float x, y;
	WorldGrid::IsoPosition(col, row, x, y);
	s_Taken.push_back({ x, y, halfWidth, height });
}

void EndingReel::Claim(float& col, float& row)
{
	// The wanted spot, then rings round it.
	for (int ring = 0; ring <= kLookRings; ring++)
	{
		for (int dr = -ring; dr <= ring; dr++)
		{
			for (int dc = -ring; dc <= ring; dc++)
			{
				if (abs(dc) != ring && abs(dr) != ring)
				{
					continue;
				}
				float atCol = col + dc * 0.5f;
				float atRow = row + dr * 0.5f;
				if (IsFree(atCol, atRow))
				{
					col = atCol;
					row = atRow;
					KeepOff(col, row, kPersonHalf, kPersonHeight);
					return;
				}
			}
		}
	}
	KeepOff(col, row, kPersonHalf, kPersonHeight);
}

void EndingReel::Set(int stage, SceneGraph& graph, const Progress& progress, float col, float row)
{
	switch (stage)
	{
	case LiminaMorning:
	{
		People(graph, kMorning, col, row);
		break;
	}
	case LumenCrowd:
	{
		People(graph, kLumen, col, row);
		break;
	}
	case TenebraeCrowd:
	{
		People(graph, kTenebrae, col, row);
		break;
	}
	case Battlefield:
	{
		People(graph, kFront, col, row);
		break;
	}
	case BesideKinis:
	{
		People(graph, kKinisThere, col, row, NpcActor::Kind::Kinis);
		break;
	}
	case FallenThrone:
	{
		Put(graph, ReelActor::King(BossRig::Lucius, 1.f), col, row);
		Put(graph, ReelActor::Mark(), col, row);
		KeepOff(col, row, 40.f, 90.f);
		NpcActor* queen = Person(graph, "queen_solena", col + 1.8f, row - 1.2f, kFaceCamera, NpcActor::Kind::Queen,
			Regions::Style::Light);
		queen->SetFallen(true);
		break;
	}
	case Hunters:
	{
		for (int i = 0; i < (int)(sizeof(kHunters) / sizeof(kHunters[0])); i++)
		{
			const Extra& hunter = kHunters[i];
			NpcActor* person = Person(graph, hunter.look, col + hunter.col * kHuntFrom, row + hunter.row * kHuntFrom,
				kFaceCamera);
			float x, y;
			WorldGrid::IsoPosition(col + hunter.col, row + hunter.row, x, y);
			person->March(x, y, kHuntSeconds);
		}
		break;
	}
	case TakenBoard:
	{
		for (int i = 0; i < (int)(sizeof(kPawns) / sizeof(kPawns[0])); i++)
		{
			Put(graph, ReelActor::Pawn(), col + kPawns[i][0], row + kPawns[i][1]);
		}
		Put(graph, ReelActor::Hand(1), col, row);
		break;
	}
	case CheckedBoard:
	{
		// Whichever nations' pairs he left standing; both, if it is not said.
		bool light = !progress.Has(Story::LightPairBroken);
		bool dark = !progress.Has(Story::DarkPairBroken);
		if (light || !dark)
		{
			Pair(graph, true, col, row);
		}
		if (dark || !light)
		{
			Pair(graph, false, col, row);
		}
		// The hand for the piece he was, at the second step.
		Put(graph, ReelActor::Hand(2), col, row);
		break;
	}
	case LumenRestored:
	case TenebraeRestored:
	{
		bool light = (stage == LumenRestored);
		Put(graph, ReelActor::King(light ? BossRig::Lucius : BossRig::Noctis, 0.f), col, row);
		KeepOff(col, row, 40.f, 90.f);
		Person(graph, light ? "queen_solena" : "queen_nocta", col + 1.8f, row - 0.8f, kFaceCamera,
			NpcActor::Kind::Queen, light ? Regions::Style::Light : Regions::Style::Dark);
		// Someone sent out down the hall - to the border, with no army.
		NpcActor* envoy = Person(graph, light ? "citizen_lumen" : "citizen_tenebrae", col, row + 2.f, 0.f);
		float x, y;
		WorldGrid::IsoPosition(col, row + 9.f, x, y);
		envoy->March(x, y, kHuntSeconds);
		break;
	}
	case Neighbours:
	{
		People(graph, kTreugaPair, col, row);
		break;
	}
	case Home:
	{
		Put(graph, ReelActor::Prop("Env_House_Border_A", 0.f, Tuning::Model::kRuinHouseScale * 2.f), col, row - 2.f);
		for (int i = 0; i < 4; i++)
		{
			Put(graph, ReelActor::Prop("Env_Props_Gravestone", kFaceCamera, Tuning::Model::kThingScale),
				col - 3.6f + i * 0.2f, row - 1.8f + i * 1.1f);
		}
		break;
	}
	case LumenTurning:
	{
		Turn(graph, kLumen, true, col, row);
		break;
	}
	case TenebraeTurning:
	{
		Turn(graph, kTenebrae, false, col, row);
		break;
	}
	case FallenGod:
	{
		// Past the far corner of the board, its face come down onto it, its
		// hands lying either side.
		float faceX, faceY, leftX, leftY, rightX, rightY;
		WorldGrid::IsoPosition(col - 3.5f, row - 3.5f, faceX, faceY);
		WorldGrid::IsoPosition(col - 5.f, row + 0.5f, leftX, leftY);
		WorldGrid::IsoPosition(col + 0.5f, row - 5.f, rightX, rightY);
		Put(graph, ReelActor::God(faceX, faceY, leftX, leftY, rightX, rightY), col - 6.5f, row - 6.5f);
		Put(graph, ReelActor::Shatter(1), col, row);
		break;
	}
	case Meeting:
	{
		// Each from his own side of the field, stopping an arm's length apart.
		float lightX, lightY, darkX, darkY;
		WorldGrid::IsoPosition(col - 0.6f, row + 0.6f, lightX, lightY);
		WorldGrid::IsoPosition(col + 0.6f, row - 0.6f, darkX, darkY);
		ReelActor* lucius = Put(graph, ReelActor::King(BossRig::Lucius, 0.f), col - 3.5f, row + 3.5f);
		lucius->MoveAtStep(1, lightX, lightY);
		lucius->Greet(darkX, darkY);
		ReelActor* noctis = Put(graph, ReelActor::King(BossRig::Noctis, 0.f), col + 3.5f, row - 3.5f);
		noctis->MoveAtStep(1, darkX, darkY);
		noctis->Greet(lightX, lightY);
		KeepOff(col - 0.6f, row + 0.6f, 32.f, 90.f);
		KeepOff(col + 0.6f, row - 0.6f, 32.f, 90.f);
		// Their queens a few steps behind them.
		Person(graph, "queen_solena", col - 3.4f, row + 1.4f, kFaceRight, NpcActor::Kind::Queen,
			Regions::Style::Light);
		Person(graph, "queen_nocta", col + 1.4f, row - 3.4f, kFaceLeft, NpcActor::Kind::Queen,
			Regions::Style::Dark);
		break;
	}
	default:
	{
		break;
	}
	}
}

void EndingReel::Arrive(int stage, SceneGraph& graph, float col, float row)
{
	if (stage == Battlefield)
	{
		People(graph, kRanks, col, row);
	}
}

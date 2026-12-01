#include "stdafx.h"
#include "Cutscenes.h"
#include "Dialogue.h"

namespace
{
	using Cutscenes::Aim;
	using Cutscenes::Wash;
	using Cutscenes::Clock;

	// Anchored at the waystone: in close on him, across to the stone, back
	// to look down on the whole place, then a white wash that hides the cut
	// home.
	const Cutscenes::Shot kTest[] =
	{
		// seconds  aim           col   row   zoom  cut    bars   wash         from  to    clock         speaker  caption                                cue                        conversation  portrait                   gray
		{ 1.0f,     Aim::Player,  0.f,  0.f,  1.0f, false, true,  Wash::None,  0.f,  0.f,  Clock::Slow,  nullptr, nullptr,                               Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
		{ 2.0f,     Aim::Player,  0.f,  0.f,  2.0f, false, true,  Wash::None,  0.f,  0.f,  Clock::Slow,  nullptr, "컷신 시험  ·  그에게 다가간다",         Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
		{ 2.5f,     Aim::Anchor,  0.f,  0.f,  1.4f, false, true,  Wash::None,  0.f,  0.f,  Clock::Stop,  "시험",  "멈춘 세계 위로 카메라만 흘러간다",      Cutscenes::CueTestBurst,   -1, Cutscenes::NoPortrait, false },
		{ 2.0f,     Aim::Anchor,  2.f,  2.f,  0.6f, false, true,  Wash::None,  0.f,  0.f,  Clock::Run,   nullptr, "물러나 내려다본다",                      Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
		{ 1.0f,     Aim::Hold,    0.f,  0.f,  0.f,  false, true,  Wash::White, 0.f,  1.f,  Clock::Run,   nullptr, nullptr,                               Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
		{ 1.2f,     Aim::Player,  0.f,  0.f,  1.0f, true,  false, Wash::White, 1.f,  0.f,  Clock::Run,   nullptr, nullptr,                               Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
	};

	// Anchored at the king he has just asked. In on it as its words break
	// off; the mark comes and turns over it; then everything goes white.
	const Cutscenes::Shot kIntervention[] =
	{
		// seconds  aim           col   row   zoom  cut    bars   wash         from  to    clock         speaker  caption  cue                        conversation  portrait                   gray
		{ 0.8f,     Aim::Anchor,  0.f,  0.f,  1.6f, false, true,  Wash::None,  0.f,  0.f,  Clock::Run,   nullptr, nullptr, Cutscenes::CueGodMark,     -1, Cutscenes::NoPortrait, false },
		{ 1.8f,     Aim::Anchor,  0.f,  0.f,  1.9f, false, true,  Wash::None,  0.f,  0.f,  Clock::Run,   nullptr, nullptr, Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
		{ 1.0f,     Aim::Hold,    0.f,  0.f,  2.1f, false, true,  Wash::White, 0.f,  1.f,  Clock::Run,   nullptr, nullptr, Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
		{ 0.4f,     Aim::Hold,    0.f,  0.f,  0.f,  false, true,  Wash::White, 1.f,  1.f,  Clock::Run,   nullptr, nullptr, Cutscenes::CueIntervene,   -1, Cutscenes::NoPortrait, false },
	};

	// At Bellum, the white thinning off him; he does not know how he came
	// to be here.
	const Cutscenes::Shot kIntervened[] =
	{
		// seconds  aim           col   row   zoom  cut    bars   wash         from  to    clock         speaker  caption  cue                        conversation  portrait                   gray
		{ 1.6f,     Aim::Player,  0.f,  0.f,  1.5f, true,  true,  Wash::White, 1.f,  0.f,  Clock::Run,   nullptr, nullptr, Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
		{ 0.4f,     Aim::Player,  0.f,  0.f,  0.f,  false, true,  Wash::None,  0.f,  0.f,  Clock::Run,   nullptr, nullptr, Cutscenes::NoCue,          Dialogue::Intervened, Cutscenes::NoPortrait, false },
		{ 0.8f,     Aim::Player,  0.f,  0.f,  1.0f, false, false, Wash::None,  0.f,  0.f,  Clock::Run,   nullptr, nullptr, Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
	};

	// The specials' cut-ins: in on him as the world stops and darkens, his
	// eyes across the screen, then back out as it runs again and the special
	// goes off. About a second, since they come often.
	const Cutscenes::Shot kLimitLight[] =
	{
		// seconds  aim           col   row   zoom  cut    bars   wash         from   to     clock         speaker  caption  cue                        conversation  portrait                   gray
		{ 0.15f,    Aim::Player,  0.f,  0.f,  1.3f, false, true,  Wash::Black, 0.f,   0.45f, Clock::Stop,  nullptr, nullptr, Cutscenes::NoCue,          -1,           Cutscenes::PortraitLight,  false },
		{ 0.7f,     Aim::Player,  0.f,  0.f,  1.4f, false, true,  Wash::Black, 0.45f, 0.45f, Clock::Stop,  nullptr, nullptr, Cutscenes::NoCue,          -1,           Cutscenes::PortraitLight,  false },
		{ 0.25f,    Aim::Player,  0.f,  0.f,  1.0f, false, false, Wash::Black, 0.45f, 0.f,   Clock::Run,   nullptr, nullptr, Cutscenes::CueLimit,       -1,           Cutscenes::NoPortrait,     false },
	};

	const Cutscenes::Shot kLimitDark[] =
	{
		// seconds  aim           col   row   zoom  cut    bars   wash         from   to     clock         speaker  caption  cue                        conversation  portrait                   gray
		{ 0.15f,    Aim::Player,  0.f,  0.f,  1.3f, false, true,  Wash::Black, 0.f,   0.45f, Clock::Stop,  nullptr, nullptr, Cutscenes::NoCue,          -1,           Cutscenes::PortraitDark,   false },
		{ 0.7f,     Aim::Player,  0.f,  0.f,  1.4f, false, true,  Wash::Black, 0.45f, 0.45f, Clock::Stop,  nullptr, nullptr, Cutscenes::NoCue,          -1,           Cutscenes::PortraitDark,   false },
		{ 0.25f,    Aim::Player,  0.f,  0.f,  1.0f, false, false, Wash::Black, 0.45f, 0.f,   Clock::Run,   nullptr, nullptr, Cutscenes::CueLimit,       -1,           Cutscenes::NoPortrait,     false },
	};

	// The gray's: the colour goes with the cut-in, and the special goes off
	// while the world is still stopped - he crosses it, and only the cuts
	// he leaves are seen, until it runs again and they burst.
	const Cutscenes::Shot kLimitAsh[] =
	{
		// seconds  aim           col   row   zoom  cut    bars   wash         from   to     clock         speaker  caption  cue                        conversation  portrait                   gray
		{ 0.15f,    Aim::Player,  0.f,  0.f,  1.3f, false, true,  Wash::Black, 0.f,   0.45f, Clock::Stop,  nullptr, nullptr, Cutscenes::NoCue,          -1,           Cutscenes::PortraitAsh,    true },
		{ 0.7f,     Aim::Player,  0.f,  0.f,  1.4f, false, true,  Wash::Black, 0.45f, 0.45f, Clock::Stop,  nullptr, nullptr, Cutscenes::NoCue,          -1,           Cutscenes::PortraitAsh,    true },
		{ 0.6f,     Aim::Player,  0.f,  0.f,  1.1f, false, true,  Wash::Black, 0.45f, 0.15f, Clock::Stop,  nullptr, nullptr, Cutscenes::CueLimit,       -1,           Cutscenes::NoPortrait,     true },
		{ 0.25f,    Aim::Player,  0.f,  0.f,  1.0f, false, false, Wash::Black, 0.15f, 0.f,   Clock::Run,   nullptr, nullptr, Cutscenes::NoCue,          -1,           Cutscenes::NoPortrait,     false },
	};

	// Anchored at the king he has come back to. The mark over it, the white
	// - and out of it, a king and a queen of the board.
	const Cutscenes::Shot kTransform[] =
	{
		// seconds  aim           col   row   zoom  cut    bars   wash         from  to    clock         speaker  caption               cue                        conversation  portrait                   gray
		{ 0.8f,     Aim::Anchor,  1.f,  0.f,  1.5f, false, true,  Wash::None,  0.f,  0.f,  Clock::Run,   nullptr, nullptr,              Cutscenes::CueGodMark,     -1, Cutscenes::NoPortrait, false },
		{ 1.6f,     Aim::Anchor,  1.f,  0.f,  1.8f, false, true,  Wash::None,  0.f,  0.f,  Clock::Run,   nullptr, nullptr,              Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
		{ 1.0f,     Aim::Hold,    0.f,  0.f,  0.f,  false, true,  Wash::White, 0.f,  1.f,  Clock::Run,   nullptr, nullptr,              Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
		{ 0.3f,     Aim::Hold,    0.f,  0.f,  0.f,  false, true,  Wash::White, 1.f,  1.f,  Clock::Run,   nullptr, nullptr,              Cutscenes::CueTransform,   -1, Cutscenes::NoPortrait, false },
		{ 1.8f,     Aim::Anchor,  1.f,  0.f,  1.2f, false, true,  Wash::White, 1.f,  0.f,  Clock::Run,   nullptr, "판이 말을 되찾는다.",  Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
		{ 0.6f,     Aim::Player,  0.f,  0.f,  1.0f, false, false, Wash::None,  0.f,  0.f,  Clock::Run,   nullptr, nullptr,              Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
	};

	// Anchored at the king of the board as it falls: slowed, named, and gone
	// in the white.
	const Cutscenes::Shot kCheckmate[] =
	{
		// seconds  aim           col   row   zoom  cut    bars   wash         from  to    clock         speaker  caption       cue                        conversation  portrait                   gray
		{ 1.6f,     Aim::Anchor,  0.f,  0.f,  1.7f, false, true,  Wash::None,  0.f,  0.f,  Clock::Slow,  nullptr, "체크메이트",   Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
		{ 1.3f,     Aim::Anchor,  0.f,  0.f,  1.4f, false, true,  Wash::None,  0.f,  0.f,  Clock::Run,   nullptr, "체크메이트",   Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
		{ 0.5f,     Aim::Hold,    0.f,  0.f,  0.f,  false, true,  Wash::White, 0.f,  1.f,  Clock::Run,   nullptr, nullptr,      Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
		{ 0.2f,     Aim::Hold,    0.f,  0.f,  0.f,  false, true,  Wash::White, 1.f,  1.f,  Clock::Run,   nullptr, nullptr,      Cutscenes::CueRestorePair, -1, Cutscenes::NoPortrait, false },
		{ 1.0f,     Aim::Player,  0.f,  0.f,  1.0f, true,  false, Wash::White, 1.f,  0.f,  Clock::Run,   nullptr, nullptr,      Cutscenes::NoCue,          -1, Cutscenes::NoPortrait, false },
	};

	// Anchored at him, at the gray's heart: the white, and out of it the
	// pieces left on the board, close round him.
	const Cutscenes::Shot kCheckmateEnd[] =
	{
		// seconds  aim           col   row   zoom  cut    bars   wash         from  to    clock         speaker  caption       cue                         conversation  portrait                   gray
		{ 0.7f,     Aim::Player,  0.f,  0.f,  1.3f, false, true,  Wash::White, 0.f,  1.f,  Clock::Run,   nullptr, nullptr,      Cutscenes::NoCue,           -1, Cutscenes::NoPortrait, false },
		{ 0.2f,     Aim::Player,  0.f,  0.f,  0.f,  false, true,  Wash::White, 1.f,  1.f,  Clock::Run,   nullptr, nullptr,      Cutscenes::CueCheckmateRise, -1, Cutscenes::NoPortrait, false },
		{ 1.4f,     Aim::Player,  0.f,  0.f,  1.5f, false, true,  Wash::White, 1.f,  0.f,  Clock::Run,   nullptr, "체크.",       Cutscenes::NoCue,           -1, Cutscenes::NoPortrait, false },
		{ 1.8f,     Aim::Player,  0.f,  0.f,  1.9f, false, true,  Wash::None,  0.f,  0.f,  Clock::Stop,  nullptr, "체크메이트.",  Cutscenes::NoCue,           -1, Cutscenes::NoPortrait, false },
		{ 1.2f,     Aim::Hold,    0.f,  0.f,  0.f,  false, true,  Wash::Black, 0.f,  1.f,  Clock::Stop,  nullptr, nullptr,      Cutscenes::NoCue,           -1, Cutscenes::NoPortrait, false },
		{ 0.3f,     Aim::Hold,    0.f,  0.f,  0.f,  false, true,  Wash::Black, 1.f,  1.f,  Clock::Stop,  nullptr, nullptr,      Cutscenes::CueCheckmateEnd,  -1, Cutscenes::NoPortrait, false },
	};

	// ---- The savior: the gray lifting, the places waking, and the war again.
	const Cutscenes::Shot kEndSaviorKinera[] =
	{
		{ 1.0f, Aim::Player, 0.0f, 0.0f, 1.7f, true, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 4.5f, Aim::Player, 0.0f, 0.0f, 0.9f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "최초의 잿빛이 쓰러지고, 세상에서 잿빛이 걷혔다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 1.2f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::White, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
	};

	const Cutscenes::Shot kEndSaviorLimina[] =
	{
		{ 1.0f, Aim::Anchor, -3.0f, -1.0f, 1.2f, true, true, Wash::White, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 3.6f, Aim::Anchor, 0.0f, 0.0f, 1.6f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "숨어 살던 마을에도 아침이 왔다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 0.8f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::White, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
	};

	const Cutscenes::Shot kEndSaviorLumen[] =
	{
		{ 1.0f, Aim::Anchor, 0.0f, 0.0f, 1.6f, true, true, Wash::White, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 4.6f, Aim::Anchor, -3.0f, -3.0f, 0.9f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "두 나라는 경계에서 온 자를 구원자라 불렀다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 0.8f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::White, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
	};

	const Cutscenes::Shot kEndSaviorTenebrae[] =
	{
		{ 1.0f, Aim::Anchor, 2.0f, -2.0f, 1.1f, true, true, Wash::White, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 3.6f, Aim::Anchor, 0.0f, 0.0f, 1.5f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "구원자의 이름이 두 수도에 새겨졌다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 1.0f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
	};

	const Cutscenes::Shot kEndSaviorWar[] =
	{
		{ 1.0f, Aim::Anchor, 0.0f, 0.0f, 1.8f, true, true, Wash::Black, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 5.0f, Aim::Anchor, 0.0f, 0.0f, 1.9f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "그리고 그해가 저물기 전에, 두 나라는 다시 전쟁을 시작했다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 4.5f, Aim::Anchor, 0.0f, 0.0f, 0.8f, false, true, Wash::Black, 0.0f, 0.4f, Clock::Run, nullptr, "누군가 바라던 대로, 놀이는 다시 이어졌다.",
			Cutscenes::CueReelStep, -1, Cutscenes::NoPortrait, false, false },
		{ 1.4f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.4f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
	};

	// ---- The gray: the colour going out of everything, and the quiet.
	const Cutscenes::Shot kEndAshKinera[] =
	{
		{ 1.0f, Aim::Player, 0.0f, 0.0f, 1.8f, true, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 4.6f, Aim::Player, 0.0f, 0.0f, 1.4f, false, true, Wash::None, 0.0f, 0.0f, Clock::Slow, nullptr, "그날, 경계에서 태어난 또 한 사람이 빛과 어둠을 버렸다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, true, false },
		{ 1.0f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.0f, 1.0f, Clock::Slow, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, true, false },
	};

	const Cutscenes::Shot kEndAshLumen[] =
	{
		{ 1.0f, Aim::Anchor, 0.0f, 0.0f, 1.5f, true, true, Wash::Black, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, true, false },
		{ 6.4f, Aim::Anchor, 0.0f, 0.0f, 1.8f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "잿빛은 빛의 수도에 닿았다.",
			Cutscenes::CueReelStep, -1, Cutscenes::NoPortrait, true, false },
		{ 0.8f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, true, false },
	};

	const Cutscenes::Shot kEndAshTenebrae[] =
	{
		{ 1.0f, Aim::Anchor, 0.0f, 0.0f, 1.5f, true, true, Wash::Black, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, true, false },
		{ 6.4f, Aim::Anchor, 0.0f, 0.0f, 1.8f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "어둠의 수도에도. 남은 이들마저 잿빛의 괴물이 되었다.",
			Cutscenes::CueReelStep, -1, Cutscenes::NoPortrait, true, false },
		{ 0.8f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, true, false },
	};

	const Cutscenes::Shot kEndAshLimina[] =
	{
		{ 1.0f, Aim::Anchor, 3.0f, 2.0f, 1.4f, true, true, Wash::Black, 1.0f, 0.0f, Clock::Slow, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, true, false },
		{ 4.4f, Aim::Anchor, -3.0f, -2.0f, 1.1f, false, true, Wash::None, 0.0f, 0.0f, Clock::Slow, nullptr, "서로를 미워할 이유도, 미워할 사람도 사라져 갔다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, true, false },
		{ 0.8f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.0f, 1.0f, Clock::Slow, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, true, false },
	};

	const Cutscenes::Shot kEndAshBellum[] =
	{
		{ 1.0f, Aim::Player, 0.0f, 0.0f, 1.6f, true, true, Wash::Black, 1.0f, 0.0f, Clock::Stop, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, true, false },
		{ 4.6f, Aim::Player, 0.0f, 0.0f, 0.7f, false, true, Wash::None, 0.0f, 0.0f, Clock::Stop, nullptr, "평화는 오지 않았다. 남은 것은 고요뿐이었다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, true, false },
		{ 3.4f, Aim::Hold, 0.0f, 0.0f, 0.6f, false, true, Wash::Black, 0.0f, 0.7f, Clock::Stop, nullptr, "놀이는 끝났다. 아무도 남지 않은 채로.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, true, false },
		{ 1.4f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.7f, 1.0f, Clock::Stop, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, true, false },
	};

	// ---- The pawn left over: off to the side with the truth, and swept away.
	const Cutscenes::Shot kEndSchemeKinera[] =
	{
		{ 1.0f, Aim::Player, 0.0f, 0.0f, 1.6f, true, true, Wash::Black, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 5.0f, Aim::Player, 0.0f, 0.0f, 1.0f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "잿빛을 거절한 채, 진실만 품고 걸음을 돌렸다.",
			Cutscenes::CueReelStroll, -1, Cutscenes::NoPortrait, false, false },
		{ 1.0f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
	};

	const Cutscenes::Shot kEndSchemeThrone[] =
	{
		{ 1.0f, Aim::Anchor, 0.0f, 1.0f, 1.2f, true, true, Wash::Black, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 5.0f, Aim::Anchor, 0.0f, -1.0f, 1.9f, false, true, Wash::None, 0.0f, 0.0f, Clock::Slow, nullptr, "판의 주인은, 판을 벗어난 말이 무엇을 아는지 알고 있었다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 1.0f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.0f, 1.0f, Clock::Slow, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
	};

	const Cutscenes::Shot kEndSchemeHunt[] =
	{
		{ 1.0f, Aim::Anchor, 0.0f, 0.0f, 0.7f, true, true, Wash::Black, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 5.0f, Aim::Anchor, 0.0f, 0.0f, 0.9f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "어느 날부터 두 나라의 병사가 같은 사람을 쫓기 시작했다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 4.0f, Aim::Player, 0.0f, 0.0f, 1.7f, false, true, Wash::None, 0.0f, 0.0f, Clock::Slow, nullptr, "아무도 이유를 묻지 않았다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 1.0f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.0f, 1.0f, Clock::Slow, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
	};

	const Cutscenes::Shot kEndSchemeBoard[] =
	{
		{ 1.0f, Aim::Anchor, 0.0f, 0.0f, 1.0f, true, true, Wash::Black, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 4.4f, Aim::Anchor, 0.0f, -1.0f, 1.1f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "판을 벗어난 말은 치워졌고,",
			Cutscenes::CueReelStep, -1, Cutscenes::NoPortrait, false, false },
		{ 3.6f, Aim::Anchor, 0.0f, 0.0f, 0.7f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "놀이는 계속되었다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 1.4f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
	};

	// ---- Checkmate: no square left to him.
	const Cutscenes::Shot kEndCheckmateBoard[] =
	{
		{ 1.0f, Aim::Player, 0.0f, 0.0f, 1.8f, true, true, Wash::Black, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 3.4f, Aim::Player, 0.0f, 0.0f, 1.6f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "판을 벗어났다고 믿었다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 4.6f, Aim::Anchor, 0.0f, 0.0f, 0.8f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "그러나 판 위에는 아직 그를 잡을 말이 남아 있었다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 4.6f, Aim::Anchor, 0.0f, 0.0f, 1.2f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "킹은 한 칸씩 다가왔고, 퀸은 모든 길을 막았다.",
			Cutscenes::CueReelStep, -1, Cutscenes::NoPortrait, false, false },
		{ 3.4f, Aim::Player, 0.0f, 0.0f, 1.7f, false, true, Wash::None, 0.0f, 0.0f, Clock::Slow, nullptr, "남은 칸은 없었다.",
			Cutscenes::CueReelFall, -1, Cutscenes::NoPortrait, false, false },
		{ 0.5f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 0.5f, Aim::Anchor, 0.0f, -1.0f, 1.0f, true, true, Wash::Black, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::CueReelVanish, -1, Cutscenes::NoPortrait, false, false },
		{ 4.6f, Aim::Anchor, 0.0f, -1.0f, 0.8f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "판의 주인은 말 하나를 잃고, 말 하나를 잡았다.",
			Cutscenes::CueReelStep, -1, Cutscenes::NoPortrait, false, false },
		{ 3.2f, Aim::Anchor, 0.0f, 0.0f, 0.6f, false, true, Wash::Black, 0.0f, 0.6f, Clock::Run, nullptr, "놀이는 계속되었다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 1.4f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.6f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
	};

	// ---- Off the board: out past its edge, and what became of everyone after.
	const Cutscenes::Shot kEndTrueRealm[] =
	{
		{ 1.0f, Aim::Anchor, -4.0f, -4.0f, 0.7f, true, true, Wash::Black, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 4.6f, Aim::Anchor, -4.0f, -4.0f, 0.7f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "판의 주인이 쓰러졌다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 5.2f, Aim::Anchor, -1.0f, -1.0f, 0.6f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "신의 영역이 무너지고, 놀이판의 주인은 사라졌다.",
			Cutscenes::CueReelStep, -1, Cutscenes::NoPortrait, false, false },
		{ 4.8f, Aim::Player, 0.0f, 0.0f, 1.2f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "빛과 어둠은 처음으로, 이유 없는 미움을 잃었다.",
			Cutscenes::CueReelStroll, -1, Cutscenes::NoPortrait, false, false },
		{ 4.4f, Aim::Anchor, 5.0f, 0.0f, 0.5f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "남은 것은 그들이 쌓아 온 것뿐이었다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 1.4f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::White, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
	};

	const Cutscenes::Shot kEndTrueLumen[] =
	{
		{ 1.0f, Aim::Anchor, 0.0f, 3.0f, 1.2f, true, true, Wash::White, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 4.8f, Aim::Anchor, 0.0f, 0.0f, 1.7f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "루키우스는 처음으로 경계에 군대가 아닌 사절을 보냈다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 1.0f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
	};

	const Cutscenes::Shot kEndTrueTenebrae[] =
	{
		{ 1.0f, Aim::Anchor, 0.0f, 3.0f, 1.2f, true, true, Wash::Black, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 4.8f, Aim::Anchor, 0.0f, 0.0f, 1.7f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "녹티스는 덮어 둔 장부를 열고, 갚아야 할 이름들을 적었다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 1.0f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::White, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
	};

	const Cutscenes::Shot kEndTrueTreuga[] =
	{
		{ 1.0f, Aim::Anchor, -2.0f, 1.0f, 1.4f, true, true, Wash::White, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 4.8f, Aim::Anchor, 0.0f, 0.0f, 1.9f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "이름을 묻지 않던 이웃들이, 서로의 이름을 불렀다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 1.0f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::White, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
	};

	const Cutscenes::Shot kEndTrueHome[] =
	{
		{ 1.2f, Aim::Anchor, 0.0f, -2.0f, 1.0f, true, true, Wash::White, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 5.0f, Aim::Anchor, 0.0f, -1.0f, 1.4f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "리미나 숲 가장자리에, 작은 집 한 채가 다시 섰다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 6.0f, Aim::Player, 0.0f, 0.0f, 2.1f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "숲에 버려졌던 아이는, 처음으로 아무것도 거두지 않는 하루를 보냈다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 2.0f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::Black, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
	};

	const Cutscenes::Shot kEndTrueLand[] =
	{
		{ 1.0f, Aim::Anchor, 0.0f, 0.0f, 1.2f, true, true, Wash::White, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 5.6f, Aim::Anchor, 0.0f, 0.0f, 0.7f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "그리고 세상에서, 잿빛이 걷혔다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, false },
		{ 1.0f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::White, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
	};

	const Cutscenes::Shot kEndTrueMeeting[] =
	{
		{ 1.0f, Aim::Anchor, 0.0f, 0.0f, 1.4f, true, true, Wash::White, 1.0f, 0.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 4.2f, Aim::Anchor, 0.0f, 0.0f, 1.6f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "두 왕은 옛 전장에서 만났다. 군대 없이.",
			Cutscenes::CueReelStep, -1, Cutscenes::NoPortrait, false, true },
		{ 4.6f, Aim::Anchor, 0.0f, 0.0f, 2.3f, false, true, Wash::None, 0.0f, 0.0f, Clock::Run, nullptr, "그리고 처음으로, 서로에게 빈손을 내밀었다.",
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
		{ 1.0f, Aim::Hold, 0.0f, 0.0f, 0.0f, false, true, Wash::White, 0.0f, 1.0f, Clock::Run, nullptr, nullptr,
			Cutscenes::NoCue, -1, Cutscenes::NoPortrait, false, true },
	};

	const Cutscenes::Script kScripts[Cutscenes::Count] =
	{
		{ kTest, sizeof(kTest) / sizeof(kTest[0]) },
		{ kIntervention, sizeof(kIntervention) / sizeof(kIntervention[0]) },
		{ kIntervened, sizeof(kIntervened) / sizeof(kIntervened[0]) },
		{ kLimitLight, sizeof(kLimitLight) / sizeof(kLimitLight[0]) },
		{ kLimitDark, sizeof(kLimitDark) / sizeof(kLimitDark[0]) },
		{ kLimitAsh, sizeof(kLimitAsh) / sizeof(kLimitAsh[0]) },
		{ kTransform, sizeof(kTransform) / sizeof(kTransform[0]) },
		{ kCheckmate, sizeof(kCheckmate) / sizeof(kCheckmate[0]) },
		{ kCheckmateEnd, sizeof(kCheckmateEnd) / sizeof(kCheckmateEnd[0]) },
		{ kEndSaviorKinera, sizeof(kEndSaviorKinera) / sizeof(kEndSaviorKinera[0]) },
		{ kEndSaviorLimina, sizeof(kEndSaviorLimina) / sizeof(kEndSaviorLimina[0]) },
		{ kEndSaviorLumen, sizeof(kEndSaviorLumen) / sizeof(kEndSaviorLumen[0]) },
		{ kEndSaviorTenebrae, sizeof(kEndSaviorTenebrae) / sizeof(kEndSaviorTenebrae[0]) },
		{ kEndSaviorWar, sizeof(kEndSaviorWar) / sizeof(kEndSaviorWar[0]) },
		{ kEndAshKinera, sizeof(kEndAshKinera) / sizeof(kEndAshKinera[0]) },
		{ kEndAshLumen, sizeof(kEndAshLumen) / sizeof(kEndAshLumen[0]) },
		{ kEndAshTenebrae, sizeof(kEndAshTenebrae) / sizeof(kEndAshTenebrae[0]) },
		{ kEndAshLimina, sizeof(kEndAshLimina) / sizeof(kEndAshLimina[0]) },
		{ kEndAshBellum, sizeof(kEndAshBellum) / sizeof(kEndAshBellum[0]) },
		{ kEndSchemeKinera, sizeof(kEndSchemeKinera) / sizeof(kEndSchemeKinera[0]) },
		{ kEndSchemeThrone, sizeof(kEndSchemeThrone) / sizeof(kEndSchemeThrone[0]) },
		{ kEndSchemeHunt, sizeof(kEndSchemeHunt) / sizeof(kEndSchemeHunt[0]) },
		{ kEndSchemeBoard, sizeof(kEndSchemeBoard) / sizeof(kEndSchemeBoard[0]) },
		{ kEndCheckmateBoard, sizeof(kEndCheckmateBoard) / sizeof(kEndCheckmateBoard[0]) },
		{ kEndTrueRealm, sizeof(kEndTrueRealm) / sizeof(kEndTrueRealm[0]) },
		{ kEndTrueLumen, sizeof(kEndTrueLumen) / sizeof(kEndTrueLumen[0]) },
		{ kEndTrueTenebrae, sizeof(kEndTrueTenebrae) / sizeof(kEndTrueTenebrae[0]) },
		{ kEndTrueTreuga, sizeof(kEndTrueTreuga) / sizeof(kEndTrueTreuga[0]) },
		{ kEndTrueHome, sizeof(kEndTrueHome) / sizeof(kEndTrueHome[0]) },
		{ kEndTrueLand, sizeof(kEndTrueLand) / sizeof(kEndTrueLand[0]) },
		{ kEndTrueMeeting, sizeof(kEndTrueMeeting) / sizeof(kEndTrueMeeting[0]) },
	};
}

const Cutscenes::Script& Cutscenes::Get(int id)
{
	return kScripts[id];
}

#include "stdafx.h"
#include "Dialogue.h"
#include "Progress.h"
#include "Quests.h"

// What the story does to a conversation: which one actually plays, and what having heard one to its end changes.

int Dialogue::Resolve(int id, const Progress& progress)
{
	bool escaped = progress.Has(Story::EscapedGodInfluence);
	switch (id)
	{
	case PriestOnGodLight:
	{
		return escaped ? PriestErrorLight : PriestOnGodLight;
	}
	case PriestOnGodDark:
	{
		return escaped ? PriestErrorDark : PriestOnGodDark;
	}
	case RumorLucius:
	{
		return progress.recognizedByLucius ? RecognizedLucius : RumorLucius;
	}
	case RumorNoctis:
	{
		return progress.recognizedByNoctis ? RecognizedNoctis : RumorNoctis;
	}
	// The pilgrims on the roads to the capitals talk as the townsfolk do,
	// once their king has acknowledged him.
	case PilgrimCandida:
	{
		return progress.recognizedByLucius ? RecognizedLucius : PilgrimCandida;
	}
	case PilgrimObscura:
	{
		return progress.recognizedByNoctis ? RecognizedNoctis : PilgrimObscura;
	}
	case EveningKeeper:
	{
		return progress.metEveningKeeper ? EveningKeeperAgain : EveningKeeper;
	}
	case PilgrimRest:
	{
		return progress.Has(Story::KnowsOneGod) ? PilgrimRestKnowing : PilgrimRest;
	}
	case AlbaMother:
	{
		bool carrying = Quests::StageOf(progress, Quests::PilgrimLetter) == Quests::Active;
		return carrying ? AlbaMotherLetter : AlbaMother;
	}
	// Only once he has heard of the collusion is there anything to ask. Free
	// of the god, he finds the god taking the king back mid-word - and once
	// that pair is broken, the king can only repeat itself.
	case KingLucius:
	{
		if (progress.Has(Story::LightPairBroken))
		{
			return KingLuciusFallen;
		}
		if (escaped)
		{
			return KingLuciusRise;
		}
		bool ask = progress.Has(Story::KnowsCollusion) && !progress.Has(Story::AskedLucius);
		return ask ? KingLuciusAsk : KingLucius;
	}
	case KingNoctis:
	{
		if (progress.Has(Story::DarkPairBroken))
		{
			return KingNoctisFallen;
		}
		if (escaped)
		{
			return KingNoctisRise;
		}
		bool ask = progress.Has(Story::KnowsCollusion) && !progress.Has(Story::AskedNoctis);
		return ask ? KingNoctisAsk : KingNoctis;
	}
	case QueenSolena:
	{
		if (progress.Has(Story::LightPairBroken))
		{
			return QueenSolenaFallen;
		}
		return progress.recognizedByLucius ? QueenSolenaAfter : QueenSolena;
	}
	case QueenSolenaOnGod:
	{
		return escaped ? QueenSolenaError : QueenSolenaOnGod;
	}
	case QueenNocta:
	{
		if (progress.Has(Story::DarkPairBroken))
		{
			return QueenNoctaFallen;
		}
		return progress.recognizedByNoctis ? QueenNoctaAfter : QueenNocta;
	}
	case QueenNoctaOnGod:
	{
		return escaped ? QueenNoctaError : QueenNoctaOnGod;
	}
	default:
	{
		return id;
	}
	}
}

void Dialogue::Finish(int id, Progress& progress)
{
	switch (id)
	{
	case KinisFirst:
	{
		progress.Set(Story::KnowsCollusion);
		break;
	}
	// One king failing to hear is strange; both is no accident.
	case KingLuciusError:
	case KingNoctisError:
	{
		progress.Set(Story::AskedKingAboutCollusion);
		if (progress.Has(Story::AskedLucius) && progress.Has(Story::AskedNoctis))
		{
			progress.Set(Story::SawKingAnomaly);
		}
		break;
	}
	case RescueLight:
	{
		progress.Set(Story::RescuedLight);
		break;
	}
	case RescueDark:
	{
		progress.Set(Story::RescuedDark);
		break;
	}
	case EavesdropChosen:
	case ChosenLater:
	{
		progress.Set(Story::KnowsOneGod);
		progress.Set(Story::EscapedGodInfluence);
		break;
	}
	case EavesdropClouded:
	case EavesdropUnaware:
	{
		progress.Set(Story::KnowsOneGod);
		break;
	}
	case RenewedWar:
	{
		progress.Set(Story::SawRenewedWar);
		break;
	}
	case KinisLastBroken:
	case KinisLastClear:
	{
		progress.Set(Story::KnowsWorldTruth);
		break;
	}
	case GodMeeting:
	{
		progress.Set(Story::MetTheGod);
		break;
	}
	case EveningKeeper:
	{
		progress.metEveningKeeper = true;
		break;
	}
	// The king's words broken off: the god takes the pair back as its pieces.
	case KingLuciusRise:
	{
		progress.Set(Story::LightPairRisen);
		break;
	}
	case KingNoctisRise:
	{
		progress.Set(Story::DarkPairRisen);
		break;
	}
	// The notice boards' requests, done.
	case Signpost:
	{
		Quests::Fulfil(Quests::BrokenSignpost, progress);
		break;
	}
	case MerchantSaved:
	{
		Quests::Fulfil(Quests::StrandedMerchant, progress);
		break;
	}
	case AlbaMotherLetter:
	{
		Quests::Fulfil(Quests::PilgrimLetter, progress);
		break;
	}
	case LostLantern:
	{
		Quests::Fulfil(Quests::LostLantern, progress);
		break;
	}
	default:
	{
		break;
	}
	}
}

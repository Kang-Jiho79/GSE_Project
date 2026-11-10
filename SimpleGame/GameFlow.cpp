/*
Copyright 2022 Lee Taek Hee (Tech University of Korea)

This program is free software: you can redistribute it and/or modify
it under the terms of the What The Hell License. Do it plz.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY.
*/

#include "stdafx.h"
#include "GameState.h"

// The screens over the world, saving, and starting over or going on.

// Outside the game proper: the title, naming him, or how it ended.
bool IsInMenu()
{
	return g_Title.IsOpen() || g_NameEntry.IsOpen() || g_Ending.IsOpen();
}

// A screen over the world that holds it still while it is open.
bool IsOverlayOpen()
{
	return IsInMenu() || g_WorldMap.IsOpen() || g_TemplePanel.IsOpen() || g_StatusScreen.IsOpen() || g_Dialogue.IsOpen()
		|| g_DialogueLog.IsOpen() || g_QuestBoard.IsOpen() || g_QuestLog.IsOpen();
}

// What the newest upgrade brings, across the top.
void AnnounceGrowth()
{
	if (g_Status.upgrades <= g_SeenUpgrades)
	{
		return;
	}
	g_SeenUpgrades = g_Status.upgrades;
	const char* gift = Growth::GiftOf(g_Status.upgrades);
	std::string notice = "강화 " + std::to_string(g_Status.upgrades);
	if (gift != nullptr)
	{
		notice += "  ·  ";
		notice += gift;
	}
	g_Hud.Notify(notice);
}

void MarkSaved()
{
	g_SavedRegion = g_Scene.CurrentRegion();
	g_SavedMilestones = SaveGame::Milestones(g_Progress);
}

void SaveJourney(const char* notice)
{
	if (SaveGame::Write(g_Status, g_Progress, g_Scene.CurrentRegion()))
	{
		MarkSaved();
		g_Hud.Notify(notice);
	}
	else
	{
		g_Hud.Notify("기록하지 못했다");
	}
}

// Saved on its own whenever he reaches another region or the story moves on -
// but never mid-conversation, mid-duel, or fallen.
void AutoSave()
{
	if (IsOverlayOpen() || g_Status.formLocked || g_Status.health <= 0.f || g_Scene.HoldsSave())
	{
		return;
	}
	if (g_Scene.CurrentRegion() == g_SavedRegion && SaveGame::Milestones(g_Progress) == g_SavedMilestones)
	{
		return;
	}
	SaveJourney("자동 기록");
}

void ResetInput()
{
	g_MoveUp = false;
	g_MoveDown = false;
	g_MoveLeft = false;
	g_MoveRight = false;
	g_AttackHeld = false;
	g_InteractHeld = false;
	g_SwitchFormHeld = false;
	g_ConfirmHeld = false;
}

// From the beginning, under the name he chose. Nothing is saved until the
// story first moves on, so quitting at once leaves an old save as it was.
void StartNewGame(const std::string& name)
{
	g_Status = PlayerStatus();
	g_Progress = Progress();
	g_Progress.heroName = name;
	g_DialogueLog.Clear();
	g_Dialogue.Close();
	g_NameEntry.Close();
	g_Title.Close();
	ResetInput();

	g_Scene.NewGame();
	MarkSaved();
	g_SeenUpgrades = g_Status.upgrades;
}

void ContinueGame()
{
	PlayerStatus status;
	Progress progress;
	int region;
	if (!SaveGame::Read(status, progress, region))
	{
		g_Title.Open(SaveGame::Exists(), SaveGame::EndingsSeen());
		g_Hud.Notify("기록을 읽지 못했다");
		return;
	}

	g_Status = status;
	g_Progress = progress;
	g_DialogueLog.Clear();
	g_Dialogue.Close();
	g_Title.Close();
	ResetInput();

	g_Scene.Continue(region);
	MarkSaved();
	g_SeenUpgrades = g_Status.upgrades;
}

// On through the ending, and back to the title at the end of it.
void AdvanceEnding()
{
	g_Ending.Advance();
	if (g_Ending.IsFinished())
	{
		g_Ending.Close();
		g_Title.Open(SaveGame::Exists(), SaveGame::EndingsSeen());
	}
}

void ConfirmTitle()
{
	switch (g_Title.Confirm())
	{
	case TitleScreen::Pick::NewGame:
	{
		g_Title.Close();
		g_NameEntry.Open(SaveGame::Exists());
		break;
	}
	case TitleScreen::Pick::Continue:
	{
		ContinueGame();
		break;
	}
	case TitleScreen::Pick::Quit:
	{
		glfwSetWindowShouldClose(g_Window, GLFW_TRUE);
		break;
	}
	default:
	{
		break;
	}
	}
}

// Everything but a conversation, which only ends by being read through.
void CloseOverlays()
{
	g_WorldMap.Close();
	g_TemplePanel.Close();
	g_StatusScreen.Close();
	g_DialogueLog.Close();
	g_QuestBoard.Close();
	g_QuestLog.Close();
}

// The world map, opened to look or to travel, with where the main road leads
// marked on it.
void OpenWorldMap(bool travel)
{
	int where;
	float col, row;
	g_Scene.MapLocation(where, col, row);
	int goals[2];
	int count = Quests::MainTargets(g_Progress, goals);
	g_WorldMap.SetGoals(goals, count);
	g_WorldMap.Open(where, g_Scene.VisitedRegions(), col, row, travel);
}

// F on the notice board's chosen request: taken up, or reported and paid -
// and whatever is said in thanks, said.
void ConfirmQuest()
{
	std::string notice;
	int script, refresh;
	if (!g_QuestBoard.Confirm(g_Status, g_Progress, notice, script, refresh))
	{
		return;
	}
	g_Hud.Notify(notice);
	g_Scene.RefreshRegion(refresh);
	if (script >= 0)
	{
		g_QuestBoard.Close();
		g_Dialogue.Open(script, g_Progress);
	}
}

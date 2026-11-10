/*
Copyright 2022 Lee Taek Hee (Tech University of Korea)

This program is free software: you can redistribute it and/or modify
it under the terms of the What The Hell License. Do it plz.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY.
*/

#include "stdafx.h"
#include "GameState.h"

// Every global the game's files share, defined once (declared in GameState.h).

int WINDOW_SIZE_X = kWindowWantX;
int WINDOW_SIZE_Y = kWindowWantY;

GLFWwindow* g_Window = NULL;
Renderer* g_Renderer = NULL;
PostProcess* g_PostProcess = NULL;
TextRenderer* g_Text = NULL;
PlayerStatus g_Status;
Progress g_Progress;
Scene g_Scene(g_Progress);
Hud g_Hud;
WorldMapScreen g_WorldMap;
TemplePanel g_TemplePanel;
StatusScreen g_StatusScreen;
QuestBoard g_QuestBoard;
QuestLog g_QuestLog;
// Watching from a browser (F4); off until switched on.
Monitor g_Monitor;
JsonWriter g_MonitorJson;
DialogueBox g_Dialogue;
DialogueLog g_DialogueLog;
TitleScreen g_Title;
NameEntryScreen g_NameEntry;
EndingScreen g_Ending;

// Real seconds since launch, for anything on a menu that breathes or blinks.
float g_MenuTime = 0.f;

bool g_MoveUp = false;
bool g_MoveDown = false;
bool g_MoveLeft = false;
bool g_MoveRight = false;
bool g_AttackHeld = false;
bool g_RunHeld = false;
// F, Space and Enter held down, for skipping a cutscene.
bool g_InteractHeld = false;
bool g_SwitchFormHeld = false;
bool g_ConfirmHeld = false;

// What was last written to the save, so an autosave happens only when there
// is something new: another region, or another step in the story.
// The last upgrade said aloud, so each new one is announced once.
int g_SeenUpgrades = 0;

int g_SavedRegion = -1;
int g_SavedMilestones = -1;

// When the last frame began, in seconds since GLFW started; below zero
// before the first.
double g_LastTime = -1.0;

// Pixels relative to the window center - the same space the player is drawn
// in, since the camera always centers on him.
float g_MouseX = 0.f;
float g_MouseY = 0.f;

// Set by the key callback, consumed by the next frame, so a press is seen
// exactly once however long the key is held.
bool g_SwitchFormPressed = false;
bool g_DodgePressed = false;
bool g_SkillPressed = false;
bool g_SpecialPressed = false;
bool g_LimitPressed = false;
bool g_InteractPressed = false;

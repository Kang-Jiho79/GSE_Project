#pragma once

// What the game's files share, so the window, the input, the screens and the frame can each
// live in a file of their own: every global (defined in GameState.cpp) and every function
// that more than one of them calls.

#include <iostream>
#include <cctype>
#include "Dependencies\glew.h"
// The window, its context and its input. glew.h has the GL headers already.
#define GLFW_INCLUDE_NONE
#include "Dependencies\GLFW\include\GLFW\glfw3.h"

#include "Renderer.h"
#include "Scene.h"
#include "Hud.h"
#include "PlayerStatus.h"
#include "Profiler.h"
#include "InputMap.h"
#include "Palette.h"
#include "PostProcess.h"
#include "TextRenderer.h"
#include "WorldMapScreen.h"
#include "TemplePanel.h"
#include "QuestBoard.h"
#include "QuestLog.h"
#include "Quests.h"
#include "Monitor.h"
#include "JsonWriter.h"
#include "StatusScreen.h"
#include "Cutscenes.h"
#include "DialogueBox.h"
#include "DialogueLog.h"
#include "TitleScreen.h"
#include "NameEntryScreen.h"
#include "SaveGame.h"
#include "EndingScreen.h"
#include "Growth.h"
#include <string>
#include "Regions.h"
#include "Progress.h"
#include "Models.h"

// The window: this large where the screen has room, shrunk to fit (keeping
// its shape) where it does not. Set once in main, before anything is made.
const int kWindowWantX = 1600;
const int kWindowWantY = 900;
extern int WINDOW_SIZE_X;
extern int WINDOW_SIZE_Y;

extern GLFWwindow* g_Window;
extern Renderer* g_Renderer;
extern PostProcess* g_PostProcess;
extern TextRenderer* g_Text;
extern PlayerStatus g_Status;
extern Progress g_Progress;
extern Scene g_Scene;
extern Hud g_Hud;
extern WorldMapScreen g_WorldMap;
extern TemplePanel g_TemplePanel;
extern StatusScreen g_StatusScreen;
extern QuestBoard g_QuestBoard;
extern QuestLog g_QuestLog;
// Watching from a browser (F4); off until switched on.
extern Monitor g_Monitor;
extern JsonWriter g_MonitorJson;
extern DialogueBox g_Dialogue;
extern DialogueLog g_DialogueLog;
extern TitleScreen g_Title;
extern NameEntryScreen g_NameEntry;
extern EndingScreen g_Ending;
// Real seconds since launch, for anything on a menu that breathes or blinks.
extern float g_MenuTime;
extern bool g_MoveUp;
extern bool g_MoveDown;
extern bool g_MoveLeft;
extern bool g_MoveRight;
extern bool g_AttackHeld;
extern bool g_RunHeld;
// F, Space and Enter held down, for skipping a cutscene.
extern bool g_InteractHeld;
extern bool g_SwitchFormHeld;
extern bool g_ConfirmHeld;
// What was last written to the save, so an autosave happens only when there
// is something new: another region, or another step in the story.
// The last upgrade said aloud, so each new one is announced once.
extern int g_SeenUpgrades;
extern int g_SavedRegion;
extern int g_SavedMilestones;
// When the last frame began, in seconds since GLFW started; below zero
// before the first.
extern double g_LastTime;
// Pixels relative to the window center - the same space the player is drawn
// in, since the camera always centers on him.
extern float g_MouseX;
extern float g_MouseY;
// Set by the key callback, consumed by the next frame, so a press is seen
// exactly once however long the key is held.
extern bool g_SwitchFormPressed;
extern bool g_DodgePressed;
extern bool g_SkillPressed;
extern bool g_SpecialPressed;
extern bool g_LimitPressed;
extern bool g_InteractPressed;

// Screens, saving and starting over (GameFlow.cpp)
bool IsInMenu();
bool IsOverlayOpen();
void AnnounceGrowth();
void MarkSaved();
void SaveJourney(const char* notice);
void AutoSave();
void ResetInput();
void StartNewGame(const std::string& name);
void ContinueGame();
void AdvanceEnding();
void ConfirmTitle();
void CloseOverlays();
void OpenWorldMap(bool travel);
void ConfirmQuest();

// Keys, the mouse and what they mean (GameInput.cpp)
void OverlayKey(int lowered);
void UpdateMousePosition(int x, int y);
void MouseInput(int button, int state, int x, int y);
void KeyInput(unsigned char key, int x, int y);
void KeyInputUp(unsigned char key, int x, int y);
void SpecialKeyInput(int key, int x, int y);
void SpecialKeyInputUp(int key, int x, int y);
int TypedKey(int key, int mods);
void OnKey(GLFWwindow* window, int key, int scancode, int action, int mods);
void OnMouseButton(GLFWwindow* window, int button, int action, int mods);
void OnCursorMove(GLFWwindow* window, double x, double y);

// One frame, drawn and updated (GameFrame.cpp)
void RenderScene(void);
void Idle(void);

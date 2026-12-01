#pragma once

#include <string>

class Renderer;
class TextRenderer;
struct Progress;

// The card at the end of an ending, once it has been told in the world: its
// name, the last name he was known by and what he chose, over a dark of its
// own. Read, the game goes back to the title.
class EndingScreen
{
public:
	// ending: a Dialogue::EndingId. firstTime: never reached before, and
	// marked as new. progress: what he did, written under the name.
	void Open(int ending, bool firstTime, const Progress& progress);
	void Close();
	bool IsOpen() const;
	// Read, and past it.
	bool IsFinished() const;

	// Real time: the card fades in.
	void Update(float deltaTime);
	// The rest of the fade at once if it is still coming in, otherwise done.
	void Advance();

	void Render(Renderer* renderer, TextRenderer* text, int windowSizeX, int windowSizeY) const;

private:
	bool m_Open = false;
	int m_Ending = 0;
	bool m_FirstTime = false;
	float m_Time = 0.f;
	bool m_Finished = false;

	// The record: his last name, his choice, the pairs he broke.
	std::string m_Title;
	std::string m_Choice;
	std::string m_Pairs;
};

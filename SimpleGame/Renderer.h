#pragma once

#include <vector>

#include "Dependencies\glew.h"
#include "Shader.h"
#include "MeshCache.h"

// All positions and sizes are in pixels, with the origin at the window center,
// +x to the right and +y up.
//
// The world's models (Models) are drawn here too, each mesh's instances in
// one instanced call, against a depth buffer the world's flat shapes share:
// a shape and a model hide each other by their depth on the ground.
//
// Nothing is drawn on the spot. Every shape is queued as one instance of the
// shared unit quad, and the queue is drawn in a single instanced call at the
// next state change (a clip) or at EndFrame. Queue order is draw order, so a
// depth-sorted list stays depth-sorted - it just costs one draw call instead
// of one per shape.
class Renderer
{
public:
	// How what is drawn from now on meets the depth buffer.
	enum class DepthMode
	{
		Off,    // not at all - the HUD, the screens
		Ground, // the flat ground: drawn under everything, leaving no depth
		Solid,  // everything standing: tested and written
	};

	// One placed model: where its foot is on screen and its tile depth there,
	// which way it is turned (radians about the up axis), how large (1 is its
	// own size), how lit and fogged, how washed toward white, a tint over its
	// colours and how strongly its glowing parts glow, and whether it is a
	// figure to be outlined.
	struct MeshInstance
	{
		float x, y, depth, yaw;
		float scale, shade, fog, flash;
		float tintR, tintG, tintB, glow;
		float figure, pitch, roll, lift;
		float stretch, spare0, spare1, spare2;
	};

	Renderer(int windowSizeX, int windowSizeY);
	~Renderer();

	bool IsInitialized();

	void DrawSolidRect(float x, float y, float width, float height, float r, float g, float b, float a);
	// Rhombus measured corner to corner - the ground tile shape a quarter view needs,
	// and the shape of the vessel gauge.
	void DrawSolidDiamond(float x, float y, float width, float height, float r, float g, float b, float a);
	// Quad spanning two arbitrary edge vectors from its center. Slanted edges are what
	// make the side faces of an isometric box, so this is what gives the world volume.
	void DrawSolidQuad(float x, float y, float edgeAX, float edgeAY, float edgeBX, float edgeBY,
		float r, float g, float b, float a);
	// Four corners given outright, wound bottom-left, top-left, top-right,
	// bottom-right. Lets a face taper, which is what keeps the world from being
	// made entirely of right angles.
	void DrawSolidCorners(const float corners[8], float r, float g, float b, float a);

	// How much everything queued from now on glows under bloom, 0..1. Sticks
	// until changed; the HUD leaves it at 0.
	void SetGlow(float glow);
	// Whether everything queued from now on is part of a figure - someone
	// standing in the world, to be outlined. Sticks until changed.
	void SetFigure(bool figure);
	// How much larger everything queued from now on is drawn, about the
	// window's centre - the camera closing in (above 1) or drawing back. Only
	// the world is zoomed: set it back to 1 before the HUD.
	void SetWorldZoom(float zoom);

	// The tile depth everything queued from now on is drawn at. Sticks until
	// changed.
	void SetQuadDepth(float depth);
	void SetDepthMode(DepthMode mode);

	// Models: queued by mesh, drawn when FlushMeshes is called (in Solid).
	// The fog colour the world fades into, for the models.
	void QueueMesh(int mesh, const MeshInstance& instance);
	void FlushMeshes();
	void SetFogColor(float r, float g, float b);

	// Confines drawing to a rectangle so a shape can be drawn partially filled.
	// Both flush whatever is queued first, since a clip is a state change.
	void SetClip(float left, float bottom, float width, float height);
	void ClearClip();

	// Draws whatever is still queued. Must be called before the buffers swap.
	void EndFrame();

	// Draw calls is the number of instanced draws actually issued; quads is how
	// many shapes went into them. After batching the first should stay small and
	// flat while the second is the real measure of the frame's work.
	unsigned int DrawCallCount() const;
	unsigned int QuadCount() const;
	void ResetCounts();

private:
	// Exactly what the vertex shader reads per instance, laid out in order.
	struct Instance
	{
		float cornerLo[4]; // bottom-left, bottom-right
		float cornerHi[4]; // top-left, top-right
		float color[4];
		float material[2]; // glow, figure
		float depth;
	};

	void Initialize(int windowSizeX, int windowSizeY);
	void CreateVertexBufferObjects();
	void CacheShaderLocations();
	void CreateVertexArray();
	// corners are in pixels, wound bottom-left, top-left, top-right, bottom-right
	void QueueCorners(const float corners[8], float r, float g, float b, float a);
	void Flush();
	void InitializeMeshes();

	bool m_Initialized = false;

	int m_WindowSizeX = 0;
	int m_WindowSizeY = 0;

	Shader m_Shader;
	MeshCache m_MeshCache;
	GLuint m_VBORect = 0;
	GLuint m_VBOInstances = 0;
	GLuint m_VAO = 0;

	GLint m_AttribPosition = -1;
	GLint m_AttribCornerLo = -1;
	GLint m_AttribCornerHi = -1;
	GLint m_AttribColor = -1;
	GLint m_AttribMaterial = -1;
	GLint m_AttribDepth = -1;

	float m_Glow = 0.f;
	float m_Figure = 0.f;
	float m_Zoom = 1.f;
	float m_Depth = 0.f;
	DepthMode m_DepthMode = DepthMode::Off;

	// The models' program, its layout over the shared model buffer and the
	// per-instance buffer, and each mesh's instances queued this frame.
	bool m_MeshesReady = false;
	Shader m_MeshShader;
	GLuint m_MeshVAO = 0;
	GLuint m_MeshInstances = 0;
	GLint m_UniformScale = -1;
	GLint m_UniformTilesPerMetre = -1;
	GLint m_UniformPixelsPerMetreUp = -1;
	GLint m_UniformFogColor = -1;
	float m_FogColor[3] = { 0.f, 0.f, 0.f };
	std::vector<std::vector<MeshInstance>> m_MeshQueues;
	std::vector<int> m_MeshesQueued;

	std::vector<Instance> m_Pending;

	unsigned int m_DrawCallCount = 0;
	unsigned int m_QuadCount = 0;
};

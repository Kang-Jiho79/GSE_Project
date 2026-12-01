#include "stdafx.h"
#include "Models.h"
#include "Tuning.h"
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
	// Where the models may be, from wherever the game was started.
	const char* const kRoots[] =
	{
		"../Assets/Models/",
		"Assets/Models/",
		"../../Assets/Models/",
		"../../../Assets/Models/",
	};

	// Every file the generator writes.
	const char* const kFiles[] =
	{
		"Env/Env_Trees.obj",
		"Env/Env_Rocks.obj",
		"Env/Env_Ruins.obj",
		"Env/Env_Houses.obj",
		"Env/Env_Temples.obj",
		"Env/Env_Altar.obj",
		"Env/Env_Capital.obj",
		"Env/Env_ThroneRoom.obj",
		"Env/Env_Props.obj",
		"Env/Env_Landmarks.obj",
		"Env/Env_Arena.obj",
		"NPC/NPC_Body.obj",
		"NPC/NPC_Hair.obj",
		"NPC/NPC_Mark.obj",
		"NPC/NPC_Outfit.obj",
		"NPC/NPC_Headgear.obj",
		"NPC/NPC_Beard.obj",
		"NPC/NPC_Prop.obj",
		"Hero/Hero_Body.obj",
		"Hero/Hero_Forms.obj",
		"Monster/Monster_LightKnight.obj",
		"Monster/Monster_DarkKnight.obj",
		"Monster/Monster_LightMage.obj",
		"Monster/Monster_DarkMage.obj",
		"Boss/Boss_TaintedPawn.obj",
		"Boss/Boss_TaintedBishop.obj",
		"Boss/Boss_TaintedRook.obj",
		"Boss/Boss_PawnSoldier.obj",
		"Boss/Boss_Stones.obj",
		"Boss/Boss_GodRook.obj",
		"Boss/Boss_GodKnight.obj",
		"Boss/Boss_LightKing.obj",
		"Boss/Boss_LightQueen.obj",
		"Boss/Boss_DarkKing.obj",
		"Boss/Boss_DarkQueen.obj",
		"Boss/Boss_Lucius.obj",
		"Boss/Boss_Noctis.obj",
		"Boss/Boss_Kinis.obj",
		"Boss/Boss_WitnessLamp.obj",
		"Boss/Boss_Snare.obj",
		"Boss/Boss_Shade.obj",
		"Boss/Boss_God.obj",
		"Boss/Boss_WardCore.obj",
		"Boss/Boss_GodMark.obj",
	};

	struct Material
	{
		float color[3] = { 0.5f, 0.5f, 0.5f };
		float glow = 0.f;
		// Which npc_* slot it is, or -1: those are repainted per person.
		int slot = -1;
	};

	const char* const kNpcSlotNames[Models::NpcSlotCount] =
	{
		"npc_main", "npc_under", "npc_trim", "npc_metal", "npc_leather", "npc_accent", "npc_skin", "npc_hair",
		"npc_eye", "npc_wood",
	};

	struct Mesh
	{
		int first = 0;
		int count = 0;
		float min[3] = { 0.f, 0.f, 0.f };
		float max[3] = { 0.f, 0.f, 0.f };
	};

	// Every vertex, kept after loading so persons can be put together from
	// them, and the npc_* slot each came from (-1 for any other).
	std::vector<float> s_Vertices;
	std::vector<signed char> s_Slots;
	bool s_Dirty = false;
	std::vector<Mesh> s_Meshes;
	std::unordered_map<std::string, int> s_Names;
	GLuint s_Buffer = 0;
	bool s_Loaded = false;

	bool Exists(const std::string& path)
	{
		std::ifstream in(path);
		return in.good();
	}

	std::unordered_map<std::string, Material> ReadMaterials(const std::string& path)
	{
		std::unordered_map<std::string, Material> materials;
		std::ifstream in(path);
		std::string line;
		std::string current;
		while (std::getline(in, line))
		{
			std::istringstream words(line);
			std::string key;
			words >> key;
			if (key == "newmtl")
			{
				words >> current;
				materials[current] = Material();
				for (int slot = 0; slot < Models::NpcSlotCount; slot++)
				{
					if (current == kNpcSlotNames[slot])
					{
						materials[current].slot = slot;
					}
				}
			}
			else if (key == "Kd" && !current.empty())
			{
				Material& material = materials[current];
				words >> material.color[0] >> material.color[1] >> material.color[2];
			}
			else if (key == "Ke" && !current.empty())
			{
				float r = 0.f, g = 0.f, b = 0.f;
				words >> r >> g >> b;
				float glow = r;
				glow = (g > glow) ? g : glow;
				glow = (b > glow) ? b : glow;
				materials[current].glow = glow;
			}
		}
		return materials;
	}

	// One OBJ file: every object in it a mesh, its faces fanned into
	// triangles, each vertex given its face's normal and its material.
	void ReadObj(const std::string& path, const std::unordered_map<std::string, Material>& materials,
		std::vector<float>& vertices)
	{
		std::ifstream in(path);
		if (!in.good())
		{
			std::cout << "Models: missing " << path << "\n";
			return;
		}

		std::vector<float> positions;
		std::vector<float> normals;
		Material material;
		int mesh = -1;
		std::string line;
		std::vector<int> faceV;
		std::vector<int> faceN;

		auto closeMesh = [&]()
		{
			if (mesh >= 0)
			{
				s_Meshes[mesh].count = (int)(vertices.size() / Models::kVertexFloats) - s_Meshes[mesh].first;
			}
		};

		while (std::getline(in, line))
		{
			if (line.size() < 2)
			{
				continue;
			}
			std::istringstream words(line);
			std::string key;
			words >> key;
			if (key == "v")
			{
				float x, y, z;
				words >> x >> y >> z;
				positions.push_back(x);
				positions.push_back(y);
				positions.push_back(z);
			}
			else if (key == "vn")
			{
				float x, y, z;
				words >> x >> y >> z;
				normals.push_back(x);
				normals.push_back(y);
				normals.push_back(z);
			}
			else if (key == "o")
			{
				closeMesh();
				std::string name;
				words >> name;
				Mesh entry;
				entry.first = (int)(vertices.size() / Models::kVertexFloats);
				entry.min[0] = entry.min[1] = entry.min[2] = 1e9f;
				entry.max[0] = entry.max[1] = entry.max[2] = -1e9f;
				mesh = (int)s_Meshes.size();
				s_Meshes.push_back(entry);
				s_Names[name] = mesh;
			}
			else if (key == "usemtl")
			{
				std::string name;
				words >> name;
				auto found = materials.find(name);
				material = (found != materials.end()) ? found->second : Material();
			}
			else if (key == "f" && mesh >= 0)
			{
				faceV.clear();
				faceN.clear();
				std::string corner;
				while (words >> corner)
				{
					// v, v/t, v//n or v/t/n; negative counts back from the end.
					int v = atoi(corner.c_str());
					int n = 0;
					size_t slash = corner.find('/');
					if (slash != std::string::npos)
					{
						size_t second = corner.find('/', slash + 1);
						if (second != std::string::npos)
						{
							n = atoi(corner.c_str() + second + 1);
						}
					}
					v = (v < 0) ? (int)(positions.size() / 3) + v : v - 1;
					n = (n < 0) ? (int)(normals.size() / 3) + n : n - 1;
					faceV.push_back(v);
					faceN.push_back(n);
				}
				if (faceV.size() < 3)
				{
					continue;
				}

				// The face's own normal, if the file gives none.
				float face[3] = { 0.f, 1.f, 0.f };
				{
					const float* a = &positions[faceV[0] * 3];
					const float* b = &positions[faceV[1] * 3];
					const float* c = &positions[faceV[2] * 3];
					float ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2];
					float vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
					float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
					float length = sqrtf(nx * nx + ny * ny + nz * nz);
					if (length > 0.f)
					{
						face[0] = nx / length;
						face[1] = ny / length;
						face[2] = nz / length;
					}
				}

				for (size_t i = 1; i + 1 < faceV.size(); i++)
				{
					size_t corners[3] = { 0, i, i + 1 };
					for (int k = 0; k < 3; k++)
					{
						int v = faceV[corners[k]];
						int n = faceN[corners[k]];
						const float* p = &positions[v * 3];
						const float* normal = (n >= 0 && n * 3 + 2 < (int)normals.size()) ? &normals[n * 3] : face;
						vertices.push_back(p[0]);
						vertices.push_back(p[1]);
						vertices.push_back(p[2]);
						vertices.push_back(normal[0]);
						vertices.push_back(normal[1]);
						vertices.push_back(normal[2]);
						vertices.push_back(material.color[0]);
						vertices.push_back(material.color[1]);
						vertices.push_back(material.color[2]);
						vertices.push_back(material.glow);
						s_Slots.push_back((signed char)material.slot);

						Mesh& entry = s_Meshes[mesh];
						for (int axis = 0; axis < 3; axis++)
						{
							entry.min[axis] = (p[axis] < entry.min[axis]) ? p[axis] : entry.min[axis];
							entry.max[axis] = (p[axis] > entry.max[axis]) ? p[axis] : entry.max[axis];
						}
					}
				}
			}
		}
		closeMesh();
	}
}

bool Models::Load()
{
	Unload();

	std::string root;
	for (size_t i = 0; i < sizeof(kRoots) / sizeof(kRoots[0]); i++)
	{
		if (Exists(std::string(kRoots[i]) + "Materials.mtl"))
		{
			root = kRoots[i];
			break;
		}
	}
	if (root.empty())
	{
		std::cout << "Models: Assets/Models not found - drawing the world the old way\n";
		return false;
	}

	std::unordered_map<std::string, Material> materials = ReadMaterials(root + "Materials.mtl");
	std::vector<float>& vertices = s_Vertices;
	for (size_t i = 0; i < sizeof(kFiles) / sizeof(kFiles[0]); i++)
	{
		ReadObj(root + kFiles[i], materials, vertices);
	}
	if (vertices.empty())
	{
		std::cout << "Models: nothing could be read from " << root << "\n";
		return false;
	}

	glGenBuffers(1, &s_Buffer);
	glBindBuffer(GL_ARRAY_BUFFER, s_Buffer);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	s_Loaded = true;
	std::cout << "Models: " << s_Meshes.size() << " meshes, " << vertices.size() / kVertexFloats / 3
		<< " triangles from " << root << "\n";
	return true;
}

void Models::Unload()
{
	if (s_Buffer != 0)
	{
		glDeleteBuffers(1, &s_Buffer);
		s_Buffer = 0;
	}
	s_Meshes.clear();
	s_Names.clear();
	s_Vertices.clear();
	s_Slots.clear();
	s_Dirty = false;
	s_Loaded = false;
}

bool Models::IsLoaded()
{
	return s_Loaded;
}

int Models::Find(const char* name)
{
	if (!s_Loaded)
	{
		return -1;
	}
	auto found = s_Names.find(name);
	return (found != s_Names.end()) ? found->second : -1;
}

int Models::First(int mesh)
{
	return s_Meshes[mesh].first;
}

int Models::Count(int mesh)
{
	return s_Meshes[mesh].count;
}

void Models::Bounds(int mesh, float min[3], float max[3])
{
	for (int axis = 0; axis < 3; axis++)
	{
		min[axis] = s_Meshes[mesh].min[axis];
		max[axis] = s_Meshes[mesh].max[axis];
	}
}

float Models::FitScale(int mesh, float tiles)
{
	float across = s_Meshes[mesh].max[0] - s_Meshes[mesh].min[0];
	float deep = s_Meshes[mesh].max[2] - s_Meshes[mesh].min[2];
	float longer = (across > deep) ? across : deep;
	return (longer > 0.f) ? tiles * Tuning::Model::kMetresPerTile / longer : 1.f;
}

GLuint Models::VertexBuffer()
{
	return s_Buffer;
}

int Models::Compose(const char* name, const char* const* parts, int partCount, const Paint& paint)
{
	if (!s_Loaded)
	{
		return -1;
	}
	Mesh entry;
	entry.first = (int)(s_Vertices.size() / kVertexFloats);
	entry.min[0] = entry.min[1] = entry.min[2] = 1e9f;
	entry.max[0] = entry.max[1] = entry.max[2] = -1e9f;

	for (int i = 0; i < partCount; i++)
	{
		int part = Find(parts[i]);
		if (part < 0)
		{
			continue;
		}
		int from = s_Meshes[part].first;
		int count = s_Meshes[part].count;
		for (int v = from; v < from + count; v++)
		{
			// Copied out first: the vector may move when it grows.
			float copy[kVertexFloats];
			for (int k = 0; k < kVertexFloats; k++)
			{
				copy[k] = s_Vertices[(size_t)v * kVertexFloats + k];
			}
			size_t at = s_Vertices.size();
			s_Vertices.insert(s_Vertices.end(), copy, copy + kVertexFloats);
			int slot = s_Slots[v];
			s_Slots.push_back((signed char)slot);
			if (slot >= 0 && paint.set[slot])
			{
				s_Vertices[at + 6] = paint.color[slot][0];
				s_Vertices[at + 7] = paint.color[slot][1];
				s_Vertices[at + 8] = paint.color[slot][2];
			}
			for (int axis = 0; axis < 3; axis++)
			{
				float p = s_Vertices[at + axis];
				entry.min[axis] = (p < entry.min[axis]) ? p : entry.min[axis];
				entry.max[axis] = (p > entry.max[axis]) ? p : entry.max[axis];
			}
		}
	}
	entry.count = (int)(s_Vertices.size() / kVertexFloats) - entry.first;
	if (entry.count == 0)
	{
		return -1;
	}
	int mesh = (int)s_Meshes.size();
	s_Meshes.push_back(entry);
	s_Names[name] = mesh;
	s_Dirty = true;
	return mesh;
}

int Models::Rebase(const char* name, const char* newName, float x, float y, float z)
{
	int part = Find(name);
	if (part < 0)
	{
		return -1;
	}
	Mesh entry;
	entry.first = (int)(s_Vertices.size() / kVertexFloats);
	entry.min[0] = entry.min[1] = entry.min[2] = 1e9f;
	entry.max[0] = entry.max[1] = entry.max[2] = -1e9f;
	const float origin[3] = { x, y, z };

	int from = s_Meshes[part].first;
	int count = s_Meshes[part].count;
	for (int v = from; v < from + count; v++)
	{
		float copy[kVertexFloats];
		for (int k = 0; k < kVertexFloats; k++)
		{
			copy[k] = s_Vertices[(size_t)v * kVertexFloats + k];
		}
		for (int axis = 0; axis < 3; axis++)
		{
			copy[axis] -= origin[axis];
			entry.min[axis] = (copy[axis] < entry.min[axis]) ? copy[axis] : entry.min[axis];
			entry.max[axis] = (copy[axis] > entry.max[axis]) ? copy[axis] : entry.max[axis];
		}
		s_Vertices.insert(s_Vertices.end(), copy, copy + kVertexFloats);
		s_Slots.push_back(s_Slots[v]);
	}
	entry.count = count;
	int mesh = (int)s_Meshes.size();
	s_Meshes.push_back(entry);
	s_Names[newName] = mesh;
	s_Dirty = true;
	return mesh;
}

void Models::Commit()
{
	if (!s_Dirty || s_Buffer == 0)
	{
		return;
	}
	glBindBuffer(GL_ARRAY_BUFFER, s_Buffer);
	glBufferData(GL_ARRAY_BUFFER, s_Vertices.size() * sizeof(float), s_Vertices.data(), GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	s_Dirty = false;
}

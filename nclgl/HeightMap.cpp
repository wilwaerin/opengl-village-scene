#include "HeightMap.h"
#include <iostream>
#include "../nclgl/Extra/OGLTexture.h"

#include <algorithm>
#include <cmath>

HeightMap::HeightMap(const std::string& name) {
	uint32_t iWidth = 0;
	uint32_t iHeight = 0;
	uint32_t iChans = 0;
	uint32_t iFlags = 0;

	char* data = nullptr;

	bool loaded = OGLTexture::LoadTexture(name, data, iWidth, iHeight, iChans, iFlags);
	
	if (!loaded || !data) {
		std::cout << "Could not load height map\n";
		return;
	}

	gridWidth = iWidth;
	gridHeight = iHeight;

	numVertices = iWidth * iHeight;
	numIndices = 6 * (iWidth - 1) * (iHeight - 1);
	vertices = new Vector3[numVertices];

	textureCoords = new Vector2[numVertices];
	indices = new GLuint[numIndices];

	Vector3 vertexScale = Vector3(16.0f, 1.0f, 16.0f);
	Vector2 textureScale = Vector2(1 / 16.0f, 1 / 16.0f);

	for (uint32_t z = 0; z < iHeight; z++) {
		for (uint32_t x = 0; x < iWidth; x++) {
			int offset = z * iWidth + x;

			// Map image coordinates to the range [-1, 1].
			float nx = 2.0f * static_cast<float>(x)
				/ static_cast<float>(iWidth - 1) - 1.0f;

			float nz = 2.0f * static_cast<float>(z)
				/ static_cast<float>(iHeight - 1) - 1.0f;

			// Rounded-square distance from the centre.
			float distance = std::pow(
				nx * nx * nx * nx + nz * nz * nz * nz,
				0.25f
			);

			// Transition from the flat centre to the seabed.
			float coast = std::clamp(
				(distance - 0.65f) / (0.95f - 0.65f),
				0.0f,
				1.0f
			);

			// Smooth the transition at both ends.
			coast = coast * coast * (3.0f - 2.0f * coast);

			float land = 1.0f - coast;
			float height = 20.0f + land * 120.0f;

			vertices[offset] =
				Vector3(static_cast<float>(x), height,
					static_cast<float>(z)) * vertexScale;

			textureCoords[offset] =
				Vector2(static_cast<float>(x),
					static_cast<float>(z)) * textureScale;
		}
	}

	OGLTexture::FreeTextureData(data);

	int i = 0;
	for (uint32_t z = 0; z < iHeight - 1; z++) {
		for (uint32_t x = 0; x < iWidth - 1; x++) {
			int a = (z * iWidth) + x;
			int b = (z * iWidth) + x + 1;
			int c = ((z + 1) * iWidth) + x + 1;
			int d = ((z + 1) * iWidth) + x;

			indices[i++] = a;
			indices[i++] = c;
			indices[i++] = b;

			indices[i++] = c;
			indices[i++] = a;
			indices[i++] = d;
		}
	}

	//GenerateNormals();
	
	// Start each vertex normal at zero.
	normals = new Vector3[numVertices];

	for (unsigned int i = 0; i < numVertices; ++i) {
		normals[i] = Vector3(0.0f, 0.0f, 0.0f);
	}

	// Accumulate the normals of neighbouring triangles.
	for (unsigned int i = 0; i < numIndices; i += 3) {
		unsigned int a = indices[i];
		unsigned int b = indices[i + 1];
		unsigned int c = indices[i + 2];

		Vector3 edge1 = vertices[b] - vertices[a];
		Vector3 edge2 = vertices[c] - vertices[a];

		Vector3 faceNormal = Vector3::Cross(edge1, edge2);

		normals[a] += faceNormal;
		normals[b] += faceNormal;
		normals[c] += faceNormal;
	}

	// Convert each accumulated normal to a unit vector.
	for (unsigned int i = 0; i < numVertices; ++i) {
		normals[i].Normalise();
	}
	//GenerateTangents();
	BufferData();

	heightMapSize.x = vertexScale.x * (iWidth - 1);
	heightMapSize.y = vertexScale.y * 255.0f;
	heightMapSize.z = vertexScale.z * (iHeight - 1);
}

float HeightMap::GetHeightAt(float localX, float localZ) const {
	if (!vertices || gridWidth < 2 || gridHeight < 2) {
		return 0.0f;
	}

	float spacingX = heightMapSize.x / (gridWidth - 1);
	float spacingZ = heightMapSize.z / (gridHeight - 1);

	float gridX = std::clamp(
		localX / spacingX,
		0.0f,
		static_cast<float>(gridWidth - 1)
	);

	float gridZ = std::clamp(
		localZ / spacingZ,
		0.0f,
		static_cast<float>(gridHeight - 1)
	);

	unsigned int x = std::min(
		static_cast<unsigned int>(std::floor(gridX)),
		gridWidth - 2
	);

	unsigned int z = std::min(
		static_cast<unsigned int>(std::floor(gridZ)),
		gridHeight - 2
	);

	float tx = gridX - x;
	float tz = gridZ - z;

	unsigned int a = z * gridWidth + x;
	unsigned int b = a + 1;
	unsigned int d = a + gridWidth;
	unsigned int c = d + 1;

	float heightA = vertices[a].y;
	float heightB = vertices[b].y;
	float heightC = vertices[c].y;
	float heightD = vertices[d].y;

	// Triangle a-c-b.
	if (tz <= tx) {
		return heightA
			+ (heightB - heightA) * tx
			+ (heightC - heightB) * tz;
	}

	// Triangle c-a-d.
	return heightA
		+ (heightC - heightD) * tx
		+ (heightD - heightA) * tz;
}
#pragma once
#include <string>
#include "Mesh.h"

class HeightMap : public Mesh {
public :
	HeightMap(const std::string& name);
	~HeightMap(void) {};
	Vector3 GetHeightMapSize() const { return heightMapSize; }
	float GetHeightAt(float localX, float localZ) const;
protected:
	Vector3 heightMapSize;
	unsigned int gridWidth = 0;
	unsigned int gridHeight = 0;
};
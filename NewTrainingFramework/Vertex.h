#pragma once
#include "../Utilities/Math.h"

struct Vertex 
{
	Vector3 pos;
	Vector3 color;
	Vector3 norm;
	Vector3 binorm;
	Vector3 tgt;
	Vector2 uv;

	Vertex() {}
	
	Vertex(const Vertex& other) {
		pos.x = other.pos.x; pos.y = other.pos.y; pos.z = other.pos.z;
		color.x = other.color.x; color.y = other.color.y; color.z = other.color.z;
		norm.x = other.norm.x; norm.y = other.norm.y; norm.z = other.norm.z;
		binorm.x = other.binorm.x; binorm.y = other.binorm.y; binorm.z = other.binorm.z;
		tgt.x = other.tgt.x; tgt.y = other.tgt.y; tgt.z = other.tgt.z;
		uv.x = other.uv.x; uv.y = other.uv.y;
	}
};
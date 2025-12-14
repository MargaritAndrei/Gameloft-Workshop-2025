#pragma once
#include "../Utilities/utilities.h"

class Shaders 
{
public:
	GLuint program, vertexShader, fragmentShader;
	char fileVS[260];
	char fileFS[260];
	GLint positionAttribute, colorAttribute, uvAttribute;
	GLint matrixUniform;
	GLint mvpUniform;
	GLint textureUniform;

	int Init(char * fileVertexShader, char * fileFragmentShader);
	~Shaders();
};
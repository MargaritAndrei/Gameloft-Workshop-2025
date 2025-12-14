// NewTrainingFramework.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include "../Utilities/rapidxml.hpp"
#include "../Utilities/rapidxml_utils.hpp"
#include "Vertex.h"
#include "Shaders.h"
#include <conio.h>
#include "Globals.h"
#include "MouseEnums.h"
#include <vector>
#include <fstream>
#include <string>
#include <iostream>
#include "../Utilities/TGA.h"

#include "Camera.h"
#include "../Utilities/utilities.h" // if you use STL, please include this line AFTER all other include


float angle = 0.0f;
float step = 0.0f;
float PI = 3.14f;
GLfloat totalTime = 0.0;

GLuint vboId;
GLuint lineVboId;
GLuint modelVboId;
GLuint modelIboId;
GLuint idTexture;

Shaders myShaders;
Shaders lineShader;
Shaders modelShader;
Camera myCamera;
Matrix mModel;

std::vector<Vertex> modelVertices;
std::vector<unsigned short> modelIndices;

void print_xml_node(rapidxml::xml_node<>* node, int depth) {
	if (!node) {
		return;
	}
	std::string indent(depth * 4, ' ');
	if (node->type() != rapidxml::node_element) {
		return;
	}
	std::cout << indent << node->name();
	std::string attributes_string = "";
	for (rapidxml::xml_attribute<>* attr = node->first_attribute(); attr; attr = attr->next_attribute()) {
		if (!attributes_string.empty()) {
			attributes_string += ", ";
		}
		attributes_string += attr->name();
		attributes_string += "=";
		attributes_string += attr->value();
	}

	if (attributes_string.empty()) {
		std::cout << "\n" << indent << "    " << "fara atribute";
	}
	else {
		std::cout << "\n" << indent << "    " << "cu atributele " << attributes_string;
	}
	rapidxml::xml_node<>* first_child = node->first_node();
	bool has_element_children = false;
	for (rapidxml::xml_node<>* child = first_child; child; child = child->next_sibling()) {
		if (child->type() == rapidxml::node_element) {
			has_element_children = true;
			break;
		}
	}

	if (!has_element_children && node->value() && *node->value() != '\0') {
		std::string value_str(node->value());
		std::cout << "\n" << indent << "    " << "cu continutul " << node->value();
	}
	if (has_element_children) {
		std::cout << "\n" << indent << "    " << "cu fiii:";
	}
	std::cout << "\n";
	for (rapidxml::xml_node<>* child = first_child; child; child = child->next_sibling()) {
		print_xml_node(child, depth + 1);
	}
}

void readNfg(const char* filePath, std::vector<Vertex>& vertices, std::vector<unsigned short>& indices)
{
	std::ifstream file(filePath);
	if (!file.is_open())
	{
		printf("Error: Could not open file %s\n", filePath);
		return;
	}

	std::string line;
	int numVertices = 0;
	int numIndices = 0;

	// Read number of vertices: "NrVertices: 301"
	file >> line >> numVertices;
	printf("Reading %d vertices...\n", numVertices);

	// Read vertices
	for (int i = 0; i < numVertices; i++)
	{
		Vertex v;
		int index;
		char dummy;

		// Format: [index]. pos:[x, y, z]; norm:[x, y, z]; binorm:[x, y, z]; tgt:[x, y, z]; uv:[u, v];
		file >> index >> dummy; // index and '.'

		file >> line; // "pos:[x,"
		// Extract x from "pos:[x," - need to skip "pos:["
		size_t bracketPos = line.find('[');
		if (bracketPos != std::string::npos) {
			std::string xStr = line.substr(bracketPos + 1);
			// Remove trailing comma if present
			if (!xStr.empty() && xStr.back() == ',') xStr.pop_back();
			v.pos.x = std::stof(xStr);
		}
		file >> v.pos.y >> dummy >> v.pos.z >> dummy >> dummy; // y, z];

		file >> line; // "norm:[x,"
		bracketPos = line.find('[');
		if (bracketPos != std::string::npos) {
			std::string xStr = line.substr(bracketPos + 1);
			if (!xStr.empty() && xStr.back() == ',') xStr.pop_back();
			v.norm.x = std::stof(xStr);
		}
		file >> v.norm.y >> dummy >> v.norm.z >> dummy >> dummy;

		file >> line; // "binorm:[x,"
		bracketPos = line.find('[');
		if (bracketPos != std::string::npos) {
			std::string xStr = line.substr(bracketPos + 1);
			if (!xStr.empty() && xStr.back() == ',') xStr.pop_back();
			v.binorm.x = std::stof(xStr);
		}
		file >> v.binorm.y >> dummy >> v.binorm.z >> dummy >> dummy;

		file >> line; // "tgt:[x,"
		bracketPos = line.find('[');
		if (bracketPos != std::string::npos) {
			std::string xStr = line.substr(bracketPos + 1);
			if (!xStr.empty() && xStr.back() == ',') xStr.pop_back();
			v.tgt.x = std::stof(xStr);
		}
		file >> v.tgt.y >> dummy >> v.tgt.z >> dummy >> dummy;

		file >> line; // "uv:[u,"
		bracketPos = line.find('[');
		if (bracketPos != std::string::npos) {
			std::string xStr = line.substr(bracketPos + 1);
			if (!xStr.empty() && xStr.back() == ',') xStr.pop_back();
			v.uv.x = std::stof(xStr);
		}
		file >> v.uv.y >> dummy >> dummy;

		vertices.push_back(v);
	}

	// Read number of indices: "NrIndices: 1074"
	file >> line >> numIndices;
	printf("Reading %d indices...\n", numIndices);

	// Read indices (3 per line, so numIndices/3 lines)
	// Format: "   0.    0,    1,    2"
	int numLines = numIndices / 3;
	for (int i = 0; i < numLines; i++)
	{
		int lineIndex;
		char dummy;
		unsigned short idx1, idx2, idx3;

		file >> lineIndex >> dummy; // line number and '.'
		file >> idx1 >> dummy >> idx2 >> dummy >> idx3;

		indices.push_back(idx1);
		indices.push_back(idx2);
		indices.push_back(idx3);
	}

	file.close();
	printf("Loaded model: %d vertices, %d indices\n", (int)vertices.size(), (int)indices.size());
}

int Init ( ESContext *esContext )
{
	glClearColor ( 0.0f, 0.0f, 0.0f, 0.0f );
	glEnable(GL_DEPTH_TEST);

	// Load model from NFG file
	readNfg("../../NewResourcesPacket/Models/Croco.nfg", modelVertices, modelIndices);

	// Create vertex buffer for model
	glGenBuffers(1, &modelVboId);
	glBindBuffer(GL_ARRAY_BUFFER, modelVboId);
	glBufferData(GL_ARRAY_BUFFER, modelVertices.size() * sizeof(Vertex), modelVertices.data(), GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	// Create index buffer for model
	glGenBuffers(1, &modelIboId);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, modelIboId);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, modelIndices.size() * sizeof(unsigned short), modelIndices.data(), GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	// Load texture
	int width, height, bpp;
	char* pixelArray = LoadTGA("../../NewResourcesPacket/Textures/Croco.tga", &width, &height, &bpp);
	
	if (pixelArray)
	{
		printf("Loaded texture: %dx%d, bpp=%d\n", width, height, bpp);
		
		// Create texture buffer
		glGenTextures(1, &idTexture);
		glBindTexture(GL_TEXTURE_2D, idTexture);

		// Set texture data
		GLenum format = (bpp == 32) ? GL_RGBA : GL_RGB;
		glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, pixelArray);

		// Set texture parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glBindTexture(GL_TEXTURE_2D, 0);
		
		delete[] pixelArray;
	}
	else
	{
		printf("Error: Could not load texture\n");
	}

	// Initialize model shader
	int result = modelShader.Init("../Resources/Shaders/ModelShaderVS.vs", "../Resources/Shaders/ModelShaderFS.fs");
	if (result != 0)
	{
		printf("Error initializing model shader: %d\n", result);
		return result;
	}

	return 0;
}

void Draw ( ESContext *esContext )
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	// Draw model
	glUseProgram(modelShader.program);

	glBindBuffer(GL_ARRAY_BUFFER, modelVboId);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, modelIboId);

	if (modelShader.positionAttribute != -1)
	{
		glEnableVertexAttribArray(modelShader.positionAttribute);
		glVertexAttribPointer(modelShader.positionAttribute, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0);
	}

	if (modelShader.uvAttribute != -1)
	{
		glEnableVertexAttribArray(modelShader.uvAttribute);
		// Offset to uv: pos(3) + color(3) + norm(3) + binorm(3) + tgt(3) = 15 floats = 60 bytes
		glVertexAttribPointer(modelShader.uvAttribute, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(15 * sizeof(GLfloat)));
	}

	// Create rotation matrix and combine with MVP
	Matrix mRotation;
	mRotation.SetRotationY(angle);  // Changed from Z to Y for better view
	
	Matrix mvp = mRotation * myCamera.viewMatrix * myCamera.perspectiveMatrix;
	
	if (modelShader.mvpUniform != -1)
	{
		glUniformMatrix4fv(modelShader.mvpUniform, 1, GL_FALSE, (GLfloat*)mvp.m);
	}

	// Bind texture
	glBindTexture(GL_TEXTURE_2D, idTexture);
	if (modelShader.textureUniform != -1)
	{
		glUniform1i(modelShader.textureUniform, 0);
	}

	glDrawElements(GL_TRIANGLES, modelIndices.size(), GL_UNSIGNED_SHORT, 0);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	eglSwapBuffers ( esContext->eglDisplay, esContext->eglSurface );
}

void Update ( ESContext *esContext, float deltaTime )
{
	totalTime += deltaTime;
	if (totalTime > Globals::frameTime)
	{
		angle += step;
		if (angle > 2 * PI)
			angle -= 2 * PI;
		myCamera.setDeltaTime(deltaTime);
		totalTime = totalTime - Globals::frameTime;
	}
}

void Key ( ESContext *esContext, unsigned char key, bool bIsPressed)
{
	if (bIsPressed) {
		switch (key) {
		case 'W': case 'w': { myCamera.moveOz(-1); break; }
		case 'A': case 'a': { myCamera.moveOx(-1); break; }
		case 'S': case 's': { myCamera.moveOz(1); break; }
		case 'D': case 'd': { myCamera.moveOx(1); break; }
		case 'Q': case 'q': { myCamera.moveOy(1); break; }
		case 'E': case 'e': { myCamera.moveOy(-1); break; }
		case VK_UP: { myCamera.rotateOx(1); break; }
		case VK_DOWN: { myCamera.rotateOx(-1);  break; }
		case VK_LEFT: { myCamera.rotateOy(1);  break; }
		case VK_RIGHT: { myCamera.rotateOy(-1);  break; }
		case 'K': case 'k': { myCamera.rotateOz(-1); break; }
		case 'L': case 'l': { myCamera.rotateOz(1); break; }
		}
	}
}

void Mouse ( ESContext *esContext, MouseButtons btn, MouseEvents event, int x, int y )
{
	if (event == MouseEvents::BTN_DOWN && btn == MouseButtons::LEFT)
	{
		int halfWidth = Globals::screenWidth / 2;
		if (x < halfWidth)
		{
			step = 0.1f;
		}
		else
		{
			step = -0.1f;
		}
	}
}

void CleanUp()
{
	glDeleteBuffers(1, &modelVboId);
	glDeleteBuffers(1, &modelIboId);
	glDeleteTextures(1, &idTexture);
}

int _tmain(int argc, _TCHAR* argv[])
{
	_CrtSetDbgFlag ( _CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF ); 

	ESContext esContext;

    esInitContext ( &esContext );

	esCreateWindow ( &esContext, "Hello Triangle", Globals::screenWidth, Globals::screenHeight, ES_WINDOW_RGB | ES_WINDOW_DEPTH);

	if ( Init ( &esContext ) != 0 )
		return 0;

	esRegisterDrawFunc ( &esContext, Draw );
	esRegisterUpdateFunc ( &esContext, Update );
	esRegisterKeyFunc ( &esContext, Key);
	esRegisterMouseFunc ( &esContext, Mouse);

	esMainLoop ( &esContext );

	CleanUp();

	printf("Press any key...\n");
	_getch();

	rapidxml::file<> file("../Resources/XML/example.xml");
	char* buffer = file.data();

	rapidxml::xml_document<> doc;
	doc.parse<0>(buffer);

	rapidxml::xml_node<>* root = doc.first_node();
	if (!root) {
		std::cerr << "Nu s-a găsit nodul rădăcină!" << std::endl;
		return 1;
	}

	std::cout << "Radacina XML: " << root->name() << "\n";
	print_xml_node(root, 0);


	return 0;
}


#include "stdafx.h"
#include "Camera.h"
#include "Globals.h"

Camera::Camera() {
	position = Vector3(0, 0, 200);
	target = Vector3(0, 0, 0);
	up = Vector3(0, 1, 0);
	moveSpeed = 50.0f;
	rotateSpeed = 1.0f;
	fov = 45.0; // grade
	nearPlane = 0.2f;
	farPlane = 1000.0f;

	perspectiveMatrix.SetPerspective(fov, 1.0f * Globals::screenWidth / Globals::screenHeight, nearPlane, farPlane);
	updateWorldView();
}

Camera::Camera(Vector3 position, Vector3 target, Vector3 up, GLfloat moveSpeed, GLfloat rotateSpeed, GLfloat nearPlane, GLfloat farPlane, GLfloat fov)
	: position(position), target(target), up(up), moveSpeed(moveSpeed), rotateSpeed(rotateSpeed), nearPlane(nearPlane), farPlane(farPlane), fov(fov)
{
	perspectiveMatrix.SetPerspective(fov, 1.0f * Globals::screenWidth / Globals::screenHeight, nearPlane, farPlane);
	updateWorldView();
}

void Camera::setDeltaTime(GLfloat deltaTime) { this->deltaTime = deltaTime; }

void Camera::moveAxis(Vector3 axis, int sens) {
	Vector3 forward = axis * sens;
	Vector3 move = forward * moveSpeed * deltaTime;
	position += move;
	target += move;

	updateWorldView();
}

void Camera::moveOx(int sens) { moveAxis(xAxis, sens); }
void Camera::moveOy(int sens) { moveAxis(yAxis, sens); }
void Camera::moveOz(int sens) { moveAxis(zAxis, sens); }

void Camera::rotateOx(int sens) {
	GLfloat unghiRotatie = sens * rotateSpeed * deltaTime;

	Matrix mRotateOX;
	mRotateOX.SetRotationX(unghiRotatie);

	Vector4 localTarget = Vector4(0, 0, -(target - position).Length(), 1.0f);
	Vector4 rotatedTarget = localTarget * mRotateOX;
	Vector4 newTarget = rotatedTarget * worldMatrix;

	target = Vector3(newTarget.x, newTarget.y, newTarget.z);
	updateWorldView();
}
void Camera::rotateOy(int sens) {
	GLfloat unghiRotatie = sens * rotateSpeed * deltaTime;

	Matrix mRotateOY;
	mRotateOY.SetRotationY(unghiRotatie);

	Vector4 rotatedUp = Vector4(0, 1, 0, 0) * mRotateOY; // localUp * mRotateOx
	Vector4 newUp = rotatedUp * worldMatrix;
	newUp = newUp.Normalize();
	up = Vector3(newUp.x, newUp.y, newUp.z);

	Vector4 localTarget = Vector4(0, 0, -(target - position).Length(), 1.0f);
	Vector4 rotatedTarget = localTarget * mRotateOY;
	Vector4 newTarget = rotatedTarget * worldMatrix;
	target = Vector3(newTarget.x, newTarget.y, newTarget.z);

	updateWorldView();
}
void Camera::rotateOz(int sens) {
	GLfloat unghiRotatie = sens * rotateSpeed * deltaTime;

	Matrix mRotateOZ;
	mRotateOZ.SetRotationZ(unghiRotatie);

	Vector4 rotatedUp = Vector4(0, 1, 0, 0) * mRotateOZ;
	Vector4 newUp = rotatedUp * worldMatrix;
	newUp = newUp.Normalize();
	up = Vector3(newUp.x, newUp.y, newUp.z);

	updateWorldView();
}

void Camera::updateAxes() {
	zAxis = -(target - position).Normalize();
	yAxis = up.Normalize();
	xAxis = zAxis.Cross(yAxis).Normalize();
}

void Camera::updateWorldView() {
	updateAxes();

	Matrix R;
	R.m[0][0] = xAxis.x; R.m[0][1] = xAxis.y; R.m[0][2] = xAxis.z; R.m[0][3] = 0;
	R.m[1][0] = yAxis.x; R.m[1][1] = yAxis.y; R.m[1][2] = yAxis.z; R.m[1][3] = 0;
	R.m[2][0] = zAxis.x; R.m[2][1] = zAxis.y; R.m[2][2] = zAxis.z; R.m[2][3] = 0;
	R.m[3][0] = 0; R.m[3][1] = 0; R.m[3][2] = 0; R.m[3][3] = 1;
	Matrix T;
	T.SetTranslation(position.x, position.y, position.z);

	worldMatrix = T * R;

	R = R.Transpose();
	T.SetTranslation(-position.x, -position.y, -position.z);

	viewMatrix = T * R;
}

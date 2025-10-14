#pragma once

struct FLinearColor
{
	float R;
	float G;
	float B;
	float A;

	FLinearColor(float InR = 0.0f, float InG = 0.0f, float InB = 0.0f, float InA = 0.0f)
		:R(InR), G(InG), B(InB), A(InA) {
	};
};
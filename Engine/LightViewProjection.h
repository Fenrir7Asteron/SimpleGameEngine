#pragma once
#include "GlobalSettings.h"
#include "Utils/SimpleMath.h"

struct LightViewProjection
{
	DirectX::SimpleMath::Matrix viewProjection[4];
	float distances[4];
};
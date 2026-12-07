#pragma once
#include "GameFramework.h"

class SandboxGame : public GameFramework
{
public:
	SandboxGame(const std::string& applicationName);
	void Init(int windowWidth, int windowHeight) override;
	void SpawnPointLights(Material* katamaryMat, const PhongCoefficients& coeff1);
	void SpawnPointLight(int& pointLightCount, const DirectX::SimpleMath::Vector3& pos, float radius, float r, float g, float b, float intensity, Material* katamaryMat, const PhongCoefficients& coeff1);
	void Update() override;

	void SpawnModel(
		const std::string& name,
		const std::string& modelDir, const std::string& modelName,
		Material* material, const PhongCoefficients& coeff,
		const DirectX::SimpleMath::Vector3& position = Vector3::Zero,
		const DirectX::SimpleMath::Quaternion& rotation = Quaternion::Identity,
		const DirectX::SimpleMath::Vector3& scale = Vector3::One,
		float startScale = 1.0f);
};

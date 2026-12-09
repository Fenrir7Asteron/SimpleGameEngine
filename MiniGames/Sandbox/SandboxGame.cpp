#define _USE_MATH_DEFINES

#include "SandboxGame.h"
#include "Component/GameObject.h"
#include "Render/RenderAPI/RenderAPI.h"
#include <iostream>

using namespace DirectX;
using namespace DirectX::SimpleMath;

SandboxGame::SandboxGame(const std::string& applicationName) : GameFramework::GameFramework(applicationName)
{
}

const std::wstring geometryPassShaderPath = L"./Shaders/GeometryShader.hlsl";
const std::wstring depthShaderPath = L"./Shaders/CascadeGeometryDepthShader.hlsl";

void SandboxGame::Init(int windowWidth, int windowHeight)
{
	GameFramework::Init(windowWidth, windowHeight);
	return;

	auto dirLightObject = CreateGameObject("DirectionalLight");
	m_renderer->dirLight = dirLightObject->AddComponent<DirectionalLight>();
	m_renderer->dirLight->Bind(
		{ 0.1f, -1.0f, 0.2f, 1.0f },
		{ 1.0f, 1.0f, 1.0f, 1.0f },
		01.5f,
		00.5f,
		01.0f,
		camera
	);
	m_renderer->dirLight->enabled = true;


	PhongCoefficients coeff1 =
	{
		{0.5f, 0.5f, 0.5f, 0.0f},
		{0.99f, 0.94f, 0.81f, 27.90f},
		{0.33f, 0.22f, 0.03f, 0.0f},
	};

	Material* katamaryMat = new Material(geometryPassShaderPath, depthShaderPath, displayWin, L"./Textures/sphere_texture.jpg");

	SpawnModel(
		"Sponza",
		"../Assets/Models/Sponza/glTF/", "Sponza.gltf",
		katamaryMat, coeff1,
		{ 0.0f, 0.0f, 0.0f },
		Quaternion::Identity,
		Vector3::One * 100.0f,
		1.0f);

	SpawnModel(
		"Miku1",
		"../Assets/Models/Miku/", "Miku.obj",
		katamaryMat, coeff1,
		{ 200.0f, 0.0f, 0.0f },
		Quaternion::CreateFromRotationMatrix(
			Matrix::CreateRotationX(XMConvertToRadians(-90.0f)) * Matrix::CreateRotationY(XMConvertToRadians(220.0f))),
		Vector3::One * 2.0f);


	SpawnPointLights(katamaryMat, coeff1);
}

void SandboxGame::SpawnPointLights(Material* katamaryMat, const PhongCoefficients& coeff1)
{
	int lightRows = 2;
	int lightColumns = 2;
	float verticalRange = 300.0f;
	float horizontalRange = 1000.0f;
	float verticalStep = 2.0f * verticalRange / lightRows;
	float horizontalStep = 2.0f * horizontalRange / lightColumns;
	float radius = 700.0f;

	float intensity = 3.0f;
	int pointLightCount = 0;

	float r = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	float g = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	float b = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	SpawnPointLight(
		pointLightCount,
		{ 390.0f, 140.0f, 110.0f },
		radius, 
		r, g, b, intensity, katamaryMat, coeff1);

	r = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	g = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	b = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	SpawnPointLight(
		pointLightCount,
		{ 390.0f, 140.0f, -170.0f },
		radius,
		r, g, b, intensity, katamaryMat, coeff1);

	r = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	g = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	b = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	SpawnPointLight(
		pointLightCount,
		{ -495.0f, 140.0f, -170.0f },
		radius,
		r, g, b, intensity, katamaryMat, coeff1);

	r = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	g = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	b = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	SpawnPointLight(
		pointLightCount,
		{ -495.0f, 140.0f, 110.0f },
		radius,
		r, g, b, intensity, katamaryMat, coeff1);

	r = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	g = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	b = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
	SpawnPointLight(
		pointLightCount,
		{ 850.0f, 140.0f, -30.0f },
		radius,
		r, g, b, intensity, katamaryMat, coeff1);
}

void SandboxGame::SpawnPointLight(int& pointLightCount, const DirectX::SimpleMath::Vector3& pos, float radius, float r, float g, float b, float intensity, Material* katamaryMat, const PhongCoefficients& coeff1)
{
	pointLightCount++;

	auto pointLightObject = new GameObject("PointLight " + std::to_string(pointLightCount));
	auto* pointLightTransform = pointLightObject->GetTransform();
	pointLightTransform->Move(pos);
	pointLightTransform->SetScale(Vector3::One * radius);

	Model* pointLightSphereMesh = pointLightObject->AddComponent<Model>();
	pointLightSphereMesh->Bind(
		"../Assets/Models/", "sphere.fbx",
		geometryPassShaderPath, depthShaderPath, 1.0f, katamaryMat, coeff1);
	pointLightSphereMesh->enabled = false;

	PointLight* pointLight = pointLightObject->AddComponent<PointLight>();
	pointLight->Bind(
		{ r, g, b, 1.0f },
		radius,
		intensity, intensity,
		pointLightSphereMesh
	);

	m_renderer->pointLights.push_back(pointLight);
}

void SandboxGame::Update()
{
	GameFramework::Update();
}

void SandboxGame::SpawnModel(const std::string& name, const std::string& modelDir, const std::string& modelName, Material* material, const PhongCoefficients& coeff, const DirectX::SimpleMath::Vector3& position, const DirectX::SimpleMath::Quaternion& rotation, const DirectX::SimpleMath::Vector3& scale, float startScale)
{
	auto* object = new GameObject(name);
	auto* transform = object->GetTransform();
	transform->Move(position);
	transform->Rotate(rotation);
	transform->SetScale(scale);

	auto* model = object->AddComponent<Model>();
	model->Bind(modelDir, modelName, geometryPassShaderPath, depthShaderPath, startScale, material, coeff);
}

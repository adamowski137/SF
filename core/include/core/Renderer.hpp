#pragma once
#include <vector>
#include <memory>
#include <string>
#include <unordered_map>
#include <glm/glm.hpp>
#include "core/ShaderManager.hpp"
#include "core/Mesh.hpp"

class Camera;
class Window;

class Renderer {
	const float DEF_LINE_WIDTH = 1.f;

	ShaderManager shaderManager;
	void initShaders();
public:
	Renderer();
	void addShader(const std::string& name, const std::string& vsPath, 
		const std::string& psPath, const std::string& gsPath = "", const std::pair<std::string, std::string>& tessPath = {"", ""},
		bool useForEntities = true);
	void setupCommonUniforms(Camera& camera, Window& window);
	void setLighting(const glm::vec3& lightPos, const glm::vec3& cameraPos, const std::string& shaderName = "phong");
	void setLighting(const glm::vec4& lightPos, const glm::vec4& cameraPos, const std::string& shaderName = "phong");
	void drawLines(const std::shared_ptr<Mesh>& mesh_);
	void drawLines(const std::shared_ptr<Mesh>& mesh_, const glm::mat4& modelMatrix, const glm::vec4& color, float lineWidth = 2.0f);
	// shaderName: dowolny program zgodny z phongFragment.glsl (np. z innym vertex shaderem)
	void drawMeshPhong(const std::shared_ptr<Mesh>& mesh_, const glm::mat4& modelMatrix, const glm::vec4& color, const std::string& shaderName = "phong");
	ShaderManager& getShaderManager() { return shaderManager; }
};

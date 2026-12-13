#pragma once
#include "Shader.hpp"

// Zi si noapte: nightFactor variaza de la 0 (zi) la 1 (noapte).
#define TRANSITION_SECONDS 5.0f
#define HORIZON_NIGHT_FACTOR 0.5f // Momentul in care soarele ajunge la orizont.
#define SUN_ELEVATION_DEGREES 35.0f
#define SUN_TRAVEL_DEGREES (SUN_ELEVATION_DEGREES / HORIZON_NIGHT_FACTOR)
#define FULL_LIGHT_HEIGHT 0.24f   // Componenta Y a directiei normalizate.
#define DAY_COLOR_HEIGHT 0.5f
#define NIGHT_LIGHTS_START 0.35f
#define NIGHT_LIGHTS_FULL 0.68f
#define SUNSET_LIGHT_COLOR glm::vec3(1.0f, 0.32f, 0.09f)
#define SUNLIGHT_COLOR glm::vec3(1.0f, 0.96f, 0.86f)
#define MOONLIGHT_COLOR glm::vec3(0.09f, 0.14f, 0.25f)
#define DAY_AMBIENT_COLOR glm::vec3(0.21f, 0.22f, 0.25f)
#define NIGHT_AMBIENT_COLOR glm::vec3(0.023f, 0.036f, 0.072f)

#define DAY_FOG_COLOR glm::vec3(0.52f, 0.65f, 0.78f)
#define NIGHT_FOG_COLOR glm::vec3(0.016f, 0.033f, 0.069f)

#define SKY_DAY_UNIT 0
#define SKY_NIGHT_UNIT 1
#define CUBEMAP_FACE_COUNT 6
#define CUBE_INDEX_COUNT (CUBEMAP_FACE_COUNT * 2 * 3) // 2 triunghiuri pe fata
#define SKY_POSITION_LOCATION 0
#define SKY_POSITION_COMPONENTS 3

namespace gps {
    class Skybox {
    public:
        bool init();
        void draw(const glm::mat4& view, const glm::mat4& projection,
                  const glm::vec3& sunDirection, float nightFactor,
                  bool fogEnabled, const glm::vec3& fogColor);
        void cleanup();

    private:
        Shader shader;
        GLuint vao = 0;
        GLuint vbo = 0;
        GLuint ebo = 0;
        GLuint dayMap = 0;
        GLuint nightMap = 0;
        void initCube();
        bool loadCubemap(GLuint& texture, const std::string& folder);
    };
}

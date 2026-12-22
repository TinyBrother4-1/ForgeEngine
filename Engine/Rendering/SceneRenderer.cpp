#include "Engine/Rendering/SceneRenderer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "Engine/Core/Log.h"
#include "raymath.h"
#include "rlgl.h"

namespace forge {
namespace {

const char* kVertexSrc = R"(#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec2 vertexTexCoord;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
out vec3 fragPos;
out vec3 fragNormal;
out vec2 fragTexCoord;
void main() {
    fragPos = vec3(matModel * vec4(vertexPosition, 1.0));
    fragNormal = normalize(vec3(matNormal * vec4(vertexNormal, 1.0)));
    fragTexCoord = vertexTexCoord;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";

const char* kFragmentSrc = R"(#version 330
in vec3 fragPos;
in vec3 fragNormal;
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 viewPos;
uniform vec3 ambient;
uniform vec3 emissive;
uniform float specStrength;
uniform float shininess;
struct Light {
    int type;          // 0 directional, 1 point, 2 spot
    vec3 position;
    vec3 direction;    // direction the light travels
    vec3 color;
    float intensity;
    float range;
    float cosInner;
    float cosOuter;
};
uniform int lightCount;
uniform Light lights[8];
out vec4 finalColor;
void main() {
    vec4 base = texture(texture0, fragTexCoord) * colDiffuse;
    vec3 n = normalize(fragNormal);
    vec3 v = normalize(viewPos - fragPos);
    vec3 diffuse = ambient;
    vec3 spec = vec3(0.0);
    for (int i = 0; i < lightCount; i++) {
        vec3 L;
        float att = 1.0;
        if (lights[i].type == 0) {
            L = normalize(-lights[i].direction);
        } else {
            vec3 d = lights[i].position - fragPos;
            float dist = length(d);
            L = d / max(dist, 0.0001);
            float r = dist / max(lights[i].range, 0.001);
            att = clamp(1.0 - r * r, 0.0, 1.0);
            att *= att;
            if (lights[i].type == 2) {
                float c = dot(-L, normalize(lights[i].direction));
                att *= smoothstep(lights[i].cosOuter, lights[i].cosInner, c);
            }
        }
        float ndl = max(dot(n, L), 0.0);
        vec3 lc = lights[i].color * lights[i].intensity * att;
        diffuse += lc * ndl;
        if (ndl > 0.0) {
            vec3 h = normalize(L + v);
            spec += lc * pow(max(dot(n, h), 0.0), shininess) * specStrength;
        }
    }
    finalColor = vec4(base.rgb * diffuse + spec + emissive, base.a);
}
)";

struct LightData {
    int     type;
    Vector3 position, direction, color;
    float   intensity, range, cosInner, cosOuter;
};

Vector3 ColorToVec3(Color c) { return {c.r / 255.0f, c.g / 255.0f, c.b / 255.0f}; }

Color MultiplyColor(Color a, Color b) {
    return {static_cast<unsigned char>(a.r * b.r / 255), static_cast<unsigned char>(a.g * b.g / 255),
            static_cast<unsigned char>(a.b * b.b / 255), static_cast<unsigned char>(a.a * b.a / 255)};
}

}  // namespace

bool SceneRenderer::Init() {
    m_shader = LoadShaderFromMemory(kVertexSrc, kFragmentSrc);
    if (m_shader.id == 0 || m_shader.id == rlGetShaderIdDefault()) {
        Log::Error("Renderer", "Scene shader failed to compile; objects cannot be drawn");
        return false;
    }
    m_locViewPos    = GetShaderLocation(m_shader, "viewPos");
    m_locAmbient    = GetShaderLocation(m_shader, "ambient");
    m_locEmissive   = GetShaderLocation(m_shader, "emissive");
    m_locSpecular   = GetShaderLocation(m_shader, "specStrength");
    m_locShininess  = GetShaderLocation(m_shader, "shininess");
    m_locLightCount = GetShaderLocation(m_shader, "lightCount");
    for (int i = 0; i < kMaxLights; ++i) {
        auto loc = [&](const char* field) {
            char name[64];
            std::snprintf(name, sizeof(name), "lights[%d].%s", i, field);
            return GetShaderLocation(m_shader, name);
        };
        m_lightLocs[i] = {loc("type"), loc("position"), loc("direction"), loc("color"),
                          loc("intensity"), loc("range"), loc("cosInner"), loc("cosOuter")};
    }

    m_material = LoadMaterialDefault();
    m_material.shader = m_shader;
    m_cube     = GenMeshCube(1.0f, 1.0f, 1.0f);
    m_sphere   = GenMeshSphere(0.5f, 24, 32);
    m_cylinder = GenMeshCylinder(0.5f, 1.0f, 32);
    m_plane    = GenMeshPlane(1.0f, 1.0f, 1, 1);
    m_ready    = true;
    Log::Info("Renderer", "Scene renderer initialized (up to " + std::to_string(kMaxLights) + " lights)");
    return true;
}

void SceneRenderer::Shutdown() {
    if (!m_ready) return;
    for (auto& kv : m_models) {
        // Materials share our shader, which is unloaded below; detach so UnloadModel does not double free it.
        for (int i = 0; i < kv.second.model.materialCount; ++i) kv.second.model.materials[i].shader = Shader{};
        UnloadModel(kv.second.model);
    }
    m_models.clear();
    for (auto& kv : m_textures) UnloadTexture(kv.second);
    m_textures.clear();
    UnloadMesh(m_cube); UnloadMesh(m_sphere); UnloadMesh(m_cylinder); UnloadMesh(m_plane);
    UnloadShader(m_shader);
    MemFree(m_material.maps);
    m_material.maps = nullptr;
    m_ready = false;
}

const Mesh& SceneRenderer::PrimitiveMesh(MeshType t) const {
    switch (t) {
        case MeshType::Sphere:   return m_sphere;
        case MeshType::Cylinder: return m_cylinder;
        case MeshType::Plane:    return m_plane;
        default:                 return m_cube;
    }
}

const Texture2D* SceneRenderer::GetTexture(const std::string& path) {
    if (path.empty()) return nullptr;
    auto it = m_textures.find(path);
    if (it != m_textures.end()) return &it->second;
    if (m_failedTextures.count(path)) return nullptr;
    Texture2D tex = LoadTexture(path.c_str());
    if (tex.id == 0) {
        m_failedTextures.insert(path);
        Log::Error("Renderer", "Could not load texture '" + path + "'");
        return nullptr;
    }
    GenTextureMipmaps(&tex);
    SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(tex, TEXTURE_WRAP_REPEAT);
    Log::Info("Renderer", "Loaded texture '" + path + "' (" + std::to_string(tex.width) + "x" + std::to_string(tex.height) + ")");
    return &m_textures.emplace(path, tex).first->second;
}

SceneRenderer::ModelEntry* SceneRenderer::GetModel(const std::string& path) {
    if (path.empty()) return nullptr;
    auto it = m_models.find(path);
    if (it != m_models.end()) return &it->second;
    if (m_failedModels.count(path)) return nullptr;

    Model model = ::LoadModel(path.c_str());
    if (model.meshCount <= 0) {
        m_failedModels.insert(path);
        Log::Error("Renderer", "Could not load model '" + path + "' (unsupported format, missing file or empty model)");
        if (model.materialCount > 0 || model.meshCount > 0) UnloadModel(model);
        return nullptr;
    }
    ModelEntry entry;
    entry.model  = model;
    entry.bounds = GetModelBoundingBox(model);
    for (int i = 0; i < model.materialCount; ++i) {
        entry.baseColors.push_back(model.materials[i].maps[MATERIAL_MAP_ALBEDO].color);
        entry.baseTextures.push_back(model.materials[i].maps[MATERIAL_MAP_ALBEDO].texture);
        model.materials[i].shader = m_shader;
    }
    entry.model = model;
    Log::Info("Renderer", "Loaded model '" + path + "' (" + std::to_string(model.meshCount) + " meshes, " +
                              std::to_string(model.materialCount) + " materials)");
    return &m_models.emplace(path, std::move(entry)).first->second;
}

bool SceneRenderer::LoadModel(const std::string& path) { return m_ready && GetModel(path) != nullptr; }

bool SceneRenderer::GetLocalBounds(const SceneObject& obj, BoundingBox& out) {
    switch (obj.mesh) {
        case MeshType::Cube:
        case MeshType::Sphere:
        case MeshType::Cylinder: out = {{-0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, 0.5f}}; return true;
        case MeshType::Plane:    out = {{-0.5f, -0.01f, -0.5f}, {0.5f, 0.01f, 0.5f}}; return true;
        case MeshType::Model: {
            ModelEntry* e = GetModel(obj.modelPath);
            if (!e) return false;
            out = e->bounds;
            return true;
        }
        default: return false;
    }
}

Vector3 SceneRenderer::LightDirection(const Scene& scene, ObjectId id) {
    const Matrix w = scene.WorldMatrix(id);
    const Vector3 p0 = Vector3Transform({0, 0, 0}, w), p1 = Vector3Transform({0, -1, 0}, w);
    const Vector3 d = Vector3Subtract(p1, p0);
    return Vector3Length(d) < 1e-6f ? Vector3{0, -1, 0} : Vector3Normalize(d);
}

void SceneRenderer::UploadLights(const Scene& scene, const Camera3D& camera) {
    std::vector<LightData> lights;
    int total = 0;
    scene.ForEach([&](const SceneObject& o) {
        if (o.light.type == LightType::None || !scene.IsEffectivelyVisible(o.id)) return;
        ++total;
        if (static_cast<int>(lights.size()) >= kMaxLights) return;
        const Matrix w = scene.WorldMatrix(o.id);
        LightData d{};
        d.type      = static_cast<int>(o.light.type) - 1;
        d.position  = {w.m12, w.m13, w.m14};
        d.direction = LightDirection(scene, o.id);
        d.color     = ColorToVec3(o.light.color);
        d.intensity = o.light.intensity;
        d.range     = std::max(0.01f, o.light.range);
        const float half = std::min(89.0f, std::max(1.0f, o.light.spotAngle * 0.5f));
        d.cosOuter  = std::cos(half * DEG2RAD);
        d.cosInner  = std::cos(half * 0.8f * DEG2RAD);
        lights.push_back(d);
    });
    if (total > kMaxLights && !m_warnedTooManyLights) {
        Log::Warn("Renderer", "Scene has " + std::to_string(total) + " lights; only " + std::to_string(kMaxLights) + " are used");
        m_warnedTooManyLights = true;
    }
    m_lastUsedDefault = lights.empty();
    if (lights.empty()) {  // built-in fallback so an unlit scene is still readable
        lights.push_back({0, {0, 0, 0}, Vector3Normalize({-0.45f, -1.0f, -0.65f}), {1, 1, 1}, 0.9f, 1, 1, 1});
    }
    m_lastLightCount = static_cast<int>(lights.size());

    const int count = m_lastLightCount;
    SetShaderValue(m_shader, m_locLightCount, &count, SHADER_UNIFORM_INT);
    for (int i = 0; i < count; ++i) {
        const LightData& d = lights[static_cast<std::size_t>(i)];
        const LightLocs& l = m_lightLocs[i];
        SetShaderValue(m_shader, l.type, &d.type, SHADER_UNIFORM_INT);
        SetShaderValue(m_shader, l.position, &d.position, SHADER_UNIFORM_VEC3);
        SetShaderValue(m_shader, l.direction, &d.direction, SHADER_UNIFORM_VEC3);
        SetShaderValue(m_shader, l.color, &d.color, SHADER_UNIFORM_VEC3);
        SetShaderValue(m_shader, l.intensity, &d.intensity, SHADER_UNIFORM_FLOAT);
        SetShaderValue(m_shader, l.range, &d.range, SHADER_UNIFORM_FLOAT);
        SetShaderValue(m_shader, l.cosInner, &d.cosInner, SHADER_UNIFORM_FLOAT);
        SetShaderValue(m_shader, l.cosOuter, &d.cosOuter, SHADER_UNIFORM_FLOAT);
    }
    const Vector3 ambient = {0.26f, 0.28f, 0.32f};
    SetShaderValue(m_shader, m_locAmbient, &ambient, SHADER_UNIFORM_VEC3);
    SetShaderValue(m_shader, m_locViewPos, &camera.position, SHADER_UNIFORM_VEC3);
}

void SceneRenderer::DrawObject(const SceneObject& o, const Matrix& world) {
    const Vector3 emissive = ColorToVec3(o.surface.emissive);
    SetShaderValue(m_shader, m_locEmissive, &emissive, SHADER_UNIFORM_VEC3);
    SetShaderValue(m_shader, m_locSpecular, &o.surface.specular, SHADER_UNIFORM_FLOAT);
    const float shininess = std::max(1.0f, o.surface.shininess);
    SetShaderValue(m_shader, m_locShininess, &shininess, SHADER_UNIFORM_FLOAT);

    const Texture2D* override = GetTexture(o.surface.texturePath);

    if (o.mesh == MeshType::Model) {
        ModelEntry* e = GetModel(o.modelPath);
        if (!e) return;
        Model& m = e->model;
        for (int i = 0; i < m.meshCount; ++i) {
            const int mi = m.meshMaterial[i];
            Material& mat = m.materials[mi];
            const Texture2D saved = mat.maps[MATERIAL_MAP_ALBEDO].texture;
            mat.maps[MATERIAL_MAP_ALBEDO].color = MultiplyColor(e->baseColors[static_cast<std::size_t>(mi)], o.color);
            if (override) mat.maps[MATERIAL_MAP_ALBEDO].texture = *override;
            DrawMesh(m.meshes[i], mat, world);
            mat.maps[MATERIAL_MAP_ALBEDO].texture = saved;
        }
        return;
    }

    Matrix m = world;
    if (o.mesh == MeshType::Cylinder) m = MatrixMultiply(MatrixTranslate(0, -0.5f, 0), world);  // mesh starts at y=0
    const Texture2D saved = m_material.maps[MATERIAL_MAP_ALBEDO].texture;
    m_material.maps[MATERIAL_MAP_ALBEDO].color = o.color;
    if (override) m_material.maps[MATERIAL_MAP_ALBEDO].texture = *override;
    DrawMesh(PrimitiveMesh(o.mesh), m_material, m);
    m_material.maps[MATERIAL_MAP_ALBEDO].texture = saved;
}

void SceneRenderer::DrawScene(const Scene& scene, const Camera3D& camera) {
    if (!m_ready) return;
    UploadLights(scene, camera);

    struct Item { const SceneObject* obj; Matrix world; float dist; };
    std::vector<Item> opaque, transparent;
    scene.ForEach([&](const SceneObject& o) {
        if (o.mesh == MeshType::None || !scene.IsEffectivelyVisible(o.id)) return;
        const Matrix w = scene.WorldMatrix(o.id);
        const Vector3 pos = {w.m12, w.m13, w.m14};
        Item item{&o, w, Vector3Distance(pos, camera.position)};
        (o.color.a < 255 ? transparent : opaque).push_back(item);
    });

    for (const Item& it : opaque) DrawObject(*it.obj, it.world);

    if (!transparent.empty()) {
        std::sort(transparent.begin(), transparent.end(), [](const Item& a, const Item& b) { return a.dist > b.dist; });
        rlDrawRenderBatchActive();
        rlDisableDepthMask();  // blended surfaces test depth but do not write it
        for (const Item& it : transparent) DrawObject(*it.obj, it.world);
        rlEnableDepthMask();
    }
}

}  // namespace forge

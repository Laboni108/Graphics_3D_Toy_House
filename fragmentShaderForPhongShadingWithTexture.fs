#version 330 core

out vec4 FragColor;

// ── inputs from vertex shader ─────────────────────────────────
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

// ── material ──────────────────────────────────────────────────
struct Material {
    vec3  ambient;
    vec3  diffuse;
    vec3  specular;
    float shininess;
};

// ── lights ────────────────────────────────────────────────────
struct DirectionalLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3  position;
    vec3  ambient;
    vec3  diffuse;
    vec3  specular;
    float k_c;
    float k_l;
    float k_q;
};

struct SpotLight {
    vec3  position;
    vec3  direction;
    float cutOff;
    vec3  ambient;
    vec3  diffuse;
    vec3  specular;
    float k_c;
    float k_l;
    float k_q;
};

#define NR_POINT_LIGHTS 4

uniform Material         material;
uniform DirectionalLight directionalLight;
uniform PointLight       pointLights[NR_POINT_LIGHTS];
uniform SpotLight        spotLight;
uniform vec3             viewPos;

// ── light type toggles (1/2/3) ────────────────────────────────
uniform bool directionalLightOn;
uniform bool pointLightOn;
uniform bool spotLightOn;

// ── component toggles (5/6/7) ─────────────────────────────────
uniform bool ambientOn;
uniform bool diffuseOn;
uniform bool specularOn;

// ── texture ───────────────────────────────────────────────────
uniform bool      useTexture;
uniform sampler2D texUnit;

// ── emissive (lamp bulbs etc.) ────────────────────────────────
uniform bool isEmissive;

// ── prototypes ────────────────────────────────────────────────
vec3 CalcDirLight  (vec3 albedo, vec3 spec, vec3 N, vec3 V);
vec3 CalcPointLight(vec3 albedo, vec3 spec, vec3 N, vec3 V, PointLight light);
vec3 CalcSpotLight (vec3 albedo, vec3 spec, vec3 N, vec3 V);

// =============================================================
void main()
{
    // ── pure emissive shortcut ────────────────────────────────
    if (isEmissive) {
        vec3 col = useTexture ? vec3(texture(texUnit, TexCoords))
                              : material.diffuse;
        FragColor = vec4(col, 1.0);
        return;
    }

    vec3 N = normalize(Normal);
    vec3 V = normalize(viewPos - FragPos);

    // ── albedo: texture OR material.diffuse ───────────────────
    // KEY FIX: when using texture we do NOT multiply by material.diffuse
    // (which would tint/darken it).  The tintColor passed from C++ is
    // stored in material.diffuse but for textured objects we want the
    // raw texture colour lit by lights only.
    // Blend texture with material.diffuse tint so a pink mattress colour
    // tints the linen texture pink. tint=vec3(1,1,1) leaves texture unchanged.
    vec3 albedo = useTexture
        ? vec3(texture(texUnit, TexCoords)) * material.diffuse
        : material.diffuse;

    // ── specular always comes from material.specular vec3 ─────
    vec3 spec = material.specular;

    // ── accumulate all active lights ──────────────────────────
    vec3 result = vec3(0.0);

    if (directionalLightOn)
        result += CalcDirLight(albedo, spec, N, V);

    if (pointLightOn)
        for (int i = 0; i < NR_POINT_LIGHTS; i++)
            result += CalcPointLight(albedo, spec, N, V, pointLights[i]);

    if (spotLightOn)
        result += CalcSpotLight(albedo, spec, N, V);

    // ── guarantee a minimum brightness so colours are visible ─
    // Without this, objects facing away from every light go pure
    // black and lose their colour entirely.
    float minBrightness = 0.15;
    result = max(result, albedo * minBrightness);

    FragColor = vec4(result, 1.0);
}

// =============================================================
vec3 CalcDirLight(vec3 albedo, vec3 spec, vec3 N, vec3 V)
{
    vec3  L        = normalize(-directionalLight.direction);
    vec3  R        = reflect(-L, N);
    float diff     = max(dot(N, L), 0.0);
    float shininess = max(material.shininess, 1.0);
    float specAmt  = pow(max(dot(V, R), 0.0), shininess);

    // Use material.ambient as the per-object ambient tint,
    // but floor it so dark-coloured objects still show their hue.
    vec3 ambientCol = max(material.ambient, albedo * 0.25);

    vec3 ambient  = ambientOn  ? directionalLight.ambient  * ambientCol  : vec3(0.0);
    vec3 diffuse  = diffuseOn  ? directionalLight.diffuse  * diff * albedo : vec3(0.0);
    vec3 specular = specularOn ? directionalLight.specular * specAmt * spec : vec3(0.0);

    return ambient + diffuse + specular;
}

// =============================================================
vec3 CalcPointLight(vec3 albedo, vec3 spec, vec3 N, vec3 V, PointLight light)
{
    vec3  L        = normalize(light.position - FragPos);
    vec3  R        = reflect(-L, N);
    float d        = length(light.position - FragPos);
    float att      = 1.0 / (light.k_c + light.k_l * d + light.k_q * d * d);
    float diff     = max(dot(N, L), 0.0);
    float shininess = max(material.shininess, 1.0);
    float specAmt  = pow(max(dot(V, R), 0.0), shininess);

    vec3 ambientCol = max(material.ambient, albedo * 0.25);

    vec3 ambient  = ambientOn  ? light.ambient  * ambientCol       : vec3(0.0);
    vec3 diffuse  = diffuseOn  ? light.diffuse  * diff * albedo    : vec3(0.0);
    vec3 specular = specularOn ? light.specular * specAmt * spec   : vec3(0.0);

    return (ambient + diffuse + specular) * att;
}

// =============================================================
vec3 CalcSpotLight(vec3 albedo, vec3 spec, vec3 N, vec3 V)
{
    vec3  L        = normalize(spotLight.position - FragPos);
    vec3  R        = reflect(-L, N);
    float d        = length(spotLight.position - FragPos);
    float att      = 1.0 / (spotLight.k_c + spotLight.k_l * d + spotLight.k_q * d * d);
    float diff     = max(dot(N, L), 0.0);
    float shininess = max(material.shininess, 1.0);
    float specAmt  = pow(max(dot(V, R), 0.0), shininess);
    float theta    = dot(L, normalize(-spotLight.direction));
    float inside   = step(spotLight.cutOff, theta);

    vec3 ambientCol = max(material.ambient, albedo * 0.25);

    vec3 ambient  = ambientOn  ? spotLight.ambient  * ambientCol            : vec3(0.0);
    vec3 diffuse  = diffuseOn  ? spotLight.diffuse  * diff * albedo * inside : vec3(0.0);
    vec3 specular = specularOn ? spotLight.specular * specAmt * spec * inside : vec3(0.0);

    return (ambient + diffuse + specular) * att;
}
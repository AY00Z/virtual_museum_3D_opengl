#version 330

in vec3 vWorldPosition;
in vec3 vWorldNormal;
in vec2 vTexCoords;

out vec3 fFragColor;

// Position de l'œil du visiteur (nécessaire pour les reflets spéculaires)
uniform vec3 uCameraPosition;

// Les lumières ponctuelles de la salle 1
// (une lumière éteinte reçoit simplement la couleur noire)
const int NB_LIGHTS = 5;
uniform vec3 uLightPositions[NB_LIGHTS];
uniform vec3 uLightColors[NB_LIGHTS];

// Pour dessiner les petites sphères qui représentent les lampes
uniform bool uIsLightBulb;
uniform vec3 uBulbColor;

// Texture de l'objet en cours de dessin (si uUseTexture est vrai)
uniform sampler2D uTexture;
uniform bool uUseTexture;
uniform float uTextureScale; // > 1 : l'image se répète plus souvent

// Frontière entre les deux salles (pointillé vert du sujet)
const float BOUNDARY_X = 0.0;

// Couleur propre de l'objet en cours de dessin 
uniform vec3 uAlbedo;

// Salle 1 : modèle de Phong 
vec3 phongRoom1(vec3 albedo, vec3 N) {
    vec3 V = normalize(uCameraPosition - vWorldPosition); // direction vers l'œil

    vec3 color = 0.18 * albedo; 

    for (int i = 0; i < NB_LIGHTS; ++i) {
        vec3 toLight = uLightPositions[i] - vWorldPosition;
        float distance = length(toLight);
        vec3 L = toLight / distance; // direction vers la lumière

        float attenuation = 1.0 / (1.0 + 0.09 * distance + 0.032 * distance * distance);

        float diffuse = max(dot(N, L), 0.0);

  
        float specular = 0.0;
        if (diffuse > 0.0) {
            vec3 R = reflect(-L, N);
            specular = pow(max(dot(R, V), 0.0), 32.0);
        }

        color += (albedo * diffuse + vec3(0.3) * specular) * uLightColors[i] * attenuation;
    }
    return color;
}

// Salle 2 : flat painting
vec3 flatRoom2(vec3 albedo, vec3 N) {
    if (N.y > 0.5)
        return albedo * 0.75;  
    if (abs(N.x) > 0.5)
        return albedo * 1.0;   
    return albedo * 0.8;       
}

void main() {
    if (uIsLightBulb) {
        fFragColor = uBulbColor; // une lampe n'est pas éclairée : elle EST la lumière
        return;
    }

    vec3 N = normalize(vWorldNormal);
    vec3 albedo = uAlbedo;

    // Salle 1
    // (la salle 2, en flat painting, garde ses couleurs unies)
    if (uUseTexture && vWorldPosition.x < BOUNDARY_X)
        albedo = texture(uTexture, vTexCoords * uTextureScale).rgb;


    if (vWorldPosition.x < BOUNDARY_X)
        fFragColor = phongRoom1(albedo, N);
    else
        fFragColor = flatRoom2(albedo, N);
}
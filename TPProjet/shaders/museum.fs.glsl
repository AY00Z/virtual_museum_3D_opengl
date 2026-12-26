#version 330

in vec3 vWorldPosition;
in vec3 vWorldNormal;
in vec2 vTexCoords;

out vec3 fFragColor;

// Position de l'œil du visiteur (nécessaire pour les reflets spéculaires)
uniform vec3 uCameraPosition;

// Les 2 lumières ponctuelles de la salle 1
uniform vec3 uLightPositions[2];
uniform vec3 uLightColors[2];

// Pour dessiner les petites sphères qui représentent les lampes
uniform bool uIsLightBulb;
uniform vec3 uBulbColor;

// Texture de l'objet en cours de dessin 
uniform sampler2D uTexture;
uniform bool uUseTexture;
uniform float uTextureScale; // > 1 : l'image se répète plus souvent

// Frontière entre les deux salles (pointillé vert du sujet)
const float BOUNDARY_X = 0.0;

// Couleur de base de la surface : sol (normale vers le haut) ou mur
vec3 getAlbedo(vec3 normal) {
    if (normal.y > 0.5)
        return vec3(0.55, 0.42, 0.30); 
    return vec3(0.85, 0.83, 0.78);     
}

// Salle 1 : modèle de Phong 
vec3 phongRoom1(vec3 albedo, vec3 N) {
    vec3 V = normalize(uCameraPosition - vWorldPosition); // direction vers l'œil

    vec3 color = 0.12 * albedo; 

    for (int i = 0; i < 2; ++i) {
        vec3 toLight = uLightPositions[i] - vWorldPosition;
        float distance = length(toLight);
        vec3 L = toLight / distance; // direction vers la lumière

        // Atténuation : la lumière faiblit avec la distance
        float attenuation = 1.0 / (1.0 + 0.09 * distance + 0.032 * distance * distance);

        // Diffuse : maximale quand la surface fait face à la lumière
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
        return albedo * 0.75;  // sol
    if (abs(N.x) > 0.5)
        return albedo * 1.0;   
    return albedo * 0.8;      
}

void main() {
    if (uIsLightBulb) {
        fFragColor = uBulbColor; 
        return;
    }

    vec3 N = normalize(vWorldNormal);
    vec3 albedo = getAlbedo(N);

    if (uUseTexture && vWorldPosition.x < BOUNDARY_X)
        albedo = texture(uTexture, vTexCoords * uTextureScale).rgb;

 
    if (vWorldPosition.x < BOUNDARY_X)
        fFragColor = phongRoom1(albedo, N);
    else
        fFragColor = flatRoom2(albedo, N);
}
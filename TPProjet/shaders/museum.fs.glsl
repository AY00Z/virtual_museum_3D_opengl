#version 330

in vec3 vWorldPosition;
in vec3 vWorldNormal;
in vec2 vTexCoords;

out vec3 fFragColor;


uniform vec3 uCameraPosition;

// Les 2 lumières ponctuelles de la salle 1
// (une lumière éteinte reçoit simplement la couleur noire)
uniform vec3 uLightPositions[2];
uniform vec3 uLightColors[2];

//les petites sphères qui représentent les lampes
uniform bool uIsLightBulb;
uniform vec3 uBulbColor;

// Frontière entre les deux salles 
const float BOUNDARY_X = 0.0;

// Couleur de base de la surface 
vec3 getAlbedo(vec3 normal) {
    if (normal.y > 0.5)
        return vec3(0.55, 0.42, 0.30); // sol : brun, en attendant une texture de parquet
    return vec3(0.85, 0.83, 0.78);     // murs : blanc cassé
}

// Salle 1 
vec3 phongRoom1(vec3 albedo, vec3 N) {
    vec3 V = normalize(uCameraPosition - vWorldPosition); // direction vers l'œil

    vec3 color = 0.12 * albedo; 

    for (int i = 0; i < 2; ++i) {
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
        fFragColor = uBulbColor; 
        return;
    }

    vec3 N = normalize(vWorldNormal);
    vec3 albedo = getAlbedo(N);

    
    if (vWorldPosition.x < BOUNDARY_X)
        fFragColor = phongRoom1(albedo, N);
    else
        fFragColor = flatRoom2(albedo, N); // MODIFIÉ
}
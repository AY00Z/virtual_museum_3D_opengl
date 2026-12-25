#version 330

in vec3 vDirection;

out vec3 fFragColor;

void main() {
    vec3 dir = normalize(vDirection);

    // Dégradé selon la hauteur 
    vec3 zenithColor  = vec3(0.20, 0.45, 0.85); 
    vec3 horizonColor = vec3(0.85, 0.90, 0.95); 
    vec3 groundColor  = vec3(0.35, 0.35, 0.40); 

    vec3 color;
    if (dir.y > 0.0)
        color = mix(horizonColor, zenithColor, sqrt(dir.y));
    else
        color = mix(horizonColor, groundColor, sqrt(-dir.y));

    // Soleil 
    vec3 sunDirection = normalize(vec3(0.3, 0.6, -0.7));
    float alignment = max(dot(dir, sunDirection), 0.0);
    color += vec3(1.0, 0.9, 0.7) * pow(alignment, 500.0); // disque du soleil
    color += vec3(1.0, 0.8, 0.5) * pow(alignment, 20.0) * 0.25; // halo autour

    fFragColor = color;
}
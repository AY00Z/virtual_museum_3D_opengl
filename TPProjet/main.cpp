#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glad/glad.h>
#include <glimac/Program.hpp>
#include <glimac/FilePath.hpp>
#include <glimac/glm.hpp>
#include <vector>
#include <memory>
#include <string>
#include "Mesh.hpp"
#include "MuseumLayout.hpp"
#include "Camera.hpp"
#include "Skybox.hpp"
#include "Shapes.hpp"
#include "Texture.hpp"

using namespace glimac;

int window_width = 800;
int window_height = 800;

bool wireframe = false;    // mode fil de fer activé ou non
bool light1Enabled = true; // lampe fixe de la salle 1 allumée ou non (touche L)
bool animationPaused = false; // animation de la salle 1 en pause ou non (touche P)

static void key_callback(GLFWwindow *window, int key, int /*scancode*/, int action, int /*mods*/)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    // F1 : bascule entre affichage plein et fil de fer
    if (key == GLFW_KEY_F1 && action == GLFW_PRESS)
    {
        wireframe = !wireframe;
        glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
    }
    // L : allume / éteint la lampe fixe de la salle 1
    if (key == GLFW_KEY_L && action == GLFW_PRESS)
    {
        light1Enabled = !light1Enabled;
    }
    // P : met en pause / relance l'animation de la salle 1 (objet animé + lampe mobile)
    if (key == GLFW_KEY_P && action == GLFW_PRESS)
    {
        animationPaused = !animationPaused;
    }
}

static void mouse_button_callback(GLFWwindow * /*window*/, int /*button*/, int /*action*/, int /*mods*/) {}
static void scroll_callback(GLFWwindow * /*window*/, double /*xoffset*/, double /*yoffset*/) {}
static void cursor_position_callback(GLFWwindow * /*window*/, double /*xpos*/, double /*ypos*/) {}

static void size_callback(GLFWwindow * /*window*/, int width, int height)
{
    window_width = width;
    window_height = height;
}

int main(int /*argc*/, char **argv)
{
    if (!glfwInit())
    {
        return -1;
    }

    GLFWwindow *window = glfwCreateWindow(window_width, window_height, "Musee virtuel", nullptr, nullptr);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    // Synchronisation verticale : évite de surcharger la machine
    glfwSwapInterval(1);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        return -1;
    }

    glfwSetKeyCallback(window, &key_callback);
    glfwSetMouseButtonCallback(window, &mouse_button_callback);
    glfwSetScrollCallback(window, &scroll_callback);
    glfwSetCursorPosCallback(window, &cursor_position_callback);
    glfwSetWindowSizeCallback(window, &size_callback);

    /* Bloc { } : les objets OpenGL (Program, Mesh, Texture) sont détruits ici,
       AVANT glfwTerminate(), tant que le contexte OpenGL existe encore */
    {
        /*********************************
         * INITIALIZATION CODE
         *********************************/
        FilePath applicationPath(argv[0]);
        Program program = loadProgram(applicationPath.dirPath() + "TPProjet/shaders/museum.vs.glsl",
                                      applicationPath.dirPath() + "TPProjet/shaders/museum.fs.glsl");
        
        // Le ciel
        Skybox skybox(applicationPath.dirPath() + "TPProjet/shaders/skybox.vs.glsl",
                      applicationPath.dirPath() + "TPProjet/shaders/skybox.fs.glsl");

        // Récupère l'emplacement des uniforms dans le programme (une seule fois)
        GLint uMVPMatrixLocation = glGetUniformLocation(program.getGLId(), "uMVPMatrix");
        GLint uModelMatrixLocation = glGetUniformLocation(program.getGLId(), "uModelMatrix");
        GLint uNormalMatrixLocation = glGetUniformLocation(program.getGLId(), "uNormalMatrix");
        GLint uCameraPositionLocation = glGetUniformLocation(program.getGLId(), "uCameraPosition");
        GLint uLightPositionsLocation = glGetUniformLocation(program.getGLId(), "uLightPositions");
        GLint uLightColorsLocation = glGetUniformLocation(program.getGLId(), "uLightColors");
        GLint uIsLightBulbLocation = glGetUniformLocation(program.getGLId(), "uIsLightBulb");
        GLint uBulbColorLocation = glGetUniformLocation(program.getGLId(), "uBulbColor");
        GLint uTextureLocation = glGetUniformLocation(program.getGLId(), "uTexture");
        GLint uUseTextureLocation = glGetUniformLocation(program.getGLId(), "uUseTexture");
        GLint uTextureScaleLocation = glGetUniformLocation(program.getGLId(), "uTextureScale");
        GLint uAlbedoLocation = glGetUniformLocation(program.getGLId(), "uAlbedo");
        GLint uIsReflectionLocation = glGetUniformLocation(program.getGLId(), "uIsReflection");
        GLint uMirrorXLocation = glGetUniformLocation(program.getGLId(), "uMirrorX");

        // Les sols et les murs sont deux Mesh séparés : on peut ainsi texturer le sol seul
        std::vector<Vertex3D> floorVertices;
        std::vector<uint32_t> floorIndices;
        MuseumLayout::buildFloors(floorVertices, floorIndices);
        Mesh floors(floorVertices, floorIndices);

        std::vector<Vertex3D> wallVertices;
        std::vector<uint32_t> wallIndices;
        MuseumLayout::buildWalls(wallVertices, wallIndices);
        Mesh walls(wallVertices, wallIndices);

        // Un tableau : "La Nuit étoilée" (Van Gogh, 1889), image 1280 x 1014 -> largeur / hauteur = 1.26
        std::vector<Vertex3D> paintingVertices;
        std::vector<uint32_t> paintingIndices;
        Shapes::buildRectangle(3.f, 2.38f, paintingVertices, paintingIndices);
        Mesh painting(paintingVertices, paintingIndices);

        // Textures (images rangées dans assets/textures/)
        Texture parquetTexture(applicationPath.dirPath() + "assets/textures/parquet_bleu.png");
        Texture paintingTexture(applicationPath.dirPath() + "assets/textures/StarryNights.jpg");
        
        /* --- Les œuvres : 4 statues (scans 3D libres de droits, voir le README) et leurs socles --- */
        // Un socle : une boîte de 0.8 m x 1 m x 0.8 m (sa hauteur sera ajustée avec la matrice Model)
        std::vector<Vertex3D> boxVertices;
        std::vector<uint32_t> boxIndices;
        Shapes::buildBox(0.8f, 1.f, 0.8f, boxVertices, boxIndices);
        Mesh pedestal(boxVertices, boxIndices);

        // Chargement d'un modèle .obj dans un Mesh (petite fonction locale pour ne pas répéter 4 fois le code)
        auto loadStatue = [&](const std::string &fileName) {
            std::vector<Vertex3D> statueVertices;
            std::vector<uint32_t> statueIndices;
            Shapes::loadObj(applicationPath.dirPath() + "assets/models/statues/" + fileName, statueVertices, statueIndices);
            return std::make_unique<Mesh>(statueVertices, statueIndices);
        };
        std::unique_ptr<Mesh> hermes = loadStatue("Hermes.obj");
        std::unique_ptr<Mesh> athena = loadStatue("Athena.obj");
        std::unique_ptr<Mesh> nymph = loadStatue("Nymph.obj");
        std::unique_ptr<Mesh> plato = loadStatue("Plato.obj");

        // Petite sphère pour montrer où sont les lampes (sphère de glimac, rayon 15 cm)
        std::vector<Vertex3D> sphereVertices;
        std::vector<uint32_t> sphereIndices;
        Shapes::buildSphere(0.15f, 16, 16, sphereVertices, sphereIndices);
        Mesh lightBulb(sphereVertices, sphereIndices);

        // Sphère de rayon 1, pour l'objet animé (sa taille réelle sera donnée par la matrice Model)
        std::vector<Vertex3D> unitSphereVertices;
        std::vector<uint32_t> unitSphereIndices;
        Shapes::buildSphere(1.f, 32, 32, unitSphereVertices, unitSphereIndices);
        Mesh unitSphere(unitSphereVertices, unitSphereIndices);

        /* --- Lumières de la salle 1 --- */
        // Lampe 1 : fixe, en hauteur, devant la statue d'Hermès, lumière chaude
        const glm::vec3 LIGHT1_POSITION(-11.5f, 4.f, -3.f);
        const glm::vec3 LIGHT1_COLOR(2.2f, 1.9f, 1.5f);
        // Lampe 2 : mobile, tourne en cercle au milieu de la salle, lumière froide
        const glm::vec3 LIGHT2_CENTER(-11.f, 3.f, 0.f);
        const float LIGHT2_RADIUS = 6.f;
        const float LIGHT2_SPEED = 0.6f; // radians par seconde
        const glm::vec3 LIGHT2_COLOR(1.4f, 1.7f, 2.3f);

        // Lampes 3, 4 et 5 : fixes, une au milieu de chaque mur plein de la salle 1,
        // à 4 m de haut et à 50 cm du mur (comme des appliques murales)
        const glm::vec3 WALL_LIGHT_COLOR(1.2f, 1.1f, 0.9f); // blanc chaud, moins fort que la lampe 1
        const glm::vec3 WALL_LIGHT_WEST(-20.5f, 4.f, 0.f);   // mur du fond (x = -21), au-dessus du tableau
        const glm::vec3 WALL_LIGHT_NORTH(-11.f, 4.f, -11.5f); // mur nord (z = -12)
        const glm::vec3 WALL_LIGHT_SOUTH(-11.f, 4.f, 11.5f);  // mur sud (z = 12)

        /* --- Le miroir de la salle 2 : sur le mur du fond (x = 21), tourné vers le visiteur --- */
        const float MIRROR_WIDTH = 8.f;
        const float MIRROR_HEIGHT = 3.8f;
        const float MIRROR_X = 20.9f; // 10 cm devant le mur
        const glm::vec3 MIRROR_CENTER(MIRROR_X, 0.3f + MIRROR_HEIGHT / 2.f, 0.f);
        std::vector<Vertex3D> mirrorVertices;
        std::vector<uint32_t> mirrorIndices;
        Shapes::buildRectangle(MIRROR_WIDTH, MIRROR_HEIGHT, mirrorVertices, mirrorIndices);
        Mesh mirrorSurface(mirrorVertices, mirrorIndices);

        // Caméra : au centre de la salle 1, yeux à 1.70 m, regard vers le passage (yaw = 0 -> axe +X)
        Camera camera(glm::vec3(-11.f, 1.7f, 0.f), 0.f, 0.f);

        // Réglages des contrôles
        const float MOVE_SPEED = 4.f;          // mètres par seconde
        const float MOUSE_SENSITIVITY = 0.1f;  // degrés par pixel de souris

        // Capture la souris : curseur invisible et bloqué dans la fenêtre
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        // Mouvement brut de la souris (sans l'accélération du pointeur de Windows)
        if (glfwRawMouseMotionSupported())
            glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);

        // Position précédente de la souris et heure de la frame précédente
        double lastMouseX, lastMouseY;
        glfwGetCursorPos(window, &lastMouseX, &lastMouseY);
        double lastTime = glfwGetTime();

        // Horloge de l'animation : elle n'avance que si l'animation n'est pas en pause
        float animationTime = 0.f;

        // Active le test de profondeur : les surfaces proches cachent les lointaines
        glEnable(GL_DEPTH_TEST);

        // Le shader lira sa texture sur l'unité de texture n°0
        program.use();
        glUniform1i(uTextureLocation, 0);

        /*********************************
         * APPLICATION LOOP
         *********************************/
        while (!glfwWindowShouldClose(window))
        {
            /* --- deltaTime : temps écoulé depuis la frame précédente (en secondes) --- */
            double currentTime = glfwGetTime();
            float deltaTime = static_cast<float>(currentTime - lastTime);
            lastTime = currentTime;

            if (!animationPaused)
                animationTime += deltaTime;

            /* --- Souris : tourner la tête --- */
            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);
            float mouseDeltaX = static_cast<float>(mouseX - lastMouseX);
            float mouseDeltaY = static_cast<float>(mouseY - lastMouseY);
            lastMouseX = mouseX;
            lastMouseY = mouseY;
            // Souris vers le haut = Y écran qui diminue = regarder vers le haut, d'où le signe -
            camera.rotate(mouseDeltaX * MOUSE_SENSITIVITY, -mouseDeltaY * MOUSE_SENSITIVITY);

            /* --- Clavier : se déplacer (touches testées à chaque frame -> mouvement fluide) --- */
            // GLFW_KEY_W/A/S/D désignent l'EMPLACEMENT physique des touches :
            // sur un clavier AZERTY, ce sont les touches Z/Q/S/D
            float forward = 0.f;
            float right = 0.f;
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
                forward += 1.f;
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
                forward -= 1.f;
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
                right += 1.f;
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
                right -= 1.f;

            /* --- Collisions : on n'accepte le déplacement que s'il reste dans le musée --- */
            glm::vec3 oldPosition = camera.getPosition();
            camera.move(forward * MOVE_SPEED * deltaTime, right * MOVE_SPEED * deltaTime);
            glm::vec3 wantedPosition = camera.getPosition();

            // On teste X puis Z séparément : contre un mur, on glisse le long au lieu d'être bloqué net
            glm::vec3 newPosition = oldPosition;
            if (MuseumLayout::isWalkable(wantedPosition.x, newPosition.z))
                newPosition.x = wantedPosition.x;
            if (MuseumLayout::isWalkable(newPosition.x, wantedPosition.z))
                newPosition.z = wantedPosition.z;
            camera.setPosition(newPosition);

            // Taille réelle de la zone de dessin (peut changer si on redimensionne la fenêtre)
            int fbWidth, fbHeight;
            glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
            glViewport(0, 0, fbWidth, fbHeight);

            glClearColor(0.f, 0.f, 0.f, 1.f); // le fond sera entièrement recouvert par le ciel
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

            /* --- Matrices --- */
            // Model : le musée est déjà construit à sa place dans le monde -> matrice identité
            glm::mat4 model = glm::mat4(1.f);

            // View : donnée par la caméra FPS
            glm::mat4 view = camera.getViewMatrix();

            // Projection : perspective, angle de vue 60°, objets visibles de 0.1 m à 200 m
            float aspect = (fbHeight > 0) ? static_cast<float>(fbWidth) / fbHeight : 1.f;
            glm::mat4 projection = glm::perspective(glm::radians(60.f), aspect, 0.1f, 200.f);

            /* =====================================================================
             * Dessin de toute la scène (ciel + musée), vue avec la matrice "sceneView".
             * On l'appelle 2 fois : une fois normalement, une fois en reflet pour le miroir.
             * sceneCameraPosition : position de l'œil (sert aux reflets spéculaires de Phong)
             * ===================================================================== */
            auto drawScene = [&](const glm::mat4 &sceneView, const glm::vec3 &sceneCameraPosition) {
                /* --- 1. Le ciel, en premier (il est "derrière" tout) --- */
                skybox.draw(sceneView, projection);

                /* --- 2. Le musée --- */
                program.use(); // on revient au shader du musée (le ciel a activé le sien)

                // Position actuelle de la lampe mobile : un cercle parcouru au cours du temps
                float t = animationTime * LIGHT2_SPEED; // s'arrête aussi quand l'animation est en pause
                glm::vec3 light2Position = LIGHT2_CENTER + LIGHT2_RADIUS * glm::vec3(glm::cos(t), 0.f, glm::sin(t));

                // Envoi des lumières au shader (une lampe éteinte = couleur noire)
                const int NB_LIGHTS = 5; // doit être égal à NB_LIGHTS dans museum.fs.glsl
                glm::vec3 lightPositions[NB_LIGHTS] = {LIGHT1_POSITION, light2Position,
                                                       WALL_LIGHT_WEST, WALL_LIGHT_NORTH, WALL_LIGHT_SOUTH};
                glm::vec3 lightColors[NB_LIGHTS] = {light1Enabled ? LIGHT1_COLOR : glm::vec3(0.f), LIGHT2_COLOR,
                                                    WALL_LIGHT_COLOR, WALL_LIGHT_COLOR, WALL_LIGHT_COLOR};
                glUniform3fv(uLightPositionsLocation, NB_LIGHTS, glm::value_ptr(lightPositions[0]));
                glUniform3fv(uLightColorsLocation, NB_LIGHTS, glm::value_ptr(lightColors[0]));
                glUniform3fv(uCameraPositionLocation, 1, glm::value_ptr(sceneCameraPosition));

                // Envoie au shader les 3 matrices d'un objet, à partir de sa matrice Model.
                // (une "lambda" : une petite fonction définie sur place, qui réutilise projection et sceneView)
                auto setMatrices = [&](const glm::mat4 &objectModel) {
                    glm::mat4 objectMVP = projection * sceneView * objectModel;
                    glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(objectModel)));
                    glUniformMatrix4fv(uMVPMatrixLocation, 1, GL_FALSE, glm::value_ptr(objectMVP));
                    glUniformMatrix4fv(uModelMatrixLocation, 1, GL_FALSE, glm::value_ptr(objectModel));
                    glUniformMatrix3fv(uNormalMatrixLocation, 1, GL_FALSE, glm::value_ptr(normalMatrix));
                };

                glUniform1i(uIsLightBulbLocation, GL_FALSE);

                // Les murs : pas de texture, couleur blanc cassé
                setMatrices(model);
                glUniform1i(uUseTextureLocation, GL_FALSE);
                glUniform3f(uAlbedoLocation, 0.85f, 0.83f, 0.78f);
                walls.draw();

                // Le sol : texture de parquet. L'image représente 2 m x 2 m,
                // et les coordonnées de texture du sol sont en mètres -> on divise par 2
                setMatrices(model);
                glUniform1i(uUseTextureLocation, GL_TRUE);
                glUniform1f(uTextureScaleLocation, 0.5f);
                parquetTexture.bind(0);
                glUniform3f(uAlbedoLocation, 0.55f, 0.42f, 0.30f); // couleur du sol de la salle 2 (non texturé)
                floors.draw();

                // Le tableau, sur le mur du fond de la salle 1 (x = -21) :
                // le rectangle est tourné vers +Z, on le fait pivoter de 90° pour qu'il regarde vers +X,
                // puis on le place juste devant le mur (1 cm) pour éviter qu'il se confonde avec lui
                glm::mat4 paintingModel = glm::translate(glm::mat4(1.f), glm::vec3(-20.99f, 2.2f, 0.f));
                paintingModel = glm::rotate(paintingModel, glm::radians(90.f), glm::vec3(0.f, 1.f, 0.f));
                setMatrices(paintingModel);
                glUniform1f(uTextureScaleLocation, 1.f);
                paintingTexture.bind(0);
                painting.draw();
                glUniform1i(uUseTextureLocation, GL_FALSE);

                /* --- Les œuvres --- */
                // Dessine une statue sur son socle.
                //  x, z            : position au sol
                //  pedestalHeight  : hauteur du socle (en mètres)
                //  scale           : agrandissement de la statue
                //  angle           : rotation autour de l'axe vertical (en degrés), pour l'orienter vers le visiteur
                auto drawArtwork = [&](const Mesh &statue, float x, float z, float pedestalHeight,
                                       float scale, float angle, const glm::vec3 &color) {
                    // Le socle : la boîte fait 1 m de haut, on l'étire verticalement à la bonne hauteur
                    glm::mat4 pedestalModel = glm::translate(glm::mat4(1.f), glm::vec3(x, 0.f, z));
                    pedestalModel = glm::scale(pedestalModel, glm::vec3(1.f, pedestalHeight, 1.f));
                    setMatrices(pedestalModel);
                    glUniform3f(uAlbedoLocation, 0.40f, 0.40f, 0.43f); // socle gris
                    pedestal.draw();

                    // La statue : posée sur le dessus du socle, tournée puis agrandie
                    glm::mat4 statueModel = glm::translate(glm::mat4(1.f), glm::vec3(x, pedestalHeight, z));
                    statueModel = glm::rotate(statueModel, glm::radians(angle), glm::vec3(0.f, 1.f, 0.f));
                    statueModel = glm::scale(statueModel, glm::vec3(scale));
                    setMatrices(statueModel);
                    glUniform3fv(uAlbedoLocation, 1, glm::value_ptr(color));
                    statue.draw();
                };

                const glm::vec3 MARBLE(0.92f, 0.90f, 0.86f); // marbre blanc
                const glm::vec3 BRONZE(0.55f, 0.38f, 0.22f); // bronze

                // Salle 1 : Hermès et Athéna, de part et d'autre de la salle, tournés vers le passage
                drawArtwork(*hermes, -14.f, -5.f, 0.9f, 1.15f, 90.f, MARBLE);
                drawArtwork(*athena, -14.f, 5.f, 0.9f, 1.2f, 90.f, MARBLE);

                // Salle 2 : la Nymphe et le buste de Platon, tournés vers le passage
                drawArtwork(*nymph, 14.f, -5.f, 0.9f, 1.6f, -90.f, BRONZE);
                drawArtwork(*plato, 14.f, 5.f, 1.1f, 1.6f, -90.f, MARBLE);

                /* --- L'objet animé de la salle 1 : une sculpture "système planétaire" --- */
                // Un socle, une sphère dorée qui flotte en montant et descendant et qui "respire",
                // et 3 petites planètes qui tournent autour sur des orbites inclinées, à des vitesses différentes.
                const glm::vec3 KINETIC_BASE(-18.f, 0.f, -8.f); // dans le coin nord-ouest de la salle 1

                glm::mat4 kineticPedestalModel = glm::translate(glm::mat4(1.f), KINETIC_BASE);
                kineticPedestalModel = glm::scale(kineticPedestalModel, glm::vec3(1.f, 0.9f, 1.f));
                setMatrices(kineticPedestalModel);
                glUniform3f(uAlbedoLocation, 0.40f, 0.40f, 0.43f);
                pedestal.draw();

                // Centre de la sculpture : il flotte au-dessus du socle en suivant une sinusoïde
                glm::vec3 kineticCenter = KINETIC_BASE + glm::vec3(0.f, 1.7f + 0.25f * glm::sin(animationTime * 1.5f), 0.f);

                // Sphère centrale : sa taille varie légèrement (elle "respire")
                float coreRadius = 0.35f * (1.f + 0.1f * glm::sin(animationTime * 3.f));
                glm::mat4 coreModel = glm::translate(glm::mat4(1.f), kineticCenter);
                coreModel = glm::scale(coreModel, glm::vec3(coreRadius));
                setMatrices(coreModel);
                glUniform3f(uAlbedoLocation, 0.85f, 0.65f, 0.20f); // doré
                unitSphere.draw();

                // Les 3 planètes : chacune a son orbite (rayon, vitesse, inclinaison), sa taille et sa couleur
                const float orbitRadius[3] = {0.8f, 1.1f, 1.4f};
                const float orbitSpeed[3] = {1.6f, -1.0f, 0.7f}; // radians par seconde (négatif : sens inverse)
                const float orbitTilt[3] = {20.f, -15.f, 35.f};  // inclinaison de l'orbite (degrés)
                const float planetRadius[3] = {0.12f, 0.15f, 0.10f};
                const glm::vec3 planetColor[3] = {glm::vec3(0.90f, 0.82f, 0.66f), glm::vec3(0.66f, 0.47f, 0.30f),
                                                  glm::vec3(0.40f, 0.25f, 0.14f)};
                for (int i = 0; i < 3; ++i)
                {
                    // Transformations hiérarchiques, à lire de bas en haut :
                    // la planète est agrandie, tourne sur elle-même, est écartée du centre,
                    // tourne autour du centre, son orbite est inclinée, puis le tout suit le centre qui flotte.
                    glm::mat4 planetModel = glm::translate(glm::mat4(1.f), kineticCenter);
                    planetModel = glm::rotate(planetModel, glm::radians(orbitTilt[i]), glm::vec3(1.f, 0.f, 0.f));
                    planetModel = glm::rotate(planetModel, animationTime * orbitSpeed[i], glm::vec3(0.f, 1.f, 0.f));
                    planetModel = glm::translate(planetModel, glm::vec3(orbitRadius[i], 0.f, 0.f));
                    planetModel = glm::rotate(planetModel, animationTime * 4.f, glm::vec3(0.f, 1.f, 0.f));
                    planetModel = glm::scale(planetModel, glm::vec3(planetRadius[i]));
                    setMatrices(planetModel);
                    glUniform3fv(uAlbedoLocation, 1, glm::value_ptr(planetColor[i]));
                    unitSphere.draw();
                }

                /* --- Le cadre du miroir (salle 2) : un panneau sombre, un peu plus grand que le miroir --- */
                glm::mat4 frameModel = glm::translate(glm::mat4(1.f), glm::vec3(MIRROR_X + 0.06f, MIRROR_CENTER.y - MIRROR_HEIGHT / 2.f - 0.15f, MIRROR_CENTER.z));
                frameModel = glm::scale(frameModel, glm::vec3(0.1f, MIRROR_HEIGHT + 0.3f, (MIRROR_WIDTH + 0.3f) / 0.8f));
                setMatrices(frameModel);
                glUniform3f(uAlbedoLocation, 0.25f, 0.18f, 0.12f); // bois sombre
                pedestal.draw();

                /* --- 3. Les lampes, dessinées comme de petites sphères lumineuses --- */
                glUniform1i(uIsLightBulbLocation, GL_TRUE);
                for (int i = 0; i < NB_LIGHTS; ++i)
                {
                    if (lightColors[i] == glm::vec3(0.f))
                        continue; // lampe éteinte : on ne la dessine pas

                    // Model : on place la sphère à la position de la lampe
                    setMatrices(glm::translate(glm::mat4(1.f), lightPositions[i]));
                    // Couleur affichée : celle de la lampe, ramenée à une couleur visible (max 1)
                    glUniform3fv(uBulbColorLocation, 1, glm::value_ptr(glm::min(lightColors[i], glm::vec3(1.f))));
                    lightBulb.draw();
                }
            };

            /* --- A. Rendu normal de la scène --- */
            drawScene(view, camera.getPosition());

            /* --- B. Le miroir de la salle 2 (technique du stencil buffer) --- */
            // Le stencil buffer est un "pochoir" : un calque invisible où l'on marque certains pixels.
            // 1) On marque (valeur 1) les pixels où le miroir est visible, sans rien dessiner à l'écran.
            glm::mat4 mirrorModel = glm::translate(glm::mat4(1.f), MIRROR_CENTER);
            mirrorModel = glm::rotate(mirrorModel, glm::radians(-90.f), glm::vec3(0.f, 1.f, 0.f)); // tourné vers -X
            glm::mat4 mirrorMVP = projection * view * mirrorModel;

            program.use();
            glUniformMatrix4fv(uMVPMatrixLocation, 1, GL_FALSE, glm::value_ptr(mirrorMVP));
            glUniformMatrix4fv(uModelMatrixLocation, 1, GL_FALSE, glm::value_ptr(mirrorModel));

            glEnable(GL_STENCIL_TEST);
            glStencilFunc(GL_ALWAYS, 1, 0xFF);         // chaque pixel dessiné...
            glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE); // ...reçoit la valeur 1 dans le pochoir
            glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE); // n'écrit aucune couleur
            glDepthMask(GL_FALSE);                               // n'écrit aucune profondeur
            mirrorSurface.draw(); // le test de profondeur reste actif : une statue devant le miroir le cache
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glDepthMask(GL_TRUE);

            // 2) On redessine toute la scène vue "à travers" le miroir, uniquement sur les pixels marqués.
            //    Matrice de réflexion par rapport au plan du miroir (x = MIRROR_X) : x devient 2 * MIRROR_X - x
            glm::mat4 reflection = glm::translate(glm::mat4(1.f), glm::vec3(2.f * MIRROR_X, 0.f, 0.f));
            reflection = glm::scale(reflection, glm::vec3(-1.f, 1.f, 1.f));
            glm::mat4 reflectedView = view * reflection;
            glm::vec3 reflectedCamera = glm::vec3(reflection * glm::vec4(camera.getPosition(), 1.f));

            glClear(GL_DEPTH_BUFFER_BIT);           // le reflet a sa propre profondeur
            glStencilFunc(GL_EQUAL, 1, 0xFF);       // on ne dessine que là où le pochoir vaut 1
            glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP); // sans modifier le pochoir

            // Tout ce qui est DERRIÈRE le miroir (le mur du fond, le cadre) ne doit pas apparaître
            // dans le reflet : le shader l'ignore (voir uIsReflection dans museum.fs.glsl)
            program.use();
            glUniform1i(uIsReflectionLocation, GL_TRUE);
            glUniform1f(uMirrorXLocation, MIRROR_X);
            drawScene(reflectedView, reflectedCamera);
            program.use();
            glUniform1i(uIsReflectionLocation, GL_FALSE);

            // 3) Une légère teinte bleutée par-dessus le reflet : on voit que c'est du verre
            program.use();
            glUniformMatrix4fv(uMVPMatrixLocation, 1, GL_FALSE, glm::value_ptr(mirrorMVP));
            glUniformMatrix4fv(uModelMatrixLocation, 1, GL_FALSE, glm::value_ptr(mirrorModel));
            glUniform1i(uIsLightBulbLocation, GL_TRUE); // couleur unie, sans éclairage
            glUniform3f(uBulbColorLocation, 0.75f, 0.85f, 0.95f);
            glEnable(GL_BLEND);
            glBlendColor(0.f, 0.f, 0.f, 0.15f);                            // 15 % de teinte...
            glBlendFunc(GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA);   // ...85 % de reflet
            mirrorSurface.draw();
            glDisable(GL_BLEND);
            glUniform1i(uIsLightBulbLocation, GL_FALSE);

            glDisable(GL_STENCIL_TEST);

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }

    glfwTerminate();
    return 0;
}
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glad/glad.h>
#include <glimac/Program.hpp>
#include <glimac/FilePath.hpp>
#include <glimac/glm.hpp>
#include <vector>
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
bool light1Enabled = true; // lampe fixe de la salle 1 allumée ou non par touche L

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

    // Évite la surcharge la machine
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

        // Les sols et les murs sont deux Mesh séparés : on peut ainsi texturer le sol seul
        std::vector<Vertex3D> floorVertices;
        std::vector<uint32_t> floorIndices;
        MuseumLayout::buildFloors(floorVertices, floorIndices);
        Mesh floors(floorVertices, floorIndices);

        std::vector<Vertex3D> wallVertices;
        std::vector<uint32_t> wallIndices;
        MuseumLayout::buildWalls(wallVertices, wallIndices);
        Mesh walls(wallVertices, wallIndices);

        // Un tableau : "La Nuit étoilée" (Van Gogh, 1889), largeur / hauteur = 1.25
        std::vector<Vertex3D> paintingVertices;
        std::vector<uint32_t> paintingIndices;
        Shapes::buildRectangle(3.f, 2.38f, paintingVertices, paintingIndices);
        Mesh painting(paintingVertices, paintingIndices);

        // Textures (images rangées dans assets/textures/)
        Texture parquetTexture(applicationPath.dirPath() + "assets/textures/parquet_bleu.png");
        Texture paintingTexture(applicationPath.dirPath() + "assets/textures/StarryNights.jpg");

        // Petite sphère pour montrer où sont les lampes (sphère de glimac, rayon 15 cm)
        std::vector<Vertex3D> sphereVertices;
        std::vector<uint32_t> sphereIndices;
        Shapes::buildSphere(0.15f, 16, 16, sphereVertices, sphereIndices);
        Mesh lightBulb(sphereVertices, sphereIndices);

        /* --- Lumières de la salle 1 --- */
        // Lampe 1 : fixe, au-dessus du fond de la salle, lumière chaude
        const glm::vec3 LIGHT1_POSITION(-17.f, 4.f, -6.f);
        const glm::vec3 LIGHT1_COLOR(2.2f, 1.9f, 1.5f);
        // Lampe 2 : mobile, tourne en cercle au milieu de la salle, lumière froide
        const glm::vec3 LIGHT2_CENTER(-11.f, 3.f, 0.f);
        const float LIGHT2_RADIUS = 6.f;
        const float LIGHT2_SPEED = 0.6f; // radians par seconde
        const glm::vec3 LIGHT2_COLOR(1.4f, 1.7f, 2.3f);

        // Caméra : au centre de la salle 1, yeux à 1.70 m, regard vers le passage (yaw = 0 -> axe +X)
        Camera camera(glm::vec3(-11.f, 1.7f, 0.f), 0.f, 0.f);

        // Réglages des contrôles
        const float MOVE_SPEED = 4.f;          // mètres par seconde
        const float MOUSE_SENSITIVITY = 0.1f;  // degrés par pixel de souris

        // Capture la souris : curseur invisible et bloqué dans la fenêtre
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        if (glfwRawMouseMotionSupported())
            glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);

        // Position précédente de la souris et heure de la frame précédente
        double lastMouseX, lastMouseY;
        glfwGetCursorPos(window, &lastMouseX, &lastMouseY);
        double lastTime = glfwGetTime();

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
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            /* --- Matrices --- */
            // Model : le musée est déjà construit à sa place dans le monde -> matrice identité
            glm::mat4 model = glm::mat4(1.f);

            // View : donnée par la caméra FPS
            glm::mat4 view = camera.getViewMatrix();

            // Projection : perspective, angle de vue 60°, objets visibles de 0.1 m à 200 m
            float aspect = (fbHeight > 0) ? static_cast<float>(fbWidth) / fbHeight : 1.f;
            glm::mat4 projection = glm::perspective(glm::radians(60.f), aspect, 0.1f, 200.f);

            /* --- 1. Le ciel, en premier (il est "derrière" tout) --- */
            skybox.draw(view, projection);

            /* --- 2. Le musée --- */
            program.use(); // on revient au shader du musée (le ciel a activé le sien)

            // Position actuelle de la lampe mobile : un cercle parcouru au cours du temps
            float t = static_cast<float>(glfwGetTime()) * LIGHT2_SPEED;
            glm::vec3 light2Position = LIGHT2_CENTER + LIGHT2_RADIUS * glm::vec3(glm::cos(t), 0.f, glm::sin(t));

            // Envoi des lumières au shader (une lampe éteinte = couleur noire)
            glm::vec3 lightPositions[2] = {LIGHT1_POSITION, light2Position};
            glm::vec3 lightColors[2] = {light1Enabled ? LIGHT1_COLOR : glm::vec3(0.f), LIGHT2_COLOR};
            glUniform3fv(uLightPositionsLocation, 2, glm::value_ptr(lightPositions[0]));
            glUniform3fv(uLightColorsLocation, 2, glm::value_ptr(lightColors[0]));
            glUniform3fv(uCameraPositionLocation, 1, glm::value_ptr(camera.getPosition()));

            // Envoie au shader les 3 matrices d'un objet, à partir de sa matrice Model.
            // (une "lambda" : une petite fonction définie sur place, qui réutilise projection et view)
            auto setMatrices = [&](const glm::mat4 &objectModel) {
                glm::mat4 objectMVP = projection * view * objectModel;
                glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(objectModel)));
                glUniformMatrix4fv(uMVPMatrixLocation, 1, GL_FALSE, glm::value_ptr(objectMVP));
                glUniformMatrix4fv(uModelMatrixLocation, 1, GL_FALSE, glm::value_ptr(objectModel));
                glUniformMatrix3fv(uNormalMatrixLocation, 1, GL_FALSE, glm::value_ptr(normalMatrix));
            };

            glUniform1i(uIsLightBulbLocation, GL_FALSE);

            // Les murs : pas de texture (couleur unie)
            setMatrices(model);
            glUniform1i(uUseTextureLocation, GL_FALSE);
            walls.draw();

            // Le sol : texture de parquet. L'image représente 2 m x 2 m,
            // et les coordonnées de texture du sol sont en mètres -> on divise par 2
            setMatrices(model);
            glUniform1i(uUseTextureLocation, GL_TRUE);
            glUniform1f(uTextureScaleLocation, 0.5f);
            parquetTexture.bind(0);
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

            /* --- 3. Les lampes, dessinées comme de petites sphères lumineuses --- */
            glUniform1i(uIsLightBulbLocation, GL_TRUE);
            for (int i = 0; i < 2; ++i)
            {
                if (lightColors[i] == glm::vec3(0.f))
                    continue; // lampe éteinte : on ne la dessine pas

                // Model : on place la sphère à la position de la lampe
                setMatrices(glm::translate(glm::mat4(1.f), lightPositions[i]));
                // Couleur affichée : celle de la lampe, ramenée à une couleur visible (max 1)
                glUniform3fv(uBulbColorLocation, 1, glm::value_ptr(glm::min(lightColors[i], glm::vec3(1.f))));
                lightBulb.draw();
            }

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }

    glfwTerminate();
    return 0;
}
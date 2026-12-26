# Musée virtuel – Deux salles, deux ambiances

Application 3D temps réel en C++ / OpenGL 3.3 : visite à la première personne d'un musée de deux salles
reliées par un passage, chacune avec son propre modèle d'éclairage.

Auteure : Aya Boussaid

## Compilation

Le projet utilise le framework des TD (glimac, GLFW, glad, glm), inclus dans le dépôt.

**Linux** (depuis la racine du dépôt) :

```bash
mkdir build
cd build
cmake ..
make
```

**Windows** (VS Code + extension CMake Tools) : `Ctrl + Shift + P` → **CMake: Configure**, puis `F7`.

## Lancement

Depuis la racine du dépôt :

```bash
./bin/TPProjet_musee          # Linux
.\bin\TPProjet_musee.exe      # Windows
```

## Touches

| Touche | Action |
|---|---|
| Z Q S D (AZERTY) / W A S D (QWERTY) / flèches | Se déplacer |
| Souris | Regarder autour de soi |
| L | Allumer / éteindre la lampe fixe centrale de la salle 1 |
| F1 | Activer / désactiver le mode fil de fer |
| Échap | Quitter |

## État actuel

**Fait :**
- Deux salles (20 m × 24 m) et un passage (2 m × 4 m) conformes au plan, sans plafond
- Navigation FPS à hauteur fixe, collisions avec les murs
- Skybox (ciel calculé par un shader : dégradé et soleil)
- Salle 1 : éclairage de Phong avec 5 lampes ponctuelles, dont une mobile
- Salle 1 : textures (parquet au sol, tableau au mur)
- Salle 2 : éclairage différent (flat painting)
- Changement de modèle d'éclairage au milieu du passage (x = 0) ; les lumières d'une salle n'éclairent pas l'autre
- Œuvres : deux statues sur socle dans chaque salle

**À faire :**
- Objet animé dans la salle 1 et touche pour mettre l'animation en pause
- Miroir et/ou surface transparente dans la salle 2

## Organisation du code (dossier `TPProjet/`)

| Fichier | Rôle |
|---|---|
| `main.cpp` | Fenêtre, boucle principale, clavier, souris, dessin de la scène |
| `Mesh` | Maillage sur la carte graphique (VBO, IBO, VAO), libéré automatiquement |
| `Camera` | Caméra FPS |
| `MuseumLayout` | Dimensions du musée, sols, murs et collisions |
| `Skybox` | Le ciel |
| `Texture` | Chargement des images en textures |
| `Shapes` | Formes de base (sphère, rectangle, boîte) et chargement des modèles `.obj` |
| `shaders/` | Shaders GLSL : `museum` (salles), `skybox` (ciel) |

## Crédits

- **Tableau** : *La Nuit étoilée*, Vincent van Gogh (1889), domaine public.
  Image : Wikimedia Commons (Google Art Project),
  https://commons.wikimedia.org/wiki/File:Van_Gogh_-_Starry_Night_-_Google_Art_Project.jpg
- **Statues** (Hermes, Athena, Nymph, Plato) : scans du projet Three D Scans (Oliver Laric, http://threedscans.com),
  sans droits d'auteur. Versions allégées issues de https://github.com/keijiro/ThreeDScans,
  converties au format OBJ avec Assimp.
- **Texture du parquet** (`parquet_bleu.png`) : création originale générée pour ce projet.

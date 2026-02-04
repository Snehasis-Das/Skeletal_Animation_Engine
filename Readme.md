Skeletal Animation Engine (Blender, OpenGL, C++)

1. Overview:

This project is a minimal but complete skeletal animation engine written in C++ using OpenGL, capable of loading GLTF 2.0 files exported from Blender and rendering GPU-skinned animated meshes in real time.

The goal of the project is not to be a full game engine, but to demonstrate a correct, ground-up implementation of:

    GLTF mesh loading
    GLTF skeleton and skin loading
    Inverse bind pose handling
    GPU vertex skinning
    Runtime animation evaluation (CPU)
    Hierarchical bone transforms

All major systems are implemented manually without using Assimp or high-level animation libraries.

2. Features:

    Loads GLTF 2.0 meshes with POSITION, JOINTS_0, WEIGHTS_0, and indices
    Correctly parses GLTF nodes and builds a bone hierarchy
    Supports inverse bind matrices exactly as defined by the GLTF specification
    Implements GPU skinning in the vertex shader
    Supports GLTF animation clips (translation, rotation, scale)
    Evaluates animation on CPU and uploads bone matrices per frame
    Uses modern OpenGL (Core Profile)
    Designed with clean separation between rendering, skeleton, and animation logic

3. Project Structure:

    src/graphics/
    Contains rendering-related code such as Mesh and Shader.
    src/gltf/
    Contains the GLTF loader implementation for meshes, skeletons, and animations.
    src/animation/
    Contains animation-related systems including Skeleton, AnimationClip, and Animator.
    shaders/
    Contains GLSL shader files used for GPU skinning.
    assets/models/
    Contains GLTF models exported from Blender.

4. Core Architecture:

4.1 Mesh System:

The mesh system is responsible only for geometry and GPU buffers.
Each vertex stores:

    Position
    Joint indices (ivec4)
    Joint weights (vec4)

The mesh system is completely unaware of skeletons or animations.

4.2 Skeleton System:

The skeleton system represents the bind-time structure of the character.

Each bone stores:

    Bone name
    Parent bone index
    Inverse bind matrix
    Global bind-pose matrix

The skeleton is static and shared across animations.

4.3 Animation System:

Animations are split into two layers:

AnimationClip: Stores keyframes per bone for translation, rotation, and scale.

Animator: Evaluates animations at runtime by:

    Advancing time
    Sampling keyframes
    Interpolating values
    Building local transforms
    Propagating hierarchy
    Producing final bone matrices

4.4 Skinning Pipeline:

At runtime, the following pipeline is used:

    CPU evaluates animation and computes final bone matrices
    Bone matrices are uploaded to the GPU as a uniform array
    Vertex shader performs skinning per vertex using weighted bone matrices
    Final transformed vertices are rasterized normally

This ensures high performance and matches industry-standard GPU skinning workflows.

5. GLTF Compliance Notes:

    Bones are represented as GLTF nodes
    Joint indices reference skins[j].joints, not raw node indices
    JOINTS_0 is read as UNSIGNED_BYTE when exported by Blender
    Inverse bind matrices are treated as immutable
    Global bind pose matrices are computed from node hierarchy

The implementation follows the GLTF 2.0 specification closely and avoids format-specific hacks.

6. Requirements:

    C++17 compatible compiler
    OpenGL 3.3 Core Profile or higher
    GLFW
    GLEW
    GLM
    CMake

The project has been tested on Windows with MSVC, but the code is portable.

7. Building the Project:

    Clone the repository
    Create a build directory
    Run CMake to generate build files
    Build the project using your compiler

Example workflow:

    mkdir build
    cd build
    cmake ..
    cmake --build .

Ensure all dependencies are correctly linked.

8. Running the Demo:

    Launch the built executable
    The program loads a GLTF file from assets/models/
    The model is rendered with GPU skinning
    The first animation clip plays automatically in a loop

If the model animates smoothly without distortion, the pipeline is working correctly.

9. How to Use Your Own Model:

To use your own animated model:

    Create a rigged mesh in Blender
    Ensure the mesh uses vertex groups for bones
    Limit vertex influences to 4
    Export as GLTF 2.0 (.gltf + .bin)
    Place the files in assets/models/
    Update the file path in main.cpp

No additional configuration is required.

10. Performance Notes:

    Animation evaluation runs on CPU
    Skinning runs entirely on GPU
    Discrete GPUs handle the workload easily
    Integrated GPUs may reach high utilization due to limited throughput

This behavior is expected and confirms correct GPU usage.

11. Scope and Limitations:

    No animation blending
    No inverse kinematics
    Single animation clip playback
    No physics integration
    No editor or tooling

These are intentional to keep the codebase focused and understandable.

12. Purpose of the Project:

This project exists to demonstrate correct skeletal animation implementation, not to compete with existing engines.

It is intended for:

    Learning how GLTF animation actually works
    Understanding GPU skinning mathematically
    Serving as a foundation for future procedural or AI-driven animation systems

13. License:

    This project is provided for educational and experimental use.
    You are free to study, modify, and extend it.
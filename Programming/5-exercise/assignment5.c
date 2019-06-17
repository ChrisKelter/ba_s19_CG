/* Standard includes */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

/* OpenGL includes */
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <LoadTexture.h>

/* Local includes */
#include "LoadShader.h"    /* Loading function for shader code */
#include "LoadTexture.h"   /* Loading function for BMP texture */
#include "Matrix.h"        /* Functions for matrix handling */
#include "Vector.h"        /* Functions for vector handling */
#include "OBJParser.h"     /* Loading function for triangle meshes in OBJ format */



/*----------------------------------------------------------------*/
/* Various Definitions, Enums & Typedefs */

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct Object {
    GLuint VBO; // Vertex Buffer handle
    GLuint CBO; // Color Buffer Handle
    GLuint IBO; // Index Buffer Handle
    GLuint NBO; // normal buffer
    GLuint UVBO; // uv buffer
    GLuint TBO; //tangent buffer
    GLuint BTBO; //bitangent buffer
    float ModelMatrix[16];
    float Translate[16];
    float Scale[16];
    float meshScale;
    char *meshFile;

    float PositionMatrix[16];

    /* Transformation matrices for orbit*/
    float orbitDuration;
    float OrbitMatrixAnim[16];

    /* Transformation matrices for rotation around self*/
    float rotationDuration;
    float RotationMatrixAnim[16];

    /* Values for Ellipse Transformation */
    float orbitBaseOffset[16]; //used to shift the ellipse off the center
    float ellipseForm[2]; //basically just the factors for height/width of ellipse (a,b)

    /* Inclination */
    float inclination;

    int rotateAround;

    //add
    float lastAngle;

    /* Shading factors */
    float ambientFactor;
    float diffuseFactor;
    float specularFactor;

    /* */
    char *TextureFile;
    char *NormalTextureFile;
    /* Texture ID */
    GLuint TextureID;
    GLuint NormalTextureID;
} Object;

/* Number of objects in the scene */

enum planetNames {
    sun = 0,
    earth = 1,
    pluto = 2,
    uranus = 3,
    moon = 4,
};

typedef enum {
    ambient = 1,
    diffuse = 2,
    specular = 3,
} ShadingCoefficients;

#define DELTA 0.1

/* Indices to vertex attributes; in this case positon only */
enum DataID {
    vPosition = 0, vColor = 1, vNormal = 2, vUV = 3, vTagent = 4, vBitagent = 5
};

/* Light source position */
float LightPosition1[] = {0.0, 0.0, 0.0};    //10.0, 5.0, 5.0
/* light color */
float LightColor1[] = {1.0, 1.0, 1.0};

/* Variables for texture handling */
GLuint TextureUniform;
GLuint TexutreUniformNormal;
TextureDataPtr Texture;

/* Variables for texture handling for skybox */
GLuint SkyBoxTextureUniform;
TextureDataPtr SkxBoxTexture;

float skyboxViewMatrix[16];


/*----------------------------------------------------------------*/
/* Function Declarations */
void Initialize();

void OnIdle();

void Display();

void ShowControlsInfo();

void AddShader(GLuint ShaderProgram, const char *ShaderCode, GLenum ShaderType);

void CreateShaderProgram();

void createSkyboxShaderProgram();

void createGuiShaderProgram();

void createPyramidMesh(Object *object);

void createCubeMesh(Object *object);

void createQuadMesh(Object *object);

void updateWindowSize(int width, int height);

void SetupTexture(GLuint *TextureID, char *filename);

float CalcRotAngle(int time, float duration);

void InitializePlanets();

void DisplayObjects(Object *objects, int arraySize);

void DisplaySkybox();

void DisplayGUI();

void
readMeshFile(char *filename, float scale, GLuint *VBO, GLuint *CBO, GLuint *NBO, GLuint *UVBO, GLuint *IBO, Vector rgb,
             GLuint *TBO, GLuint *BTBO);

void Mouse(int button, int state, int x, int y);

void Keyboard(unsigned char key, int x, int y);

void updateShadingCoefficient(ShadingCoefficients coefficient, float d_value);

void updateSpeedScale(float d_value);

// debug helper function
void SetupMeshFile(Object *object, Vector rgb);

void SetupTextureFile(Object *object);

void printMatrix(float *arr, int len);

void placePlanet(Object *object, int time);

void PositionCamera();

Vector getColor(float red, float green, float blue);

void MulitiplyToVector(float *v1, float factor, float *result, int size);

void SubtracVector(float *v1, float *v2, float *result, int size);

void InitializeSkybox();

/* Window parameters */
int winWidth = 1000;
int winHeight = 800;

/* Flag for starting/stopping animation */
GLboolean anim = GL_TRUE;
float speedScale = .3;

/* Define the number of Planets */
#define nbPlanets 5
Object planets[nbPlanets];


/* Strings for loading and storing shader code */
static const char *PhongVertexShaderString;
static const char *PhongFragmentShaderString;
static const char *SkyboxVertexShaderString;
static const char *SkyboxFragmentShaderString;

GLuint ShaderProgram;

/* Skybox variables*/
GLuint SkyboxShaderProgram;
GLuint skyboxVAO, skyboxVBO;
GLuint skyboxTextureID;

GLuint GuiShaderProgram;


/* Matrices for uniform variables in vertex shader */
float ProjectionMatrix[16];     /* Perspective projection matrix */
float ViewMatrix[16];           /* Camera view matrix */
float IdentityMatrix[16];
int oldTime = 0;


/* Globals for Camera Position */

float walkspeed = 0.5; //you can modify this to adjust the movement speed
float CameraPoseChange[6]; // x y z;  angles x y z
int camera_following = -1; //indicates whether the camera is following a planet
float originX, originY; //they are just temporary data for mouse movement
int updateCamera = 0; //this too


/******************************************************************
*
* OpenGL Functions
*
* Functions to work with OpenGL and the main function can
* be found here
*
*******************************************************************/

/**
* Main function to setup GLUT, GLEW, and enter rendering loop
*/
int main(int argc, char **argv) {
    /* Initialize GLUT; set double buffered window and RGBA color model */
    glutInit(&argc, argv);
    glutInitContextProfile(GLUT_COMPATIBILITY_PROFILE);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(winWidth, winHeight);
    //glutInitWindowPosition(200, 100);
    glutCreateWindow("CG Proseminar - Assignment 5");

    /* callback makes sure the program is aware of its window size*/
    glutReshapeFunc(updateWindowSize);

    /* Initialize GL extension wrangler */
    GLenum res = glewInit();
    if (res != GLEW_OK) {
        fprintf(stderr, "Error: '%s'\n", glewGetErrorString(res));
        return 1;
    }

    /* Setup scene and rendering parameters */
    Initialize();

    /* Provide basic information on movement */
    ShowControlsInfo();

    /* Specify callback functions;enter GLUT event processing loop,
     * handing control over to GLUT */
    glutIdleFunc(OnIdle);
    glutDisplayFunc(Display);
    glutKeyboardFunc(Keyboard);
    glutMouseFunc(Mouse);

    glutMainLoop();

    /* ISO C requires main to return int */
    return 0;
}


/**
 * This function is called to initialize rendering elements, setup
 * vertex buffer objects, and to setup the vertex and fragment shader;
 */
void Initialize() {
    /* We create all the planets */
    InitializePlanets();
    InitializeSkybox();

    /* Set background (clear) color to dark olive */
    glClearColor(0.0, 0.01, 0.01, 0.0);
    glClearColor(.7, .7, .7, 0.0);

    /* Enable depth testing */
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    glDisable(GL_CULL_FACE);

    // Fill out faces on rendering
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    /* Setup shaders and shader program */
    CreateShaderProgram();
    createSkyboxShaderProgram();
    createGuiShaderProgram();

    /* Initialize matrices For view and Camera */
    SetIdentityMatrix(ProjectionMatrix);
    SetIdentityMatrix(ViewMatrix);
    SetIdentityMatrix(IdentityMatrix);

    /* Set projection transform */
    float aspect = (float) winWidth / winHeight;
    float nearPlane = 1.0;
    float farPlane = 3000.0;
    SetPerspectiveMatrix(45.0, aspect, nearPlane, farPlane, ProjectionMatrix);

    /* Set viewing transform */
    CameraPoseChange[0] = -10;    // x coordinate
    CameraPoseChange[1] = -20;    // y coordinate
    CameraPoseChange[2] = -70.0f; // z coordinate
    CameraPoseChange[3] = 15;     // x angle
    CameraPoseChange[4] = 0;      // y angle
    CameraPoseChange[5] = 0;      // z angle

    PositionCamera();
}

/**
* Function executed when no other events are processed;
* set by call to glutIdleFunc()
* holds code for animation
*/
void OnIdle() {

    /* time passed since start in ms */
    int time = glutGet(GLUT_ELAPSED_TIME);
    int delta = time - oldTime;
    oldTime = time;
    time = (int) (time * speedScale);
    //float angle;

    anim = 1;
    if (!anim) {
        time = 0;
    }

    if (delta != 0) {
        for (int i = 0; i < nbPlanets; ++i) {
            //printf("\n\n--------------------------------\n\n");
            //printf("Planet Number %d \n", i);
            placePlanet(&planets[i], time);
        }
    }

    /* camera positioning*/
    if (camera_following > -1 && camera_following < nbPlanets) {
        //printf("camera follow not implemented\n");
    }

    /* Issue display refresh */
    glutPostRedisplay();
}

/**
 * This function is called when the content of the window needs to be drawn/redrawn.
 * It has been specified through 'glutDisplayFunc()';
 * Enable vertex attributes, create binding between C program and * attribute name in shader,
 * provide data for uniform variables
 */
void Display() {
    /* Clear window; color specified in 'Initialize()' */
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* For each object in the scene */
    DisplayGUI();
    DisplayObjects(planets, nbPlanets);
    DisplaySkybox();
    /* Swap between front and back buffer */
    glutSwapBuffers();
}


void drawText(const unsigned char *text) {

    glutBitmapString(GLUT_BITMAP_9_BY_15, text);
}

unsigned int guiVBO, guiVAO, guiEBO;

void initGui() {

    float vertices[] = {
            0.5f, 0.5f, 0.0f,  // top right
            0.5f, -0.5f, 0.0f,  // bottom right
            -0.5f, -0.5f, 0.0f,  // bottom left
            -0.5f, 0.5f, 0.0f   // top left
    };
    unsigned int indices[] = {  // note that we start from 0!
            0, 1, 3,  // first Triangle
            1, 2, 3   // second Triangle
    };

    glGenVertexArrays(1, &guiVAO);
    glGenBuffers(1, &guiVBO);
    glGenBuffers(1, &guiEBO);
    // bind the Vertex Array Object first, then bind and set vertex buffer(s), and then configure vertex attributes(s).
    glBindVertexArray(guiVAO);

    glBindBuffer(GL_ARRAY_BUFFER, guiVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, guiEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *) 0);
    glEnableVertexAttribArray(0);

    // note that this is allowed, the call to glVertexAttribPointer registered VBO as the vertex attribute's bound vertex buffer object so afterwards we can safely unbind
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // remember: do NOT unbind the EBO while a VAO is active as the bound element buffer object IS stored in the VAO; keep the EBO bound.
    //glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    // You can unbind the VAO afterwards so other VAO calls won't accidentally modify this VAO, but this rarely happens. Modifying other
    // VAOs requires a call to glBindVertexArray anyways so we generally don't unbind VAOs (nor VBOs) when it's not directly necessary.
    glBindVertexArray(0);

}

void DisplayGUI() {
    initGui();
    glUseProgram(GuiShaderProgram);

    int ColorUniform = glGetUniformLocation(GuiShaderProgram, "color");
    glUniform4f(ColorUniform, 1, 1, 1, 1);

    glBindVertexArray(guiVAO);

    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

    glUniform4f(ColorUniform, 0,0,0,1);

    glBindTexture(0, 0);
    glWindowPos2d(20, winHeight - 20);
    char text[512];

    sprintf(text, "Ambient [-] %.1f [+]\n"
                  "Diffuse [-] %.1f [+]\n"
                  "Specular[-] %.1f [+]\n"
                  "Speed   [-] %.1f [+]",
            planets[earth].ambientFactor,
            planets[earth].diffuseFactor,
            planets[earth].specularFactor,
            speedScale);
    drawText(text);


    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
/*

    Object quad;
    createQuadMesh(&quad);

    MultiplyMatrix(IdentityMatrix, ViewMatrix, quad.ModelMatrix);
    quad.ModelMatrix[1] = 0;
    quad.ModelMatrix[2] = 0;
    quad.ModelMatrix[4] = 0;
    quad.ModelMatrix[6] = 0;
    quad.ModelMatrix[8] = 0;
    quad.ModelMatrix[9] = 0;

    quad.ModelMatrix[3] = 0;
    quad.ModelMatrix[7] = 0;
    quad.ModelMatrix[11] = 0;
    quad.ModelMatrix[12] = 0;
    quad.ModelMatrix[13] = 0;
    quad.ModelMatrix[14] = 0;


    DisplayObjects(&quad, 1);
*/
};

void DisplaySkybox() {
    // calc view matrix for skybox
    MultiplyMatrix(ViewMatrix, IdentityMatrix, skyboxViewMatrix);
    skyboxViewMatrix[3] = 0;
    skyboxViewMatrix[7] = 0;
    skyboxViewMatrix[11] = 0;
    skyboxViewMatrix[12] = 0;
    skyboxViewMatrix[13] = 0;
    skyboxViewMatrix[14] = 0;

    float tmp[16];
    SetScaleMatrix(800, 800, 800, tmp);
    MultiplyMatrix(skyboxViewMatrix, tmp, skyboxViewMatrix);

    glDepthFunc(
            GL_LEQUAL);  // change depth function so depth test passes when values are equal to depth buffer's content
    glUseProgram(SkyboxShaderProgram);

    /* Bind texture of skybox  */
    glBindTexture(GL_TEXTURE_CUBE_MAP, skyboxTextureID);

    /* activate skybox */
    glActiveTexture(GL_TEXTURE0);

    /* Get texture uniform handle from fragment shader */
    SkyBoxTextureUniform = glGetUniformLocation(SkyboxShaderProgram, "skybox");
    /* Set location of uniform sampler variable */
    glUniform1i(SkyBoxTextureUniform, 0);

    glEnableVertexAttribArray(vPosition);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glVertexAttribPointer(vPosition, 3, GL_FLOAT, GL_FALSE, 0, 0);

    GLint view = glGetUniformLocation(SkyboxShaderProgram, "view");
    if (view == -1) {
        fprintf(stderr, "Could not bind uniform view\n");
        exit(-1);
    }
    glUniformMatrix4fv(view, 1, GL_TRUE, skyboxViewMatrix);    //ViewMatrix

    GLint projection = glGetUniformLocation(SkyboxShaderProgram, "projection");
    if (projection == -1) {
        fprintf(stderr, "Could not bind uniform projection\n");
        exit(-1);
    }
    glUniformMatrix4fv(projection, 1, GL_TRUE, ProjectionMatrix);

    //may needed
    glBindVertexArray(skyboxVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glDepthFunc(GL_LESS); // set depth function back to default
}

/**
 * This function creates and adds individual shaders
 */
void AddShader(GLuint ShaderProgram, const char *ShaderCode, GLenum ShaderType) {
    /* Create shader object */
    GLuint ShaderObj = glCreateShader(ShaderType);

    if (ShaderObj == 0) {
        fprintf(stderr, "Error creating shader type %d\n", ShaderType);
        exit(0);
    }

    /* Associate shader source code string with shader object */
    glShaderSource(ShaderObj, 1, &ShaderCode, NULL);

    GLint success = 0;
    GLchar InfoLog[1024];

    /* Compile shader source code */
    glCompileShader(ShaderObj);
    glGetShaderiv(ShaderObj, GL_COMPILE_STATUS, &success);

    if (!success) {
        glGetShaderInfoLog(ShaderObj, 1024, NULL, InfoLog);
        fprintf(stderr, "Error compiling shader type %d: '%s'\n", ShaderType, InfoLog);
        exit(1);
    }

    /* Associate shader with shader program */
    glAttachShader(ShaderProgram, ShaderObj);
}

/**
 * This function creates the shader program;
 * vertex and fragment shaders are loaded and linked into program;
 * final shader program is put into the rendering pipeline
 */
void CreateShaderProgram() {
    /* Allocate shader object */
    ShaderProgram = glCreateProgram();

    if (ShaderProgram == 0) {
        fprintf(stderr, "Error creating shader program\n");
        exit(1);
    }

    /* Load shader code from file */
    PhongVertexShaderString = LoadShader("shaders/phong.vs");
    PhongFragmentShaderString = LoadShader("shaders/phong.fs");

    /* Separately add vertex and fragment shader to program */
    AddShader(ShaderProgram, PhongVertexShaderString, GL_VERTEX_SHADER);
    AddShader(ShaderProgram, PhongFragmentShaderString, GL_FRAGMENT_SHADER);

    GLint Success = 0;
    GLchar ErrorLog[1024];

    /* Link shader code into executable shader program */
    glLinkProgram(ShaderProgram);

    /* Check results of linking step */
    glGetProgramiv(ShaderProgram, GL_LINK_STATUS, &Success);

    if (Success == 0) {
        glGetProgramInfoLog(ShaderProgram, sizeof(ErrorLog), NULL, ErrorLog);
        fprintf(stderr, "Error linking shader program: '%s'\n", ErrorLog);
        exit(1);
    }

    /* Check if shader program can be executed */
    glValidateProgram(ShaderProgram);
    glGetProgramiv(ShaderProgram, GL_VALIDATE_STATUS, &Success);

    if (!Success) {
        glGetProgramInfoLog(ShaderProgram, sizeof(ErrorLog), NULL, ErrorLog);
        fprintf(stderr, "Invalid shader program: '%s'\n", ErrorLog);
        exit(1);
    }

    /* Put linked shader program into drawing pipeline */
    glUseProgram(ShaderProgram);
}


static const char *GuiVertexShaderString;
static const char *GuiFragmentShaderString;


void createSkyboxShaderProgram() {
/* Allocate shader object */
    SkyboxShaderProgram = glCreateProgram();

    if (SkyboxShaderProgram == 0) {
        fprintf(stderr, "Error creating shader program\n");
        exit(1);
    }

    /* Load shader code from file */
    SkyboxVertexShaderString = LoadShader("shaders/skybox.vs");
    SkyboxFragmentShaderString = LoadShader("shaders/skybox.fs");

    /* Separately add vertex and fragment shader to program */
    AddShader(SkyboxShaderProgram, SkyboxVertexShaderString, GL_VERTEX_SHADER);
    AddShader(SkyboxShaderProgram, SkyboxFragmentShaderString, GL_FRAGMENT_SHADER);

    GLint Success = 0;
    GLchar ErrorLog[1024];

    /* Link shader code into executable shader program */
    glLinkProgram(SkyboxShaderProgram);

    /* Check results of linking step */
    glGetProgramiv(SkyboxShaderProgram, GL_LINK_STATUS, &Success);

    if (Success == 0) {
        glGetProgramInfoLog(SkyboxShaderProgram, sizeof(ErrorLog), NULL, ErrorLog);
        fprintf(stderr, "Error linking shader program: '%s'\n", ErrorLog);
        exit(1);
    }

    /* Check if shader program can be executed */
    glValidateProgram(SkyboxShaderProgram);
    glGetProgramiv(SkyboxShaderProgram, GL_VALIDATE_STATUS, &Success);

    if (!Success) {
        glGetProgramInfoLog(SkyboxShaderProgram, sizeof(ErrorLog), NULL, ErrorLog);
        fprintf(stderr, "Invalid shader program: '%s'\n", ErrorLog);
        exit(1);
    }
}


/******************************************************************
*
* Custom Functions
*
* All custom functions can be found below
*
*******************************************************************/


/**
 * This function will initialize all the planets with their initial values
*/
void InitializePlanets() {
    //Create them
    for (int i = 0; i < nbPlanets; i++) {
        SetIdentityMatrix(planets[i].ModelMatrix);
        SetIdentityMatrix(planets[i].Scale);
        SetIdentityMatrix(planets[i].Translate);
        SetIdentityMatrix(planets[i].OrbitMatrixAnim);
        SetIdentityMatrix(planets[i].RotationMatrixAnim);
        SetIdentityMatrix(planets[i].orbitBaseOffset);
        planets[i].rotateAround = sun;
    }

    //And initialize the values

    //sun init
    int pl = sun;
    planets[pl].meshFile = "models/boo.obj";
    planets[pl].TextureFile = "data/boo.bmp";
    planets[pl].NormalTextureFile = "data/boo_normal.bmp";
    planets[pl].meshScale = .5f;
    planets[pl].ambientFactor = 2;
    planets[pl].diffuseFactor = 0;
    planets[pl].specularFactor = 0;
    SetupMeshFile(&planets[pl], getColor(.5, .5, .5));
    SetupTextureFile(&planets[pl]);

    //earth init
    pl = earth;
    planets[pl].meshFile = "models/Earth.obj";
    planets[pl].meshScale = 0.05;
    planets[pl].TextureFile = "data/earth_tex.bmp";
    planets[pl].NormalTextureFile = "data/earth_tex.bmp";
    planets[pl].ambientFactor = 0.2;
    planets[pl].diffuseFactor = 0.8;
    planets[pl].specularFactor = 0.8;
    SetupTextureFile(&planets[pl]);
    SetupMeshFile(&planets[pl], getColor(0, 0.5, 1));
    SetTranslation(10, 0, 0, planets[pl].Translate);
    planets[pl].orbitDuration = 20000;
    planets[pl].rotationDuration = 2000;

    //uranus init
    pl = uranus;
    planets[pl].meshFile = "models/bowserjr.obj";
    planets[pl].TextureFile = "data/bowserjr.bmp";
    planets[pl].NormalTextureFile = "data/bowserjr_normal.bmp";
    planets[pl].meshScale = .05;
    planets[pl].ambientFactor = 0.2;
    planets[pl].diffuseFactor = 0.8;
    planets[pl].specularFactor = 0.8;
    SetupMeshFile(&planets[pl], getColor(0.4, 0.5, 0.5));
    SetupTextureFile(&planets[pl]);
    planets[pl].orbitDuration = 3000;
    planets[pl].rotationDuration = 750;
    SetTranslation(10, 0, 0, planets[pl].orbitBaseOffset);
    planets[pl].ellipseForm[0] = 30; //a
    planets[pl].ellipseForm[1] = 20; //b

    //pluto init
    pl = pluto;
    planets[pl].meshFile = "models/benny.obj";
    planets[pl].TextureFile = "data/benny.bmp";
    planets[pl].NormalTextureFile = "data/benny_normal.bmp";
    planets[pl].meshScale = 8;
    planets[pl].ambientFactor = 0.2;
    planets[pl].diffuseFactor = 0.8;
    planets[pl].specularFactor = 0.8;
    SetupMeshFile(&planets[pl], getColor(0.2, 0.75, 0.55));
    SetupTextureFile(&planets[pl]);
    SetTranslation(30, 0, 0, planets[pl].Translate);
    //SetScaleMatrix(.3, .3, .3, planets[pl].Scale);
    planets[pl].orbitDuration = 10000;
    planets[pl].rotationDuration = 350;
    planets[pl].inclination = 45;

    // moon init
    pl = moon;
    planets[pl].meshFile = "models/Earth.obj";
    planets[pl].meshScale = .016;
    planets[pl].TextureFile = "data/sun_tex.bmp";
    planets[pl].NormalTextureFile = "data/sun_tex_normal.bmp";
    planets[pl].ambientFactor = 0.2;
    planets[pl].diffuseFactor = 0.8;
    planets[pl].specularFactor = 0.8;
    SetupTextureFile(&planets[pl]);
    SetupMeshFile(&planets[pl], getColor(1, 1, 1));
    SetTranslation(5, 0, 0, planets[pl].Translate);
    //SetScaleMatrix(1, 1, 1, planets[pl].Scale);
    planets[pl].orbitDuration = 3000;
    planets[pl].rotateAround = earth;
}

/**
* Function to show a quick controls guide at the beginning
*/
void ShowControlsInfo() {
    /* Keyboard-Controls are:
        ^       -> Reset Camera
        0-4     -> Fix Camera to a planet
        " "     -> Disable fixed camera
        w/a/s/d -> Move along X/Y
        y/x     -> Move along Z         //ugh, pretty unlucky named isn't it?
        q/e     -> Rotate
        
        Mouse-Controls are:
        LMB     -> Move along X/Y
        RMB     -> Move along Z
        MMB     -> Rotate
     */

    printf(
            "^       -> Reset Camera\n"
            "0-4     -> Fix Camera to a planet\n"
            "' '     -> Disable fixed camera\n"
            "w/a/s/d -> Move along X/Y\n"
            "y/x     -> Move along Z\n"
            "q/e     -> Rotate\n"
            "\n"
            "Mouse-Controls are:\n"
            "LMB     -> Move along X/Y\n"
            "RMB     -> Move along Z\n"
            "MMB     -> Rotate\n"
            "\n"
            "Light-Controls are\n"
            "u/j     -> Ambient\n"
            "i/k     -> Diffuse\n"
            "o/l     -> Specular\n");
}

/**
* Function to update the camera when the Camera Position has changed. Call it after changes!
*/
void PositionCamera() {

    //printMatrix(CameraPoseChange, 6);
    //printf("before:");
    //printMatrix(ViewMatrix, 16);

    float rot[16];
    float tmp[16];

    //Translation
    SetTranslation(CameraPoseChange[0], CameraPoseChange[1], CameraPoseChange[2], tmp);
    MultiplyMatrix(ViewMatrix, tmp, ViewMatrix);

    //printf("Translation:\n");
    //printMatrix(tmp, 16);

    // Rotations
    SetRotationX(CameraPoseChange[3], rot);
    SetRotationY(CameraPoseChange[4], tmp);
    MultiplyMatrix(rot, tmp, rot);
    SetRotationZ(CameraPoseChange[5], tmp);
    MultiplyMatrix(rot, tmp, rot);
    MultiplyMatrix(ViewMatrix, rot, ViewMatrix);

    //printf("after:");
    //printMatrix(ViewMatrix, 16);
    //printf("\n-------\n\n");

    // reset array
    for (int i = 0; i < 6; ++i) {
        CameraPoseChange[i] = 0;
    }
}

/**
* Function to place the planets in the space
*/
void placePlanet(Object *object, int time) {

    float angle;
    // Translate to position of other Planet
    if (object->rotateAround > 0) {
        MultiplyMatrix(IdentityMatrix, planets[object->rotateAround].PositionMatrix, object->ModelMatrix);
    } else {
        SetIdentityMatrix(object->ModelMatrix);
    }

    // Translate for offcenter Rotation middlepoint
    // Translate to off
    MultiplyMatrix(object->ModelMatrix, object->orbitBaseOffset, object->ModelMatrix);

    //printf("after translation for off center orbit:\n");
    //printMatrix(object->ModelMatrix, 16);

    // 1. Rotation for Orbit
    // 1.1 Rotation around z for inclined orbit
    if (object->inclination != 0) {
        SetRotationZ(object->inclination, object->RotationMatrixAnim);
        MultiplyMatrix(object->ModelMatrix, object->RotationMatrixAnim, object->ModelMatrix);

        //printf("after rot z for inclined orbit:\n");
        //printMatrix(object->ModelMatrix, 16);
    }


    // 1.2 Rotation around y axis for orbit
    if (object->orbitDuration != 0) {
        angle = CalcRotAngle(time, object->orbitDuration);
        SetRotationY(angle, object->OrbitMatrixAnim);
        MultiplyMatrix(object->ModelMatrix, object->OrbitMatrixAnim, object->ModelMatrix);

        // printf("after rot y for orbit:\n");
        // printMatrix(object->ModelMatrix, 16);
    }


    // 2. Translation for Orbit

    if (object->ellipseForm[0] != 0 && object->ellipseForm[1] != 0) {
        // printf("elliptical orbit\n");
        //Translate distance from center depends on time -> elliptic orbit
        // ellipse formula for distance from center to line
        float distance = (float)
                sqrt(1 / (pow(cos(angle * M_PI / 180) / object->ellipseForm[0], 2)
                          + pow(sin(angle * M_PI / 180) / object->ellipseForm[1], 2)));
        SetTranslation(distance, 0, 0, object->Translate);
        MultiplyMatrix(object->ModelMatrix, object->Translate, object->ModelMatrix);
    } else {
        // printf("normal round orbit\n");
        // printMatrix(object->Translate, 16);
        MultiplyMatrix(object->ModelMatrix, object->Translate, object->ModelMatrix);
    }

    //printf("after translation x for for orbit:\n");
    //printMatrix(object->ModelMatrix, 16);


//    MultiplyMatrix(object->ModelMatrix, object->Translate, object->ModelMatrix);
    // 3. Save Position
    MultiplyMatrix(object->ModelMatrix, IdentityMatrix, object->PositionMatrix);



    // 4. Rotation around Self
    if (object->rotationDuration != 0) {
        SetRotationY(CalcRotAngle(time, object->rotationDuration), object->RotationMatrixAnim);
        MultiplyMatrix(object->ModelMatrix, object->RotationMatrixAnim, object->ModelMatrix);

        //printf("after rotation around self:\n");
        //printMatrix(object->ModelMatrix, 16);
    }

    // 5. Scale
    MultiplyMatrix(object->ModelMatrix, object->Scale, object->ModelMatrix);

    //printf("Final Planet Position:\n");
    //printMatrix(object->ModelMatrix, 16);
}


/**
 * Prints a matrix of float values with total length len
 * @param arr Array consisting of float values
 * @param len total Length of matrix to Print
 */
void printMatrix(float *arr, int len) {
    int sidelen = (int) sqrt(len);
    printf("[");
    for (int i = 0; i < len; ++i) {
        printf("%f, ", arr[i]);
        if ((i % sidelen) == (sidelen - 1)) {
            printf("\n");
        }
    }
    printf("]\n");
}

/**
 * @param time passed time in ms
 * @param duration ms a whole circle should take
 * @return andgle in degree
 */
float CalcRotAngle(int time, float duration) {
    return fmodf(time / duration * 360.0f, 360);
}

void DisplayObjects(Object *objects, int arraySize) {
    glUseProgram(ShaderProgram);

    for (int i = 0; i < arraySize; i++) {

        /* Activate first (and only) texture unit */
        glActiveTexture(GL_TEXTURE0);

        /* Bind current texture  */
        glBindTexture(GL_TEXTURE_2D, objects[i].TextureID);

        /* Activate secound texture unit for normal mapping */
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, objects[i].NormalTextureID);


        /* Get texture uniform handle from fragment shader */
        TextureUniform = glGetUniformLocation(ShaderProgram, "myTextureSampler");
        TexutreUniformNormal = glGetUniformLocation(ShaderProgram, "normalSampler");
        /* Set location of uniform sampler variable */
        glUniform1i(TextureUniform, 0);
        glUniform1i(TexutreUniformNormal, 1);

        /* Bind buffer with vertex data of currently active object */
        glEnableVertexAttribArray(vPosition);
        glBindBuffer(GL_ARRAY_BUFFER, objects[i].VBO);
        glVertexAttribPointer(vPosition, 3, GL_FLOAT, GL_FALSE, 0, 0);

        /* Bind color buffer */
        glEnableVertexAttribArray(vColor);
        glBindBuffer(GL_ARRAY_BUFFER, objects[i].CBO);
        glVertexAttribPointer(vColor, 3, GL_FLOAT, GL_FALSE, 0, 0);

        /* Bind normal buffer */
        glEnableVertexAttribArray(vNormal);
        glBindBuffer(GL_ARRAY_BUFFER, objects[i].NBO);
        glVertexAttribPointer(vNormal, 3, GL_FLOAT, GL_FALSE, 0, 0);

        /* Bind uv buffer */
        glEnableVertexAttribArray(vUV);
        glBindBuffer(GL_ARRAY_BUFFER, objects[i].UVBO);
        glVertexAttribPointer(vUV, 2, GL_FLOAT, GL_FALSE, 0, 0);

        /* Bind Tangent buffer */
        glEnableVertexAttribArray(vTagent);
        glBindBuffer(GL_ARRAY_BUFFER, objects[i].TBO);
        glVertexAttribPointer(vTagent, 3, GL_FLOAT, GL_FALSE, 0, 0);

        /* Bind Bitagent buffer */
        glEnableVertexAttribArray(vBitagent);
        glBindBuffer(GL_ARRAY_BUFFER, objects[i].BTBO);
        glVertexAttribPointer(vBitagent, 3, GL_FLOAT, GL_FALSE, 0, 0);

        /* Bind index buffer */
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, objects[i].IBO);

        GLint size;
        glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);

        /* Associate program with uniform shader matrices */
        GLint projectionUniform = glGetUniformLocation(ShaderProgram, "ProjectionMatrix");
        if (projectionUniform == -1) {
            fprintf(stderr, "Could not bind uniform ProjectionMatrix\n");
            exit(-1);
        }
        glUniformMatrix4fv(projectionUniform, 1, GL_TRUE, ProjectionMatrix);

        GLint ViewUniform = glGetUniformLocation(ShaderProgram, "ViewMatrix");
        if (ViewUniform == -1) {
            fprintf(stderr, "Could not bind uniform ViewMatrix\n");
            exit(-1);
        }
        glUniformMatrix4fv(ViewUniform, 1, GL_TRUE, ViewMatrix);

        GLint RotationUniform = glGetUniformLocation(ShaderProgram, "ModelMatrix");
        if (RotationUniform == -1) {
            fprintf(stderr, "Could not bind uniform ModelMatrix\n");
            exit(-1);
        }
        glUniformMatrix4fv(RotationUniform, 1, GL_TRUE, objects[i].ModelMatrix);

        GLint LightPos1Uniform = glGetUniformLocation(ShaderProgram, "LightPosition1");
        glUniform3f(LightPos1Uniform, LightPosition1[0], LightPosition1[1], LightPosition1[2]);

        GLint LightCol1Uniform = glGetUniformLocation(ShaderProgram, "LightColor1");
        glUniform3f(LightCol1Uniform, LightColor1[0], LightColor1[1], LightColor1[2]);

        GLint AmbientFactorUniform = glGetUniformLocation(ShaderProgram, "AmbientFactor");
        glUniform1f(AmbientFactorUniform, objects[i].ambientFactor);

        GLint DiffuseFactorUniform = glGetUniformLocation(ShaderProgram, "DiffuseFactor");
        glUniform1f(DiffuseFactorUniform, objects[i].diffuseFactor);

        GLint SpecularFactorUniform = glGetUniformLocation(ShaderProgram, "SpecularFactor");
        glUniform1f(SpecularFactorUniform, objects[i].specularFactor);

        /* Use Wireframe rendering */
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        /* Issue draw command, using indexed triangle list */
        glDrawElements(GL_TRIANGLES, size / sizeof(GLushort), GL_UNSIGNED_SHORT, 0);

        /* Disable attributes */
        glDisableVertexAttribArray(vPosition);
        glDisableVertexAttribArray(vColor);
        glDisableVertexAttribArray(vNormal);
        glDisableVertexAttribArray(vUV);
        glDisableVertexAttribArray(vTagent);
        glDisableVertexAttribArray(vBitagent);
    }
}

/**
 * Updates the global state of the window size
 * @param width Window width in pixel
 * @param height Window height in pixel
 */
void updateWindowSize(int width, int height) {
    // reshape the window to original intended size
    glutReshapeWindow(winWidth, winHeight);
}

void SetupTextureFile(Object *object) {
    SetupTexture(&object->TextureID, object->TextureFile);
    SetupTexture(&object->NormalTextureID, object->NormalTextureFile);
}


/******************************************************************
*
* SetupTexture
*
* This function is called to load the texture and initialize
* texturing parameters
*
* Input: TextureID = id of the texture to setup
*        filename = path to bitmap file to read
*******************************************************************/

void SetupTexture(GLuint *TextureID, char *filename) {
    /* Allocate texture container */
    Texture = malloc(sizeof(TextureDataPtr));

    int success = LoadTexture(filename, Texture);
    if (!success) {
        printf("Error loading texture. Exiting.\n");
        exit(-1);
    }

    /* Create texture name and store in handle */
    glGenTextures(1, TextureID);

    /* Bind texture */
    glBindTexture(GL_TEXTURE_2D, *TextureID);

    /* Load texture image into memory */
    glTexImage2D(GL_TEXTURE_2D,     /* Target texture */
                 0,                 /* Base level */
                 GL_RGB,            /* Each element is RGB triple */
                 Texture->width,    /* Texture dimensions */
                 Texture->height,
                 0,                 /* Border should be zero */
                 GL_BGR,            /* Data storage format for BMP file */
                 GL_UNSIGNED_BYTE,  /* Type of pixel data, one byte per channel */
                 Texture->data);    /* Pointer to image data  */

    /* Next set up texturing parameters */

    /* Repeat texture on edges when tiling */
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    /* Linear interpolation for magnification */
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    /* Trilinear MIP mapping for minification */
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);

    /* Note: MIP mapping not visible due to fixed, i.e. static camera */
}

/**
 * Creates the Mesh and color values for a Rainbow colored pyramid
 * @param object Object whose color buffer, index buffer and vertex buffer will be set
 */
void createPyramidMesh(Object *object) {
    GLfloat vertex_buffer_data[] = { /* 5 pyramid vertices XYZ */
            -1, -1, -1,
            1, -1, -1,
            1, -1, 1,
            -1, -1, 1,
            0, 1, 0
    };

    GLfloat color_buffer_data[] = { /* RGB color values for 5 vertices */
            0, 0, 1,
            0, 1, 0,
            1, 0, 0,
            1, 1, 0,
            1, 1, 1,
    };

    GLushort index_buffer_data[] = { /* Indices of 6*2 triangles (6 sides) */
            0, 1, 2,
            2, 3, 0,
            0, 1, 4,
            1, 2, 4,
            2, 3, 4,
            2, 0, 4
    };

    glGenBuffers(1, &object->VBO);
    glBindBuffer(GL_ARRAY_BUFFER, object->VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &object->IBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, object->IBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &object->CBO);
    glBindBuffer(GL_ARRAY_BUFFER, object->CBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(color_buffer_data), color_buffer_data, GL_STATIC_DRAW);
}

/**
 * Creates the Mesh and color values for a Rainbow colored cube
 * @param object Object whose color buffer, index buffer and vertex buffer will be set
 */
void createCubeMesh(Object *object) {
    GLfloat vertex_buffer_data[] = { /* 8 cube vertices XYZ */
            -1, -1, 1,
            1, -1, 1,
            1, 1, 1,
            -1, 1, 1,
            -1, -1, -1,
            1, -1, -1,
            1, 1, -1,
            -1, 1, -1,
    };

    GLfloat color_buffer_data[] = { /* RGB color values for 8 vertices */
            0, 0, 1,
            1, 0, 1,
            1, 1, 1,
            0, 1, 1,
            0, 0, 0,
            1, 0, 0,
            1, 1, 0,
            0, 1, 0,
    };

    GLushort index_buffer_data[] = { /* Indices of 6*2 triangles (6 sides) */
            0, 1, 2,
            2, 3, 0,
            1, 5, 6,
            6, 2, 1,
            7, 6, 5,
            5, 4, 7,
            4, 0, 3,
            3, 7, 4,
            4, 5, 1,
            1, 0, 4,
            3, 2, 6,
            6, 7, 3,
    };

    glGenBuffers(1, &object->VBO);
    glBindBuffer(GL_ARRAY_BUFFER, object->VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &object->IBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, object->IBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &object->CBO);
    glBindBuffer(GL_ARRAY_BUFFER, object->CBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(color_buffer_data), color_buffer_data, GL_STATIC_DRAW);
}

/******************************************************************
*
* createQuadMesh
*
* This function creates a simple quad mesh
*
* Input : VBO = pointer to the Vertex buffer object to fill
*         CBO = pointer to the Color buffer object to fill
*         NBO = pointer to the Normal buffer object to fill
*         UVBO = pointer to the UVcoords buffer object to fill
*         IBO = pointer to the Index buffer object to fill
*         rgb = 3D vector containing the color of the object (r=x, g=y, b=z)
*******************************************************************/


void createQuadMesh(Object *object) {
    Vector rgb;
    rgb.x = 1.0;
    rgb.y = 1.0;
    rgb.z = 1.0;

    GLfloat vertex_buffer_data[] = { /* 8 cube vertices XYZ */
            -1.0, -1.0, 0.0,
            1.0, -1.0, 0.0,
            1.0, 1.0, 0.0,
            -1.0, 1.0, 0.0,
    };

    GLfloat color_buffer_data[] = { /* RGB values for 8 vertices */
            rgb.x, rgb.y, rgb.z,
            rgb.x, rgb.y, rgb.z,
            rgb.x, rgb.y, rgb.z,
            rgb.x, rgb.y, rgb.z,
    };

    GLfloat normal_buffer_data[] = { /* Normal coords for 8 vertices */
            0.0, 0.0, -1.0,
            0.0, 0.0, -1.0,
            0.0, 0.0, -1.0,
            0.0, 0.0, -1.0,
    };

    GLfloat uv_buffer_data[] = { /* UV coords for 8 vertices */
            0.0, 0.0,
            1.0, 0.0,
            1.0, 1.0,
            0.0, 1.0,
    };

    GLushort index_buffer_data[] = { /* Indices of 2 triangles */
            0, 1, 2,
            2, 3, 0,
    };

    glGenBuffers(1, &object->VBO);
    glBindBuffer(GL_ARRAY_BUFFER, object->VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &object->CBO);
    glBindBuffer(GL_ARRAY_BUFFER, object->CBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(color_buffer_data), color_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &object->NBO);
    glBindBuffer(GL_ARRAY_BUFFER, object->NBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(normal_buffer_data), normal_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &object->UVBO);
    glBindBuffer(GL_ARRAY_BUFFER, object->UVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(uv_buffer_data), uv_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &object->IBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, object->IBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);
}

/******************************************************************
*
* Mesh
*
* These functions serve to work with Meshes.
*
*******************************************************************/

/**
 * Sets the Mesh of an object to one from a file
 * @param filename  relative path and filename from the mesh to load
 * @param scale Factor by which the Mesh gets scaled
 * @param object    The Object where the Mesh will be set
 * @param rgb 
 */
void SetupMeshFile(Object *object, Vector rgb) {
    readMeshFile(object->meshFile, object->meshScale, &object->VBO, &object->CBO, &object->NBO, &object->UVBO,
                 &object->IBO, rgb, &object->TBO, &object->BTBO);
}

Vector getColor(float red, float green, float blue) {
    Vector color;
    color.x = red;
    color.y = green;
    color.z = blue;
    return color;
}

/******************************************************************
*
* readMeshFile
*
* This function read the content of an OBJ file and then fill the
* buffer objects with the data
*
* Input : filename = name of file.obj
*         scale = scale factor applied to the vertices
*         VBO = pointer to the Vertex buffer object to fill
*         CBO = pointer to the Color buffer object to fill
*         NBO = pointer to the Normal buffer object to fill
*         UVBO = pointer to the UVcoords buffer object to fill
*         IBO = pointer to the Index buffer object to fill
*         rgb = 3D vector containing the color of the object (r=x, g=y, b=z)
*******************************************************************/

void readMeshFile(char *filename, float scale, GLuint *VBO, GLuint *CBO, GLuint *NBO, GLuint *UVBO, GLuint *IBO,
                  Vector rgb, GLuint *TBO, GLuint *BTBO) {
    int i, j;

    /* Structure for loading of OBJ data */
    obj_scene_data data;

    /* Load first OBJ model */
    int success = parse_obj_scene(&data, filename);

    if (!success)
        printf("Could not load file. Exiting.\n");

    /*  Copy mesh data from structs into appropriate arrays */
    int indx = data.face_count;

    GLushort *index_buffer_data = (GLushort *) calloc(indx * 3, sizeof(GLushort));
    GLfloat *vertex_buffer_data = (GLfloat *) calloc(indx * 9, sizeof(GLfloat));
    GLfloat *color_buffer_data = (GLfloat *) calloc(indx * 9, sizeof(GLfloat));
    GLfloat *normal_buffer_data = (GLfloat *) calloc(indx * 9, sizeof(GLfloat));
    GLfloat *uv_buffer_data = (GLfloat *) calloc(indx * 6, sizeof(GLfloat));

    GLfloat *tangent_buffer_data = (GLfloat *) calloc(indx * 9, sizeof(GLfloat));
    GLfloat *bitangent_buffer_data = (GLfloat *) calloc(indx * 9, sizeof(GLfloat));

    /* Normal mapping */

    /* for each triangle... */
    for (i = 0; i < indx; i++) {
        int offset3D = i * 9;
        int offset2D = i * 6;

        /* fill VBO for this triangle (x,y,z coords for 3 vertices = 9 values) */
        for (j = 0; j < 3; j++) {
            /* Index of current vertex */
            int idVert = (GLushort) (*data.face_list[i]).vertex_index[j];
            vertex_buffer_data[offset3D + j * 3] = (GLfloat) (*data.vertex_list[idVert]).e[0] * scale;
            vertex_buffer_data[offset3D + j * 3 + 1] = (GLfloat) (*data.vertex_list[idVert]).e[1] * scale;
            vertex_buffer_data[offset3D + j * 3 + 2] = (GLfloat) (*data.vertex_list[idVert]).e[2] * scale;
        }

        /* fill Normal buffer for this triangle */
        if ((*data.face_list[i]).normal_index[0] != -1) {
            for (j = 0; j < 3; j++) {
                int idNorm = (GLushort) (*data.face_list[i]).normal_index[j];
                normal_buffer_data[offset3D + j * 3] = (GLfloat) (*data.vertex_normal_list[idNorm]).e[0];
                normal_buffer_data[offset3D + j * 3 + 1] = (GLfloat) (*data.vertex_normal_list[idNorm]).e[1];
                normal_buffer_data[offset3D + j * 3 + 2] = (GLfloat) (*data.vertex_normal_list[idNorm]).e[2];
            }
        } else {
            for (j = 0; j < 3; j++) {
                normal_buffer_data[offset3D + j * 3] = vertex_buffer_data[offset3D + j * 3];
                normal_buffer_data[offset3D + j * 3 + 1] = vertex_buffer_data[offset3D + j * 3 + 1];
                normal_buffer_data[offset3D + j * 3 + 2] = vertex_buffer_data[offset3D + j * 3 + 2];
            }
        }

        /* fill UV buffer for this triangle */
        if ((*data.face_list[i]).texture_index[0] != -1) {
            for (j = 0; j < 3; j++) {
                int idUV = (GLushort) (*data.face_list[i]).texture_index[j];
                uv_buffer_data[offset2D + j * 2] = (GLfloat) (*data.vertex_texture_list[idUV]).e[0];
                uv_buffer_data[offset2D + j * 2 + 1] = (GLfloat) (*data.vertex_texture_list[idUV]).e[1];
            }
        }

        /* fill Color buffer for this triangle */
        for (j = 0; j < 3; j++) {
            color_buffer_data[offset3D + j * 3] = (GLfloat) (rgb.x);
            color_buffer_data[offset3D + j * 3 + 1] = (GLfloat) (rgb.y);
            color_buffer_data[offset3D + j * 3 + 2] = (GLfloat) (rgb.z);
        }

        /* Fill indices buffer for this triangles (3 indices) */
        index_buffer_data[i * 3] = i * 3;
        index_buffer_data[i * 3 + 1] = i * 3 + 1;
        index_buffer_data[i * 3 + 2] = i * 3 + 2;
    }

    /* Fill tangent und bitangent buffer data */
    /* for each triangle... */
    for (i = 0; i < indx; i += 3) {
        int offset3D = i * 9;
        int offset2D = i * 6;

        float tangent[3];
        float bitangent[3];

        float v0[3];
        float v1[3];
        float v2[3];

        float uv0[2];
        float uv1[2];
        float uv2[2];

        float deltaPos1[3];
        float deltaPos2[3];

        float deltaUV1[2];
        float deltaUV2[2];

        /* fill arrays v0-v2 and uv0-uv2 */
        for (int i1 = 0; i1 < 3; i1++) {
            v0[0] = vertex_buffer_data[offset3D + i1 * 3];
            v1[1] = vertex_buffer_data[offset3D + i1 * 3 + 1];
            v2[2] = vertex_buffer_data[offset3D + i1 * 3 + 2];

            uv0[0] = uv_buffer_data[offset2D + i1 * 2];
            uv1[1] = uv_buffer_data[offset2D + i1 * 2 + 1];
        }
        // Edges of the triangle : position delta
        SubtracVector(v1, v0, deltaPos1, 3);
        SubtracVector(v2, v0, deltaPos1, 3);

        // UV delta
        SubtracVector(uv1, uv0, deltaUV1, 3);
        SubtracVector(uv2, uv0, deltaUV2, 3);

        /* compute the tangent and the bitangent  */
        float r = 1.0f / (deltaUV1[0] * deltaUV2[1] - deltaUV1[1] * deltaUV2[0]);
        float temp_1[3];
        float temp_2[3];

        MulitiplyToVector(deltaPos1, deltaUV2[1], temp_1, 3);
        MulitiplyToVector(deltaPos2, deltaUV1[1], temp_2, 3);
        SubtracVector(temp_1, temp_2, tangent, 3);
        MulitiplyToVector(tangent, r, tangent, 3);

        MulitiplyToVector(deltaPos2, deltaUV1[0], temp_1, 3);
        MulitiplyToVector(deltaPos1, deltaUV2[0], temp_2, 3);
        SubtracVector(temp_1, temp_2, bitangent, 3);
        MulitiplyToVector(bitangent, r, bitangent, 3);

        //save calculated tangent and bitangent in arraybuffer
        for (int i1 = 0; i1 < 3; i1++) {
            tangent_buffer_data[offset3D + i1 * 3] = tangent[0];
            tangent_buffer_data[offset3D + i1 * 3 + 1] = tangent[1];
            tangent_buffer_data[offset3D + i1 * 3 + 2] = tangent[2];

            bitangent_buffer_data[offset3D + i1 * 3] = bitangent[0];
            bitangent_buffer_data[offset3D + i1 * 3 + 1] = bitangent[1];
            bitangent_buffer_data[offset3D + i1 * 3 + 2] = bitangent[2];
        }
    }

    /* Create buffer objects and load data into buffers*/
    glGenBuffers(1, VBO);
    glBindBuffer(GL_ARRAY_BUFFER, *VBO);
    glBufferData(GL_ARRAY_BUFFER, data.face_count * 9 * sizeof(GLfloat), vertex_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, CBO);
    glBindBuffer(GL_ARRAY_BUFFER, *CBO);
    glBufferData(GL_ARRAY_BUFFER, data.face_count * 9 * sizeof(GLfloat), color_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, NBO);
    glBindBuffer(GL_ARRAY_BUFFER, *NBO);
    glBufferData(GL_ARRAY_BUFFER, data.face_count * 9 * sizeof(GLfloat), normal_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, UVBO);
    glBindBuffer(GL_ARRAY_BUFFER, *UVBO);
    glBufferData(GL_ARRAY_BUFFER, data.face_count * 6 * sizeof(GLfloat), uv_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, IBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *IBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, data.face_count * 3 * sizeof(GLushort), index_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, TBO);
    glBindBuffer(GL_ARRAY_BUFFER, *TBO);
    glBufferData(GL_ARRAY_BUFFER, data.face_count * 9 * sizeof(GLfloat), tangent_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, BTBO);
    glBindBuffer(GL_ARRAY_BUFFER, *BTBO);
    glBufferData(GL_ARRAY_BUFFER, data.face_count * 9 * sizeof(GLfloat), bitangent_buffer_data, GL_STATIC_DRAW);
}


GLboolean guiButtonCheck(int x, int y);

/******************************************************************
*
* Mouse
*
* Function is called on mouse button press; has been seta
* with glutMouseFunc(), x and y specify mouse coordinates,
* but are not used here.
*
*******************************************************************/

void Mouse(int button, int state, int x, int y) {
    printf("mouse pressed with button %d.\n"
           "Mouse State is %d \n"
           "Mouse Position is (%d,%d)\n\n", button, state, x, y);

    if (state == GLUT_DOWN && button == 0) {
        if (guiButtonCheck(x, y))
            return;
    }

    //We store the coordinates upon clicking down
    if (state == GLUT_DOWN) {
        originX = x;
        originY = y;
        updateCamera = 1;
    }

    //and update according to the difference once up occurs
    if (updateCamera && button == 0 && state == GLUT_UP) {

        //Here we move "towards" and "sideways"
        float diffX = (originX - x) * walkspeed * 0.25;
        float diffY = (originY - y) * walkspeed * 0.25;

        printf("Difference X: %f.\n"
               "Difference Y: %f \n\n", diffX, diffY);

        CameraPoseChange[0] += diffX;
        CameraPoseChange[2] += diffY;
    }

    if (updateCamera && button == 1 && state == GLUT_UP) {
        //Here we rotate
        float diffX = (originX - x) * walkspeed * 0.25;
        float diffY = (originY - y) * walkspeed * 0.25;

        printf("Difference X: %f.\n"
               "Difference Y: %f \n\n", diffX, diffY);

        CameraPoseChange[4] += diffX;
        CameraPoseChange[3] += diffY;
    }

    if (updateCamera && button == 2 && state == GLUT_UP) {
        //Here we go up and down
        float diffX = (originX - x) * walkspeed * 0.15;
        float diffY = (originY - y) * walkspeed * 0.15;

        printf("Difference X: %f.\n"
               "Difference Y: %f \n\n", diffX, diffY);

        CameraPoseChange[1] -= diffY;

    }

    if (updateCamera && state == GLUT_UP) {
        PositionCamera();
        updateCamera = 0;
    }
    glutPostRedisplay();
}


GLboolean guiButtonCheck(int x, int y) {

    typedef enum ButtonActions {
        ambientPlus, ambientMinus, diffusePlus, diffuseMinus,
        specularPlus, specularMinus, speedPlus, speedMinus, NOTHING
    } ButtonAction;
    ButtonAction action = NOTHING;
    printf("gui button check %d, %d\n", x, y);
    int buttonWidth = 18;
    int buttonHeight = 9;

    // buttonaction, startx, starty
    int buttons[][3] = {{ambientMinus,  97,  9},
                        {ambientPlus,   168, 9},
                        {diffuseMinus,  97,  26},
                        {diffusePlus,   168, 26},
                        {specularMinus, 97,  43},
                        {specularPlus,  168, 43},
                        {speedMinus,    97,  60},
                        {speedPlus,     168, 60}};

    for (int i = 0; i < sizeof(buttons); ++i) {
        if (x >= buttons[i][1] && x <= buttons[i][1] + buttonWidth
            && y >= buttons[i][2] && y <= buttons[i][2] + buttonHeight) {
            action = buttons[i][0];
            break;
        }
    }
    printf("action: %d\n", action);

    switch (action) {
        case ambientPlus:
            updateShadingCoefficient(ambient, DELTA);
            break;
        case ambientMinus:
            updateShadingCoefficient(ambient, -DELTA);
            break;
        case diffusePlus:
            updateShadingCoefficient(diffuse, DELTA);
            break;
        case diffuseMinus:
            updateShadingCoefficient(diffuse, -DELTA);
            break;
        case specularPlus:
            updateShadingCoefficient(specular, DELTA);
            break;
        case specularMinus:
            updateShadingCoefficient(specular, -DELTA);
            break;
        case speedPlus:
            updateSpeedScale(DELTA);
            break;
        case speedMinus:
            updateSpeedScale(-DELTA);
            break;
        case NOTHING:
        default:
            return GL_FALSE;
    }

    return GL_TRUE;
}

/******************************************************************
*
* Keyboard
*
* Function to be called on key press in window; set by
* glutKeyboardFunc(); x and y specify mouse position on keypress;
* not used in this example
*
*******************************************************************/

void Keyboard(unsigned char key, int x, int y) {
    /* Here we change the rotation axis when a key is pressed */
    //printf("Key [%c] was pressed\n at position (%d,%d)\n\n", key, x, y);


    float RotationMatrix[16];

    switch (key) {
        case '-':
            printf("View Matrix:\n");
            printMatrix(ViewMatrix, 16);

        case '0':
            printf("follow sun\n");
            camera_following = sun;
            break;

        case '1':
            printf("follow earth\n");
            camera_following = earth;
            break;

        case '2':
            printf("follow moon\n");
            camera_following = moon;
            break;

        case '3':
            printf("follow uranus\n");
            camera_following = uranus;
            break;

        case '4':
            printf("follow pluto\n");
            camera_following = pluto;
            break;


        case '^':
            camera_following = -1;

            SetRotationX(15, RotationMatrix);
            SetTranslation(CameraPoseChange[0], CameraPoseChange[1], CameraPoseChange[2], ViewMatrix);
            MultiplyMatrix(RotationMatrix, ViewMatrix, ViewMatrix);

            break;

        case ' ':
            camera_following = -1;
            break;

        case 'w':
            CameraPoseChange[2] += walkspeed;
            PositionCamera();
            break;

        case 's':
            CameraPoseChange[2] -= walkspeed;
            PositionCamera();
            break;

        case 'a':
            CameraPoseChange[0] += walkspeed;
            PositionCamera();
            break;

        case 'd':
            CameraPoseChange[0] -= walkspeed;
            PositionCamera();
            break;

        case 'q':
            CameraPoseChange[4] -= walkspeed * 5;
            PositionCamera();
            break;
        case 'e':
            CameraPoseChange[4] += walkspeed * 5;
            PositionCamera();
            break;

        case 'y':
            CameraPoseChange[1] += walkspeed;
            PositionCamera();
            break;
        case 'x':
            CameraPoseChange[1] -= walkspeed;
            PositionCamera();
            break;

        case 'u':
            updateShadingCoefficient(ambient, DELTA);
            break;
        case 'j':
            updateShadingCoefficient(ambient, -DELTA);
            break;

        case 'i':
            updateShadingCoefficient(diffuse, DELTA);
            break;
        case 'k':
            updateShadingCoefficient(diffuse, -DELTA);
            break;

        case 'o':
            updateShadingCoefficient(specular, DELTA);
            break;
        case 'l':
            updateShadingCoefficient(specular, -DELTA);
            break;
        default:
            break;
    }

    glutPostRedisplay();
}

void updateShadingCoefficient(ShadingCoefficients coefficient, float d_value) {
    for (int i = 0; i < nbPlanets; i++) {
        if (i != sun) {
            switch (coefficient) {
                case ambient:
                    planets[i].ambientFactor += d_value;
                    if (planets[i].ambientFactor < 0) {
                        planets[i].ambientFactor = 0;
                    }
                    break;
                case diffuse:
                    planets[i].diffuseFactor += d_value;
                    if (planets[i].diffuseFactor < 0) {
                        planets[i].diffuseFactor = 0;
                    }
                    break;
                case specular:
                    planets[i].specularFactor += d_value;
                    if (planets[i].specularFactor < 0) {
                        planets[i].specularFactor = 0;
                    }
                    break;
            }
        }
    }
}


void updateSpeedScale(float d_value) {
    speedScale += d_value;
}

void InitializeSkybox() {
    // right - left - top - bottom - back - front
    char texturenames[6][23] = {"data/skybox/right.bmp", "data/skybox/left.bmp", "data/skybox/top.bmp",
                                "data/skybox/bottom.bmp", "data/skybox/back.bmp", "data/skybox/front.bmp"};

    glActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &skyboxTextureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skyboxTextureID);

    for (int i = 0; i < 6; i++) {
        Texture = malloc(sizeof(TextureDataPtr));
        int success = LoadTexture(texturenames[i], Texture);
        if (!success) {
            printf("error loading texture %s . Exiting.\n", texturenames[i]);
            exit(-1);
        }

        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i,
                     0, GL_RGB,
                     Texture->width, Texture->height,
                     0, GL_BGR,
                     GL_UNSIGNED_BYTE, Texture->data);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    float skyboxVertices[] = {
            -1.0f, 1.0f, -1.0f,
            -1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f, 1.0f, -1.0f,
            -1.0f, 1.0f, -1.0f,

            -1.0f, -1.0f, 1.0f,
            -1.0f, -1.0f, -1.0f,
            -1.0f, 1.0f, -1.0f,
            -1.0f, 1.0f, -1.0f,
            -1.0f, 1.0f, 1.0f,
            -1.0f, -1.0f, 1.0f,

            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,

            -1.0f, -1.0f, 1.0f,
            -1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, -1.0f, 1.0f,
            -1.0f, -1.0f, 1.0f,

            -1.0f, 1.0f, -1.0f,
            1.0f, 1.0f, -1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            -1.0f, 1.0f, 1.0f,
            -1.0f, 1.0f, -1.0f,

            -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f, 1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f, 1.0f,
            1.0f, -1.0f, 1.0f
    };


    glGenBuffers(1, &skyboxVBO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);


    glGenVertexArrays(1, &skyboxVAO);
    glBindVertexArray(skyboxVAO);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *) 0);

    //initialize skybox
    float tmpMatrix[16];
    SetIdentityMatrix(skyboxViewMatrix);
    SetScaleMatrix(200, 200, 200, tmpMatrix);
    MultiplyMatrix(skyboxViewMatrix, tmpMatrix, skyboxViewMatrix);
}

void MulitiplyToVector(float *v1, float factor, float *result, int size) {
    float temp[size];

    for (int i = 0; i < size; i++) {
        temp[i] = v1[i] * factor;
    }

    memcpy(result, temp, size * sizeof(float));
}

void SubtracVector(float *v1, float *v2, float *result, int size) {
    float temp[size];

    for (int i = 0; i < size; i++) {
        temp[i] = v1[i] - v2[i];
    }

    memcpy(result, temp, size * sizeof(float));
}

void createGuiShaderProgram() {
    GuiShaderProgram = glCreateProgram();
    GuiVertexShaderString = LoadShader("shaders/gui.vs");
    GuiFragmentShaderString = LoadShader("shaders/gui.fs");

    AddShader(GuiShaderProgram, GuiVertexShaderString, GL_VERTEX_SHADER);
    AddShader(GuiShaderProgram, GuiFragmentShaderString, GL_FRAGMENT_SHADER);

    glLinkProgram(GuiShaderProgram);

    GLint Success = 0;
    GLchar ErrorLog[1024];

    glGetProgramiv(GuiShaderProgram, GL_LINK_STATUS, &Success);

    if (Success == 0) {
        glGetProgramInfoLog(GuiShaderProgram, sizeof(ErrorLog), NULL, ErrorLog);
        fprintf(stderr, "Error linking gui shader program: '%s'\n", ErrorLog);
        exit(1);
    }

    /* Check if shader program can be executed */
    glValidateProgram(GuiShaderProgram);
    glGetProgramiv(GuiShaderProgram, GL_VALIDATE_STATUS, &Success);

    if (!Success) {
        glGetProgramInfoLog(GuiShaderProgram, sizeof(ErrorLog), NULL, ErrorLog);
        fprintf(stderr, "Invalid gui shader program: '%s'\n", ErrorLog);
        exit(1);
    }


}

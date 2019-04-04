/* Standard includes */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

/* OpenGL includes */
#include <GL/glew.h>
#include <GL/freeglut.h>

/* Local includes */
#include "LoadShader.h"    /* Loading function for shader code */
#include "Matrix.h"        /* Functions for matrix handling */


/*----------------------------------------------------------------*/
/* Various Definitions, Enums & Typedefs */

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct Object {
    GLuint VBO; // Vertex Buffer handle
    GLuint CBO; // Color Buffer Handle
    GLuint IBO; // Index Buffer Handle
    float ModelMatrix[16];
    float Translate[16];
    float Scale[16];

    /* Transformation matrices for orbit*/
    float orbitDuration;
    float OrbitMatrixAnim[16];

    /* Transformation matrices for rotation around self*/
    float rotationDuration;
    float RotationMatrixAnim[16];

    /* Values for Ellipse Transformation */  
    float ellipseBaseOffset[3]; //used to shift the ellipse off the center (x,y,z)
    float ellipseForm[2]; //basically just the factors for height/width of ellipse (a,b)

    /* Inclination */
    float inclination;
} Object;

/* Number of objects in the scene */

enum planetNames {
    sun = 0,
    earth = 1,
    pluto = 2,
    uranus = 3
};

enum satelliteNames {
    moon = 0
};

/* Indices to vertex attributes; in this case positon only */
enum DataID {
    vPosition = 0, vColor = 1
};


/*----------------------------------------------------------------*/
/* Function Declarations */
void Initialize();
void OnIdle();
void Display();
void AddShader(GLuint ShaderProgram, const char *ShaderCode, GLenum ShaderType);
void CreateShaderProgram();
void createPyramidMesh(Object *object);
void createCubeMesh(Object *object);
void updateWindowSize(int width, int height);
float CalcRotAngle(int time, float duration);
void InitializePlanets();
void InitializeSatellites();
void DisplayObjects(Object *objects, int arraySize);


/*----------------------------------------------------------------*/
/* Window parameters */
int winWidth = 1000;
int winHeight = 800;

/* Flag for starting/stopping animation */
GLboolean anim = GL_TRUE;
float speedScale = -1;

/* Define the number of Planets and Satellites */
#define nbPlanets 4
#define nbSatellites 1
Object planets[nbPlanets];
Object satellites[nbSatellites];

/* Strings for loading and storing shader code */
static const char *VertexShaderString;
static const char *FragmentShaderString;
GLuint ShaderProgram;

/* Matrices for uniform variables in vertex shader */
float ProjectionMatrix[16];     /* Perspective projection matrix */
float ViewMatrix[16];           /* Camera view matrix */
float IdentityMatrix[16];
int oldTime = 0;


/*----------------------------------------------------------------*/
/* OpenGL Basic Functions */
/**
* Main function to setup GLUT, GLEW, and enter rendering loop
*/
int main(int argc, char **argv) {
    /* Initialize GLUT; set double buffered window and RGBA color model */
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(winWidth, winHeight);
    glutInitWindowPosition(200, 100);
    glutCreateWindow("CG Proseminar - Assignment 1");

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

    /* Specify callback functions;enter GLUT event processing loop,
     * handing control over to GLUT */
    glutIdleFunc(OnIdle);
    glutDisplayFunc(Display);

    glutMainLoop();

    /* ISO C requires main to return int */
    return 0;
}


/**
 * This function is called to initialize rendering elements, setup
 * vertex buffer objects, and to setup the vertex and fragment shader;
 */
void Initialize() {

    /* Set background (clear) color to dark olive */
    glClearColor(0.0, 0.2, 0.2, 0.0);

    /* Enable depth testing */
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    // Only show Mesh
    //glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    /* Setup shaders and shader program */
    CreateShaderProgram();

    /* Initialize matrices For view and Camera */
    SetIdentityMatrix(ProjectionMatrix);
    SetIdentityMatrix(ViewMatrix);
    SetIdentityMatrix(IdentityMatrix);

    /* We create all the planets */
    InitializePlanets();
    /* And all the satellites */
    InitializeSatellites();

    /* Set projection transform */
    float aspect = (float) winWidth / winHeight;
    float nearPlane = 1.0;
    float farPlane = 300.0;
    SetPerspectiveMatrix(45.0, aspect, nearPlane, farPlane, ProjectionMatrix);

    /* Set viewing transform */
    float RotationMatrix[16];
    SetRotationX(15, RotationMatrix);
    float camera_disp = -70.0f;
    SetTranslation(-10, -20, camera_disp, ViewMatrix);
    MultiplyMatrix(RotationMatrix, ViewMatrix, ViewMatrix);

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
    float angle;


    if (anim && delta != 0) {
        /* SUN */
        // scale sun
        MultiplyMatrix(planets[sun].Scale, IdentityMatrix, planets[sun].ModelMatrix);


        /* Earth & Moon */
        // earth orbit (year)
        SetRotationY(CalcRotAngle(time, planets[earth].orbitDuration), planets[earth].OrbitMatrixAnim);
        // earth translate
        MultiplyMatrix(planets[earth].OrbitMatrixAnim, planets[earth].Translate, planets[earth].ModelMatrix);
        // move moon to center of earth
        MultiplyMatrix(planets[earth].ModelMatrix, IdentityMatrix, satellites[moon].ModelMatrix);
        //earth rotate (day)
        SetRotationY(CalcRotAngle(time, planets[earth].rotationDuration), planets[earth].RotationMatrixAnim);
        MultiplyMatrix(planets[earth].ModelMatrix, planets[earth].RotationMatrixAnim, planets[earth].ModelMatrix);
        //earth scale
        MultiplyMatrix(planets[earth].ModelMatrix, planets[earth].Scale, planets[earth].ModelMatrix);
        //moon orbit
        SetRotationY(CalcRotAngle(time, satellites[moon].orbitDuration), satellites[moon].OrbitMatrixAnim);
        MultiplyMatrix(satellites[moon].ModelMatrix, satellites[moon].OrbitMatrixAnim, satellites[moon].ModelMatrix);
        //moon Translate
        MultiplyMatrix(satellites[moon].ModelMatrix, satellites[moon].Translate, satellites[moon].ModelMatrix);
        //moon scale
        MultiplyMatrix(satellites[moon].ModelMatrix, satellites[moon].Scale, satellites[moon].ModelMatrix);


        /* Uranus */
        //uranus translate so ellipse is off center
        SetTranslation(
            planets[uranus].ellipseBaseOffset[0],
            planets[uranus].ellipseBaseOffset[1],
            planets[uranus].ellipseBaseOffset[2],
            planets[uranus].Translate);
        MultiplyMatrix(IdentityMatrix, planets[uranus].Translate, planets[uranus].ModelMatrix);
        // uranus orbit
        SetRotationY(CalcRotAngle(time, planets[uranus].orbitDuration), planets[uranus].OrbitMatrixAnim);
        MultiplyMatrix( planets[uranus].ModelMatrix, planets[uranus].OrbitMatrixAnim, planets[uranus].ModelMatrix);

        //Translate distance from center depends on time -> elliptic orbit
        angle = CalcRotAngle(time, planets[uranus].orbitDuration);
        // ellipse formula for distance from center to line
        float distance = (float)
            sqrt(1 / (pow(cos(angle * M_PI / 180) / planets[uranus].ellipseForm[0], 2)
            + pow(sin(angle * M_PI / 180) / planets[uranus].ellipseForm[1], 2)));
        SetTranslation( distance     , 0, 0, planets[uranus].Translate);
        MultiplyMatrix(planets[uranus].ModelMatrix, planets[uranus].Translate, planets[uranus].ModelMatrix);

        // uranus rotate
        SetRotationY(angle, planets[uranus].RotationMatrixAnim);
        MultiplyMatrix(planets[uranus].ModelMatrix, planets[uranus].RotationMatrixAnim, planets[uranus].ModelMatrix);
        //uranus scale
        MultiplyMatrix(planets[uranus].ModelMatrix, planets[uranus].Scale, planets[uranus].ModelMatrix);


        /* Pluto */
        //pluto incline
        SetRotationZ(planets[pluto].inclination,planets[pluto].RotationMatrixAnim);
        //pluto orbit
        SetRotationY(CalcRotAngle(time, planets[pluto].orbitDuration), planets[pluto].OrbitMatrixAnim);
        MultiplyMatrix(planets[pluto].RotationMatrixAnim, planets[pluto].OrbitMatrixAnim, planets[pluto].ModelMatrix);
        //pluto translate
        MultiplyMatrix(planets[pluto].ModelMatrix, planets[pluto].Translate, planets[pluto].ModelMatrix);
        //rotate pluto
        SetRotationY(CalcRotAngle(time, planets[pluto].rotationDuration), planets[pluto].RotationMatrixAnim);
        MultiplyMatrix(planets[pluto].ModelMatrix, planets[pluto].RotationMatrixAnim, planets[pluto].ModelMatrix);
        //scale pluto
        MultiplyMatrix(planets[pluto].ModelMatrix, planets[pluto].Scale, planets[pluto].ModelMatrix);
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
    DisplayObjects(planets, nbPlanets);
    DisplayObjects(satellites, nbSatellites);

    /* Swap between front and back buffer */
    glutSwapBuffers();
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
    VertexShaderString = LoadShader("shaders/vertexshader.vs");
    FragmentShaderString = LoadShader("shaders/fragmentshader.fs");

    /* Separately add vertex and fragment shader to program */
    AddShader(ShaderProgram, VertexShaderString, GL_VERTEX_SHADER);
    AddShader(ShaderProgram, FragmentShaderString, GL_FRAGMENT_SHADER);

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


/*----------------------------------------------------------------*/
/* Custom Functions */

void InitializePlanets()
{
    //Create them
    for(int i = 0; i < nbPlanets; i++)
    {
        createCubeMesh(&planets[i]);
        SetIdentityMatrix(planets[i].ModelMatrix);
        SetIdentityMatrix(planets[i].Scale);
        SetIdentityMatrix(planets[i].Translate);
        SetIdentityMatrix(planets[i].OrbitMatrixAnim);
        SetIdentityMatrix(planets[i].RotationMatrixAnim);
    }

    //And initialize the values
    
    //sun init
    SetScaleMatrix(1.5, 1.5, 1.5, planets[sun].Scale);

    //earth init
    SetTranslation(10, 0, 0, planets[earth].Translate);
    SetScaleMatrix(1, 1, 1, planets[earth].Scale);
    planets[earth].orbitDuration = 20000;
    planets[earth].rotationDuration = 2000;

    //uranus init
    SetScaleMatrix(.75,.75,.75,planets[uranus].Scale);
    planets[uranus].orbitDuration = 3000;
    planets[uranus].rotationDuration = 750;
    planets[uranus].ellipseBaseOffset[0] = 10; //x
    planets[uranus].ellipseBaseOffset[1] = 0; //y
    planets[uranus].ellipseBaseOffset[2] = 0; //z
    planets[uranus].ellipseForm[0] = 30; //a
    planets[uranus].ellipseForm[1] = 20; //b

    //pluto init
    SetTranslation(30,0,0, planets[pluto].Translate);
    SetScaleMatrix(.3,.3,.3,planets[pluto].Scale);
    planets[pluto].orbitDuration = 10000;
    planets[pluto].rotationDuration = 350;
    planets[pluto].inclination = 45;
}

void InitializeSatellites()
{
    for(int i = 0; i < nbSatellites; i++)
    {
        createPyramidMesh(&satellites[i]);
        SetIdentityMatrix(satellites[i].ModelMatrix);
        SetIdentityMatrix(satellites[i].Scale);
        SetIdentityMatrix(satellites[i].Translate);
        SetIdentityMatrix(satellites[i].OrbitMatrixAnim);
        SetIdentityMatrix(satellites[i].RotationMatrixAnim);
    }

    /* And initialize them */
    // moon init
    SetTranslation(3, 0, 0, satellites[moon].Translate);
    SetScaleMatrix(.5, .5, .5, satellites[moon].Scale);
    satellites[moon].orbitDuration = 3000;
}

/**
 * @param time passed time in ms
 * @param duration ms a whole circle should take
 * @return andgle in degree
 */
float CalcRotAngle(int time, float duration) {
    return fmodf(time / duration * 360.0f, 360);
}

void DisplayObjects(Object *objects, int arraySize)
{
    for (int i = 0; i < arraySize; i++) {
        /* Bind buffer with vertex data of currently active object */
        glEnableVertexAttribArray(vPosition);
        glBindBuffer(GL_ARRAY_BUFFER, objects[i].VBO);
        glVertexAttribPointer(vPosition, 3, GL_FLOAT, GL_FALSE, 0, 0);

        /* Bind color buffer */
        glEnableVertexAttribArray(vColor);
        glBindBuffer(GL_ARRAY_BUFFER, objects[i].CBO);
        glVertexAttribPointer(vColor, 3, GL_FLOAT, GL_FALSE, 0, 0);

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


        /* Issue draw command, using indexed triangle list */
        glDrawElements(GL_TRIANGLES, size / sizeof(GLushort), GL_UNSIGNED_SHORT, 0);

        /* Disable attributes */
        glDisableVertexAttribArray(vPosition);
        glDisableVertexAttribArray(vColor);
    }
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

/**
 * Updates the global state of the window size
 * @param width Window width in pixel
 * @param height Window height in pixel
 */
void updateWindowSize(int width, int height) {
    winWidth = width;
    winHeight = height;
}


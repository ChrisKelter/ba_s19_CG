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

typedef struct Object {

    GLuint VBO; // Vertex Buffer handle
    GLuint CBO; // Color Buffer Handle
    GLuint IBO; // Index Buffer Handle
    float ModelMatrix[16];

    float Translate[16];
    float Scale[16];

    float orbitDuration;
    /* Transformation matrices for orbit*/
    float OrbitMatrixAnim[16];
    float OrbitMatrixAnimX[16];
    float OrbitMatrixAnimY[16];
    float OrbitMatrixAnimZ[16];

    float rotationDuration;
    /* Transformation matrices for rotation around self*/
    float RotationMatrixAnim[16];
    float RotationMatrixAnimX[16];
    float RotationMatrixAnimY[16];
    float RotationMatrixAnimZ[16];

    float angleX, angleY, angleZ;

    float rotX, rotY, rotZ;

} Object;

/* Number of objects in the scene */

enum objectnames {
    sun = 0,
    earth = 1,
    moon = 2,
};

/* Indices to vertex attributes; in this case positon only */
enum DataID {
    vPosition = 0, vColor = 1
};

/*----------------------------------------------------------------*/
/* Window parameters */
int winWidth = 1000;
int winHeight = 800;

/* Flag for starting/stopping animation */
GLboolean anim = GL_TRUE;

#define nbObjects 3
Object objects[nbObjects];

/* Strings for loading and storing shader code */
static const char *VertexShaderString;
static const char *FragmentShaderString;

GLuint ShaderProgram;

/* Matrices for uniform variables in vertex shader */
float ProjectionMatrix[16];     /* Perspective projection matrix */
float ViewMatrix[16];           /* Camera view matrix */


/* Reference time for animation */
int oldTime = 0;

void Initialize();

void OnIdle();

void Display();

void AddShader(GLuint ShaderProgram, const char *ShaderCode, GLenum ShaderType);

void CreateShaderProgram();

void createPyramidMesh(Object *object);

void createCubeMesh(Object *object);

void updateOrbitMatrix(Object *obj);

void updateRotationMatrix(Object *obj);

void updateWindowSize(int width, int height);

void printFloatArray(float *arr, int len);

void printDoubleArray(double *arr, int len);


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

    /* Create 2 cube meshes */
    createCubeMesh(&objects[sun]);
    createCubeMesh(&objects[earth]);
    createPyramidMesh(&objects[moon]);

    /* Set background (clear) color to blue */
    glClearColor(0.0, 0.2, 0.2, 0.0);

    /* Enable depth testing */
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    // Only show Mesh
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    /* Setup shaders and shader program */
    CreateShaderProgram();

    /* Initialize matrices For view and Camera */
    SetIdentityMatrix(ProjectionMatrix);
    SetIdentityMatrix(ViewMatrix);

    // Initialize planets
    // sun
    SetScaleMatrix(2.0f, 2.0f, 2.0f, objects[sun].Scale);
    SetTranslation(0, 0, 0, objects[sun].Translate);

    // earth
    SetScaleMatrix(1.1, 1.1, 1.1, objects[earth].Scale);
    SetTranslation(8, 0, 0, objects[earth].Translate);
    objects[earth].orbitDuration = 365;
    objects[earth].rotationDuration = 1;

    // moon
    SetScaleMatrix(0.4, 0.4, 0.4, objects[moon].Scale);
    SetTranslation(3, 0, 0, objects[moon].Translate);
    objects[moon].orbitDuration = 28;

    for (int i = 0; i < nbObjects; i++) {
        /* Initalize model matrices */
        SetIdentityMatrix(objects[i].ModelMatrix);
        /* Initialize animation matrices */
        SetIdentityMatrix(objects[i].OrbitMatrixAnimX);
        SetIdentityMatrix(objects[i].OrbitMatrixAnimY);
        SetIdentityMatrix(objects[i].OrbitMatrixAnimZ);
        SetIdentityMatrix(objects[i].OrbitMatrixAnim);

        SetIdentityMatrix(objects[i].RotationMatrixAnimX);
        SetIdentityMatrix(objects[i].RotationMatrixAnimY);
        SetIdentityMatrix(objects[i].RotationMatrixAnimZ);
        SetIdentityMatrix(objects[i].RotationMatrixAnim);
    }

    /* Set projection transform */
    float aspect = (float) winWidth / winHeight;
    float nearPlane = 1.0;
    float farPlane = 50.0;
    SetPerspectiveMatrix(45.0, aspect, nearPlane, farPlane, ProjectionMatrix);

    /* Set viewing transform */
    float RotationMatrix[16];
    SetRotationX(15.0, RotationMatrix);
    float camera_disp = -20.0f;
    SetTranslation(0.0, -5.0f, camera_disp, ViewMatrix);
    MultiplyMatrix(RotationMatrix, ViewMatrix, ViewMatrix);

}

/**
* Function executed when no other events are processed;
* set by call to glutIdleFunc()
* holds code for animation
*/
void OnIdle() {

    /* Determine delta time between two frames to ensure constant animation */
    int newTime = glutGet(GLUT_ELAPSED_TIME);
    int delta = newTime - oldTime;
    oldTime = newTime;


    if (anim && delta > 0) {
        // calculate and set y rotation for orbit of earth
        objects[earth].angleY = (float) fmod(objects[earth].angleY + delta / objects[earth].orbitDuration, 360.0);
        SetRotationY(objects[earth].angleY, objects[earth].OrbitMatrixAnimY);
        updateOrbitMatrix(&objects[earth]);

        // calculate and set y rotation for orbit of moon
        objects[moon].angleY = (float) fmod(objects[moon].angleY + delta / objects[moon].orbitDuration, 360.0);
        SetRotationY(objects[moon].angleY, objects[moon].OrbitMatrixAnimY);
        updateOrbitMatrix(&objects[moon]);

        //calculate and set self rotation of earth
        objects[earth].rotY = (float) fmod(objects[earth].rotY + delta / objects[earth].rotationDuration, 360.0);
        SetRotationY(objects[earth].rotY, objects[earth].RotationMatrixAnimY);
        updateRotationMatrix(&objects[earth]);
    }

    //Reset Model Matrices
    for (int i = 0; i < nbObjects; ++i) {
        SetIdentityMatrix(objects[i].ModelMatrix);
    }
    // scale sun
    MultiplyMatrix(objects[sun].ModelMatrix, objects[sun].Scale, objects[sun].ModelMatrix);
//    MultiplyMatrix(objects[sun].ModelMatrix, objects[sun].RotationMatrixAnim, objects[sun].ModelMatrix);
//    MultiplyMatrix(objects[sun].ModelMatrix, objects[sun].OrbitMatrixAnim, objects[sun].ModelMatrix);
//    MultiplyMatrix(objects[sun].ModelMatrix, objects[sun].Translate, objects[sun].ModelMatrix);

    //printf("Model Sun");
    //printFloatArray(objects[sun].ModelMatrix, 16);


    // orbit, translate, rotate, scale
    //MultiplyMatrix(objects[earth].ModelMatrix, objects[earth].OrbitMatrixAnim, objects[earth].ModelMatrix);
    MultiplyMatrix(objects[earth].OrbitMatrixAnim, objects[earth].Translate, objects[earth].ModelMatrix);
    MultiplyMatrix(objects[earth].ModelMatrix, objects[earth].RotationMatrixAnim, objects[earth].ModelMatrix);
    MultiplyMatrix(objects[earth].ModelMatrix, objects[earth].Scale, objects[earth].ModelMatrix);

    //printf("Model Earth");
    //printFloatArray(objects[earth].ModelMatrix, 16);


    // position moon at earth
    MultiplyMatrix(objects[earth].OrbitMatrixAnim, objects[earth].Translate, objects[moon].ModelMatrix);
    //orbit , translate, rotate and scale earth
    MultiplyMatrix(objects[moon].ModelMatrix, objects[moon].OrbitMatrixAnim, objects[moon].ModelMatrix);
    MultiplyMatrix(objects[moon].ModelMatrix, objects[moon].Translate, objects[moon].ModelMatrix);
    MultiplyMatrix(objects[moon].ModelMatrix, objects[moon].RotationMatrixAnim, objects[moon].ModelMatrix);
    MultiplyMatrix(objects[moon].ModelMatrix, objects[moon].Scale, objects[moon].ModelMatrix);

    //printf("Model Moon");
    //printFloatArray(objects[earth].ModelMatrix, 16);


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
    for (int i = 0; i < nbObjects; i++) {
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

/**
 * Creates the Mesh and color values for a Rainbow colored pyramid
 * @param object Object whose color buffer, index buffer and vertex buffer will be set
 */
void createPyramidMesh(Object *object) {
    GLfloat vertex_buffer_data[] = { /* 5 pyramid vertices XYZ */
            -1, -1, -1,
            1, -1, -1,
            1, 1, -1,
            -1, 1, -1,
            0, 0, 1
    };

    GLfloat color_buffer_data[] = { /* RGB color values for 5 vertices */
            0, 0, 1,
            1, 0, 1,
            1, 0, 0,
            1, 1, 0,
            0, 1, 0,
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
 * Multiplies X Y and Z Rotation matrices into the RotationMatrixAnim
 * @param obj Object whose Rotation Matrix should be updated
 */
void updateRotationMatrix(Object *obj) {
    MultiplyMatrix(obj->RotationMatrixAnimX, obj->RotationMatrixAnimY, obj->RotationMatrixAnim);
    MultiplyMatrix(obj->RotationMatrixAnim, obj->RotationMatrixAnimZ, obj->RotationMatrixAnim);
}

/**
 * Multiplies X Y and Z Orbit matrices into the RotationMatrixAnim
 * @param obj Object whose Orbit Matrix should be updated
 */
void updateOrbitMatrix(Object *obj) {
    MultiplyMatrix(obj->OrbitMatrixAnimX, obj->OrbitMatrixAnimY, obj->OrbitMatrixAnim);
    MultiplyMatrix(obj->OrbitMatrixAnim, obj->OrbitMatrixAnimZ, obj->OrbitMatrixAnim);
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

/**
 * Prints an array of float values with the length len
 * @param arr Array consisting of float values
 * @param len Length of the array to Print
 */
void printFloatArray(float *arr, int len) {
    printf("[");
    for (int i = 0; i < len; ++i) {
        printf("%f, ", arr[i]);
    }
    printf("]\n");
}

/**
 * Prints an array of double values with the length len
 * @param arr Array consisting of double values
 * @param len Length of the array to Print
 */
void printDoubleArray(double *arr, int len) {
    printf("[");
    for (int i = 0; i < len; ++i) {
        printf("%lf, ", arr[i]);
    }
    printf("]\n");
}


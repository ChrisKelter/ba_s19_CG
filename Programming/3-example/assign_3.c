/******************************************************************
*
* Interaction.c  
*
* Description: This file demonstrates the loading of external 
* triangle meshes provided in OBJ format. In addition, user
* interaction via mouse and keyboard is employed.
*
* The loaded triangle mesh is draw in wireframe mode and rotated
* around a reference axis. The user can control the rotation axis
* via the mouse and start/stop/reset animation via the keyboard.
*
* Computer Graphics Proseminar SS 2018
* 
* Interactive Graphics and Simulation Group
* Institute of Computer Science
* University of Innsbruck
*
*******************************************************************/


/* Standard includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* OpenGL includes */
#include <GL/glew.h>
#include <GL/freeglut.h>

/* Local includes */
#include "LoadShader.h"    /* Loading function for shader code */
#include "Matrix.h"        /* Functions for matrix handling */
#include "Vector.h"        /* Functions for vector handling */
#include "OBJParser.h"     /* Loading function for triangle meshes in OBJ format */


/*----------------------------------------------------------------*/
/* Window parameters */
float winWidth = 1000.0f;
float winHeight = 800.0f;

/* Flag for starting/stopping animation */
GLboolean anim = GL_TRUE;

/* Define handles to several vertex buffer objects */
GLuint VB0s[2];

/* Define handle to several normal buffer object */
GLuint NBOs[2];

/* Define handle to several color buffer object */
GLuint CBOs[2];

/* Define handles to several index buffer objects */
GLuint IBOs[2];

/* Indices to vertex attributes; in this case positon only */ 
enum DataID {vPosition = 0, vColor = 1, vNormal = 2};

/* Strings for loading and storing shader code */
static const char* VertexShaderString;
static const char* FragmentShaderString;

GLuint ShaderProgram;

/* Number of objects in the scene */
int nbObjects = 2;

/* Matrices for uniform variables in vertex shader */
float ProjectionMatrix[16];     /* Perspective projection matrix */
float ViewMatrix[16];           /* Camera view matrix */
float ModelMatrix[2][16];       /* Array of model matrix */

  
/* Transformation matrices for model rotation */
float RotationMatrixAnimX[16];
float RotationMatrixAnimY[16];
float RotationMatrixAnimZ[16];
float RotationMatrixAnim[16];

float Translate[16];

/* Light source position */
float LightPosition1[] = { 10.0, 5.0, 5.0 };
/* light color */
float LightColor1[] = { 1.0, 1.0, 1.0 };
/* Shading factors */
float ambientFactor = 0.2;
float diffuseFactor = 0.8;
float specularFactor = 0.8;


/* Variables for storing current rotation angles */
float angleX, angleY, angleZ = 0.0f; 

/* Indices to active rotation axes */
enum {Xaxis=0, Yaxis=1, Zaxis=2};
int axis = Yaxis;


/* Reference time for animation */
int oldTime = 0;

/*----------------------------------------------------------------*/


/******************************************************************
*
* readMeshFile
*
* This function read the content of an OBJ file and then fill the
* buffer objects with the data
*
* Inpute: filename = name of file.obj
*         scale = scale factor applied to the vertices
*         VBO = pointer to the Vertex buffer object to fill
*         NBO = pointer to the Normal buffer object to fill
*         CBO = pointer to the Color buffer object to fill
*         IBO = pointer to the Index buffer object to fill
*         rgb = 3D vector containing the color of the object (r=x, g=y, b=z)
*******************************************************************/

void readMeshFile(char* filename, float scale, GLuint* VBO, GLuint* NBO, GLuint* CBO, GLuint* IBO, Vector rgb)
{
    int i;
    
    /* Structure for loading of OBJ data */
    obj_scene_data data;

    /* Load first OBJ model */
    int success = parse_obj_scene(&data, filename);

    if(!success)
        printf("Could not load file. Exiting.\n");

    /*  Copy mesh data from structs into appropriate arrays */
    int indx = data.face_count;

    GLushort* index_buffer_data = (GLushort*) calloc (indx*3, sizeof(GLushort));
    GLfloat* vertex_buffer_data = (GLfloat*) calloc (indx*9, sizeof(GLfloat));
    GLfloat* normal_buffer_data = (GLfloat*) calloc (indx*9, sizeof(GLfloat));
    GLfloat* color_buffer_data = (GLfloat*) calloc (indx*9, sizeof(GLfloat));   

    /* for each triangle... */
    for(i=0; i<indx; i++)
    {
        int offset = i*9;
        
        /* indices of 3 Vertices of the triangle */
        int idVert1 = (GLushort)(*data.face_list[i]).vertex_index[0];      
        int idVert2  = (GLushort)(*data.face_list[i]).vertex_index[1];
        int idVert3  = (GLushort)(*data.face_list[i]).vertex_index[2];
        /* fill VBO for this triangle (x,y,z coords for 3 vertices = 9 values) */
        vertex_buffer_data[offset] = (GLfloat)(*data.vertex_list[idVert1]).e[0]*scale;
        vertex_buffer_data[offset+1] = (GLfloat)(*data.vertex_list[idVert1]).e[1]*scale;
        vertex_buffer_data[offset+2] = (GLfloat)(*data.vertex_list[idVert1]).e[2]*scale;
        vertex_buffer_data[offset+3] = (GLfloat)(*data.vertex_list[idVert2]).e[0]*scale;
        vertex_buffer_data[offset+4] = (GLfloat)(*data.vertex_list[idVert2]).e[1]*scale;
        vertex_buffer_data[offset+5] = (GLfloat)(*data.vertex_list[idVert2]).e[2]*scale;
        vertex_buffer_data[offset+6] = (GLfloat)(*data.vertex_list[idVert3]).e[0]*scale;
        vertex_buffer_data[offset+7] = (GLfloat)(*data.vertex_list[idVert3]).e[1]*scale;
        vertex_buffer_data[offset+8] = (GLfloat)(*data.vertex_list[idVert3]).e[2]*scale;
        
        /* Normals */
        int idNorm1 = (GLushort)(*data.face_list[i]).normal_index[0];      
        int idNorm2  = (GLushort)(*data.face_list[i]).normal_index[1];
        int idNorm3  = (GLushort)(*data.face_list[i]).normal_index[2];
        /* fill NBO for this triangle */
        if(  (*data.face_list[i]).normal_index[0] != -1 )
        {
                normal_buffer_data[offset] = (GLfloat)(*data.vertex_normal_list[idNorm1]).e[0];
                normal_buffer_data[offset+1] = (GLfloat)(*data.vertex_normal_list[idNorm1]).e[1];
                normal_buffer_data[offset+2] = (GLfloat)(*data.vertex_normal_list[idNorm1]).e[2];
                normal_buffer_data[offset+3] = (GLfloat)(*data.vertex_normal_list[idNorm2]).e[0];
                normal_buffer_data[offset+4] = (GLfloat)(*data.vertex_normal_list[idNorm2]).e[1];
                normal_buffer_data[offset+5] = (GLfloat)(*data.vertex_normal_list[idNorm2]).e[2];
                normal_buffer_data[offset+6] = (GLfloat)(*data.vertex_normal_list[idNorm3]).e[0];
                normal_buffer_data[offset+7] = (GLfloat)(*data.vertex_normal_list[idNorm3]).e[1];
                normal_buffer_data[offset+8] = (GLfloat)(*data.vertex_normal_list[idNorm3]).e[2];
        }
        else
        {
                normal_buffer_data[offset] = vertex_buffer_data[offset];
                normal_buffer_data[offset+1] = vertex_buffer_data[offset+1];
                normal_buffer_data[offset+2] = vertex_buffer_data[offset+2];
                
                normal_buffer_data[offset+3] = vertex_buffer_data[offset+3];
                normal_buffer_data[offset+4] = vertex_buffer_data[offset+4];
                normal_buffer_data[offset+5] = vertex_buffer_data[offset+5];
                
                normal_buffer_data[offset+6] = vertex_buffer_data[offset+6];
                normal_buffer_data[offset+7] = vertex_buffer_data[offset+7];
                normal_buffer_data[offset+8] = vertex_buffer_data[offset+8];
        }
                
        /* fill CBO for this triangle */
        color_buffer_data[offset] = (GLfloat)(rgb.x);
        color_buffer_data[offset+1] = (GLfloat)(rgb.y);
        color_buffer_data[offset+2] = (GLfloat)(rgb.z);
        color_buffer_data[offset+3] = (GLfloat)(rgb.x);
        color_buffer_data[offset+4] = (GLfloat)(rgb.y);
        color_buffer_data[offset+5] = (GLfloat)(rgb.z);
        color_buffer_data[offset+6] = (GLfloat)(rgb.x);
        color_buffer_data[offset+7] = (GLfloat)(rgb.y);
        color_buffer_data[offset+8] = (GLfloat)(rgb.z);

        /* Fill indices buffer for this triangles (3 indices) */
        index_buffer_data[i*3] = i*3;      
        index_buffer_data[i*3+1] = i*3+1;
        index_buffer_data[i*3+2] = i*3+2;
    }

    /* Create buffer objects and load data into buffers*/
    glGenBuffers(1, VBO);
    glBindBuffer(GL_ARRAY_BUFFER, *VBO);
    glBufferData(GL_ARRAY_BUFFER, data.face_count*9*sizeof(GLfloat), vertex_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, NBO);
    glBindBuffer(GL_ARRAY_BUFFER, *NBO);
    glBufferData(GL_ARRAY_BUFFER, data.face_count*9*sizeof(GLfloat), normal_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, CBO);
    glBindBuffer(GL_ARRAY_BUFFER, *CBO);
    glBufferData(GL_ARRAY_BUFFER, data.face_count*9*sizeof(GLfloat), color_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, IBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *IBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, data.face_count*3*sizeof(GLushort), index_buffer_data, GL_STATIC_DRAW);
}

/******************************************************************
*
* Display
*
* This function is called when the content of the window needs to be
* drawn/redrawn. It has been specified through 'glutDisplayFunc()';
* Enable vertex attributes, create binding between C program and 
* attribute name in shader, provide data for uniform variables
*
*******************************************************************/

void Display()
{
    int i;
    
    /* Clear window; color specified in 'Initialize()' */
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* For each object in the scene */
    for(i = 0; i < nbObjects; i++)
    {
        /* Bind buffer with vertex data of currently active object */
        glEnableVertexAttribArray(vPosition);
        glBindBuffer(GL_ARRAY_BUFFER, VB0s[i]);
        glVertexAttribPointer(vPosition, 3, GL_FLOAT, GL_FALSE, 0, 0);

        /* Bind color buffer */
        glEnableVertexAttribArray(vColor);
        glBindBuffer(GL_ARRAY_BUFFER, CBOs[i]);
        glVertexAttribPointer(vColor, 3, GL_FLOAT,GL_FALSE, 0, 0);

        /* Bind normal buffer */
        glEnableVertexAttribArray(vNormal);
        glBindBuffer(GL_ARRAY_BUFFER, NBOs[i]);
        glVertexAttribPointer(vNormal, 3, GL_FLOAT,GL_FALSE, 0, 0);

        /* Bind index buffer */
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBOs[i]);

        GLint size;
        glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);

        /* Associate program with uniform shader matrices */
        GLint projectionUniform = glGetUniformLocation(ShaderProgram, "ProjectionMatrix");
        if (projectionUniform == -1)
        {
            fprintf(stderr, "Could not bind uniform ProjectionMatrix\n");
            exit(-1);
        }
        glUniformMatrix4fv(projectionUniform, 1, GL_TRUE, ProjectionMatrix);

        GLint ViewUniform = glGetUniformLocation(ShaderProgram, "ViewMatrix");
        if (ViewUniform == -1)
        {
            fprintf(stderr, "Could not bind uniform ViewMatrix\n");
            exit(-1);
        }
        glUniformMatrix4fv(ViewUniform, 1, GL_TRUE, ViewMatrix);

        GLint RotationUniform = glGetUniformLocation(ShaderProgram, "ModelMatrix");
        if (RotationUniform == -1)
        {
            fprintf(stderr, "Could not bind uniform ModelMatrix\n");
            exit(-1);
        }
        glUniformMatrix4fv(RotationUniform, 1, GL_TRUE, ModelMatrix[i]);

        GLint LightPos1Uniform = glGetUniformLocation(ShaderProgram, "LightPosition1");
        glUniform3f(LightPos1Uniform, LightPosition1[0], LightPosition1[1], LightPosition1[2]);

        GLint LightCol1Uniform = glGetUniformLocation(ShaderProgram, "LightColor1");
        glUniform3f(LightCol1Uniform, LightColor1[0], LightColor1[1], LightColor1[2]);

        GLint AmbientFactorUniform = glGetUniformLocation(ShaderProgram, "AmbientFactor");
        glUniform1f(AmbientFactorUniform, ambientFactor );

        GLint DiffuseFactorUniform = glGetUniformLocation(ShaderProgram, "DiffuseFactor");
        glUniform1f(DiffuseFactorUniform, diffuseFactor);

        GLint SpecularFactorUniform = glGetUniformLocation(ShaderProgram, "SpecularFactor");
        glUniform1f(SpecularFactorUniform, specularFactor);

        /* Issue draw command, using indexed triangle list */
        glDrawElements(GL_TRIANGLES, size/sizeof(GLushort), GL_UNSIGNED_SHORT, 0);

        /* Disable attributes */
        glDisableVertexAttribArray(vPosition);
        glDisableVertexAttribArray(vColor);
        glDisableVertexAttribArray(vNormal);
    }
    /* Swap between front and back buffer */
    glutSwapBuffers();
}


/******************************************************************
*
* Mouse
*
* Function is called on mouse button press; has been seta
* with glutMouseFunc(), x and y specify mouse coordinates,
* but are not used here.
*
*******************************************************************/

void Mouse(int button, int state, int x, int y)
{
    if(state == GLUT_DOWN)
    {
        printf("mouse pressed \n");
    }

    glutPostRedisplay();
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

void Keyboard(unsigned char key, int x, int y)
{
    /* Here we change the rotation axis when a key is pressed */
    switch( key )
    {
        case 'x': case 'X':
            axis = Xaxis;
            SetIdentityMatrix(RotationMatrixAnimY);
            SetIdentityMatrix(RotationMatrixAnimZ);
            break;

        case 'y': case 'Y':
            axis = Yaxis;
            SetIdentityMatrix(RotationMatrixAnimX);
            SetIdentityMatrix(RotationMatrixAnimZ);
            break;

        case 'z': case 'Z':
            axis = Zaxis;
            SetIdentityMatrix(RotationMatrixAnimX);
            SetIdentityMatrix(RotationMatrixAnimY);
            break;

        case 'q': case 'Q':
            exit(0);
                break;
    }

    glutPostRedisplay();
}


/******************************************************************
*
* OnIdle
*
* Function executed when no other events are processed; set by
* call to glutIdleFunc(); holds code for animation  
*
*******************************************************************/

void OnIdle()
{
    /* Determine delta time between two frames to ensure constant animation */
    int newTime = glutGet(GLUT_ELAPSED_TIME);
    int delta = newTime - oldTime;
    oldTime = newTime;

    if(anim)
    {
        /* Increment rotation angles and update matrix */
        if(axis == Xaxis)
        {
            angleX = fmod(angleX + delta/20.0, 360.0);
            SetRotationX(angleX, RotationMatrixAnimX);
        }
        else if(axis == Yaxis)
        {
            angleY = fmod(angleY + delta/20.0, 360.0);
            SetRotationY(angleY, RotationMatrixAnimY);
        }
        else if(axis == Zaxis)
        {
            angleZ = fmod(angleZ + delta/20.0, 360.0);
            SetRotationZ(angleZ, RotationMatrixAnimZ);
        }
    }

    /* temporary matrices */
    float tempMatrix1[16];

    /* Update of transformation matrices
     * Note order of transformations and rotation of reference axes */
    MultiplyMatrix(RotationMatrixAnimX, RotationMatrixAnimY, tempMatrix1);

    /* Model matrix of the first object */
    MultiplyMatrix(tempMatrix1, RotationMatrixAnimZ, ModelMatrix[0]);

    /* Model matrix of the second object */
    MultiplyMatrix(ModelMatrix[0], Translate, ModelMatrix[1]);
    
    /* Issue display refresh */
    glutPostRedisplay();
}



/******************************************************************
*
* AddShader
*
* This function creates and adds individual shaders
*
*******************************************************************/

void AddShader(GLuint ShaderProgram, const char* ShaderCode, GLenum ShaderType)
{
    /* Create shader object */
    GLuint ShaderObj = glCreateShader(ShaderType);

    if (ShaderObj == 0) 
    {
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

    if (!success) 
    {
        glGetShaderInfoLog(ShaderObj, 1024, NULL, InfoLog);
        fprintf(stderr, "Error compiling shader type %d: '%s'\n", ShaderType, InfoLog);
        exit(1);
    }

    /* Associate shader with shader program */
    glAttachShader(ShaderProgram, ShaderObj);
}


/******************************************************************
*
* CreateShaderProgram
*
* This function creates the shader program; vertex and fragment
* shaders are loaded and linked into program; final shader program
* is put into the rendering pipeline 
*
*******************************************************************/

void CreateShaderProgram()
{
    /* Allocate shader object */
    ShaderProgram = glCreateProgram();

    if (ShaderProgram == 0) 
    {
        fprintf(stderr, "Error creating shader program\n");
        exit(1);
    }

    /* Load shader code from file */
    VertexShaderString = LoadShader("shaders/gouraud.vs");
    FragmentShaderString = LoadShader("shaders/gouraud.fs");

    /* Separately add vertex and fragment shader to program */
    AddShader(ShaderProgram, VertexShaderString, GL_VERTEX_SHADER);
    AddShader(ShaderProgram, FragmentShaderString, GL_FRAGMENT_SHADER);

    GLint Success = 0;
    GLchar ErrorLog[1024];

    /* Link shader code into executable shader program */
    glLinkProgram(ShaderProgram);

    /* Check results of linking step */
    glGetProgramiv(ShaderProgram, GL_LINK_STATUS, &Success);

    if (Success == 0) 
    {
        glGetProgramInfoLog(ShaderProgram, sizeof(ErrorLog), NULL, ErrorLog);
        fprintf(stderr, "Error linking shader program: '%s'\n", ErrorLog);
        exit(1);
    }

    /* Check if shader program can be executed */ 
    glValidateProgram(ShaderProgram);
    glGetProgramiv(ShaderProgram, GL_VALIDATE_STATUS, &Success);

    if (!Success) 
    {
        glGetProgramInfoLog(ShaderProgram, sizeof(ErrorLog), NULL, ErrorLog);
        fprintf(stderr, "Invalid shader program: '%s'\n", ErrorLog);
        exit(1);
    }

    /* Put linked shader program into drawing pipeline */
    glUseProgram(ShaderProgram);
}


/******************************************************************
*
* Initialize
*
* This function is called to initialize rendering elements, setup
* vertex buffer objects, and to setup the vertex and fragment shader;
* meshes are loaded from files in OBJ format; data is copied from
* structures into vertex and index arrays
*
*******************************************************************/

void Initialize()
{   
    int i;
    
    //Create 3 meshes
    Vector color;
    color.x = 1.0; color.y = 0.5; color.z = 0.0;
    char* filename = "models/icosphere.obj";
    readMeshFile(filename, 2.0f, &VB0s[0], &NBOs[0], &CBOs[0], &IBOs[0],color);

    color.x = 0.0; color.y = 1.0; color.z = 0.5;
    readMeshFile(filename, 2.0f, &VB0s[1], &NBOs[1], &CBOs[1], &IBOs[1],color);

	
    /* Set background (clear) color to blue */ 
    glClearColor(0.0, 0.0, 0.4, 0.0);

    /* Enable depth testing */
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);    


    /* Setup shaders and shader program */
    CreateShaderProgram();  


    /* Initialize matrices */
    SetIdentityMatrix(ProjectionMatrix);
    SetIdentityMatrix(ViewMatrix);

    /* Initalize model matrices */
    for(i=0; i< nbObjects; i++)
    {
        SetIdentityMatrix(ModelMatrix[i]);
    }

    SetTranslation(7, 0, 0, Translate);

    /* Initialize animation matrices */
    SetIdentityMatrix(RotationMatrixAnimX);
    SetIdentityMatrix(RotationMatrixAnimY);
    SetIdentityMatrix(RotationMatrixAnimZ);
    SetIdentityMatrix(RotationMatrixAnim);
    
    /* Set projection transform */
    float fovy = 45.0;
    winWidth = 1000.0f;
    winHeight = 800.0f;
    float aspect = winWidth / winHeight;
    float nearPlane = 1.0; 
    float farPlane = 100.0;
    SetPerspectiveMatrix(fovy, aspect, nearPlane, farPlane, ProjectionMatrix);

    /* Set viewing transform */
    float RotationMatrix[16];
    SetRotationX(10.0, RotationMatrix);
    float camera_disp = -30.0;
    SetTranslation(0.0, -5.0, camera_disp, ViewMatrix);
    MultiplyMatrix(RotationMatrix, ViewMatrix, ViewMatrix);

}


/******************************************************************
*
* main
*
* Main function to setup GLUT, GLEW, and enter rendering loop
*
*******************************************************************/

int main(int argc, char** argv)
{
    /* Initialize GLUT; set double buffered window and RGBA color model */
    glutInit(&argc, argv);
    glutInitContextProfile( GLUT_COMPATIBILITY_PROFILE );
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(winWidth, winHeight);
    glutInitWindowPosition(200, 100);
    glutCreateWindow("CG Proseminar - Shading");

    /* Initialize GL extension wrangler */
    GLenum res = glewInit();
    if (res != GLEW_OK) 
    {
        fprintf(stderr, "Error: '%s'\n", glewGetErrorString(res));
        return 1;
    }

    /* Setup scene and rendering parameters */
    Initialize();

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

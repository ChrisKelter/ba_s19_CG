#version 330

// Based on shaders of David Oberhollenzer

// THIS IS A VERTEX SHADER

// Uniform input
uniform mat4 ProjectionMatrix;
uniform mat4 ViewMatrix;
uniform mat4 ModelMatrix;

uniform vec3 LightPosition1;
uniform vec3 LightColor1;

uniform float DiffuseFactor;
uniform float SpecularFactor;
uniform float AmbientFactor;

// Content of the vertex data
layout (location = 0) in vec3 Position;
layout (location = 1) in vec3 Color;
layout (location = 2) in vec3 Normal;
layout (location = 3) in vec2 UV;
layout (location = 4) in vec3 tangent;
layout (location = 5) in vec3 bitangent;

// Output sent to the fragment Shader
out vec3 normal, halfVector1;
out float aFactor, sFactor, dFactor;
out vec3 vColor, lightVector1, lColor1;
out vec2 UVcoords;
out mat3 TBN;
// Main function
void main()
{
    // Compute modelview matrix
    mat4 modelViewMatrix = ViewMatrix * ModelMatrix;
    mat4 modelViewProjectionMatrix = ProjectionMatrix * modelViewMatrix;
            
    // Compute a 4*4 normal matrix
    mat4 normalMatrix = transpose(inverse(modelViewMatrix));
    normal = normalize((normalMatrix * vec4(normalize(Normal), 1.0)).xyz);

    //NORMAL Mapping
    vec3 tan = normalize(mat3(normalMatrix) * tangent);
    vec3 bitan =normalize( mat3(normalMatrix) * bitangent);

    vec3 T = normalize(vec3(ModelMatrix * vec4(normalize(tangent),   0.0)));
    vec3 B = normalize(vec3(ModelMatrix * vec4(normalize(bitangent), 0.0)));
    TBN = transpose(mat3(T, B, normal));

    vec3 lightPosition1 = TBN * (ViewMatrix * vec4(LightPosition1, 1.0)).xyz;

    // Compute vertex position in Model space
    vec4 vertexPositionModelSpace =  modelViewMatrix * vec4(Position,1.0);

    // vertex to eye vector (V)
    vec3 vertexNormalized = TBN * normalize(-vertexPositionModelSpace.xyz);

    // vertex to lightsource vector (L)
    lightVector1 = normalize((lightPosition1 - TBN*vertexPositionModelSpace.xyz));
    
    // half vector (H = V + L)
    halfVector1 = normalize(lightVector1 + vertexNormalized);


    // SHADING 
    aFactor = AmbientFactor;
    sFactor = SpecularFactor;
    dFactor = DiffuseFactor;
    vColor = Color;
    lColor1 = LightColor1;

    UVcoords = UV;
    

    gl_Position =  (modelViewProjectionMatrix * vec4(Position, 1.0));
}

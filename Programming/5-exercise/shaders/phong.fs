#version 330

in vec3 normal, halfVector1;
in vec3 vColor, lightVector1, lColor1;
in float aFactor, sFactor, dFactor;

// Texture
in vec2 UVcoords;

uniform sampler2D myTextureSampler;
uniform sampler2D normalSampler;
uniform int UseTexture;

out vec4 FragColor;

void main()
{
    // normal mapping
    vec3 normal_1 = normalize((texture(normalSampler, UVcoords).xyz-0.5)*2.0);

    // Read color at UVcoords position in the texture
    vec4 TexColor = texture2D(myTextureSampler, UVcoords);

    // Ambient term 
    vec3 ambientPart = vec3(vColor * aFactor);

    // Diffuse term
    vec3 diffusePart = clamp(dot(normal_1, lightVector1), 0.0, 1.0)*lColor1;
    diffusePart *= vec3(dFactor);

    // Specular term
    vec3 specularPart = pow(clamp(dot(normal_1, halfVector1),0.0,1.0),5.0 )*lColor1;
    specularPart *= vec3(sFactor);

    // final color is the sum of 3 terms
    FragColor = 0.5*vec4(vColor*diffusePart + specularPart + ambientPart, 1.0) + 0.5*TexColor;
    // FragColor = vec4(vColor*diffusePart + specularPart + ambientPart, 1.0) + TexColor;
    // FragColor = vec4(vColor*diffusePart + specularPart + ambientPart, 1.0);

}

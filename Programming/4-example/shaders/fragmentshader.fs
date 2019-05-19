#version 330

in vec2 UVcoords;
in vec4 vColor;

uniform sampler2D myTextureSampler;
uniform int UseTexture;

out vec4 FragColor;

void main()
{
    // Read color at UVcoords position in the texture
    vec4 TexColor = texture2D(myTextureSampler, UVcoords);

    if(UseTexture == 0)
    {
        // If texture mapping disabled, return objects's color
        FragColor = vColor;
    }
    else
    {
        // If texture mapping enabled, return texture color
        FragColor = TexColor;
    }
}

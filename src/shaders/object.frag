#version 330 core
out vec4 FragColor;

in VS_OUT {
    vec3 FragPos;
    vec2 TexCoords;
    mat3 TBN;
} fs_in;

uniform sampler2D diffuseMap;
uniform sampler2D normalMap;
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform bool useNormalMap;

void main()
{
    vec3 normal = texture(normalMap, fs_in.TexCoords).rgb;
    normal = normalize(normal * 2.0 - 1.0);

    if(useNormalMap) {
        normal = normalize(fs_in.TBN * normal);
    } else {
        normal = normalize(fs_in.TBN[2]);
    }

    // Brighter ambient light to make the worm less dark
    float ambientStrength = 0.35;
    vec3 ambient = ambientStrength * vec3(1.0, 1.0, 1.0);

    // Standard diffuse lighting
    vec3 lightDir = normalize(lightPos - fs_in.FragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 diffuse = diff * vec3(1.0, 1.0, 1.0);

    // Softer specular highlight for a more natural look
    float specularStrength = 0.4;
    vec3 viewDir = normalize(viewPos - fs_in.FragPos);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 16.0);
    vec3 specular = specularStrength * spec * vec3(1.0, 1.0, 1.0);

    vec3 lighting = (ambient + diffuse + specular);
    vec3 finalColor = lighting * texture(diffuseMap, fs_in.TexCoords).rgb;
    FragColor = vec4(finalColor, 1.0);
}
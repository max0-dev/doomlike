#version 430
in vec3 outFragPos;

out vec4 FragColor;

uniform vec3 color;

void main(){
    // No normals in the vertex data: take the face normal from how the world position changes
    // across the triangle on screen. Faces at different angles get different brightness, so
    // walls, floors and ceilings can be told apart without any lighting setup.
    vec3 normal = normalize(cross(dFdx(outFragPos), dFdy(outFragPos)));
    vec3 lightDir = normalize(vec3(0.3, 1.0, 0.5));
    float shade = 0.35 + 0.65 * abs(dot(normal, lightDir));
    FragColor = vec4(color * shade, 1.0);
}

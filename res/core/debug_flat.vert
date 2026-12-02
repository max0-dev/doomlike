#version 430
// Position-only vertices (vec3, location 0), e.g. a mesh without normals or UVs yet.
layout (location = 0) in vec3 aPos;

out vec3 outFragPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;

void main(){
    vec4 worldPos = model * vec4(aPos, 1.0);
    outFragPos = worldPos.xyz;
    gl_Position = proj * view * worldPos;
}

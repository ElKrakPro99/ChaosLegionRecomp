#version 330 core
// PS temporal: base texture × diffuse color.
// Será reemplazado por ps_02.frag (chrome simple) cuando el modelo
// tenga UVs de env map correctas.

uniform sampler2D uTex0;

in vec4 oD0;
in vec2 oT0;

out vec4 fragColor;

void main() {
    vec4 c = texture(uTex0, oT0);
    fragColor = c * oD0;
}
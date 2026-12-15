#version 330 core
uniform samplerCube uEnvCube;
uniform vec4 uLightColor;

in vec4 oD0;
in vec2 oT0;
in vec3 vNormal;
in vec3 vLightDir;

out vec4 fragColor;

void main() {
    vec3 N = normalize(vNormal);
    vec3 env = texture(uEnvCube, N).rgb;
    fragColor.rgb = env * uLightColor.rgb * oD0.rgb;
    fragColor.a   = oD0.a;
}
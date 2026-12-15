// ps_00.frag CORRECTO (con vs_06)
#version 330 core
uniform sampler2D uTex0;   // textura base (si se usa)
in vec4 oD0;        // diffuse color (viene del VS)
in vec3 vNormal;    // normal (OT0 del VS original)
in vec3 vLightDir;  // light dir (OT1 del VS original)
in vec2 oT2;        // UV base (OT2 del VS original)

out vec4 fragColor;

void main() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(vLightDir);

    float d = clamp(dot(N, L), 0.0, 1.0);
    float f = pow(d, 16.0);  // x^16

    fragColor.rgb = vec3(f) * oD0.rgb;
    fragColor.a   = oD0.a;
}
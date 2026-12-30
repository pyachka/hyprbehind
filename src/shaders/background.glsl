uniform WALL wall;
uniform vec4 layer;
uniform vec2 look;

void main() {
    vec2 p = gl_FragCoord.xy;
    vec3 c = vec3(0.);
    if (look.y < .5) {
        c = texture(wall, (p - layer.xy) / layer.zw).rgb;
    } else {
        for (int i = 0; i < 32; i++) {
            float r = sqrt((float(i) + .5) / 32.) * look.y, a = float(i) * 2.39996;
            c += texture(wall, clamp((p + vec2(cos(a), sin(a)) * r - layer.xy) / layer.zw, 0., 1.)).rgb;
        }
        c /= 32.;
    }
    color = vec4(c * (1. - look.x), 1.);
}

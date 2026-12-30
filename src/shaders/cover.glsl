uniform sampler2D back;
uniform float full;

void main() {
    vec2 p = gl_FragCoord.xy;
    float dist = abs(p.x - slit.x) - slit.y;
    if (style.x != 0. || style.y != 0.) {
        float edge = (p.x - slit.x) * style.x - style.z;
        dist = max(edge, sweepDistance(p, vec4(slit.xy, bounds), style));
    }

    float deep = max(-dist, 0.);
    if (bounds.x > .5)
        deep = min(deep, max(0., p.y - bounds.x));
    if (bounds.y < canvas.y - .5)
        deep = min(deep, max(0., bounds.y - p.y));

    float room = smoothstep(0., 60., slit.y) * slit.z;
    float shadow = (.62 * exp(-deep / 9.) + .30 * exp(-deep / 34.)) * room;
    float shut = clamp(.5 + dist, 0., 1.) * full;
    color = mix(vec4(0., 0., 0., shadow) * step(dist, .5), vec4(texelFetch(back, ivec2(p), 0).rgb, 1.), shut);
}

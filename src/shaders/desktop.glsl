uniform sampler2D back;
uniform int count;
uniform vec4 cuts[16];
uniform vec4 styles[16];

void main() {
    vec2 p = gl_FragCoord.xy;
    float nearest = 1.e9, open = 0., shade = 0.;
    vec2 from = vec2(-1.e9), to = vec2(1.e9), right = vec2(0.), left = vec2(0.);

    for (int i = 0; i < count; ++i) {
        vec4 r = cuts[i], dir = styles[i];
        if (r.y <= 0.)
            continue;

        bool split = dir.x == 0. && dir.y == 0.;
        bool corner = dir.x != 0. && dir.y != 0.;
        int axis = dir.x == 0. && dir.y != 0. ? 1 : 0;
        if (axis == 1 ? p.x < r.x - dir.z || p.x >= r.x + dir.z : p.y < r.z || p.y >= r.w)
            continue;

        float tall = max(1., r.w - r.z), t = r.y / max(1., dir.z);
        float a, b, backward = 0., forward = 0.;
        if (split) {
            a = r.x - r.y;
            b = r.x + r.y;
            backward = forward = r.y;
        } else {
            float e = axis == 1 ? t * tall : 2. * r.y;
            if (corner)
                e = clamp(t * (2. * dir.z + tall) - (dir.y > 0. ? p.y - r.z : r.w - p.y), 0., 2. * dir.z);
            float first = axis == 1 ? r.z : r.x - dir.z;
            float last = axis == 1 ? r.w : r.x + dir.z;
            if (dir[axis] > 0.) {
                a = first;
                b = first + e;
                forward = e;
            } else {
                a = last - e;
                b = last;
                backward = e;
            }
        }

        float pos = p[axis];
        float dist = corner ? max(sweepDistance(p, r, dir), abs(p.x - r.x) - dir.z) : max(a - pos, pos - b);
        if (dist < nearest) {
            nearest = dist;
            open = r.y;
            shade = dir.w;
        }

        bool after = pos >= b || (pos > a && (split ? pos >= r.x : forward > 0.));
        if (after) {
            if (b >= from[axis]) {
                from[axis] = b;
                right[axis] = forward;
            }
        } else if (a <= to[axis]) {
            to[axis] = a;
            left[axis] = backward;
        }
    }

    vec2 q = clamp(p - floor(right - left + .5), vec2(.5), canvas - .5);
    vec3 c = texelFetch(back, ivec2(q), 0).rgb;
    float strength = smoothstep(0., 24., open) * shade;
    c *= 1. - .30 * strength * exp(-max(nearest, 0.) / 26.);
    float keep = 1. - clamp(.5 - nearest, 0., 1.);
    color = vec4(c * keep, keep);
}

R"GLSL(
uniform vec4 projection;
uniform vec3 bubble;     // Centre in projected ground metres and the vertical tilt.
uniform vec2 bubbleSize; // Clear radius and outer radius.
uniform float dim;
uniform vec3 footprint; // Depth, bubble opening and sprite switch.
uniform float cutaway;
uniform vec4 turned; // Cosine, sine and half sizes. Zero size means a straight box.
// Local sprite coordinates in projected ground metres. Open runs from solid 0 to clear 1.
vec4 column(vec2 local, float open) {
    float width = projection.z, height = projection.w, depth = footprint.x;
    float side = min(local.x, width - local.x);
    float bottom = height - local.y;
    float rim = min(side, min(local.y, bottom));
    vec3 color = vec3(107.,117.,119.);
    if (local.x < .086) color = vec3(133.,143.,143.);
    if (width-local.x < .093) color = vec3(75.,84.,86.);
    if (bottom < .29) color = vec3(204.,155.,78.);
    if (bottom < .22) color = vec3(61.,71.,75.);
    if (local.y < depth) {
        color = vec3(169.,179.,179.);
        if (side > .07 && local.y > .11 && local.y < depth-.11)
            color = vec3(143.,154.,155.);
    }
    if (rim < .026 || abs(local.y-depth) < .024) color = vec3(34.,41.,44.);
    float alpha = mix(1., .07 + .2 * (1. - smoothstep(.012,.035,rim)), open);
    vec4 surface = vec4(color/255.,1.);
    if (footprint.z > .5) surface = texture2D(texture0,fragTexCoord);
    return vec4(surface.rgb*dim,alpha*surface.a);
}
// Extruded box at any angle: q is the pixel on the ground, relative to the centre.
vec4 prism(vec2 local, float open) {
    float rise = projection.w - footprint.x;
    vec2 q = local - vec2(projection.z * .5, rise + footprint.x * .5);
    vec2 u = turned.xy, v = vec2(-u.y, u.x), size = turned.zw;
    vec2 p = vec2(dot(q,u), dot(q,v)), up = vec2(u.y, v.y); // Screen-down in object axes.
    vec2 low = size + max(vec2(0.), rise * up) + p, high = size + max(vec2(0.), -rise * up) - p;
    float rim = min(projection.z * .5 - abs(q.x), min(min(low.x,low.y), min(high.x,high.y)));
    float pixel = fwidth(local.x);
    float cover = smoothstep(0., 1.5 * pixel, rim);
    if (footprint.z > .5) {
        vec4 image = texture2D(texture0,fragTexCoord);
        return vec4(image.rgb * dim, image.a * mix(1.,.07,open));
    }
    vec2 lid = size - abs(p + rise * up);
    float top = min(lid.x, lid.y);
    // Height where the pixel meets each front face. The nearer one is drawn.
    vec2 way = vec2(up.x < 0. ? -1. : 1., up.y < 0. ? -1. : 1.);
    vec2 face = (size * way - p) / (way * max(abs(up), vec2(.0001))) ;
    bool first = face.x < face.y;
    float height = first ? face.x : face.y;
    float slope = first ? u.x * way.x : v.x * way.y;
    vec3 color = vec3(104.,113.,115.) * (1. - .28 * slope);
    if (height < .29) color = vec3(204.,155.,78.);
    if (height < .22) color = vec3(61.,71.,75.);
    if (top > 0.) color = top > .09 ? vec3(143.,154.,155.) : vec3(169.,179.,179.);
    float line = max(1. - smoothstep(.02, .02 + pixel, abs(top)), 1. - smoothstep(.026, .026 + pixel, rim));
    color = mix(color, vec3(34.,41.,44.), line);
    float alpha = cover * mix(1., .07 + .2 * (1. - smoothstep(.012,.035,rim)), open);
    return vec4(color / 255. * dim, alpha);
}
void main() {
    vec2 local = fragTexCoord * projection.zw;
    vec2 q = local - vec2(projection.z * .5, projection.w - footprint.x * .5);
    vec2 size = projection.zw * .5;
    size.y = footprint.x * .5;
    if (turned.z > 0.) {
        q = vec2(dot(q, turned.xy), dot(q, vec2(-turned.y, turned.x)));
        size = turned.zw;
    }
    vec2 inside = size - abs(q);
    float base = smoothstep(0., .015, min(inside.x, inside.y));
    vec2 spot = projection.xy + local;
    float away = length((spot - bubble.xy) * vec2(1., bubble.z));
    float open = footprint.y * (1. - smoothstep(bubbleSize.x, bubbleSize.y, away));
    // The part above the base also clears where it covers visible floor. The bubble only adds
    // to it: approaching an object must never make a clear part solid again. The base stays
    // solid: the floor under it was never seen, and the body is drawn over it anyway.
    float clear = (1. - base) * max(open, cutaway * visibility(spot));
    gl_FragColor = turned.z > 0. ? prism(local, clear) : column(local, clear);
}
)GLSL"

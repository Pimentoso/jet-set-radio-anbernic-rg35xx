/* KNULLI draws at the original 4:3 aspect. Resolve sampling once for
   each input draw, before depth sorting splits it into separate runs. */
static GLuint samplers[2][3][3];
static const struct rdraw *bound;

static void prepare_state(void)
{
    bound = NULL;
    glUniform1f(u_squeeze, 1.0f);
    glUniform1f(u_anchor, scr_w * 0.5f);
    glUniform1f(u_alpha_ref, (float)render_alpha_ref);
    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_DEPTH_TEST);
    for (unsigned i = 0; i < ndraws; i++) {
        struct rdraw *d = draws + i;
        int u = 1, v = 1;
        for (unsigned j = d->first; j < d->first + d->count && (u || v); j++) {
            if (verts[j].u < -0.0001f || verts[j].u > 1.0001f) u = 0;
            if (verts[j].v < -0.0001f || verts[j].v > 1.0001f) v = 0;
        }
        d->clamp_u |= u;
        d->clamp_v |= v;
        if (d->clamp_u) d->flip_u = 0;
        if (d->clamp_v) d->flip_v = 0;
    }
}

static GLuint sampler_for(const struct rdraw *d)
{
    unsigned u = d->clamp_u ? 2 : d->flip_u;
    unsigned v = d->clamp_v ? 2 : d->flip_v;
    GLuint *s = &samplers[!!d->filter][u][v];
    if (!*s) {
        static const GLenum wrap[] = {GL_REPEAT, GL_MIRRORED_REPEAT, GL_CLAMP_TO_EDGE};
        GLint filter = d->filter ? GL_LINEAR : GL_NEAREST;
        glGenSamplers(1, s);
        glSamplerParameteri(*s, GL_TEXTURE_MIN_FILTER, filter);
        glSamplerParameteri(*s, GL_TEXTURE_MAG_FILTER, filter);
        glSamplerParameteri(*s, GL_TEXTURE_WRAP_S, wrap[u]);
        glSamplerParameteri(*s, GL_TEXTURE_WRAP_T, wrap[v]);
    }
    return *s;
}

static void bind_state(const struct rdraw *d)
{
    static const GLenum func[] = {GL_NEVER, GL_LESS, GL_EQUAL, GL_LEQUAL, GL_GREATER, GL_NOTEQUAL, GL_GEQUAL, GL_ALWAYS};
    const struct rdraw *p = bound;
    if (p == d) return;
    if (!p || d->texture != p->texture)
        glBindTexture(GL_TEXTURE_2D, d->texture ? d->texture : white);
    GLuint s = sampler_for(d);
    if (!p || sampler_for(p) != s) glBindSampler(0, s);
    if (!p || d->blend != p->blend) {
        if (d->blend == 2) glEnable(GL_BLEND);
        else glDisable(GL_BLEND);
        glUniform1i(u_alpha_test, d->blend == 1);
    }
    if (d->blend == 2 && (!p || p->blend != 2 || d->src != p->src || d->dst != p->dst))
        glBlendFunc(src_factor[d->src & 7], dst_factor[d->dst & 7]);
    if (!p || p->clip_mode != d->clip_mode) glUniform1i(u_clip_mode, d->clip_mode);
    if (d->clip_mode && (!p || !p->clip_mode || memcmp(d->tile, p->tile, 4)))
        glUniform4f(u_clip_rect, 32 * d->tile[0], 32 * d->tile[1], 32 * (d->tile[2] + 1), 32 * (d->tile[3] + 1));
    if (!p || p->shade != d->shade) glUniform1i(u_shade, d->shade);
    if (!p || p->textured != d->textured) glUniform1i(u_textured, d->textured);
    if (!p || p->ignore_tex_alpha != d->ignore_tex_alpha) glUniform1i(u_ignore_tex_alpha, d->ignore_tex_alpha);
    if (!p || p->depth_func != d->depth_func) glDepthFunc(func[d->depth_func & 7]);
    if (!p || p->depth_write != d->depth_write) glDepthMask(d->depth_write ? GL_TRUE : GL_FALSE);
    bound = d;
}

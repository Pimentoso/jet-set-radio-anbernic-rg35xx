/* Included by draw.c after the translucent polygons have been defined.
   Materialize the sorted order as indices. A draw can now cover polygons
   that were far apart in the original vertex stream. */
static void draw_sorted(unsigned n)
{
    static GLuint buffer;
    static uint32_t *order;
    if (!n) return;
    if (!buffer) {
        glGenBuffers(1, &buffer);
        order = malloc(MAX_VERTS * sizeof *order);
        if (!order) abort();
    }
    unsigned count = 0;
    for (unsigned i = 0; i < n; i++) {
        const struct tpoly *p = &tpolys[i];
        for (unsigned j = 0; j < p->count; j++)
            order[count++] = p->first + j;
    }
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, count * sizeof *order, order, GL_STREAM_DRAW);
    unsigned first = 0;
    for (unsigned i = 0; i < n;) {
        unsigned draw = tpolys[i].draw;
        unsigned total = 0;
        do {
            total += tpolys[i++].count;
        } while (i < n && (tpolys[i].draw == draw ||
                 !memcmp(&draws[draw].texture, &draws[tpolys[i].draw].texture,
                         sizeof(struct rdraw) - offsetof(struct rdraw, texture))));
        bind_state(&draws[draw]);
#ifdef PORT_TIMING
        timing.draws++;
#endif
        glDrawElements(GL_TRIANGLES, total, GL_UNSIGNED_INT, (void *)((uintptr_t)first * sizeof *order));
        first += total;
    }
}

/* HarfBuzz bridge for the Python 2 Ren'Py port. Limit shaping to runs that
 * need it, preserving the old kerning and metrics of Latin and CJK text. */
#pragma once

#include <hb-ft.h>

static PyObject *rata_shape_run(FT_Face face, PyObject *text, int flags)
{
    const Py_ssize_t n = PyUnicode_GET_SIZE(text);
    const Py_UNICODE *s = PyUnicode_AS_UNICODE(text);
    Py_ssize_t i;
    for (i = 0; i < n; ++i) {
        if ((s[i] >= 0x0590 && s[i] <= 0x097f) || (s[i] >= 0x0e00 && s[i] <= 0x0e7f))
            break;
    }
    if (i < n) {
        hb_font_t *font = hb_ft_font_create(face, NULL);
        hb_buffer_t *buf = hb_buffer_create();
        hb_ft_font_set_load_flags(font, flags);
        if (sizeof(*s) == 2)
            hb_buffer_add_utf16(buf, (const uint16_t *)s, (int)n, 0, (int)n);
        else
            hb_buffer_add_utf32(buf, (const uint32_t *)s, (int)n, 0, (int)n);
        /* Layout.rtl_paragraph has already put the run in visual order. */
        hb_buffer_set_direction(buf, HB_DIRECTION_LTR);
        hb_buffer_guess_segment_properties(buf);
        hb_buffer_set_cluster_level(buf, HB_BUFFER_CLUSTER_LEVEL_MONOTONE_CHARACTERS);
        hb_shape(font, buf, NULL, 0);
        unsigned int count = 0;
        const hb_glyph_info_t *glyphs = hb_buffer_get_glyph_infos(buf, &count);
        const hb_glyph_position_t *positions = hb_buffer_get_glyph_positions(buf, NULL);
        PyObject *result = PyList_New(count);
        for (i = 0; result && i < count; ++i) {
            PyObject *entry = Py_BuildValue("(IIiii)", glyphs[i].cluster, glyphs[i].codepoint,
                positions[i].x_advance, positions[i].x_offset, positions[i].y_offset);
            if (!entry) {
                Py_CLEAR(result);
                break;
            }
            PyList_SET_ITEM(result, i, entry);
        }
        hb_buffer_destroy(buf);
        hb_font_destroy(font);
        return result;
    }
    Py_RETURN_NONE;
}

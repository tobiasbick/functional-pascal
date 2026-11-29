// [Documentation](../../../../docs/ui/gui/charts/README.md)
/* Strict widget parity against the pinned CUI implementation, including input. */
#include "../fpas_cui.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { cui_ctx *ui; cui_sw_renderer *sw; unsigned char *pixels; } sample;
static int failures, comparisons;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); failures++; } } while (0)
static sample create(int width, bool dark) {
    sample s = {0};
    s.sw = cui_sw_create(); s.ui = cui_create(&(cui_ctx_desc){.renderer = cui_sw_iface(s.sw)});
    cui_set_viewport(s.ui, width, 400, 1); cui_set_reduced_motion(s.ui, true);
    cui_set_theme(s.ui, dark ? CUI_THEME_DARK : CUI_THEME_LIGHT);
    cui_input_mouse_leave(s.ui); s.pixels = malloc((size_t)width * 400 * 4);
    return s;
}
static void destroy(sample s) { free(s.pixels); cui_destroy(s.ui); cui_sw_destroy(s.sw); }

static int draw(sample *s, bool adapter, int kind, int width, bool gray) {
    float a[] = {18,22,21,27,31,29}, b[] = {12,13,15,14}, shares[] = {46,27,17,10};
    const char *labels[] = {"Jan","Feb","Mar","Apr","May","Jun"};
    const char *names[] = {"Windows","macOS","Linux","Other"};
    cui_series series[] = {{"Revenue",a,6,CUI_COLOR_SERIES(3)},{"Costs",b,4,{0}}};
    fpas_chart_series bridge[] = {{"Revenue",a,6,4,0},{"Costs",b,4,0,0}};
    cui_chart_annotation annotations[] = {{.kind=CUI_ANNOTATION_Y,.y=20,.label="Target",.detail="Threshold",.accent=true},
        {.kind=CUI_ANNOTATION_POINT,.x=2,.y=21,.label="Point"}};
    fpas_chart_annotation ba[] = {{1,0,20,"Target","Threshold",1},{2,2,21,"Point",NULL,0}};
    cui_chart_opts o = {.labels=labels,.label_count=6,.height=220,.format="$%.0fk"};
    fpas_chart_options bo = {.width_kind=1,.labels=labels,.label_count=6,.height=220,.format="$%.0fk"};
    int shown = -1, node; unsigned int key;
    cui_begin_frame(s->ui,.04f);
    cui_column(s->ui,.pad=16,.gap=12) {
        switch(kind) {
        case 0: case 1: case 2: case 3:
            if (kind==1) { o.area=true; o.smooth=true; bo.flags=1|16; }
            if (kind==2) { o.dither=true; o.stacked=true; o.smooth=true; bo.flags=32|8|16; }
            if (kind==3) { o.min=0;o.max=50;o.no_grid=true;o.no_legend=true;
                o.annotations=annotations;o.annotation_count=2;
                bo.minimum=0;bo.maximum=50;bo.flags=2|4;bo.annotations=ba;bo.annotation_count=2; }
            if (adapter) fpas_cui_line_chart(s->ui,"line",bridge,2,&bo);
            else cui_line_chart_ex(s->ui,"line",series,2,&o);
            break;
        case 4: case 5:
            o.stacked=kind==5; bo.flags=kind==5?8:0;
            o.x_min = bo.x_minimum = 100;
            o.x_max = bo.x_maximum = 200;
            annotations[1].x = ba[1].x = 140;
            annotations[1].color = CUI_COLOR_SUCCESS;
            ba[1].palette = -CUI_TOKEN_SUCCESS - 1;
            series[1].color = CUI_COLOR_WARNING;
            bridge[1].palette = -CUI_TOKEN_WARNING - 1;
            o.annotations = annotations; o.annotation_count = 2;
            bo.annotations = ba; bo.annotation_count = 2;
            if (adapter) fpas_cui_bar_chart(s->ui,"bar",bridge,2,&bo);
            else cui_bar_chart_ex(s->ui,"bar",series,2,&o);
            break;
        case 6: case 10:
            o=(cui_chart_opts){.height=180,.format="%.0f%%"};
            bo=(fpas_chart_options){.height=180,.format="%.0f%%",.labels=names,.label_count=4};
            if (kind == 10) {
                o.width = CUI_PX(210);
                o.no_legend = true;
                o.format = "%+6.2e";
                bo.width_kind = 2;
                bo.width = 210;
                bo.flags = 4;
                bo.format = o.format;
            }
            if (adapter) fpas_cui_donut_chart(s->ui,"donut",shares,4,&bo);
            else cui_donut_chart_ex(s->ui,"donut",shares,names,4,&o);
            break;
        case 7:
            if (adapter) fpas_cui_gauge(s->ui,"gauge","CPU ### literal",.42f,130);
            else cui_gauge(s->ui,"CPU ### literal",.42f,130);
            break;
        case 8: {
            cui_meter_part parts[]={{"Photos",81},{"Video",58},{"Apps",41},{"Docs",32}};
            fpas_meter_part bp[]={{"Photos",81},{"Video",58},{"Apps",41},{"Docs",32}};
            cui_pattern_meter_opts po={.total=256,.label="Storage",.unit="GB",.grayscale=gray};
            fpas_meter_options bpo={.total=256,.label="Storage",.unit="GB",.flags=gray?1:0,.width_kind=1};
            if (adapter) shown=fpas_cui_pattern_meter(s->ui,"storage",bp,4,&bpo,1,0,&node,&key);
            else shown=cui_pattern_meter_ex(s->ui,"storage",parts,4,&po);
            break;
        }
        case 9:
            if (adapter) fpas_cui_line_chart(s->ui,"empty",NULL,0,&bo);
            else cui_line_chart_ex(s->ui,"empty",NULL,0,&o);
            break;
        }
    }
    /* Destroy caller storage before CUI lays out and paints the frame. */
    memset(a,0,sizeof a); memset(b,0,sizeof b); memset(shares,0,sizeof shares);
    cui_end_frame(s->ui);
    cui_sw_render(s->sw,cui_get_draw_data(s->ui),s->pixels,width,400,width*4,CUI_SW_RGBA);
    return shown;
}
static void line_single_sample_hover(void) {
    enum { WIDTH = 450, Y = 65 };
    sample s = create(WIDTH, false);
    const float values[] = { 20 };
    const char *labels[] = { "One" };
    const fpas_chart_series series = { "Sample", values, 1, 0, 0 };
    const fpas_chart_options options = {
        .minimum = 0, .maximum = 100, .labels = labels, .label_count = 1, .height = 130
    };
    unsigned char rest[WIDTH * 4];
    for (int hover = 0; hover < 2; ++hover) {
        int node = -1;
        if (hover) cui_input_mouse_move(s.ui, 170, 100);
        cui_begin_frame(s.ui, .016f);
        cui_column(s.ui, .pad = 48) {
            node = fpas_cui_line_chart(s.ui, "single", &series, 1, &options);
        }
        cui_end_frame(s.ui);
        CHECK((fpas_cui_hovered(s.ui, node) != 0) == (hover != 0));
        cui_sw_render(s.sw, cui_get_draw_data(s.ui), s.pixels, WIDTH, 400, WIDTH * 4, CUI_SW_RGBA);
        const unsigned char *row = s.pixels + Y * WIDTH * 4;
        if (!hover) memcpy(rest, row, sizeof rest);
        else {
            int changed = 0;
            for (int x = 0; x < WIDTH; ++x) {
                if (memcmp(rest + 4 * x, row + 4 * x, 4) == 0) continue;
                changed++;
                CHECK(x >= 48 && x < 120);
            }
            CHECK(changed > 0 && changed <= 2);
        }
    }
    destroy(s);
}

/* Count the vertices of a line chart over the values, and those with a non-finite position. */
static int range_vertices(const float *values, int count, int *invalid) {
    sample s = create(600, false);
    cui_series series = {"Range", (float *)values, count, {0}};
    cui_begin_frame(s.ui, .04f);
    cui_line_chart_ex(s.ui, "range", &series, 1, NULL);
    cui_end_frame(s.ui);
    const cui_draw_data *draw = cui_get_draw_data(s.ui);
    *invalid = 0;
    for (int i = 0; i < draw->vertex_count; ++i)
        if (!isfinite(draw->vertices[i].x) || !isfinite(draw->vertices[i].y)) ++*invalid;
    const int total = draw->vertex_count;
    destroy(s);
    return total;
}

/* Large constant ranges and ranges narrower than a float resolves draw finite geometry. */
static void range_regression(void) {
    const float constant[] = {1e10f, 1e10f, 1e10f}, narrow[] = {1e10f, 10000001024.0f, 1e10f};
    int invalid;
    CHECK(range_vertices(constant, 3, &invalid) > 0 && invalid == 0);
    CHECK(range_vertices(narrow, 3, &invalid) > 0 && invalid == 0);
    /* CUI-178: a span that overflows float produces NaN geometry. Do not rasterize it. */
    const float overflow[] = {-3e38f, 3e38f, 0};
    CHECK(range_vertices(overflow, 3, &invalid) > 0 && invalid > 0);
}

static void pattern_meter_retirement(void) {
    sample s = create(600, false);
    const fpas_meter_part parts[] = {{"Photos", 81}, {"Apps", 41}};
    const fpas_meter_options options = {.total = 256, .label = "Storage", .unit = "GB"};
    int node;
    unsigned int key;

    cui_begin_frame(s.ui, .04f);
    fpas_cui_pattern_meter(s.ui, "storage", parts, 2, &options, 1, 1, &node, &key);
    CHECK(fpas_cui_focus_key(s.ui, key));
    cui_end_frame(s.ui);

    fpas_cui_forget(s.ui, key);
    cui_begin_frame(s.ui, .04f);
    fpas_cui_pattern_meter(s.ui, "storage", parts, 2, &options, 1, 0, &node, &key);
    CHECK(!fpas_cui_focus_key(s.ui, key));
    cui_end_frame(s.ui);
    destroy(s);
}

int main(void) {
    line_single_sample_hover();
    range_regression();
    pattern_meter_retirement();
    for(int dark=0;dark<2;dark++) for(int compact=0;compact<2;compact++) for(int kind=0;kind<11;kind++) {
        int width=compact?300:700; sample reference=create(width,dark), actual=create(width,dark);
        for(int frame=0;frame<8;frame++) {
            if(frame==3) {
                cui_rect r = cui_get_rect(reference.ui, cui_make_id(reference.ui,"storage") ^ 0x9E7E5u);
                float x = kind==8 ? r.x+12 : kind==6 ? 190 : 130;
                float y = kind==8 ? r.y+r.h/2 : 130;
                cui_input_mouse_move(reference.ui,x,y);cui_input_mouse_move(actual.ui,x,y);
            }
            if(frame==5) {
                cui_input_mouse_leave(reference.ui);cui_input_mouse_leave(actual.ui);
            }
            if(kind==8 && frame>=5) {
                cui_key key=frame==5?CUI_KEY_TAB:frame==6?CUI_KEY_RIGHT:CUI_KEY_END;
                cui_input_key(reference.ui,key,true,0);cui_input_key(reference.ui,key,false,0);
                cui_input_key(actual.ui,key,true,0);cui_input_key(actual.ui,key,false,0);
            }
            int a=draw(&reference,false,kind,width,frame>=6), b=draw(&actual,true,kind,width,frame>=6);
            CHECK(a==b);
            if(kind==8 && frame==3) CHECK(a==0);
            if(kind==8 && frame==7) CHECK(a==3);
            if(memcmp(reference.pixels,actual.pixels,(size_t)width*400*4)) {
                fprintf(stderr,"parity dark=%d width=%d kind=%d frame=%d\n",dark,width,kind,frame); failures++;
            }
            comparisons++;
        }
        destroy(reference);destroy(actual);
    }
    printf("%d strict chart pixel comparisons, %d failures\n",comparisons,failures);
    return failures?1:0;
}

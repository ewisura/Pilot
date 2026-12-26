/* Host test. Run from modules/menu_ui with
 * cc -rdynamic -I. -I../../patch -I../../sdk tests/language_de.c -ldl -pthread -o /tmp/menu_lang && /tmp/menu_lang
 */
#include "../pilot_menu_ui.c"
#include <assert.h>
#include "../../grid/pilot_grid.h"
#include "../../grid/localization.h"
#include "../../utils/localization.h"

static char config[32] = "lang=en\n";
static PilotStatus save(const PilotFileApi *file, const char *path, const char *value)
{
    (void)file;
    assert(!strcmp(path, "config.txt"));
    snprintf(config, sizeof(config), "%s", value);
    return PILOT_STATUS_OK;
}

static PilotStatus read_config(const PilotFileApi *file, const char *path, char *buf, size_t cap)
{
    (void)file;
    assert(!strcmp(path, "config.txt"));
    snprintf(buf, cap, "%s", config);
    return PILOT_STATUS_OK;
}

int main(void)
{
    const PilotFileApi file = {.read = read_config, .write = save};
    const PilotApi api = {.file = &file};
    reg_load_lang_config(&api, "pilot_menu_ui");
    refresh_all_ui_language();
    assert(pilot_ui_register_menu_v2("pilot_menu_ui.so", &k_menu_ui_spec) == PILOT_STATUS_OK);
    PilotUiOption *opt = &g_menu_ui_options[0];
    assert(opt->choice_count == 3 && !strcmp(opt->choices[2], "Deutsch"));
    const char *labels[] = {"Language", "语言", "Sprache"};
    const char *captions[] = {"EN", "ZH", "DE"};
    int sequence[] = {1, 2, 0, 2};
    PilotUiResolvedOptionText text;
    for (size_t i = 0; i < 4; ++i) {
        int id = sequence[i];
        opt->value = id;
        opt->on_change(opt, NULL);
        assert((int)g_menu_lang == id && reg_get_language() == id);
        const char *grid_labels[] = {"Composition Guide", "构图网格", "Gitternetz"};
        assert(!strcmp(grid_ui_str()->opt_mode, grid_labels[id]));
        assert(!strcmp(reg_get_language_code(), k_pilot_lang_codes[id]));
        assert(reg_resolve_option_text("pilot_menu_ui.so", NULL, 0, 0, opt, &text) == PILOT_STATUS_OK);
        assert(!strcmp(text.label, labels[id]));
        char caption[PILOT_FN_CAPTION_MAX + 1];
        assert(pilot_fn_caption(caption, opt) && !strcmp(caption, captions[id]));
    }
    assert(!strcmp(config, "lang=de\n"));
    g_reg_lang = PILOT_UI_LANG_EN;
    reg_load_lang_config(&api, "pilot_menu_ui");
    assert(reg_get_language() == PILOT_UI_LANG_DE);
    assert(!strcmp(ui_str()->next_page, "Nächste Seite"));
    assert(reg_set_language(3, 0, NULL) == PILOT_STATUS_INVALID_ARGUMENT);
    PilotUiOption grid[] = {
        {.kind = PILOT_UI_OPT_ENUM, .label = "Composition Guide",
         .choices = k_grid_mode_choices_en, .choice_count = GRID_MODE_COUNT},
        {.kind = PILOT_UI_OPT_ENUM, .label = "Guide Opacity",
         .choices = k_grid_alpha_choices_en, .choice_count = GRID_ALPHA_COUNT},
    };
    PilotUiMenuSpec grid_spec = {
        .struct_size = sizeof(grid_spec), .langs = k_grid_langs,
        .lang_count = sizeof(k_grid_langs) / sizeof(k_grid_langs[0]),
        .options = grid, .option_count = 2,
    };
    assert(reg_register_menu("pilot_grid.so", &grid_spec) == PILOT_STATUS_OK);
    assert(reg_resolve_option_text("pilot_grid.so", NULL, 0, 1, &grid[1], &text) == PILOT_STATUS_OK);
    assert(!strcmp(text.label, "Deckkraft") && !strcmp(text.choices[2], "75%"));
    assert(reg_resolve_option_text("pilot_grid.so", NULL, 0, 0, &grid[0], &text) == PILOT_STATUS_OK);
    assert(!strcmp(text.label, "Gitternetz"));
    assert(!strcmp(text.choices[GRID_MODE_GOLDEN], "Goldener Schnitt"));
    assert(!strcmp(text.choices[GRID_MODE_CENTER_CROSS], "Mittelkreuz"));
    PilotUiOption old = {.kind = PILOT_UI_OPT_SUBMENU, .label = "示波器"};
    assert(!strcmp(pilot_legacy_option_text("pilot_canvas.so", &old).label, "Signalmonitor"));
    PilotUiOption focus = {.kind = PILOT_UI_OPT_ENUM, .label = "Focus Distance",
                           .choices = k_canvas_strings[0].onoff_choices, .choice_count = 2};
    assert(reg_resolve_option_text("pilot_canvas.so", NULL, 0, 0, &focus, &text) == PILOT_STATUS_OK);
    assert(!strcmp(text.label, "Fokusentfernung") && !strcmp(text.choices[1], "Ein"));
    assert(!strcmp(utils_ui_str()->toast_ftp_off, "FTP: Aus"));
    assert(!strcmp(canvas_ui_str()->size_choices[2], "Groß"));
    PilotUiOption dsq = {.kind = PILOT_UI_OPT_ENUM, .label = "De-Squeeze",
                         .choices = k_dsq_strings[PILOT_UI_LANG_EN].mode_names, .choice_count = 8};
    assert(reg_resolve_option_text("pilot_desqueeze.so", NULL, 0, 0, &dsq, &text) == PILOT_STATUS_OK);
    assert(!strcmp(text.label, "Entzerrung") && !strcmp(text.choices[6], "2,0x (Beschnitt)"));
    assert(!strcmp(dsq_ui_str()->opt_evf, "Sucher (EVF)"));
    PilotUiOption lens = {.label = "Monitor (LCD)"};
    assert(!strcmp(pilot_legacy_option_text("pilot_desqueeze.so", &lens).label, "Monitor (LCD)"));
    PilotUiOptionText en = {.label = "English"}, de = {0};
    PilotUiLangTexts langs[] = {{"de", &de, 1}, {"en", &en, 1}};
    PilotUiMenuSpec spec = {.struct_size = sizeof(spec), .langs = langs, .lang_count = 2,
                            .options = &old, .option_count = 1};
    assert(reg_register_menu("test", &spec) == PILOT_STATUS_OK);
    assert(reg_resolve_option_text("test", NULL, 0, 0, &old, &text) == PILOT_STATUS_OK);
    assert(!strcmp(text.label, "English"));
    puts("MenuUI language tests passed");
}

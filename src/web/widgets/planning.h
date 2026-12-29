// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

#ifndef FPAS_WEB_PLANNING_H
#define FPAS_WEB_PLANNING_H

_Static_assert(sizeof(cui_month_event) == 40 && offsetof(cui_month_opts, movable) == 40, "month layout");
_Static_assert(sizeof(cui_cal_event) == 24 && offsetof(cui_week_opts, read_only) == 24, "week layout");
_Static_assert(sizeof(cui_gantt_task) == 36 && offsetof(cui_gantt_opts, read_only) == 24, "task layout");

// Keep the calendar's keyboard cursor in sync with a direct selection. Day
// is counted from 1970-01-01. Use the same result as clicking a day in ui.
void web_pick_day(cui_ctx *ui, cui_id id, int day, cui_date *month, const cui_month_opts *opts,
                  cui_month_result *result) {
    if (!month || !opts || !opts->selected || !result || cui_is_disabled(ui) || cui__keys_covered(ui)) return;
    if (day < -719162 || day > 2932896) return;
    cui__mc_state *s = cui_state(ui, id, sizeof(*s));
    if (!s) return;
    cui_date date = cui_date_from_days(day);
    s->focus_day = day;
    result->day_clicked = true;
    result->month_changed = month->year != date.year || month->month != date.month;
    *opts->selected = date;
    *month = (cui_date){ date.year, date.month, 1 };
}

// Return the card currently lifted on the board being submitted to ui.
int web_lifted_card(cui_ctx *ui) {
    const struct cui_kanban_build *board = ui->building.kanban;
    return board && board->st ? board->st->drag_card : -1;
}

// Return the zero-based insertion position in the current column of ui,
// or -1 if the keyboard or pointer is over a different column.
int web_card_position(cui_ctx *ui) {
    const struct cui_kanban_build *board = ui->building.kanban;
    return board && board->col_is_target ? board->target_index : -1;
}

#endif

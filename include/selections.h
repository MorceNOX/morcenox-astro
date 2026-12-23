/*
 * MorceNOX-ASTRO™
 * Copyright (C) 2026 Amilcar Antonio Mesquita Rizk amilcar.rizk@gmail.com
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as
 * published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <https://gnu.org>.
 */

#ifndef SELECTIONS_H
#define SELECTIONS_H

#include "number_helper.h"
#include "var.h"

// Estrutura para consolidar a data de nascimento
typedef struct {
    int ano;
    int mes;
    int dia;
} DataNascimento;



typedef struct {
    DataNascimento date;
    int changed;
} DateEdition;



typedef struct {
    Hora hora;
    int changed;
} HoraEdition;



typedef struct {
    Grau grau;
    int changed;
} GrausEdition;



typedef struct {
    int dark_mode;
    int reindex_db;
    char house_system;
    int triplicity_system;
    int terms_system;
    int modern_planets_rulling;
    int show_modern_planets;
    int ant_prom;
    int star_prom;
    int gender;
    char language[10];
    int time_key;
    DirZodLatitude zod_pd_with_lat;
    MetodoDirecaoGlobal pd_arc_calc;
    unsigned int star_classes;
    int theme;
} ChartOptions;

typedef struct {
    ChartOptions options;
    int changed;
} OptionsEdition;

int show_confirm_yesno_win(WINDOW *win, WINDOW *shadow, const char *name, const char *text);
int show_confirm_yesno(const char *name, const char *text);
int show_confirm_delete_popup(const char *name);
void show_alert_popup(const char *txt_line1, const char *txt_line2);
ChartOptions load_default_options();
OptionsEdition select_options();
GrausEdition set_lat();
GrausEdition set_lon();
int set_elev();
int set_elevation();
int set_tz();
int set_dst();
int select_calendar_mode();
DateEdition select_chart_date(int calendar_mode);
int select_location_type(char *type);
int set_location_filter(char *name, size_t max_length, const char *country);
int set_location_name(char *chart_name, size_t max_length);
int select_country(char *country_chart);
int set_country(char *location_name, size_t max_length);
int set_state(char *location_name, size_t max_length);
int set_chart_name(char *chart_name, size_t max_length);
int set_file_name(char *chart_name, size_t max_length);
int selecionar_idade_visual(int idade_inicial);
double selecionar_idade_visual_fracionada(double idade_inicial);
int select_gender();
DateEdition selecionar_data();
HoraEdition selecionar_hora();
int *get_topics_grep_split(char ***lines, int *line_count, char *file, int max_width);
int *get_topics_grep(char ***lines, int *line_count, char *file);
int select_topic(char *file, int max_line_width);
int load_city_coordinates(char *city_chart, char *country_chart, char *state_chart, char *county_chart, char *tz_iana_chart, double *tz_offset_chart, double *lat, double *lon, double *elev);
void set_default_city();

#endif

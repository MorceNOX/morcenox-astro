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

#ifndef VAR_H
#define VAR_H

#include <sqlite3.h>
#include <libintl.h>
#include <stdbool.h>
#include <ncursesw/curses.h>
#include "zonedetect.h"

#ifndef LOCALEDIR
#define LOCALEDIR "./locale"
#endif



#define CURRENT_DB_SCHEMA_VERSION 7




//#define _(String) gettext(String)
#define _(String) dgettext(LANGUAGE, String)
#define N_(String) (String)

#define MAX_AGE 105.0

#define TIME_KEY_NAIBOD                            1
#define TIME_KEY_CARDANO                           2
#define TIME_KEY_PTOLEMY                           3
#define TIME_KEY_PLACIDUS                          4
#define TIME_KEY_TRUE_SOLAR_ARC_LONGITUDE_BIRTHDAY 5
#define TIME_KEY_KEPLER                            6
#define TIME_KEY_TRUE_SOLAR_ARC_RA                 7
#define TIME_KEY_TRUE_SOLAR_ARC_RA_BIRTHDAY        8



typedef struct {
    const char *db_name;
    const char *short_en;
} ShortCountryMap;


typedef enum {
    METODO_PLACIDUS_SEMI_ARCO = 1,
    METODO_TOPOCENTRICO = 2,
    METODO_REGIOMONTANUS = 3
} MetodoDirecaoGlobal;


typedef enum {
    PROM_SIG = 1,
    PROM = 2,
    SIG = 3,
    NONE = 4
} DirZodLatitude;


// typedef struct {
//     int color_1;
//     int color_2;
// } ColorTheme;


// Esta é a variável global que sua tela de opções vai alterar
extern MetodoDirecaoGlobal METODO_CALCULO_ATIVO; 
extern DirZodLatitude ZOD_PD_WITH_LAT;




extern sqlite3 *global_db;

extern char LANGUAGE[8];


extern char DEFAULT_CITY[100];
extern char DEFAULT_COUNTRY[100];
extern char DEFAULT_STATE[100];
extern char DEFAULT_COUNTY[100];
extern char DEFAULT_TZ_IANA[100];
extern double DEFAULT_TZ_OFFSET;

extern char CITY[100];
extern char COUNTRY[100];
extern char STATE[100];
extern char COUNTY[100];
extern char TZ_IANA[100];
extern int CITY_ID;

extern double LAT;
extern double LON;
extern double ELEV;

extern bool USAR_COORDENADAS;
extern bool QUICK_CHART;

extern int CALENDAR_MODE;

extern char CHART_NAME[100];
extern char MESSAGE[100];
extern double TZ_OFFSET;
extern double DST_OFFSET;

extern int YY, MM, DD, HH, MIN, SEC, DST;

extern int DARK_MODE;
extern char HOUSE_SYSTEM;

extern char CONFIG_PATH[256];
extern const char *DB_PATH;
extern bool REINDEX_DB;
extern const char *ZD_DATABASE_TIMEZONE_PATH;
extern const char *ZD_DATABASE_COUNTRY_PATH;


extern bool MAPA_DIURNO_GEOMETRICO;
extern bool MAPA_DIURNO_CIVIL;
extern int GENDER;

extern bool show_modern_planets;
extern bool consider_modern_planets_rulling;

extern int terms_system;

extern int FLAGS;

extern const char *planet_symbols[7];

extern const char *planet_regent_symbols[7];
extern const char *planet_regent_names[7];

extern const int MAX_HELP_LINE_WIDTH;
extern const int MAX_LINE_WIDTH;

extern const double ASP_MAJOR_EXACT;
extern const double CUSP_ORB;

extern const double TEMPERAMENT_RANK_PROPORTION;

extern int prom_id;

extern int NUM_OBJECTS;

extern int TIME_KEY;
extern int ANT_PROM;
extern int STAR_PROM;

extern const double MAX_ORB_PARAN;
extern const double ORB_PARAN_EXACT;

extern WINDOW *shadow_bar;
extern WINDOW *bar_win;

extern int THEME;

//extern ColorTheme THEMES[3];

extern int COLOR_BACK_1; 
extern int COLOR_BACK_2; 


void update_interface_language();
const char *translate_country(const char *country_en);

#endif

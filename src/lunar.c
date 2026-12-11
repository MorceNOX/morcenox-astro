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

 
 #include <sqlite3.h>
 #include <stdio.h>
 #include <stdlib.h>
 #include <string.h>
 #include <math.h>
 #include <ncursesw/curses.h>
 #include "swephexp.h"
 #include "var.h"
 #include "helper.h"
 #include "draw-chart.h"
 #include "planet_table.h"
 #include "db-utils.h"
 #include "directions.h"
 #include "fuso-horario.h"
 #include "temperament.h"
 #include "lunar.h"


static const MansaoLunar MANSOES_LUNARES[NUM_MANSOES] = {
    {  1, "Al-Sharatain",          "الشرطان",      N_("The Two Signs"),             N_("The Spear"),            "Alnath",           "♂", "Beta Arietis (Sheratan)",           0.0 * TAMANHO_MANSAO, MANSAO_MISTA,      N_("Journeys, quick beginnings, combative energy") },
    {  2, "Al-Butain",             "البطين",       N_("The Little Belly"),          N_("The Olive Branch"),     "Albotaim",         "☉", "Delta Arietis (Botein)",            1.0 * TAMANHO_MANSAO, MANSAO_MISTA,      N_("Finding treasures, trade, caution in travel") },
    {  3, "Al-Thurayya",           "الثريا",       N_("The Many Little Ones"),      N_("The Lady"),             "Athoray",          "☽", "Alcyone (Pleiades)",                2.0 * TAMANHO_MANSAO, MANSAO_FORTUNA,    N_("Navigation, alchemy, study, material gains") },
    {  4, "Al-Dabaran",            "الدبران",      N_("The Follower"),              N_("The Knight"),           "Aldebaram",        "♀", "Alpha Tauri (Aldebaran)",           3.0 * TAMANHO_MANSAO, MANSAO_INFORTUNIO, N_("Conflicts, destruction of obstacles, rupture") },
    {  5, "Al-Haq'ah",             "الهقعة",       N_("The White Spot"),            N_("The Crown"),            "Alchatay",         "☿", "Lambda Orionis (Meissa)",           4.0 * TAMANHO_MANSAO, MANSAO_FORTUNA,    N_("Intellect, safe journeys, return from travel") },
    {  6, "Al-Han'ah",             "الهنعة",       N_("The Brand Mark"),            N_("The Lovers"),           "Alhanna",          "☽", "Gamma Geminorum (Alhena)",          5.0 * TAMANHO_MANSAO, MANSAO_MISTA,      N_("Alliances, hunting, sieges, martial matters") },
    {  7, "Al-Dhira",              "الذراع",       N_("The Forearm"),               N_("The Open Hand"),        "Aldirah",          "♃", "Alpha Geminorum (Castor)",          6.0 * TAMANHO_MANSAO, MANSAO_FORTUNA,    N_("Profits, friendship, favors from authorities") },
    {  8, "Al-Nathrah",            "النثرة",       N_("The Gap / Crib"),            N_("The Eagle"),            "Alnathra",         "♄", "Praesepe (M44)",                    7.0 * TAMANHO_MANSAO, MANSAO_FORTUNA,    N_("Love, victory, healing, overland journeys") },
    {  9, "Al-Tarf",               "الطرف",        N_("The Glance"),                N_("The Eye"),              "Altarf",           "♂", "Lambda Leonis (Alterf)",            8.0 * TAMANHO_MANSAO, MANSAO_INFORTUNIO, N_("Discord, blocking enemies, need for caution") },
    { 10, "Al-Jabhah",             "الجبهة",       N_("The Forehead"),              N_("The Lion"),             "Algebha",          "☉", "Alpha Leonis (Regulus)",            9.0 * TAMANHO_MANSAO, MANSAO_MISTA,      N_("Building, consolidation, healing, love") },
    { 11, "Al-Zubrah",             "الزبرة",       N_("The Mane"),                  N_("The Bracelet"),         "Azobra",           "♀", "Delta Leonis (Zosma)",             10.0 * TAMANHO_MANSAO, MANSAO_FORTUNA,    N_("Trade, multiplication of wealth, liberation") },
    { 12, "Al-Sarfah",             "الصرفة",       N_("The Changer"),               N_("The Dragon"),           "Alzarfa",          "☿", "Beta Leonis (Denebola)",           11.0 * TAMANHO_MANSAO, MANSAO_MISTA,      N_("Agriculture, changes, service to others") },
    { 13, "Al-Awwa",               "العواء",       N_("The Barker"),                N_("The Alchemist"),        "Alhaire",          "☽", "Beta Virginis (Zavijava)",         12.0 * TAMANHO_MANSAO, MANSAO_FORTUNA,    N_("Benevolence, harvests, journeys, unions") },
    { 14, "Al-Simak",              "السماك",       N_("The Unarmed"),               N_("The Harvest"),          "Achimech",         "♃", "Alpha Virginis (Spica)",           13.0 * TAMANHO_MANSAO, MANSAO_MISTA,      N_("Healing, marital love, sailing, material loss") },
    { 15, "Al-Ghafr",              "الغفر",        N_("The Covering"),              N_("The Scribe"),           "Algafra",          "♄", "Iota Virginis (Syrma)",            14.0 * TAMANHO_MANSAO, MANSAO_FORTUNA,    N_("Extraction, finding hidden goods, reconciliation") },
    { 16, "Al-Zubana",             "الزبانى",      N_("The Claws"),                 N_("The Scale"),            "Azubene",          "♂", "Alpha Librae (Zubenelgenubi)",     15.0 * TAMANHO_MANSAO, MANSAO_INFORTUNIO, N_("Obstacles in travel and business, separations") },
    { 17, "Al-Iklil",              "الإكليل",      N_("The Crown"),                 N_("The Ape"),              "Alichil",          "☉", "Beta Scorpii (Acrab)",             16.0 * TAMANHO_MANSAO, MANSAO_MISTA,      N_("Protection, firmness, fortification, friendship") },
    { 18, "Al-Qalb",               "القلب",        N_("The Heart"),                 N_("The Caduceus"),         "Alcalb",           "♀", "Alpha Scorpii (Antares)",          17.0 * TAMANHO_MANSAO, MANSAO_INFORTUNIO, N_("Disputes, defense against enemies, tension") },
    { 19, "Al-Shawlah",            "الشولة",       N_("The Sting"),                 N_("The Stinger"),          "Exaula",           "☿", "Lambda Scorpii (Shaula)",          18.0 * TAMANHO_MANSAO, MANSAO_MISTA,      N_("Conquests, journeys, loss of adversaries") },
    { 20, "Al-Na'aim",             "النعايم",      N_("The Ostriches"),             N_("The Hunter"),           "Nahaym",           "☽", "Epsilon Sagittarii (Kaus Australis)",19.0 * TAMANHO_MANSAO, MANSAO_FORTUNA,  N_("Taming, swift journeys, union of people") },
    { 21, "Al-Baldah",             "البلدة",       N_("The City / District"),       N_("The Closed Door"),      "Elbelda",          "♃", "Pi Sagittarii (Albaldah)",         20.0 * TAMANHO_MANSAO, MANSAO_MISTA,      N_("Buildings, harvests, divorces, financial gain") },
    { 22, "Sa'd al-Dhabih",        "سعد الذابح",   N_("Luck of the Slaughterer"),   N_("The Winged Messenger"), "Caadaldeba",       "♄", "Beta Capricorni (Dabih)",          21.0 * TAMANHO_MANSAO, MANSAO_MISTA,      N_("Escape, healing, breaking of bonds") },
    { 23, "Sa'd Bula",             "سعد بلع",      N_("Luck of the Swallower"),     N_("The Jackal"),           "Caaddebolach",     "♂", "Epsilon Aquarii (Albali)",         22.0 * TAMANHO_MANSAO, MANSAO_MISTA,      N_("Release of prisoners, healing, divorce") },
    { 24, "Sa'd al-Su'ud",         "سعد السعود",   N_("Luck of Lucks"),             N_("The Mother"),           "Caadacohot",       "☉", "Beta Aquarii (Sadalsuud)",         23.0 * TAMANHO_MANSAO, MANSAO_FORTUNA,    N_("Prosperity, marriages, victory") },
    { 25, "Sa'd al-Akhbiyah",      "سعد الأخبية",  N_("Luck of the Tents"),         N_("The Butterfly"),        "Caadalachbia",     "♀", "Gamma Aquarii (Sadachbia)",        24.0 * TAMANHO_MANSAO, MANSAO_MISTA,      N_("Protection of crops, messengers, defense") },
    { 26, "Al-Fargh al-Muqaddam",  "الفرغ المقدم", N_("The First Spout"),           N_("The Muse"),             "Alfarg Almucaden", "☿", "Alpha Pegasi (Markab)",            25.0 * TAMANHO_MANSAO, MANSAO_FORTUNA,    N_("Union, health, safety during crossings") },
    { 27, "Al-Fargh al-Mu'akhkhar","الفرغ المؤخر", N_("The Second Spout"),          N_("The Water Wheel"),      "Alfarg Almuhar",   "☽", "Gamma Pegasi (Algenib)",           26.0 * TAMANHO_MANSAO, MANSAO_FORTUNA,    N_("Trade, multiplication of income, healing") },
    { 28, "Batn al-Hut",           "بطن الحوت",    N_("Belly of the Fish"),         N_("The Fishes"),           "Arrexhe",          "♃", "Beta Andromedae (Mirach)",         27.0 * TAMANHO_MANSAO, MANSAO_FORTUNA,    N_("Fishing, trade, marriage, completions") }
};


const char *get_mansion_meaning(int id) {
    switch(id) {
        case 1: return _("Named for the stars marking the Ram's horns/head, this station carries brisk, pioneering energy. Traditional sources favor it for starting journeys, taking medicine or purgatives, and launching decisive moves, while warning against discord, lawsuits, or forced partnerships.");
        case 2: return _("Evoking the belly of the Ram holding what is stored within, this mansion leans toward uncovering treasures, securing provisions, planting, and making practical gains. It is generally unhelpful for smooth travel or harmonious romance, favoring grounded material work instead.");
        case 3: return _("Anchored by the Pleiades cluster, this mansion highlights skilled labor, craftsmanship, hunting/gathering, and building lasting assets. Traditional texts advise caution with sea voyages or risky ventures, while favoring work that requires focus and persistence.");
        case 4: return _("Named for the bright eye of the Bull following the Pleiades, Al-Dabaran has a reputation for intensity, friction, and stubbornness. It is traditionally avoided for auspicious beginnings, marriage, or travel, though some texts note its raw force in overcoming obstacles or dismantling rivalries.");
        case 5: return _("Associated with the head/white spot of Orion, this mansion supports study, writing, instruction, and setting out on travels. Traditional sources generally treat it as constructive for intellectual pursuits and constructive agreements, though less ideal for contentious disputes.");
        case 6: return _("Tied to the stars at the foot/mark of the Twins, Al-Han'ah centers on partnership, mutual goodwill, and favorable conditions for civic or commercial cooperation. It is traditionally favorable for love, friendship, and town/community matters, and often linked to hunting or capturing what you pursue.");
        case 7: return _("Picturing the outstretched arm or paw reaching out to grasp, this mansion is classic for buying, selling, negotiating, and attracting profit or advancement. Traditional lore links it with gain, harvest, and favorable outcomes in trade when the Moon is well-placed.");
        case 8: return _("Linked to the star cluster in the face/manger of Cancer, Al-Nathrah is strongly associated with health, remedies, recovery, and affection. Traditional texts favor it for medical care, strengthening bonds, and securing safety, while warning against harshness or discord in travel.");
        case 9: return _("Referring to the gaze of the Lion's eye/front, this mansion carries sharp, confrontational undertones. Traditional astrology generally treats it as difficult for travel, new alliances, or smooth negotiations, advising caution against hostility, illness, or setbacks.");
        case 10: return _("Anchored near the Lion's brow and Regulus, Al-Jabhah speaks to leadership, status, protection, and commanding respect. Traditional sources favor it for strengthening position, seeking favor from superiors, building alliances, and taking care of health or household stability.");
        case 11: return _("Drawing on the thick mane of the Lion, this mansion supports ambition, travel, promotion, and assertive enterprise. Traditional texts view it as helpful for journeys, gaining rank or income, and standing firm, though less suited for peaceful reconciliation.");
        case 12: return _("Named for the turning of weather or seasons at the Lion's tail, Al-Sarfah is a mansion of change and pivot. Traditional astrology associates it with shifting circumstances—helpful for ending a streak, harvesting, or changing course, yet tricky if you want static stability.");
        case 13: return _("Often pictured as barking dogs or a raising/gathering motion in Virgo, Al-Awwa is widely considered one of the more helpful mansions. It traditionally supports travel, commerce, good harvests, benevolence, and favorable beginnings.");
        case 14: return _("Associated with Spica, this mansion leans toward diplomacy, artistry, healing, and gentle improvement rather than brute force. Traditional sources often note that it favors marriage, friendship, and remedies, while warning against land journeys.");
        case 15: return _("Meaning \"covering\" or \"veil\", Al-Ghafr points to things hidden, sheltered, or kept under wraps. It is traditionally considered unfavorable for travel, marriage, or public expansion, and better suited to quiet tasks, searching for what is lost, or laying low.");
        case 16: return _("Named for the outstretched claws of the Scales/Scorpion, Al-Zubana carries a tense, contentious edge. Traditional astrology generally advises against taking journeys, buying livestock, or entering smooth partnerships during this mansion, treating it as a time of friction and hard bargains.");
        case 17: return _("Referring to the crown of stars above Scorpio, Al-Iklil emphasizes protection, honor, and keeping what you have built. Traditional texts favor it for founding buildings, securing property, fostering marital harmony, and safeguarding status.");
        case 18: return _("Centered near Antares, the heart of the Scorpion, this mansion is dramatic and forceful. Traditional sources link it with strategy, fortifications, and bold moves against rivals, while cautioning against recklessness, betrayal, or rash agreements.");
        case 19: return _("Named for the raised stinger of the Scorpion, Al-Shaulah is one of the sharper, more challenging stations. Traditional lore associates it with siege, rebellion, trapping or binding, and difficult journeys—best avoided for peaceful or celebratory starts.");
        case 20: return _("Tied to stars often read as ostriches or watering/pasture imagery in Sagittarius, Al-Na'am focuses on managing animals, estates, and daily routines. Traditional texts favor taming, hunting, and practical organization, while advising care on rough roads or open water.");
        case 21: return _("Meaning \"the city\" or \"place\", Al-Baldah relates to civic life, building, trade, and setting out on journeys. Traditional sources generally regard it as constructive for travel, craftsmanship, and practical ventures, provided you stay clear of outright hostility.");
        case 22: return _("The first of the \"Sa'd\" (luck) mansions in Capricorn carries an intense, paradoxical edge: named for a lucky star near a sacrificial/slaughter motif. Traditional astrology links it with escaping danger, seeking healing or remedies, and breaking free from confinement.");
        case 23: return _("Evoking a \"swallowing\" or taking-in motion, Sa'd Bula points to absorbing influences, recovering health, or freeing oneself from restraint. Traditional texts often note mixed currents—good for healing or release, yet cautious around divorce, discord, or loss if misused.");
        case 24: return _("Regarded as the happiest and most fortunate of the luck mansions, Sa'd al-Su'ud favors growth, joy, union, and auspicious beginnings. Traditional sources highlight its strength for marriage, celebration, career boost, and constructive initiatives.");
        case 25: return _("Linked to \"tents\" or covered dwellings in Aquarius, this mansion blends good fortune with strategic concealment. Traditional astrology associates it with protection, resourceful planning, talismans/remedies, and gaining advantage through smarts rather than noise.");
        case 26: return _("Named for the first pouring spout of the water urn in Pegasus/Aquarius, this mansion carries a fluid, relational tone. Traditional texts favor it for love, partnership, harmony, and steady work, while being less ideal for long, turbulent journeys.");
        case 27: return _("Named for the first pouring spout of the water urn in Pegasus/Aquarius, this mansion carries a fluid, relational tone. Traditional texts favor it for love, partnership, harmony, and steady work, while being less ideal for long, turbulent journeys.");
        case 28: return _("The final mansion closes the cycle right before the spring equinox, carrying themes of harvest, culmination, and preparation for renewal. Traditional astrology generally views it favorably for travel, trade, marriage, and gathering results, while urging care not to let valuables slip away.");
        default: return ""; 
    }
}



const MansaoLunar *obter_mansao_lunar(double longitude_ecliptica) {
    // Normaliza para [0.0, 360.0
    double lon = fmod(longitude_ecliptica, 360.0);
    if (lon < 0.0) {
        lon += 360.0;
    }

    int idx = (int)(lon / TAMANHO_MANSAO);
    if (idx >= NUM_MANSOES) {
        idx = NUM_MANSOES - 1; // Proteção contra imprecisão de ponto flutuante em 359.9999999°
    }

    return &MANSOES_LUNARES[idx];
}



// Retorna a longitude eclíptica tropical da Lua em [0, 360)
static double obter_lon_lua(double jd_ut) {
    double xx[6];
    char serr[AS_MAXCH];
    swe_calc_ut(jd_ut, SE_MOON, SEFLG_SWIEPH | SEFLG_TOPOCTR, xx, serr);
    double lon = fmod(xx[0], 360.0);
    return (lon < 0.0) ? lon + 360.0 : lon;
}

// Calcula (a - b) normalizado para [-180.0, +180.0)
// Positivo significa que 'a' está à frente de 'b' no zodíaco
static double dif_angular(double a, double b) {
    double d = fmod(a - b + 180.0, 360.0);
    if (d < 0.0) d += 360.0;
    return d - 180.0;
}

// Busca o JD exato em que a Lua cruza 'lon_alvo' dentro de [jd_min, jd_max]
static double buscar_cruzamento_lua(double jd_min, double jd_max, double lon_alvo) {
    // 40 iterações dividem ~1,25 dia por 2^40 (~0,1 milissegundo de precisão)
    for (int i = 0; i < 40; i++) {
        double jd_meio = 0.5 * (jd_min + jd_max);
        double lon_meio = obter_lon_lua(jd_meio);

        if (dif_angular(lon_meio, lon_alvo) < 0.0) {
            jd_min = jd_meio; // Ainda não atingiu o grau alvo
        } else {
            jd_max = jd_meio; // Já passou do grau alvo
        }
    }
    return 0.5 * (jd_min + jd_max);
}

// Calcula os Julian Days (UT) de entrada e saída da mansão atual
void calcular_transicao_mansao(double jd_ut, double *jd_entrada, double *jd_saida) {
    double lon_atual = obter_lon_lua(jd_ut);
    int idx = (int)(lon_atual / TAMANHO_MANSAO);
    if (idx >= NUM_MANSOES) idx = NUM_MANSOES - 1;

    double lon_inicio = idx * TAMANHO_MANSAO;
    double lon_fim = fmod((idx + 1) * TAMANHO_MANSAO, 360.0);

    // Janela segura de 1,25 dia (30h) para trás e para frente
    *jd_entrada = buscar_cruzamento_lua(jd_ut - 1.25, jd_ut, lon_inicio);
    *jd_saida   = buscar_cruzamento_lua(jd_ut, jd_ut + 1.25, lon_fim);
}


void formatar_jd_local(double jd_ut, char *buf, size_t tam, char *tz_iana, double lon) {
    int y, m, d;
    double h;
    struct tm t = {0};

    int corte = obter_corte_gregoriano_por_tz(tz_iana); 
    double corte_jd = corte_aaaammdd_para_jd(corte);
    int gregflag = (jd_ut < corte_jd) ? SE_JUL_CAL : SE_GREG_CAL;

    // 1. Decompõe UT e normaliza (resolve 23:59:59.8 -> 00:00:00 do dia seguinte)
    swe_revjul(jd_ut, gregflag, &y, &m, &d, &h);
    Hora hora_ut = get_fmt_hour(h);
    t.tm_year = y - 1900;
    t.tm_mon  = m - 1;
    t.tm_mday = d;
    t.tm_hour = hora_ut.hora;
    t.tm_min  = hora_ut.min;
    t.tm_sec  = hora_ut.sec;
    normalizar_struct_tm(&t, gregflag);

    // 2. Consulta o offset usando os campos já garantidos dentro de [0..23], [0..59]
    int tipo_time = TZ_TIME;
    double offset_total = (double)obter_offset_total_segundos(tz_iana, lon, t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, gregflag, &tipo_time) / 3600.0;

    // 3. Reavalia o calendário no instante local e normaliza o resultado final
    double jd_local = jd_ut + (offset_total / 24.0);
    gregflag = (jd_local < corte_jd) ? SE_JUL_CAL : SE_GREG_CAL;

    swe_revjul(jd_local, gregflag, &y, &m, &d, &h);
    Hora hora_loc = get_fmt_hour(h);
    t.tm_year = y - 1900;
    t.tm_mon  = m - 1;
    t.tm_mday = d;
    t.tm_hour = hora_loc.hora;
    t.tm_min  = hora_loc.min;
    t.tm_sec  = hora_loc.sec;
    normalizar_struct_tm(&t, gregflag);

    snprintf(buf, tam, "%02d/%02d/%04d %02d:%02d:%02d %s%s",
             t.tm_mday, t.tm_mon + 1, t.tm_year + 1900,
             t.tm_hour, t.tm_min, t.tm_sec,
             (gregflag == SE_JUL_CAL) ? _("(Jul) ") : "",
             (tipo_time == TZ_TIME) ? _("Local") : ((tipo_time == LMT_TIME) ? _("LMT") : _("UTC")));
}




ProgressoMansao calcular_progresso_mansao(double jd_ut, double lon_lua, double jd_entrada, double jd_saida) {
    ProgressoMansao p = {0};
    p.jd_entrada = jd_entrada;
    p.jd_saida = jd_saida;

    p.duracao_dias   = jd_saida - jd_entrada;
    p.decorrido_dias = jd_ut - jd_entrada;
    p.restante_dias  = jd_saida - jd_ut;

    // Proteção contra ruído de ponto flutuante nas extremidades
    if (p.decorrido_dias < 0.0) p.decorrido_dias = 0.0;
    if (p.restante_dias < 0.0)  p.restante_dias = 0.0;

    if (p.duracao_dias > 0.0) {
        p.progresso_pct = (p.decorrido_dias / p.duracao_dias) * 100.0;
        if (p.progresso_pct < 0.0)   p.progresso_pct = 0.0;
        if (p.progresso_pct > 100.0) p.progresso_pct = 100.0;
    }

    double arco_percorrido = fmod(lon_lua, TAMANHO_MANSAO);
    if (arco_percorrido < 0.0) arco_percorrido += TAMANHO_MANSAO;
    p.progresso_graus_pct = (arco_percorrido / TAMANHO_MANSAO) * 100.0;

    return p;
}



void formatar_intervalo_horas(double dias, char *buf, size_t tam) {
    if (dias < 0.0) dias = 0.0;

    // Converte para segundos inteiros arredondados ao mais próximo
    long total_segundos = (long)floor(dias * 86400.0 + 0.5);

    long horas = total_segundos / 3600;
    int minutos = (int)((total_segundos % 3600) / 60);
    int segundos = (int)(total_segundos % 60);

    snprintf(buf, tam, "%02ldh %02dm %02ds", horas, minutos, segundos);
}


void formatar_barra_progresso(double pct, char *buf, size_t tam) {
    int largura = 20;
    int cheios = (int)floor((pct / 100.0) * largura + 0.5);
    if (cheios < 0) cheios = 0;
    if (cheios > largura) cheios = largura;

    char barra[64] = {0};
    int pos = 0;
    for (int i = 0; i < largura; i++) {
        if (i < cheios) {
            // Bloco cheio UTF-8: █ (\xE2\x96\x88) ou '#' para ASCII puro
            pos += snprintf(barra + pos, sizeof(barra) - pos, "#");
        } else {
            pos += snprintf(barra + pos, sizeof(barra) - pos, "-");
        }
    }
    snprintf(buf, tam, "[%s] %.1f%%", barra, pct);
}


void display_mansion(double moon_lon, double jd, char *tz_iana, double lon) {

    int term_w, term_h;
    getmaxyx(stdscr, term_h, term_w);
    
    int table_width = term_w - 50 > 90 ? term_w - 50 : 90;
    int table_height = 24;
    int start_x = (term_w - table_width) / 2;
    int start_y = (term_h - table_height) / 2;

    WINDOW *table_win = newwin(table_height, table_width, start_y, start_x);
    WINDOW *shadow_win = newwin(table_height, table_width, start_y + 1, start_x + 1);
    
    werase(shadow_win);
    wattron(shadow_win, COLOR_PAIR(9));
    box(shadow_win, 0, 0);
    wattroff(shadow_win, COLOR_PAIR(9));
    wnoutrefresh(shadow_win);

    werase(table_win);
    box(table_win, 0, 0);
    wbkgd(table_win, COLOR_PAIR(13) | FLAGS); 
    
    wattron(table_win, A_BOLD);
    const char *title = _(" The Lunar Mansion ");
    mvwprintw(table_win, 0, (table_width - get_visual_width(title)) / 2, title);
    wattroff(table_win, A_BOLD);

    int col_fechar = getmaxx(table_win) - 4;

    wattron(table_win, COLOR_PAIR(13)); 
    mvwprintw(table_win, 0, col_fechar, "[");
    mvwprintw(table_win, 0, col_fechar + 2, "]");
    wattroff(table_win, COLOR_PAIR(13));

    wattron(table_win, COLOR_PAIR(13) | A_BOLD);
    mvwprintw(table_win, 0, col_fechar + 1, "✖");
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED, NULL);
    mouseinterval(100);


    WINDOW *pad = newpad(120, table_width - 5);

    idlok(pad, TRUE);
    scrollok(pad, TRUE);

    wbkgd(pad, COLOR_PAIR(13) | FLAGS);



    const MansaoLunar *m = obter_mansao_lunar(moon_lon);
    double jd_entrada = 0.0, jd_saida = 0.0;

    calcular_transicao_mansao(jd, &jd_entrada, &jd_saida);

    ProgressoMansao prog = calcular_progresso_mansao(jd, moon_lon, jd_entrada, jd_saida);

    char dt_entrada_str[64], dt_saida_str[64];;
    memset(dt_entrada_str, 0, sizeof(dt_entrada_str));
    memset(dt_saida_str, 0, sizeof(dt_saida_str));
    
    char str_duracao[32], str_decorrido[32], str_restante[32];
    memset(str_duracao, 0, sizeof(str_duracao));
    memset(str_decorrido, 0, sizeof(str_decorrido));
    memset(str_restante, 0, sizeof(str_restante));
        
    formatar_jd_local(jd_entrada, dt_entrada_str, 100, tz_iana, lon);
    formatar_jd_local(jd_saida, dt_saida_str, 100, tz_iana, lon);

    formatar_intervalo_horas(prog.duracao_dias,   str_duracao,   sizeof(str_duracao));
    formatar_intervalo_horas(prog.decorrido_dias, str_decorrido, sizeof(str_decorrido));
    formatar_intervalo_horas(prog.restante_dias,  str_restante,  sizeof(str_restante));


    // Bloco 1: Longitude Zodiacal da Lua
    int degree = (int)fmod(moon_lon, 30.0);

    // 1. Pega apenas a fração decimal do grau
    double graus_decimais = moon_lon;
    double fracao_grau = graus_decimais - (int)graus_decimais;

    // 2. Calcula minutos decimais e extrai os segundos com arredondamento
    double minutos_decimais = fracao_grau * 60.0;
    int min = (int)minutos_decimais;
    
    double segundos_decimais = (minutos_decimais - min) * 60.0;
    int seg = (int)round(segundos_decimais);

    // 3. TRATAMENTO CRÍTICO DE ESTOURO (O Efeito Cascata de Arredondamento)
    if (seg >= 60) {
        seg = 0;
        min++;
        if (min >= 60) {
            min = 0;
            degree++;
            
            // TRAVA EXTRA DE BORDA DO SIGNO:
            // Se o arredondamento jogou o planeta para 30°, nós seguramos ele em 29°59'59"
            // para não exibir "30°" na tela e não dessincronizar com a string do signo natal.
            if (degree >= 30) {
                degree = 29;
                min = 59;
                seg = 59;
            }
        }
    }    
    char sign_str[10];
    snprintf(sign_str, sizeof(sign_str), "%s", get_sign((int)(moon_lon / 30.0)));

    int row_pad = 1;

    wattron(pad, A_BOLD);
    mvwprintw(pad, row_pad++, 4, _("Moon's Zodiacal Longitude:"));
    wattroff(pad, A_BOLD);

    wattron(pad, COLOR_PAIR(10) | A_DIM);
    wmove(pad, row_pad++, 4);
    whline(pad, ACS_HLINE, table_width - 6);
    wattroff(pad, COLOR_PAIR(10) | A_DIM);

    row_pad++;

    wattron(pad, COLOR_PAIR(8) | A_BOLD);
    mvwprintw(pad, row_pad++, 4, "%s %02d°%s%02d'%02d", "☾", degree, sign_str, min, seg);
    wattroff(pad, COLOR_PAIR(8) | A_BOLD);
    
    row_pad += 2;



   
    // Bloco 2: A Mansão Lunar
    wattron(pad, A_BOLD);
    mvwprintw(pad, row_pad++, 4, _("The Lunar Mansion:"));
    wattroff(pad, A_BOLD);
    
    wattron(pad, COLOR_PAIR(10) | A_DIM);
    wmove(pad, row_pad++, 4);
    whline(pad, ACS_HLINE, table_width - 6);
    wattroff(pad, COLOR_PAIR(10) | A_DIM);

    row_pad++;

    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Number & Name:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);

    wprintw(pad, " [%02d] %s", m->numero, _(m->nome_en));
    row_pad += 2;


    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Arabic Name:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);

    wprintw(pad, " %s (%s)", _(m->nome_arabe), m->grafia_arabe);

    row_pad += 2;

    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Meaning:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);

    wprintw(pad, " %s", _(m->significado_en));
    
    row_pad += 2;

    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Star of Reference:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);

    wprintw(pad, " %s", m->estrela_ref);
    
    row_pad += 2;

    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Planetary Regency of the Mansion:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);

    wprintw(pad, " %s", m->regente_glifo);
    
    row_pad += 2;

    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Mansion's Nature:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);

    wprintw(pad, " %s", m->natureza == MANSAO_FORTUNA ? _("Fortunate") : (m->natureza == MANSAO_INFORTUNIO ? _("Unfortunate") : _("Mixed")));
    
    row_pad += 2;

    wattron(pad, COLOR_PAIR(10) | A_DIM);
    wmove(pad, row_pad++, 4);
    whline(pad, ACS_HLINE, table_width - 6);
    wattroff(pad, COLOR_PAIR(10) | A_DIM);

    row_pad += 2;
    
    wattron(pad, A_BOLD);
    mvwprintw(pad, row_pad++, 4, _("Elective Synthesis:"));
    wattroff(pad, A_BOLD);
    
    wattron(pad, COLOR_PAIR(10) | A_DIM);
    wmove(pad, row_pad++, 4);
    whline(pad, ACS_HLINE, table_width - 6);
    wattroff(pad, COLOR_PAIR(10) | A_DIM);

    row_pad++;
    
    mvwprintw(pad, row_pad++, 4, "%s.", _(m->resumo_uso_en));
    
    row_pad += 2;


    wattron(pad, A_BOLD);
    mvwprintw(pad, row_pad++, 4, _("Traditional Meaning:"));
    wattroff(pad, A_BOLD);

    wattron(pad, COLOR_PAIR(10) | A_DIM);
    wmove(pad, row_pad++, 4);
    whline(pad, ACS_HLINE, table_width - 6);
    wattroff(pad, COLOR_PAIR(10) | A_DIM);

    row_pad++;

    const char *meaning = get_mansion_meaning(m->numero);
    row_pad += print_text_multiline(pad, row_pad, 4, 80, meaning);

    row_pad += 3;


    wattron(pad, COLOR_PAIR(10) | A_DIM);
    wmove(pad, row_pad++, 4);
    whline(pad, ACS_HLINE, table_width - 6);
    wattroff(pad, COLOR_PAIR(10) | A_DIM);

    row_pad++;


    wattron(pad, A_BOLD);
    mvwprintw(pad, row_pad++, 4, _("Time:"));
    wattroff(pad, A_BOLD);

    wattron(pad, COLOR_PAIR(10) | A_DIM);
    wmove(pad, row_pad++, 4);
    whline(pad, ACS_HLINE, table_width - 6);
    wattroff(pad, COLOR_PAIR(10) | A_DIM);

    row_pad++;

    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Date & Time of Entry into the Mansion:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);

    wprintw(pad, " %s", dt_entrada_str);

    row_pad += 2;

    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Date & Time of Departure from the Mansion:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);

    wprintw(pad, " %s", dt_saida_str);

    row_pad += 2;

    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Total Time in this Mansion:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);

    wprintw(pad, " %s", str_duracao);

    row_pad += 2;

    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Elapsed Time:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);

    wprintw(pad, " %s", str_decorrido);

    row_pad += 2;

    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Time Remaining:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);

    wprintw(pad, " %s", str_restante);

    row_pad += 2;

    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Mansion Progress:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);

    row_pad += 2;

    int cor_mansao = m->natureza == MANSAO_FORTUNA ? 12 : (m->natureza == MANSAO_INFORTUNIO ? 11 : 7);
    desenhar_barra_porcentagem(pad, row_pad, 4, (float)prog.progresso_pct, cor_mansao, 60);

    row_pad += 2;

    wattron(pad, COLOR_PAIR(10) | A_DIM);
    wmove(pad, row_pad++, 4);
    whline(pad, ACS_HLINE, table_width - 6);
    wattroff(pad, COLOR_PAIR(10) | A_DIM);
    
    row_pad += 4;


    // Considerando mansao_atual->numero de 1 a 28 (ou idx_atual de 0 a 27)
    int idx_proxima = m->numero % NUM_MANSOES; // Se numero == 28, vira 0 (Mansão 1)
    const MansaoLunar *proxima_mansao = &MANSOES_LUNARES[idx_proxima];

    wattron(pad, A_BOLD);
    mvwprintw(pad, row_pad++, 4, _("Next Lunar Mansion:"));
    wattroff(pad, A_BOLD);

    wattron(pad, COLOR_PAIR(10) | A_DIM);
    wmove(pad, row_pad++, 4);
    whline(pad, ACS_HLINE, table_width - 6);
    wattroff(pad, COLOR_PAIR(10) | A_DIM);

    row_pad++;

    // Número, Nome, Significado e Regente
    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Mansion:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);
    wprintw(pad, " [%02d] - %s (%s) [%s]",
            proxima_mansao->numero,
            _(proxima_mansao->nome_en),
            _(proxima_mansao->significado_en),
            proxima_mansao->regente_glifo);

    row_pad += 2;

    // Início da próxima mansão (idêntico à saída da atual)
    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Starts at:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);
    wprintw(pad, " %s (in %s)", dt_saida_str, str_restante);

    row_pad += 2;

    // Natureza tradicional
    const char *str_nat_prox = (proxima_mansao->natureza == MANSAO_FORTUNA)    ? _("Fortunate") :
                               (proxima_mansao->natureza == MANSAO_INFORTUNIO) ? _("Unfortunate") :
                                                                                 _("Mixed");
    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Nature:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);
    wprintw(pad, " %s", str_nat_prox);

    row_pad += 2;

    // Resumo de uso eletivo
    wattron(pad, COLOR_PAIR(15) | A_BOLD);
    mvwprintw(pad, row_pad, 4, _("Traditional Use:"));
    wattroff(pad, COLOR_PAIR(15) | A_BOLD);
    wprintw(pad, " %s", _(proxima_mansao->resumo_uso_en));

    row_pad += 3;

    wattron(pad, A_BOLD);
    mvwprintw(pad, row_pad++, 4, _("Traditional Meaning:"));
    wattroff(pad, A_BOLD);

    wattron(pad, COLOR_PAIR(10) | A_DIM);
    wmove(pad, row_pad++, 4);
    whline(pad, ACS_HLINE, table_width - 6);
    wattroff(pad, COLOR_PAIR(10) | A_DIM);

    row_pad++;

    const char *meaning_prox = get_mansion_meaning(proxima_mansao->numero);
    row_pad += print_text_multiline(pad, row_pad, 4, 80, meaning_prox);

    row_pad += 3;


    wattron(pad, COLOR_PAIR(10) | A_DIM);
    wmove(pad, row_pad++, 4);
    whline(pad, ACS_HLINE, table_width - 6);
    wattroff(pad, COLOR_PAIR(10) | A_DIM);

    row_pad++;




    
    
    mvwprintw(table_win, table_height - 1, 2, _(" Press ESC to return to chart | [↓↑] Scroll "));
    wnoutrefresh(table_win);

    doupdate();

    // 6. LOOP DE INTERAÇÃO E SCROLL DA PAD
    int pad_line_pos = 0;
    //int max_scroll_y = (qtd_vencedores > 1) ? 90 : 45; // Adapta a profundidade de scroll
    int ch;
    
    row_pad += 5;
   
    // Altura visível real onde o texto do pad aparece na tela
    int visible_height = (start_y + table_height - 4) - (start_y + 1) + 1;
    
    // A altura física da scrollbar deve bater com o espaço vertical interno da table_win
    //int scrollbar_height = table_height - 2; 

    // Habilita as setas do teclado na janela de borda para o wgetch capturar corretamente
    keypad(table_win, TRUE);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(100);

    drag_and_drop_on();

    int running = 1;
    while (running) {
        
        int flag = 0;
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(table_win, COLOR_PAIR(28) | flag);
        desenhar_scrollbar(table_win, pad_line_pos, row_pad, visible_height, 1);
        wattroff(table_win, COLOR_PAIR(28) | flag);
        wnoutrefresh(table_win);

        mvwaddstr(table_win, 1, table_width - 2, "▲");
        mvwaddstr(table_win, 2 + visible_height, table_width - 2, "▼");

        // prefresh envia os dados do pad diretamente para a tela virtual
        pnoutrefresh(pad, pad_line_pos, 0, start_y + 1, start_x + 3, start_y + table_height - 3, start_x + table_width - 5);
        doupdate(); // Executa a pintura unificada na tela física

        // --- 3. CAPTURA DE INPUT (Na table_win, não no pad) ---
        ch = wgetch(table_win);
        if (ch == 27 || ch == 'q' || ch == 'Q') {
            break;
        }

        // --- 4. TRATAMENTO DA ROLAGEM ---
        switch (ch) {
            case KEY_UP: case 'k': case 'K': 
                if (pad_line_pos > 0) pad_line_pos--; 
                break;
            case KEY_DOWN: case 'j': case 'J': 
                // Não permite rolar além da última página de texto visível
                if (pad_line_pos < (row_pad - visible_height)) pad_line_pos++; 
                break;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // Coordenadas do clique convertidas para o plano local da janela
                    int linha_clique_janela = event.y - getbegy(table_win);
                    int col_clique_janela = event.x - getbegx(table_win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(table_win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'

                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                            running = 0;
                            break; // Sai do switch do mouse e fecha a janela
                        }
                    }

                    // 1. Descobre a coluna onde a barra é desenhada
                    int col_scrollbar_absoluta = getbegx(table_win) + (getmaxx(table_win) - 2);

                    // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                    if (event.x == col_scrollbar_absoluta) {
                        
                        // Definição das posições verticais (Seta de Cima é linha 1, Canal inicia na linha 2)
                        int linha_seta_cima = 1;
                        int offset_inicio_barra = 2; 
                        int linha_seta_baixo = offset_inicio_barra + visible_height; // Linha logo após o canal

                        int max_scroll_y = row_pad - visible_height;
                        if (max_scroll_y < 0) max_scroll_y = 0;

                        // ========================================================
                        // A: CLIQUE NA SETA PARA CIMA (▲) - ROLAGEM CONTÍNUA
                        // ========================================================
                        if (linha_clique_janela == linha_seta_cima) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(table_win, TRUE);
                                while (1) {
                                    if (pad_line_pos > 0) {
                                        pad_line_pos--;

                                        // Redesenho imediato do Pad e da Scrollbar
                                        
                                        desenhar_scrollbar(table_win, pad_line_pos, row_pad, visible_height, 1);

                                        wnoutrefresh(table_win);
                                        pnoutrefresh(pad, pad_line_pos, 0, start_y + 1, start_x + 3, start_y + table_height - 3, start_x + table_width - 4);
                                        doupdate();
                                    }

                                    napms(80); // Velocidade confortável das setas

                                    int ch_check = wgetch(table_win);
                                    if (ch_check == KEY_MOUSE) {
                                        MEVENT check_event;
                                        if (getmouse(&check_event) == OK && (check_event.bstate & BUTTON1_RELEASED)) {
                                            break;
                                        }
                                    }
                                }
                                nodelay(table_win, FALSE);
                            }
                        }

                        // ========================================================
                        // B: CLIQUE NA SETA PARA BAIXO (▼) - ROLAGEM CONTÍNUA
                        // ========================================================
                        else if (linha_clique_janela == linha_seta_baixo) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(table_win, TRUE);
                                while (1) {
                                    if (pad_line_pos < max_scroll_y) {
                                        pad_line_pos++;

                                        // Redesenho imediato do Pad e da Scrollbar
                                        
                                        desenhar_scrollbar(table_win, pad_line_pos, row_pad, visible_height, 1);

                                        wnoutrefresh(table_win);
                                        pnoutrefresh(pad, pad_line_pos, 0, start_y + 1, start_x + 3, start_y + table_height - 3, start_x + table_width - 4);
                                        doupdate();
                                    } else {
                                        break;
                                    }

                                    napms(80);

                                    int ch_check = wgetch(table_win);
                                    if (ch_check == KEY_MOUSE) {
                                        MEVENT check_event;
                                        if (getmouse(&check_event) == OK && (check_event.bstate & BUTTON1_RELEASED)) {
                                            break;
                                        }
                                    }
                                }
                                nodelay(table_win, FALSE);
                            }
                        }

                        // ========================================================
                        // C: TRILHO DO PAD (CLIQUE E ARRASTO SEM SALTO)
                        // ========================================================
                        else if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(table_win, TRUE);

                            // Calcula de forma reversa a posição visual exata do indicador do trilho
                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && (visible_height - 1) > 0) {
                                linha_trilho_atual = (pad_line_pos * (visible_height - 1)) / max_scroll_y;
                            }
                            int linha_trilho_janela = linha_trilho_atual + offset_inicio_barra;

                            // Se clicou sobre o trilho existente, ativa o modo de arrasto relativo
                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            int linha_inicial_mouse = linha_clique_janela;
                            int pad_line_pos_original = pad_line_pos;

                            while (1) {
                                int novo_offset = pad_line_pos;
                                int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                if (modo_arrasto_trilho) {
                                    // Arrasto relativo baseado na movimentação da mão
                                    int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                    if ((visible_height - 1) > 0 && max_scroll_y > 0) {
                                        int delta_scroll = (delta_mouse * max_scroll_y) / (visible_height - 1);
                                        novo_offset = pad_line_pos_original + delta_scroll;
                                    }
                                } else {
                                    // Clique absoluto fora do trilho (teleporte de página)
                                    if (linha_clique_barra >= 0 && linha_clique_barra < visible_height) {
                                        if ((visible_height - 1) > 0 && max_scroll_y > 0) {
                                            novo_offset = (linha_clique_barra * max_scroll_y) / (visible_height - 1);
                                        }
                                    }
                                }

                                if (novo_offset < 0) novo_offset = 0;
                                if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                if (pad_line_pos != novo_offset) {
                                    pad_line_pos = novo_offset;
                                    
                                    // Redesenho imediato
                                    
                                    desenhar_scrollbar(table_win, pad_line_pos, row_pad, visible_height, 1);

                                    wnoutrefresh(table_win);
                                    pnoutrefresh(pad, pad_line_pos, 0, start_y + 1, start_x + 3, start_y + table_height - 3, start_x + table_width - 4);
                                    doupdate();
                                }
    
    
                                // Se for um clique estático fora do trilho, encerra o loop na hora
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }
                                napms(10); // Rastreamento fino de arrasto
                                int ch_check = wgetch(table_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                        linha_clique_janela = check_event.y - getbegy(table_win);
                                    }
                                } else if (ch_check != ERR) {
                                    ungetch(ch_check);
                                    break;
                                }
                            }
                            nodelay(table_win, FALSE);
                        }
                    }
                }
                break;
            }
        }
    }
    
    // CLEAN UP: Desaloca todas as janelas do escopo e devolve o controle para a stdscr limpa
    delwin(pad);
    delwin(shadow_win);
    delwin(table_win);
    refresh();

    drag_and_drop_off();
}


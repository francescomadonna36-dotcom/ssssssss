/* Outfit IDs and display names from the ROB RUN Wiki cosmetics catalog. */
#ifndef RR_SKIN_CATALOG_H
#define RR_SKIN_CATALOG_H
#include <string.h>
#define RR_SKIN_CATALOG_COUNT 34
typedef struct { const char* id; const char* name; } RR_SKIN_CATALOG_ENTRY;
static const RR_SKIN_CATALOG_ENTRY rr_skin_catalog[2][RR_SKIN_CATALOG_COUNT] = {
    { /* male */
        {"body_2_type_1_paint_1", "Classic Sporty"},
        {"body_2_type_1_paint_2", "Bucks Sporty"},
        {"body_2_type_1_paint_3", "Rust Sporty"},
        {"body_2_type_1_paint_4", "Smoke Sporty"},
        {"body_3_type_1_paint_2", "AKINA Sporty"},
        {"body_3_type_1_paint_3", "Wolf Sporty"},
        {"body_3_type_1_paint_4", "Energy Sporty"},
        {"body_5_type_1_paint_1", "New Chapter"},
        {"body_12_type_1_paint_1", "Apex"},
        {"body_16_type_1_paint_1", "Hornet Cook"},
        {"body_16_type_1_paint_2", "Sky Cook"},
        {"body_16_type_1_paint_3", "Sea Cook"},
        {"body_18_type_1_paint_1", "Noise Street"},
        {"body_18_type_1_paint_2", "Tone Street"},
        {"body_18_type_1_paint_3", "Heat Street"},
        {"body_18_type_1_paint_4", "Angle Street"},
        {"body_19_type_1_paint_1", "Shadow Freedom"},
        {"body_19_type_1_paint_2", "Hail Freedom"},
        {"body_22_type_2_paint_2", "ALPHA Athlete"},
        {"body_24_type_1_paint_1", "Farmer Country"},
        {"body_24_type_1_paint_2", "Hunter Country"},
        {"body_24_type_1_paint_3", "Lumberjack Country"},
        {"body_28_type_1_paint_1", "Sinner"},
        {"body_30_type_1_paint_1", "Snow Cartel"},
        {"body_30_type_1_paint_2", "Sea Cartel"},
        {"body_31_type_1_paint_1", "Drive Retreat"},
        {"body_31_type_2_paint_1", "Style Retreat"},
        {"body_33_type_2_paint_1", "Power"},
        {"body_42_type_1_paint_1", "Sports Jacket"},
        {"body_42_type_1_paint_3", "Blue Sports Jacket"},
        {"body_42_type_1_paint_2", "Black Sports Jacket"},
        {"body_46_type_1_paint_1", "Agent"},
        {"prisonbody_1", "Topless Prisoner"},
        {"prisonbody_2", "Covered Prisoner"},
    },
    { /* female */
        {"f_body_2_type_1_paint_1", "Classic Sporty"},
        {"f_body_2_type_1_paint_2", "Bucks Sporty"},
        {"f_body_2_type_1_paint_3", "Rust Sporty"},
        {"f_body_2_type_1_paint_4", "Smoke Sporty"},
        {"f_body_3_type_2_paint_1", "HUNTER Runner"},
        {"f_body_3_type_2_paint_2", "GYM Runner"},
        {"f_body_3_type_2_paint_3", "AKINA Runner"},
        {"f_body_5_type_1_paint_1", "New Chapter"},
        {"f_body_16_type_1_paint_1", "Hornet Cook"},
        {"f_body_16_type_1_paint_2", "Sky Cook"},
        {"f_body_16_type_1_paint_3", "Sea Cook"},
        {"f_body_18_type_1_paint_1", "1997 Street"},
        {"f_body_18_type_1_paint_2", "Khaki Street"},
        {"f_body_18_type_1_paint_3", "Wasp Street"},
        {"f_body_18_type_1_paint_4", "INSTINCT Street"},
        {"f_body_19_type_1_paint_1", "Shadow Freedom"},
        {"f_body_19_type_2_paint_2", "Storm Freedom"},
        {"f_body_22_type_2_paint_1", "ALPHA Athlete"},
        {"f_body_24_type_1_paint_1", "Farmer Country"},
        {"f_body_24_type_1_paint_2", "Hunter Country"},
        {"f_body_24_type_1_paint_3", "Lumberjack Country"},
        {"f_body_28_type_1_paint_1", "Sinner"},
        {"f_body_30_type_1_paint_1", "Snow Cartel"},
        {"f_body_30_type_1_paint_2", "Sea Cartel"},
        {"f_body_31_type_1_paint_1", "Drive Retreat"},
        {"f_body_31_type_2_paint_1", "Style Retreat"},
        {"f_body_33_type_2_paint_1", "Power"},
        {"f_prisonbody_1", "Topless Prisoner"},
        {"f_prisonbody_2", "Covered Prisoner"},
        {"f_body_35_type_1_paint_1", "Raid"},
        {"f_body_42_type_1_paint_1", "Sports Jacket"},
        {"f_body_42_type_1_paint_2", "Black Sports Jacket"},
        {"f_body_42_type_1_paint_3", "Blue Sports Jacket"},
        {"f_body_47_type_1_paint_1", "Apex"},
    },
};
static const RR_SKIN_CATALOG_ENTRY* rr_skin_catalog_choice(int gender, int one_based_index) {
    if (gender < 0 || gender > 1 || one_based_index < 1 || one_based_index > RR_SKIN_CATALOG_COUNT) return 0;
    return &rr_skin_catalog[gender][one_based_index - 1];
}
static const RR_SKIN_CATALOG_ENTRY* rr_skin_catalog_find(const char* id) {
    if (!id) return 0;
    for (int gender = 0; gender < 2; ++gender)
        for (int i = 0; i < RR_SKIN_CATALOG_COUNT; ++i)
            if (!strcmp(rr_skin_catalog[gender][i].id, id)) return &rr_skin_catalog[gender][i];
    return 0;
}
#endif

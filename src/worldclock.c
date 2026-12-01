/* SPDX-License-Identifier: GPL-3.0-only */
#include "worldclock.h"

/* DST rules, one per region. start/end hour is local standard time. */
/* US: forward 2nd Sun Mar 02:00 standard; back 1st Sun Nov 02:00 daylight,
 * which is 01:00 standard — the end hour is in standard time. */
static const struct wc_rule WC_US = {3, 2, 0, 2, 11, 1, 0, 1, false};
static const struct wc_rule WC_EU_GMT = {3, 5, 0, 1, 10, 5, 0, 1, false};
static const struct wc_rule WC_EU_CET = {3, 5, 0, 2, 10, 5, 0, 2, false};
static const struct wc_rule WC_SYD = {10, 1, 0, 2, 4, 1, 0, 2, true};
static const struct wc_rule WC_AKL = {9, 5, 0, 2, 4, 1, 0, 2, true};

const struct wc_city WC_CITIES[] = {
    {"LAX", "Los Angeles", "America/Los_Angeles", -480, &WC_US, 34.05, -118.24, "United States", "PST", "PDT"},
    {"NYC", "New York", "America/New_York", -300, &WC_US, 40.71, -74.01, "United States", "EST", "EDT"},
    {"CHI", "Chicago", "America/Chicago", -360, &WC_US, 41.88, -87.63, "United States", "CST", "CDT"},
    {"DEN", "Denver", "America/Denver", -420, &WC_US, 39.74, -104.99, "United States", "MST", "MDT"},
    {"HNL", "Honolulu", "Pacific/Honolulu", -600, NULL, 21.31, -157.86, "United States", "HST", NULL},
    {"LON", "London", "Europe/London", 0, &WC_EU_GMT, 51.51, -0.13, "United Kingdom", "GMT", "BST"},
    {"PAR", "Paris", "Europe/Paris", 60, &WC_EU_CET, 48.85, 2.35, "France", "CET", "CEST"},
    {"BER", "Berlin", "Europe/Berlin", 60, &WC_EU_CET, 52.52, 13.40, "Germany", "CET", "CEST"},
    {"MOW", "Moscow", "Europe/Moscow", 180, NULL, 55.76, 37.62, "Russia", "MSK", NULL},
    {"DXB", "Dubai", "Asia/Dubai", 240, NULL, 25.20, 55.27, "United Arab Emirates", "GST", NULL},
    {"BOM", "Mumbai", "Asia/Kolkata", 330, NULL, 19.08, 72.88, "India", "IST", NULL},
    {"SGN", "Ho Chi Minh City", "Asia/Ho_Chi_Minh", 420, NULL, 10.82, 106.63, "Vietnam", "ICT", NULL},
    {"SIN", "Singapore", "Asia/Singapore", 480, NULL, 1.35, 103.82, "Singapore", "SGT", NULL},
    {"TYO", "Tokyo", "Asia/Tokyo", 540, NULL, 35.68, 139.69, "Japan", "JST", NULL},
    {"SYD", "Sydney", "Australia/Sydney", 600, &WC_SYD, -33.87, 151.21, "Australia", "AEST", "AEDT"},
    {"AKL", "Auckland", "Pacific/Auckland", 720, &WC_AKL, -36.85, 174.76, "New Zealand", "NZST", "NZDT"},
    {"Z00", "Baker Island", "Etc/fixed", -720, NULL, -0.2, -176.5, "Fixed UTC offset", "UTC", NULL},
    {"Z01", "Pago Pago", "Etc/fixed", -660, NULL, -14.3, -170.7, "Fixed UTC offset", "UTC", NULL},
    {"Z02", "Marquesas", "Etc/fixed", -570, NULL, -9.5, -139.5, "Fixed UTC offset", "UTC", NULL},
    {"Z03", "Gambier Islands", "Etc/fixed", -540, NULL, -23, -135, "Fixed UTC offset", "UTC", NULL},
    {"Z04", "Pitcairn", "Etc/fixed", -480, NULL, -25, -130, "Fixed UTC offset", "UTC", NULL},
    {"Z05", "Phoenix", "Etc/fixed", -420, NULL, 33.4, -112, "Fixed UTC offset", "UTC", NULL},
    {"Z06", "Guatemala", "Etc/fixed", -360, NULL, 14.6, -90.5, "Fixed UTC offset", "UTC", NULL},
    {"Z07", "Bogota", "Etc/fixed", -300, NULL, 4.7, -74, "Fixed UTC offset", "UTC", NULL},
    {"Z08", "San Juan", "Etc/fixed", -240, NULL, 18.5, -66, "Fixed UTC offset", "UTC", NULL},
    {"Z09", "UTC-03:30", "Etc/fixed", -210, NULL, 47, -52, "Fixed UTC offset", "UTC", NULL},
    {"Z10", "Buenos Aires", "Etc/fixed", -180, NULL, -34.6, -58.4, "Fixed UTC offset", "UTC", NULL},
    {"Z11", "South Georgia", "Etc/fixed", -120, NULL, -54, -36, "Fixed UTC offset", "UTC", NULL},
    {"Z12", "Cape Verde", "Etc/fixed", -60, NULL, 15, -23, "Fixed UTC offset", "UTC", NULL},
    {"Z13", "Accra", "Etc/fixed", 0, NULL, 5.6, -0.2, "Fixed UTC offset", "UTC", NULL},
    {"Z14", "Lagos", "Etc/fixed", 60, NULL, 6.5, 3.4, "Fixed UTC offset", "UTC", NULL},
    {"Z15", "Johannesburg", "Etc/fixed", 120, NULL, -26, 28, "Fixed UTC offset", "UTC", NULL},
    {"Z16", "Nairobi", "Etc/fixed", 180, NULL, -1.3, 36.8, "Fixed UTC offset", "UTC", NULL},
    {"Z17", "Tehran", "Etc/fixed", 210, NULL, 35.7, 51.4, "Fixed UTC offset", "UTC", NULL},
    {"Z18", "Muscat", "Etc/fixed", 240, NULL, 23.6, 58.4, "Fixed UTC offset", "UTC", NULL},
    {"Z19", "Kabul", "Etc/fixed", 270, NULL, 34.5, 69.2, "Fixed UTC offset", "UTC", NULL},
    {"Z20", "Karachi", "Etc/fixed", 300, NULL, 24.9, 67, "Fixed UTC offset", "UTC", NULL},
    {"Z21", "Kathmandu", "Etc/fixed", 345, NULL, 27.7, 85.3, "Fixed UTC offset", "UTC", NULL},
    {"Z22", "Dhaka", "Etc/fixed", 360, NULL, 23.8, 90.4, "Fixed UTC offset", "UTC", NULL},
    {"Z23", "Yangon", "Etc/fixed", 390, NULL, 16.8, 96.2, "Fixed UTC offset", "UTC", NULL},
    {"Z24", "Eucla", "Etc/fixed", 525, NULL, -31.7, 128.9, "Fixed UTC offset", "UTC", NULL},
    {"Z25", "Darwin", "Etc/fixed", 570, NULL, -12.5, 130.8, "Fixed UTC offset", "UTC", NULL},
    {"Z26", "Brisbane", "Etc/fixed", 600, NULL, -27.5, 153, "Fixed UTC offset", "UTC", NULL},
    {"Z27", "UTC+10:30", "Etc/fixed", 630, NULL, -31.5, 159, "Fixed UTC offset", "UTC", NULL},
    {"Z28", "Noumea", "Etc/fixed", 660, NULL, -22.3, 166.5, "Fixed UTC offset", "UTC", NULL},
    {"Z29", "Tarawa", "Etc/fixed", 720, NULL, 1.4, 173, "Fixed UTC offset", "UTC", NULL},
    {"Z30", "UTC+12:45", "Etc/fixed", 765, NULL, -44, -176, "Fixed UTC offset", "UTC", NULL},
    {"Z31", "Apia", "Etc/fixed", 780, NULL, -13.8, -171.8, "Fixed UTC offset", "UTC", NULL},
    {"Z32", "Kiritimati", "Etc/fixed", 840, NULL, 1.9, -157.4, "Fixed UTC offset", "UTC", NULL},
#define WC_GENERATE_CITIES
#include "worldclock_data.inc"
#undef WC_GENERATE_CITIES
};
const int WC_CITY_COUNT = (int)(sizeof WC_CITIES / sizeof WC_CITIES[0]);

/* West to east: HNL, LAX, DEN, CHI, NYC, LON, PAR, BER, MOW, DXB, BOM,
 * SIN, SGN, TYO, SYD, AKL. Singapore (103.82E) sits just west of
 * Ho Chi Minh City (106.63E). */
const int WC_MAP_ORDER[] = {16, 46, 47, 17, 4, 48, 18, 19, 20, 0, 21, 3, 22, 2, 1, 23, 24, 26, 25, 27, 28, 29, 5, 6, 30, 7, 31, 32, 8, 33, 9, 34, 36, 35, 10, 37, 38, 39, 12, 11, 40, 41, 13, 14, 42, 43, 44, 45, 15,
#define WC_GENERATE_ORDER
#include "worldclock_data.inc"
#undef WC_GENERATE_ORDER
};
const int WC_MAP_COUNT = (int)(sizeof WC_MAP_ORDER / sizeof WC_MAP_ORDER[0]);

struct wc_transition { int64_t utc; int offset; bool dst; const char *abbr; };
struct wc_span { int first, count; };
#include "worldclock_data.inc"

static const struct wc_transition *regional(const struct wc_city *city, int64_t utc)
{
    int i = (int)(city - WC_CITIES) - 49;
    if (i < 0 || i >= (int)(sizeof wc_spans / sizeof wc_spans[0])) return NULL;
    struct wc_span s = wc_spans[i];
    int lo = s.first, hi = lo + s.count;
    while (hi - lo > 1) {
        int mid = lo + (hi - lo) / 2;
        if (wc_transitions[mid].utc <= utc) lo = mid;
        else hi = mid;
    }
    return &wc_transitions[lo];
}

const char *wc_abbreviation(const struct wc_city *city, int64_t utc)
{
    const struct wc_transition *t = regional(city, utc);
    return t ? t->abbr : wc_is_dst(city, utc) && city->abbr_dst ? city->abbr_dst : city->abbr_std;
}

int wc_map_position(const struct wc_city *city)
{
    for (int i = 0; i < WC_MAP_COUNT; ++i)
        if (&WC_CITIES[WC_MAP_ORDER[i]] == city)
            return i;
    return 0;
}

static double wrap_lon(double dlon)
{
    while (dlon > 180.0)
        dlon -= 360.0;
    while (dlon < -180.0)
        dlon += 360.0;
    return dlon;
}

const struct wc_city *wc_nearest_city(double lon, double lat)
{
    /* Plain equirectangular distance, longitude wrapped at the date
     * line. The cities are far apart, so no cos(lat) scaling is needed
     * to tell them apart; this also keeps libm out of the Q2 build. */
    const struct wc_city *best = &WC_CITIES[0];
    double best_d2 = 1e30;
    for (int i = 0; i < WC_CITY_COUNT; ++i) {
        double dx = wrap_lon(WC_CITIES[i].lon - lon);
        double dy = WC_CITIES[i].lat - lat;
        double d2 = dx * dx + dy * dy;
        if (d2 < best_d2) {
            best_d2 = d2;
            best = &WC_CITIES[i];
        }
    }
    return best;
}

const struct wc_city *wc_nearest_longitude(double lon)
{
    const struct wc_city *best = &WC_CITIES[0];
    double best_d = 1e30;
    for (int i = 0; i < WC_CITY_COUNT; ++i) {
        double d = wrap_lon(WC_CITIES[i].lon - lon);
        if (d < 0)
            d = -d;
        if (d < best_d) {
            best_d = d;
            best = &WC_CITIES[i];
        }
    }
    return best;
}

int64_t wc_days_from_civil(int year, unsigned month, unsigned day)
{
    year -= month <= 2;
    int64_t era = (year >= 0 ? year : year - 399) / 400;
    unsigned yoe = (unsigned)(year - era * 400);
    unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (int64_t)doe - 719468;
}

void wc_civil_from_days(int64_t days, int *year, unsigned *month, unsigned *day)
{
    int64_t z = days + 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int64_t y = (int64_t)yoe + era * 400;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned mp = (5 * doy + 2) / 153;
    *day = doy - (153 * mp + 2) / 5 + 1;
    *month = mp + (mp < 10 ? 3 : -9);
    *year = (int)(y + (*month <= 2));
}

int wc_weekday(int year, unsigned month, unsigned day)
{
    /* 1970-01-01 was a Thursday; days_from_civil(1970,1,1) == 0. */
    int64_t d = wc_days_from_civil(year, month, day) + 4;
    int w = (int)(d % 7);
    return w < 0 ? w + 7 : w;
}

int wc_nth_weekday(int year, int month, int week, int dow)
{
    int first = wc_weekday(year, (unsigned)month, 1);
    int day = 1 + (dow - first + 7) % 7 + (week - 1) * 7;
    if (week == 5) {
        /* Last such weekday: the 5th occurrence, or the 4th if the
         * month is too short for a 5th. */
        static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        int dim = days[month - 1];
        if (month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))
            dim = 29;
        if (day > dim)
            day -= 7;
    }
    return day;
}

static int64_t transition_utc(const struct wc_city *city, int year, bool start)
{
    const struct wc_rule *r = city->dst;
    int month = start ? r->start_month : r->end_month;
    int week = start ? r->start_week : r->end_week;
    int dow = start ? r->start_dow : r->end_dow;
    int hour = start ? r->start_hour : r->end_hour;
    int day = wc_nth_weekday(year, month, week, dow);
    int64_t local_std = wc_days_from_civil(year, (unsigned)month, (unsigned)day) * 86400 +
                        (int64_t)hour * 3600;
    return local_std - (int64_t)city->base_min * 60;
}

bool wc_is_dst(const struct wc_city *city, int64_t utc_seconds)
{
    const struct wc_transition *t = regional(city, utc_seconds);
    if (t) return t->dst;
    if (!city->dst)
        return false;
    int64_t days = utc_seconds / 86400;
    if (utc_seconds < 0 && utc_seconds % 86400)
        --days;
    int year;
    unsigned month, day;
    wc_civil_from_days(days, &year, &month, &day);
    if (!city->dst->southern) {
        return utc_seconds >= transition_utc(city, year, true) &&
               utc_seconds < transition_utc(city, year, false);
    }
    /* Southern hemisphere: DST runs start(year) .. end(year+1), and
     * end(year) .. start(year) is standard time. */
    if (utc_seconds >= transition_utc(city, year, true) ||
        utc_seconds < transition_utc(city, year, false))
        return true;
    return false;
}

int wc_offset_minutes(const struct wc_city *city, int64_t utc_seconds)
{
    const struct wc_transition *t = regional(city, utc_seconds);
    if (t) return t->offset;
    return city->base_min + (wc_is_dst(city, utc_seconds) ? 60 : 0);
}

void wc_local_time(const struct wc_city *city, int64_t utc_seconds,
                   int *year, int *month, int *mday, int *hour, int *min,
                   int *sec, int *wday)
{
    int64_t local = utc_seconds + (int64_t)wc_offset_minutes(city, utc_seconds) * 60;
    int64_t days = local / 86400;
    int64_t rem = local % 86400;
    if (rem < 0) {
        rem += 86400;
        --days;
    }
    unsigned m, d;
    wc_civil_from_days(days, year, &m, &d);
    *month = (int)m;
    *mday = (int)d;
    *hour = (int)(rem / 3600);
    *min = (int)(rem / 60 % 60);
    *sec = (int)(rem % 60);
    *wday = wc_weekday(*year, (unsigned)*month, (unsigned)*mday);
}

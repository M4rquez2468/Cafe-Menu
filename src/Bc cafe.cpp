// bc_cafe.cpp - BC Cafe (console version), all in one file.
//
// A text-menu C++ program that shows what the Benedict College dining hall is
// serving, by day, meal and station. The menu itself is the MENU_CSV table
// below, so this one file is all the program needs. It uses only standard
// C++98, so it also builds on older compilers like Codeboard's.
// CSC 138, Team 4.
//
// Build and run:
//     g++ bc_cafe.cpp -o bc_cafe
//     ./bc_cafe            (bc_cafe.exe on Windows)
//
// Using it: type the number of an option and press Enter. 0 goes back.
//   1. What's being served right now (uses Eastern time, worked out from UTC)
//   2. Pick a day and meal (the next 7 days)
//   3. Browse a station (a meal today, or everything it makes)
//   4. Search dishes and ingredients
//   5. This week's daily specials
//   6. Dining hours
//   7. Settings: calories on or off (saved to settings.txt)
//
// Menu rules (for editing MENU_CSV):
//   - One dish per line, cells separated by commas. Don't put commas inside a
//     cell. Lists like ingredients use ';'.
//   - served_at codes: bk weekday breakfast, br weekend brunch, l lunch, d dinner.
//   - Hours: breakfast or brunch 7 AM-12 PM, lunch 12-5 PM, dinner 5 PM-12 AM,
//     closed overnight.
//   - A daily special has special = y and a special_day. It only shows on that
//     day, at its meals.
//
// Layout of this file: menu data, the classes (Date, MenuItem, Menu, Page and
// its seven pages, ConsoleApp), then the code for each, then main().
//
// ----------------------------------------------------------------------------
// CONCEPT MARKERS
// ----------------------------------------------------------------------------
// Every spot that shows a course concept has a comment starting with
// "// [CONCEPT: ...]" on the line above it. Search the file for "[CONCEPT:" to
// jump between them, or for one concept, e.g. "[CONCEPT: Inheritance]".
//
//   [CONCEPT: Classes]               Date, MenuItem, Menu, Page, the seven
//                                    ...Page classes, ConsoleApp (and the
//                                    Station struct).
//   [CONCEPT: Constructor]           Date(), Date(int, int, int), MenuItem(),
//                                    Menu() and ConsoleApp(), the ~ConsoleApp()
//                                    destructor, and places objects are created.
//   [CONCEPT: Getter]                Menu::items(), ConsoleApp::inputEnded()
//                                    and ConsoleApp::getShowCalories(): each
//                                    returns a private member, plus the places
//                                    getShowCalories() is called.
//   [CONCEPT: Setter]                ConsoleApp::setShowCalories() changes the
//                                    private showCalories_, plus the places it
//                                    is called.
//   [CONCEPT: Inheritance]           Page (base class) and the seven classes
//                                    derived from it with ": public Page".
//   [CONCEPT: Polymorphism]          Page's virtual functions, the overrides in
//                                    each derived class, the vector of Page
//                                    pointers, and the calls made through it
//                                    in ConsoleApp::run().
//   [CONCEPT: Function (internal)]   Member function written inside the class
//                                    body.
//   [CONCEPT: Function (external)]   Member function declared in the class but
//                                    written outside it with ClassName::
//   [CONCEPT: Function (non-member)] Plain function that belongs to no class
//                                    (toLower, trim, split, askMeal, main...).

#include <algorithm>
#include <cctype>
#include <ctime>
#include <fstream>
#include <iostream>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
using namespace std;

// ============================================================================
// The menu data
// ============================================================================

// Columns: id, name, station, classification, ingredients, special,
// special_day, served_at, calories_min, calories_max
const string MENU_CSV =
    "id,name,station,classification,ingredients,special,special_day,served_at,calories_min,calories_max\n"
    "alfredopasta,Alfredo pasta,casaitaliana,entree,fettuccine;cream;butter;parmesan;garlic,n,,l;d,600,900\n"
    "spaghetti,Spaghetti,casaitaliana,entree,spaghetti noodles;tomato sauce;garlic;onion;parmesan,n,,l;d,450,650\n"
    "nycitalianpizza,NYC Italian pizza,casaitaliana,entree,pizza dough;tomato sauce;mozzarella,n,,l;d,280,400\n"
    "risolli,Risolli,casaitaliana,entree,rice;parmesan;butter;onion;broth,n,,l;d,400,550\n"
    "assassinsspaghetti,Assassin's Spaghetti,casaitaliana,entree,spaghetti;tomato paste;chili flakes;garlic;olive oil,n,,l;d,500,700\n"
    "mozzarellaspecial,Mozzarella special,casaitaliana,entree,mozzarella;breadcrumbs;egg;marinara sauce,y,monday,l;d,400,600\n"
    "assortedmuffins,Assorted muffins,bcoven,bakery,flour;sugar;eggs;butter;milk,n,,bk;br,350,480\n"
    "bagels,Bagels,bcoven,bakery,flour;yeast;water;salt;sugar,n,,bk;br,250,320\n"
    "breakfastbreads,Breakfast breads,bcoven,bakery,flour;sugar;butter;eggs;cinnamon,n,,bk;br,200,350\n"
    "cerealandmilk,Cereal and milk,bcoven,breakfast,cereal;milk,n,,bk;br,180,280\n"
    "buildyourownwafflebar,Build-your-own waffle bar,bcoven,breakfast,waffle batter;syrup;whipped cream;fruit;butter,n,,bk;br,350,600\n"
    "spreadsandcondiments,Spreads and condiments,bcoven,condiment,butter;jelly;cream cheese;peanut butter;syrup,n,,bk;br,50,200\n"
    "cake,Cake,bcoven,dessert,flour;sugar;eggs;butter;vanilla,n,,l;d,300,450\n"
    "tiramisu,Tiramisu,bcoven,dessert,ladyfingers;mascarpone;espresso;eggs;cocoa,y,tuesday,l;d,400,500\n"
    "omelets,Omelets,southernhospitality,breakfast,eggs;cheese;ham;peppers;onion,n,,bk;br,250,450\n"
    "texastoast,Texas toast,southernhospitality,side,bread;butter;garlic,n,,bk;br;l;d,150,220\n"
    "jamabalaya,Jamabalaya,southernhospitality,entree,rice;sausage;chicken;peppers;onion,n,,l;d,450,650\n"
    "gizzards,Gizzards,southernhospitality,entree,chicken gizzards;flour;seasoning;oil,n,,l;d,300,450\n"
    "waffles,Waffles,southernhospitality,breakfast,flour;eggs;milk;butter;sugar,y,wednesday,bk;br,350,550\n"
    "calamarirings,Calamari rings,bikinibottomtavern,entree,squid;flour;egg;breadcrumbs;oil,n,,l;d,350,500\n"
    "fishandchips,Fish and chips,bikinibottomtavern,entree,fish;batter;potatoes;oil,n,,l;d,750,1000\n"
    "salmonandfriedrice,Salmon and fried rice,bikinibottomtavern,entree,salmon;rice;egg;soy sauce;peas,n,,l;d,600,800\n"
    "codfishsoup,Cod fish soup,bikinibottomtavern,soup,cod;broth;potatoes;onion;celery,n,,l;d,200,300\n"
    "daveysjonesspecial,Davey's Jones special,bikinibottomtavern,entree,seafood;butter;garlic,y,thursday,l;d,500,750\n"
    "lomein,Lo mein,internationalcuisine,entree,noodles;soy sauce;cabbage;carrots;onion,n,,l;d,450,650\n"
    "padthai,Pad thai,internationalcuisine,entree,rice noodles;egg;peanuts;tamarind;bean sprouts,n,,l;d,550,750\n"
    "hibachichickenandrice,Hibachi chicken and rice,internationalcuisine,entree,chicken;rice;soy sauce;butter;onion,n,,l;d,600,800\n"
    "shawarma,Shawarma,internationalcuisine,entree,chicken;pita;garlic sauce;tomato;pickles,n,,l;d,500,700\n"
    "goatbriyanai,Goat briyanai,internationalcuisine,entree,goat meat;basmati rice;yogurt;onion;spices,n,,l;d,650,850\n"
    "fajitas,Fajitas,internationalcuisine,entree,chicken;bell peppers;onion;tortillas;fajita seasoning,y,friday,l;d,500,750\n"
    "apple,Apple,edendiet,fruit,apple,n,,bk;br;l;d,80,110\n"
    "grapes,Grapes,edendiet,fruit,grapes,n,,bk;br;l;d,60,100\n"
    "cantaloupe,Cantaloupe,edendiet,fruit,cantaloupe,n,,bk;br;l;d,50,70\n"
    "oranges,Oranges,edendiet,fruit,oranges,n,,bk;br;l;d,60,85\n"
    "lettuce,Lettuce,edendiet,vegetable,lettuce,n,,l;d,5,15\n"
    "ham,Ham,edendiet,deli,ham,n,,l;d,100,150\n"
    "turkey,Turkey,edendiet,deli,turkey,n,,l;d,80,120\n"
    "bread,Bread,edendiet,deli,wheat flour;water;yeast,n,,bk;br;l;d,70,140\n"
    "olives,Olives,edendiet,topping,olives,n,,l;d,25,50\n"
    "pickles,Pickles,edendiet,topping,cucumbers;vinegar;salt;dill,n,,l;d,5,15\n"
    "jalapeno,Jalapeño,edendiet,topping,jalapeño peppers,n,,l;d,3,10\n"
    "chickenandwaffles,Chicken and waffles,southernhospitality,entree,fried chicken;waffles;butter;maple syrup,y,sunday,br,750,1000\n"
    "shrimpandgrits,Shrimp and grits,southernhospitality,entree,shrimp;grits;cheddar;butter;andouille sausage,y,saturday,br,500,700\n"
    "biscuitsandgravy,Biscuits and gravy,southernhospitality,breakfast,buttermilk biscuits;sausage gravy;black pepper,n,,br,450,650\n"
    "salmoncroquettes,Salmon croquettes,bikinibottomtavern,entree,salmon;breadcrumbs;egg;onion;seasoning,n,,br,300,450\n"
    "frenchtoast,French toast,bcoven,breakfast,brioche;eggs;milk;cinnamon;powdered sugar,n,,br,400,600\n"
    "cinnamonrolls,Cinnamon rolls,bcoven,bakery,flour;butter;brown sugar;cinnamon;cream cheese icing,n,,br,350,500\n"
    "breakfastpizza,Breakfast pizza,casaitaliana,entree,pizza dough;eggs;sausage;mozzarella;bell peppers,n,,br,350,500\n"
    "italianfrittata,Italian frittata,casaitaliana,breakfast,eggs;spinach;tomato;parmesan;onion,n,,br,250,400\n"
    "breakfastburrito,Breakfast burrito,internationalcuisine,entree,flour tortilla;eggs;potatoes;cheddar;salsa,n,,br,500,750\n"
    "yogurtparfait,Yogurt parfait,edendiet,breakfast,yogurt;granola;strawberries;blueberries;honey,n,,br,200,350\n"
    "scrambledeggs,Scrambled eggs,southernhospitality,side,eggs;butter;salt;pepper,n,,bk;br,140,220\n"
    "boiledeggs,Boiled eggs,southernhospitality,side,eggs,n,,bk;br,70,150\n"
    "grits,Grits,southernhospitality,side,grits;water;butter;salt,n,,bk;br,150,250\n"
    "cheesegrits,Cheese grits,southernhospitality,side,grits;cheddar;butter;milk,n,,bk;br,220,320\n"
    "porksausage,Pork sausage links,southernhospitality,side,pork;sage;salt;pepper,n,,bk;br,180,280\n"
    "turkeysausage,Turkey sausage links,southernhospitality,side,turkey;sage;salt;pepper,n,,bk;br,120,180\n"
    "bacon,Bacon,southernhospitality,side,pork belly;salt;sugar,n,,bk;br,120,180\n"
    "turkeybacon,Turkey bacon,southernhospitality,side,turkey;salt;sugar,n,,bk;br,70,120\n"
    "pancakes,Pancakes,southernhospitality,breakfast,flour;milk;eggs;butter;sugar,n,,bk;br,300,450\n"
    "milk,Milk,edendiet,drink,milk,n,,bk;br;l;d,100,150\n";

// One food station in the dining hall.
// [CONCEPT: Classes] Station is a struct: a class whose members are all public (data only, no functions).
struct Station {
    string id;         // as written in the station column of MENU_CSV
    string name;       // shown on screen
    string shortName;  // what kind of food it is
};

const int STATION_COUNT = 6;
const Station STATIONS[STATION_COUNT] = {
    {"casaitaliana", "Casa Italiana", "Italian"},
    {"bcoven", "BC Oven", "Bakery"},
    {"southernhospitality", "Southern Hospitality", "Comfort"},
    {"bikinibottomtavern", "Bikini Bottom Tavern", "Seafood"},
    {"internationalcuisine", "International Cuisine", "Global"},
    {"edendiet", "Eden Diet", "Fresh"},
};

// All of these lists start on Monday (weekday 0).
const string DAY_NAMES[7] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
const string SPECIAL_NAMES[7] = {"Mozzarella Monday", "Tiramisu Tuesday", "Waffle Wednesday",
                                 "Davey's Jones Thursday", "Fajita Friday", "Shrimp & Grits Saturday",
                                 "Chicken & Waffles Sunday"};
const string MONTH_NAMES[12] = {"January", "February", "March", "April", "May", "June", "July",
                                "August", "September", "October", "November", "December"};

// Meals of the day, with when each one starts and ends (same order as the enum).
enum Meal { CLOSED, BREAKFAST, LUNCH, DINNER };
const string MEAL_START[4] = {"", "7 AM", "12 PM", "5 PM"};
const string MEAL_END[4] = {"", "12 PM", "5 PM", "12 AM"};

const string LINE(52, '=');
const string THIN(52, '-');

// ============================================================================
// The classes
// ============================================================================

// A calendar day.
// [CONCEPT: Classes] class Date
class Date {
public:
    int year;
    int month;   // 0 = January ... 11 = December
    int day;     // 1 ... 31

    // [CONCEPT: Constructor] Default constructor (no arguments), declared here and written outside the class as Date::Date().
    Date();
    // [CONCEPT: Constructor] Constructor with parameters (declared here, written outside the class as Date::Date).
    Date(int y, int m, int d);

    static Date today();
    static int nowMinutes();        // minutes since midnight, Eastern time

    Date addDays(int n) const;
    int weekday() const;            // 0 = Monday ... 6 = Sunday
    string text() const;            // "Friday, November 13"
    // [CONCEPT: Function (internal)] Date::operator== is written inside the class body.
    bool operator==(const Date& other) const { return year == other.year && month == other.month && day == other.day; }
};

// One dish: one row of MENU_CSV.
// [CONCEPT: Classes] class MenuItem
class MenuItem {
public:
    string id;
    string name;
    string station;               // station id
    string classification;
    vector<string> ingredients;
    bool special;
    string specialDay;            // "monday" ... "sunday" (only for specials)
    vector<string> servedAt;      // "bk", "br", "l", "d"
    int caloriesMin;              // -1 = not listed
    int caloriesMax;

    // [CONCEPT: Constructor] MenuItem's default constructor: gives special and the calories their starting values.
    MenuItem();

    bool servedFor(const string& code) const;
    // [CONCEPT: Function (internal)] MenuItem::hasCalories is written inside the class body.
    bool hasCalories() const { return caloriesMin >= 0 && caloriesMax >= 0; }
    string calorieText() const;   // "600-900"
    string servedWords() const;   // "lunch and dinner"
};

// Every dish, plus the rules for what is served when.
// [CONCEPT: Classes] class Menu
class Menu {
public:
    // [CONCEPT: Constructor] Menu's constructor (declared here, written outside the class as Menu::Menu). It fills the menu from MENU_CSV.
    Menu();   // reads MENU_CSV

    // [CONCEPT: Getter] items() only returns the private member items_; code outside the class can read it but not change it.
    // [CONCEPT: Function (internal)] Menu::items is written inside the class body.
    const vector<MenuItem>& items() const { return items_; }

    // The special for a weekday (0 = Monday), or NULL if there isn't one.
    const MenuItem* specialFor(int weekday) const;

    // Dishes for one meal on one weekday. stationId = "all" or a station id.
    // That day's special comes first; specials from other days are left out.
    vector<const MenuItem*> servedAt(int weekday, Meal meal, const string& stationId) const;

    // Dishes whose name or ingredients contain the text (upper/lower case doesn't matter).
    vector<const MenuItem*> search(const string& text) const;

private:
    vector<MenuItem> items_;
};

class ConsoleApp;

// One option on the main menu. Each option is its own class, and the main menu
// keeps them all as Page pointers, calling show() without knowing which one it has.
// [CONCEPT: Classes] class Page
// [CONCEPT: Inheritance] Page is the base class. The seven ...Page classes below all inherit from it.
// [CONCEPT: Polymorphism] Page is abstract: label() and show() are pure virtual (= 0), so each derived class must write its own.
class Page {
public:
    // [CONCEPT: Polymorphism] Virtual destructor, so deleting a derived page through a Page pointer cleans up correctly.
    // [CONCEPT: Function (internal)] Page::Page is written inside the class body.
    virtual ~Page() {}
    virtual string label(const ConsoleApp& app) const = 0;   // text on the main menu
    virtual void show(ConsoleApp& app) = 0;                   // runs when picked
};

// [CONCEPT: Classes] class ServingNowPage (derived class)
// [CONCEPT: Inheritance] ServingNowPage inherits from Page (": public Page"), so a ServingNowPage is a Page.
// [CONCEPT: Polymorphism] ServingNowPage overrides Page's virtual label() and show() with its own versions.
class ServingNowPage : public Page {
public:
    string label(const ConsoleApp& app) const;
    void show(ConsoleApp& app);
};

// [CONCEPT: Classes] class PickDayPage (derived class)
// [CONCEPT: Inheritance] PickDayPage inherits from Page (": public Page"), so a PickDayPage is a Page.
// [CONCEPT: Polymorphism] PickDayPage overrides Page's virtual label() and show() with its own versions.
class PickDayPage : public Page {
public:
    // [CONCEPT: Function (internal)] PickDayPage::label is written inside the class body.
    string label(const ConsoleApp&) const { return "Pick a day and meal"; }
    void show(ConsoleApp& app);
};

// [CONCEPT: Classes] class StationPage (derived class)
// [CONCEPT: Inheritance] StationPage inherits from Page (": public Page"), so a StationPage is a Page.
// [CONCEPT: Polymorphism] StationPage overrides Page's virtual label() and show() with its own versions.
class StationPage : public Page {
public:
    // [CONCEPT: Function (internal)] StationPage::label is written inside the class body.
    string label(const ConsoleApp&) const { return "Browse a station"; }
    void show(ConsoleApp& app);
};

// [CONCEPT: Classes] class SearchPage (derived class)
// [CONCEPT: Inheritance] SearchPage inherits from Page (": public Page"), so a SearchPage is a Page.
// [CONCEPT: Polymorphism] SearchPage overrides Page's virtual label() and show() with its own versions.
class SearchPage : public Page {
public:
    // [CONCEPT: Function (internal)] SearchPage::label is written inside the class body.
    string label(const ConsoleApp&) const { return "Search dishes and ingredients"; }
    void show(ConsoleApp& app);
};

// [CONCEPT: Classes] class SpecialsPage (derived class)
// [CONCEPT: Inheritance] SpecialsPage inherits from Page (": public Page"), so a SpecialsPage is a Page.
// [CONCEPT: Polymorphism] SpecialsPage overrides Page's virtual label() and show() with its own versions.
class SpecialsPage : public Page {
public:
    // [CONCEPT: Function (internal)] SpecialsPage::label is written inside the class body.
    string label(const ConsoleApp&) const { return "This week's daily specials"; }
    void show(ConsoleApp& app);
};

// [CONCEPT: Classes] class HoursPage (derived class)
// [CONCEPT: Inheritance] HoursPage inherits from Page (": public Page"), so a HoursPage is a Page.
// [CONCEPT: Polymorphism] HoursPage overrides Page's virtual label() and show() with its own versions.
class HoursPage : public Page {
public:
    // [CONCEPT: Function (internal)] HoursPage::label is written inside the class body.
    string label(const ConsoleApp&) const { return "Dining hours"; }
    void show(ConsoleApp& app);
};

// [CONCEPT: Classes] class SettingsPage (derived class)
// [CONCEPT: Inheritance] SettingsPage inherits from Page (": public Page"), so a SettingsPage is a Page.
// [CONCEPT: Polymorphism] SettingsPage overrides Page's virtual label() and show() with its own versions.
class SettingsPage : public Page {
public:
    string label(const ConsoleApp& app) const;
    void show(ConsoleApp& app);
};

// The program itself: the main menu, reading what the user types, and the
// dish list and dish details that every page shares.
// [CONCEPT: Classes] class ConsoleApp
class ConsoleApp {
public:
    Menu menu;

    // [CONCEPT: Constructor] ConsoleApp's constructor: sets the starting values and creates the page objects.
    ConsoleApp();
    // [CONCEPT: Constructor] Destructor (the opposite of a constructor): runs when the object is destroyed and deletes the pages.
    ~ConsoleApp();
    void run();

    // Calories on or off. showCalories_ is private, so other code uses these.
    // [CONCEPT: Getter] getShowCalories() only returns the private member showCalories_; code outside the class can read it but not change it.
    // [CONCEPT: Function (internal)] ConsoleApp::getShowCalories is written inside the class body.
    bool getShowCalories() const { return showCalories_; }
    // [CONCEPT: Setter] setShowCalories() is the only way code outside the class can change the private member showCalories_.
    // [CONCEPT: Function (internal)] ConsoleApp::setShowCalories is written inside the class body.
    void setShowCalories(bool on) { showCalories_ = on; }

    void heading(const string& title) const;
    // Prints a numbered list of dishes and lets the user open one. Returns when they go back.
    void dishList(const vector<const MenuItem*>& items, const string& emptyMessage);
    void dishDetails(const MenuItem& item);
    // Reads a whole line ("" if input ended).
    string ask(const string& prompt);
    // Reads a number from lo to hi, asking again until it gets one. Returns -1 if
    // input ended or after 5 wrong answers in a row.
    int askNumber(const string& prompt, int lo, int hi);
    void pause();
    // [CONCEPT: Getter] inputEnded() only returns the private member ended_; code outside the class can read it but not change it.
    // [CONCEPT: Function (internal)] ConsoleApp::inputEnded is written inside the class body.
    bool inputEnded() const { return ended_; }
    void saveSettings() const;

private:
    // [CONCEPT: Polymorphism] One list of base-class (Page) pointers holds every kind of page.
    vector<Page*> pages_;
    bool showCalories_;
    bool ended_;

    void loadSettings();
    void banner();
};

// ============================================================================
// Small helper functions
// ============================================================================

// [CONCEPT: Function (non-member)] toLower() is a plain function that belongs to no class.
string toLower(string s) {
    for (size_t i = 0; i < s.size(); i++) s[i] = (char)tolower((unsigned char)s[i]);
    return s;
}

// 42 -> "42"
// [CONCEPT: Function (non-member)] toText() is a plain function that belongs to no class.
string toText(int n) {
    ostringstream out;
    out << n;
    return out.str();
}

// [CONCEPT: Function (non-member)] capitalize() is a plain function that belongs to no class.
string capitalize(string s) {
    if (!s.empty()) s[0] = (char)toupper((unsigned char)s[0]);
    return s;
}

// Removes spaces from both ends.
// [CONCEPT: Function (non-member)] trim() is a plain function that belongs to no class.
string trim(const string& s) {
    size_t a = 0, b = s.size();
    while (a < b && isspace((unsigned char)s[a])) a++;
    while (b > a && isspace((unsigned char)s[b - 1])) b--;
    return s.substr(a, b - a);
}

// Cuts "a;b;c" into {"a", "b", "c"}.
// [CONCEPT: Function (non-member)] split() is a plain function that belongs to no class.
vector<string> split(const string& s, char sep) {
    vector<string> parts;
    string piece;
    istringstream in(s);
    while (getline(in, piece, sep)) parts.push_back(piece);
    if (s.empty() || s[s.size() - 1] == sep) parts.push_back("");   // keep an empty last cell
    return parts;
}

// How many letters show on screen. A letter like "ñ" is stored as two bytes,
// so size() would count it twice and the calorie column wouldn't line up.
// [CONCEPT: Function (non-member)] shownLength() is a plain function that belongs to no class.
int shownLength(const string& s) {
    int n = 0;
    for (size_t i = 0; i < s.size(); i++)
        if (((unsigned char)s[i] & 0xC0) != 0x80) n++;
    return n;
}

// The station's full name, or the id itself if it isn't in STATIONS.
// [CONCEPT: Function (non-member)] stationName() is a plain function that belongs to no class.
string stationName(const string& id) {
    for (int i = 0; i < STATION_COUNT; i++)
        if (STATIONS[i].id == id) return STATIONS[i].name;
    return id;
}

// Breakfast/brunch 7 AM-12 PM, lunch 12-5 PM, dinner 5 PM-12 AM, closed overnight.
// [CONCEPT: Function (non-member)] mealAt() is a plain function that belongs to no class.
Meal mealAt(int minutes) {
    if (minutes < 7 * 60) return CLOSED;
    if (minutes < 12 * 60) return BREAKFAST;
    if (minutes < 17 * 60) return LUNCH;
    return DINNER;
}

// The served_at code for a meal: "bk", "br", "l" or "d".
// [CONCEPT: Function (non-member)] mealCode() is a plain function that belongs to no class.
string mealCode(Meal meal, bool weekend) {
    if (meal == BREAKFAST) return weekend ? "br" : "bk";
    if (meal == LUNCH) return "l";
    if (meal == DINNER) return "d";
    return "";
}

// [CONCEPT: Function (non-member)] mealName() is a plain function that belongs to no class.
string mealName(Meal meal, bool weekend) {
    if (meal == BREAKFAST) return weekend ? "Brunch" : "Breakfast";
    if (meal == LUNCH) return "Lunch";
    if (meal == DINNER) return "Dinner";
    return "Closed";
}

// 465 minutes -> "7:45 AM"
// [CONCEPT: Function (non-member)] formatTime() is a plain function that belongs to no class.
string formatTime(int minutes) {
    int h = minutes / 60, m = minutes % 60;
    int h12 = h % 12 == 0 ? 12 : h % 12;
    return toText(h12) + ":" + (m < 10 ? "0" : "") + toText(m) + (h < 12 ? " AM" : " PM");
}

// ============================================================================
// Date code
// ============================================================================

// ---------- Eastern time ----------
// Benedict College is in Columbia, SC, on US Eastern time. Online compilers
// like Codeboard run on servers set to UTC, so localtime() there comes out
// 5 hours ahead. Instead, the program takes UTC and converts it to Eastern
// itself, so the clock is right no matter where the program runs.
const int EASTERN_STANDARD_OFFSET = -5;   // EST = UTC-5 (EDT = UTC-4 in summer)

// Is this moment (given in Eastern *standard* time) inside daylight saving time?
// US rule: DST runs from 2 AM on the 2nd Sunday of March to 2 AM on the
// 1st Sunday of November.
// [CONCEPT: Function (non-member)] isDaylightSaving() is a plain function that belongs to no class.
bool isDaylightSaving(const tm& est) {
    int month = est.tm_mon;                                     // 0 = January
    if (month > 2 && month < 10) return true;                   // April - October
    if (month < 2 || month > 10) return false;                  // December - February
    int firstDayWeekday = (est.tm_wday - (est.tm_mday - 1) % 7 + 7) % 7;   // 0 = Sunday
    int firstSunday = 1 + (7 - firstDayWeekday) % 7;
    if (month == 2) {                                           // March
        int secondSunday = firstSunday + 7;
        if (est.tm_mday != secondSunday) return est.tm_mday > secondSunday;
        return est.tm_hour >= 2;                                // starts 2 AM EST
    }
    // November
    if (est.tm_mday != firstSunday) return est.tm_mday < firstSunday;
    return est.tm_hour < 1;                                     // ends 2 AM EDT = 1 AM EST
}

// The current date and time in Eastern time, worked out from UTC.
// [CONCEPT: Function (non-member)] easternNow() is a plain function that belongs to no class.
tm easternNow() {
    time_t now = time(NULL);
    time_t standard = now + EASTERN_STANDARD_OFFSET * 3600;
    tm est = *gmtime(&standard);
    if (!isDaylightSaving(est)) return est;
    time_t daylight = standard + 3600;
    return *gmtime(&daylight);
}

// Noon on a date, as the <ctime> library's tm. mktime() fixes values that
// spill over (day 32 becomes the 1st of the next month) and fills in the weekday.
// [CONCEPT: Function (non-member)] toTm() is a plain function that belongs to no class.
tm toTm(int y, int m, int d) {
    tm t;
    memset(&t, 0, sizeof(t));   // start with every field at 0
    t.tm_year = y - 1900;
    t.tm_mon = m;
    t.tm_mday = d;
    t.tm_hour = 12;
    t.tm_isdst = -1;
    mktime(&t);
    return t;
}

// [CONCEPT: Constructor] The default Date constructor: same name as the class, no return type. Starts at January 1, 2000.
// [CONCEPT: Function (external)] Date::Date is written outside the class body, using Date::
Date::Date() {
    year = 2000;
    month = 0;
    day = 1;
}

// [CONCEPT: Constructor] The Date(year, month, day) constructor: same name as the class, no return type.
// [CONCEPT: Function (external)] Date::Date is written outside the class body, using Date::
Date::Date(int y, int m, int d) {
    tm t = toTm(y, m, d);
    year = t.tm_year + 1900;
    month = t.tm_mon;
    day = t.tm_mday;
}

// [CONCEPT: Function (external)] Date::today is a member function written outside the class body, using Date::
Date Date::today() {
    tm t = easternNow();
    // [CONCEPT: Constructor] Creating a Date with no arguments calls the default constructor Date().
    Date d;
    d.year = t.tm_year + 1900;
    d.month = t.tm_mon;
    d.day = t.tm_mday;
    return d;
}

// [CONCEPT: Function (external)] Date::nowMinutes is a member function written outside the class body, using Date::
int Date::nowMinutes() {
    tm t = easternNow();
    return t.tm_hour * 60 + t.tm_min;
}

// [CONCEPT: Function (external)] Date::addDays is a member function written outside the class body, using Date::
Date Date::addDays(int n) const {
    // [CONCEPT: Constructor] Calls the Date(year, month, day) constructor to build the new date.
    return Date(year, month, day + n);
}

// [CONCEPT: Function (external)] Date::weekday is a member function written outside the class body, using Date::
int Date::weekday() const {
    // tm_wday counts from Sunday = 0; the app counts from Monday = 0
    return (toTm(year, month, day).tm_wday + 6) % 7;
}

// [CONCEPT: Function (external)] Date::text is a member function written outside the class body, using Date::
string Date::text() const {
    return DAY_NAMES[weekday()] + ", " + MONTH_NAMES[month] + " " + toText(day);
}

// ============================================================================
// MenuItem and Menu code
// ============================================================================

// [CONCEPT: Constructor] The MenuItem constructor: a new dish starts as not a special, with no calories listed (-1).
// [CONCEPT: Function (external)] MenuItem::MenuItem is written outside the class body, using MenuItem::
MenuItem::MenuItem() {
    special = false;
    caloriesMin = -1;
    caloriesMax = -1;
}

// [CONCEPT: Function (external)] MenuItem::servedFor is a member function written outside the class body, using MenuItem::
bool MenuItem::servedFor(const string& code) const {
    return find(servedAt.begin(), servedAt.end(), code) != servedAt.end();
}

// [CONCEPT: Function (external)] MenuItem::calorieText is a member function written outside the class body, using MenuItem::
string MenuItem::calorieText() const {
    return toText(caloriesMin) + "-" + toText(caloriesMax);
}

// [CONCEPT: Function (external)] MenuItem::servedWords is a member function written outside the class body, using MenuItem::
string MenuItem::servedWords() const {
    vector<string> words;
    for (size_t i = 0; i < servedAt.size(); i++) {
        string code = servedAt[i];
        if (code == "bk") words.push_back("breakfast");
        else if (code == "br") words.push_back("brunch");
        else if (code == "l") words.push_back("lunch");
        else if (code == "d") words.push_back("dinner");
    }
    string out;
    for (size_t i = 0; i < words.size(); i++) {
        if (i > 0) out += (i == words.size() - 1) ? " and " : ", ";
        out += words[i];
    }
    return out;
}

// Reads MENU_CSV: one dish per line, cells separated by commas.
// [CONCEPT: Constructor] The Menu constructor: runs by itself when a Menu object is created, so the menu is ready to use right away.
// [CONCEPT: Function (external)] Menu::Menu is written outside the class body, using Menu::
Menu::Menu() {
    istringstream in(MENU_CSV);
    string line;
    getline(in, line);   // skip the heading row
    while (getline(in, line)) {
        vector<string> cell = split(line, ',');
        if (cell.size() < 10) continue;   // blank or unfinished line
        // [CONCEPT: Constructor] Creating a MenuItem here calls the MenuItem() constructor.
        MenuItem item;
        item.id = cell[0];
        item.name = cell[1];
        item.station = cell[2];
        item.classification = cell[3];
        if (!cell[4].empty()) item.ingredients = split(cell[4], ';');
        item.special = cell[5] == "y";
        item.specialDay = cell[6];
        if (!cell[7].empty()) item.servedAt = split(cell[7], ';');
        if (!cell[8].empty()) item.caloriesMin = atoi(cell[8].c_str());
        if (!cell[9].empty()) item.caloriesMax = atoi(cell[9].c_str());
        items_.push_back(item);
    }
}

// [CONCEPT: Function (external)] Menu::specialFor is a member function written outside the class body, using Menu::
const MenuItem* Menu::specialFor(int weekday) const {
    for (size_t i = 0; i < items_.size(); i++)
        if (items_[i].special && items_[i].specialDay == toLower(DAY_NAMES[weekday])) return &items_[i];
    return NULL;
}

// [CONCEPT: Function (external)] Menu::servedAt is a member function written outside the class body, using Menu::
vector<const MenuItem*> Menu::servedAt(int weekday, Meal meal, const string& stationId) const {
    vector<const MenuItem*> specials, regular;
    string code = mealCode(meal, weekday >= 5);
    // Going station by station keeps each station's dishes together in the list
    for (int s = 0; s < STATION_COUNT; s++) {
        const Station& st = STATIONS[s];
        if (stationId != "all" && stationId != st.id) continue;
        for (size_t i = 0; i < items_.size(); i++) {
            const MenuItem& item = items_[i];
            if (item.station != st.id || !item.servedFor(code)) continue;
            if (!item.special) regular.push_back(&item);
            else if (item.specialDay == toLower(DAY_NAMES[weekday])) specials.push_back(&item);
        }
    }
    specials.insert(specials.end(), regular.begin(), regular.end());
    return specials;
}

// [CONCEPT: Function (external)] Menu::search is a member function written outside the class body, using Menu::
vector<const MenuItem*> Menu::search(const string& text) const {
    vector<const MenuItem*> found;
    string wanted = toLower(text);
    for (int s = 0; s < STATION_COUNT; s++) {
        for (size_t i = 0; i < items_.size(); i++) {
            const MenuItem& item = items_[i];
            if (item.station != STATIONS[s].id) continue;
            string words = toLower(item.name);
            for (size_t j = 0; j < item.ingredients.size(); j++) words += " " + toLower(item.ingredients[j]);
            if (words.find(wanted) != string::npos) found.push_back(&item);
        }
    }
    return found;
}

// ============================================================================
// ConsoleApp code
// ============================================================================

// ---------- settings (settings.txt, in the folder the program is started from) ----------
// [CONCEPT: Function (external)] ConsoleApp::loadSettings is a member function written outside the class body, using ConsoleApp::
void ConsoleApp::loadSettings() {
    ifstream in("settings.txt");
    string line;
    while (getline(in, line)) {
        // [CONCEPT: Setter] Uses the setter setShowCalories() to change the private showCalories_.
        if (line == "show_calories=0") setShowCalories(false);
        // [CONCEPT: Setter] Uses the setter setShowCalories() to change the private showCalories_.
        if (line == "show_calories=1") setShowCalories(true);
    }
}

// [CONCEPT: Function (external)] ConsoleApp::saveSettings is a member function written outside the class body, using ConsoleApp::
void ConsoleApp::saveSettings() const {
    ofstream out("settings.txt");
    // [CONCEPT: Getter] Uses the getter getShowCalories() to read the private showCalories_.
    out << "show_calories=" << (getShowCalories() ? 1 : 0) << "\n";
}

// ---------- input ----------
// [CONCEPT: Function (external)] ConsoleApp::ask is a member function written outside the class body, using ConsoleApp::
string ConsoleApp::ask(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) {
        ended_ = true;
        cout << "\n";
        return "";
    }
    return trim(s);
}

// [CONCEPT: Function (external)] ConsoleApp::askNumber is a member function written outside the class body, using ConsoleApp::
int ConsoleApp::askNumber(const string& prompt, int lo, int hi) {
    int badAnswers = 0;
    while (!ended_) {
        string s = ask(prompt);
        if (ended_) break;
        bool digits = !s.empty() && s.size() < 6;
        for (size_t i = 0; i < s.size(); i++)
            if (!isdigit((unsigned char)s[i])) digits = false;
        if (digits) {
            int n = atoi(s.c_str());
            if (n >= lo && n <= hi) return n;
        }
        // Stop after 5 bad answers in a row, so the program can't get stuck
        // asking forever (for example if the input is nothing but blank lines).
        badAnswers++;
        if (badAnswers >= 5) {
            cout << "  Too many answers that weren't a number from " << lo << " to " << hi << ". Closing.\n";
            ended_ = true;
            break;
        }
        cout << "  Please type a number from " << lo << " to " << hi << ".\n";
    }
    return -1;
}

// [CONCEPT: Function (external)] ConsoleApp::pause is a member function written outside the class body, using ConsoleApp::
void ConsoleApp::pause() {
    if (!ended_) ask("\nPress Enter to go back... ");
}

// ---------- printing ----------
// [CONCEPT: Function (external)] ConsoleApp::heading is a member function written outside the class body, using ConsoleApp::
void ConsoleApp::heading(const string& title) const {
    cout << "\n" << LINE << "\n  " << title << "\n" << LINE << "\n";
}

// [CONCEPT: Function (external)] ConsoleApp::banner is a member function written outside the class body, using ConsoleApp::
void ConsoleApp::banner() {
    Date d = Date::today();
    int now = Date::nowMinutes();
    Meal meal = mealAt(now);
    cout << "\n" << LINE << "\n"
         << "   BC CAFE  -  Benedict College Dining\n"
         << LINE << "\n"
         << "  " << d.text() << "  |  " << formatTime(now) << "\n";
    if (meal == CLOSED) cout << "  The cafe is closed. Opens at 7 AM.\n";
    else cout << "  Now serving: " << mealName(meal, d.weekday() >= 5) << " (until " << MEAL_END[(int)meal] << ")\n";
    const MenuItem* special = menu.specialFor(d.weekday());
    if (special) cout << "  Today's special: " << SPECIAL_NAMES[d.weekday()] << " - " << special->name << "\n";
    cout << THIN << "\n";
}

// [CONCEPT: Function (external)] ConsoleApp::dishList is a member function written outside the class body, using ConsoleApp::
void ConsoleApp::dishList(const vector<const MenuItem*>& items, const string& emptyMessage) {
    if (items.empty()) {
        cout << "  " << emptyMessage << "\n";
        pause();
        return;
    }
    while (!ended_) {
        string lastGroup;
        for (size_t i = 0; i < items.size(); i++) {
            const MenuItem& item = *items[i];
            // Specials get their own group at the top; other dishes are grouped by station
            string group = stationName(item.station);
            if (item.special && items.size() > 1) group = "Daily special (" + group + ")";
            if (group != lastGroup) {
                cout << "\n  " << group << "\n";
                lastGroup = group;
            }
            string line = (i + 1 < 10 ? "    " : "   ") + toText((int)i + 1) + ". " + item.name;
            if (item.special) line += "  [SPECIAL]";
            // [CONCEPT: Getter] Uses the getter getShowCalories() to read the private showCalories_.
            if (getShowCalories() && item.hasCalories()) {
                // Pad with spaces so the calories start in column 40
                int length = shownLength(line);
                int spaces = length < 40 ? 40 - length : 2;
                line += string(spaces, ' ') + item.calorieText() + " cal";
            }
            cout << line << "\n";
        }
        cout << "\n    0. Back\n";
        int n = askNumber("\nOpen a dish (number): ", 0, (int)items.size());
        if (n <= 0) return;
        dishDetails(*items[n - 1]);
    }
}

// [CONCEPT: Function (external)] ConsoleApp::dishDetails is a member function written outside the class body, using ConsoleApp::
void ConsoleApp::dishDetails(const MenuItem& item) {
    heading(item.name);
    cout << "  Station:      " << stationName(item.station) << "\n";
    if (item.special) {
        for (int wd = 0; wd < 7; wd++)
            if (item.specialDay == toLower(DAY_NAMES[wd]))
                cout << "  Special:      " << SPECIAL_NAMES[wd] << " (" << DAY_NAMES[wd] << "s only)\n";
    }
    string words = item.servedWords();
    cout << "  Served at:    " << (words.empty() ? "not listed" : words) << "\n";

    // The four meals as a little column of boxes: [x] served, [ ] not served
    const string labels[4] = {"Breakfast", "Brunch (weekends)", "Lunch", "Dinner"};
    const string codes[4] = {"bk", "br", "l", "d"};
    for (int i = 0; i < 4; i++)
        cout << "                [" << (item.servedFor(codes[i]) ? "x" : " ") << "] " << labels[i] << "\n";

    cout << "  Ingredients:  ";
    if (item.ingredients.empty()) cout << "not listed yet";
    for (size_t i = 0; i < item.ingredients.size(); i++) {
        if (i == 0) cout << capitalize(item.ingredients[i]);
        else cout << ", " << item.ingredients[i];
    }
    cout << "\n";

    // [CONCEPT: Getter] Uses the getter getShowCalories() to read the private showCalories_.
    if (getShowCalories() && item.hasCalories()) {
        int average = (item.caloriesMin + item.caloriesMax) / 2;
        int percent = average * 100 / 2000;
        int bars = min(20, (percent + 2) / 5);   // one # for every 5%
        cout << "  Calories:     " << item.calorieText() << " kcal (estimate)\n"
             << "                [" << string(bars, '#') << string(20 - bars, '.') << "] about " << percent
             << "% of a 2,000 kcal day\n";
    }
    cout << "\n  Menu items may contain allergens. If you have a food allergy or\n"
            "  dietary need, check with dining staff before eating.\n";
    pause();
}

// ---------- creating and cleaning up ----------
// Sets the starting values and creates one object for each main-menu option.
// [CONCEPT: Constructor] The ConsoleApp constructor: runs when the app object is created in main().
// [CONCEPT: Function (external)] ConsoleApp::ConsoleApp is written outside the class body, using ConsoleApp::
ConsoleApp::ConsoleApp() {
    showCalories_ = true;
    ended_ = false;
    // [CONCEPT: Constructor] new ...Page() constructs each page object (default constructors).
    // [CONCEPT: Polymorphism] Seven different derived objects are all stored as Page pointers in one vector.
    pages_.push_back(new ServingNowPage());
    pages_.push_back(new PickDayPage());
    pages_.push_back(new StationPage());
    pages_.push_back(new SearchPage());
    pages_.push_back(new SpecialsPage());
    pages_.push_back(new HoursPage());
    pages_.push_back(new SettingsPage());
}

// Deletes the page objects made with new in the constructor.
// [CONCEPT: Constructor] The destructor: runs by itself when the app object goes away, and frees the pages made with new.
// [CONCEPT: Function (external)] ConsoleApp::~ConsoleApp is written outside the class body, using ConsoleApp::
ConsoleApp::~ConsoleApp() {
    for (size_t i = 0; i < pages_.size(); i++) delete pages_[i];
}

// ---------- main loop ----------
// [CONCEPT: Function (external)] ConsoleApp::run is a member function written outside the class body, using ConsoleApp::
void ConsoleApp::run() {
    loadSettings();

    while (!ended_) {
        banner();
        for (size_t i = 0; i < pages_.size(); i++)
            // [CONCEPT: Polymorphism] label() is called through a Page pointer; the version that runs depends on the real page type.
            cout << "   " << i + 1 << ". " << pages_[i]->label(*this) << "\n";
        cout << "   0. Quit\n";
        int n = askNumber("\nChoose an option: ", 0, (int)pages_.size());
        if (n <= 0) break;
        // [CONCEPT: Polymorphism] Same call, different behavior: show() runs ServingNowPage::show, SearchPage::show, etc. depending on the pick.
        pages_[n - 1]->show(*this);
    }
    cout << "\nCome so hungry, you could eat a tiger!! Goodbye.\n";
}

// ============================================================================
// The pages: what each main-menu option does
// ============================================================================

// Asks which meal of a day to show. Returns CLOSED if the user went back.
// [CONCEPT: Function (non-member)] askMeal() is a plain function that belongs to no class.
Meal askMeal(ConsoleApp& app, const Date& day) {
    bool weekend = day.weekday() >= 5;
    cout << "\n   1. " << (weekend ? "Brunch   " : "Breakfast") << "   7 AM - 12 PM\n"
         << "   2. Lunch       12 PM -  5 PM\n"
         << "   3. Dinner       5 PM - 12 AM\n"
         << "   0. Back\n";
    int n = app.askNumber("\nWhich meal? ", 0, 3);
    return n <= 0 ? CLOSED : (Meal)n;
}

// Shows the dishes for one meal on one day. stationId = "all" or a station id.
// [CONCEPT: Function (non-member)] showMeal() is a plain function that belongs to no class.
void showMeal(ConsoleApp& app, const Date& day, Meal meal, const string& stationId) {
    string name = mealName(meal, day.weekday() >= 5);
    string title = name + " - " + day.text();
    if (stationId != "all") title += " - " + stationName(stationId);
    app.heading(title);
    cout << "  Served " << MEAL_START[(int)meal] << " to " << MEAL_END[(int)meal] << "\n";
    app.dishList(app.menu.servedAt(day.weekday(), meal, stationId),
                 "Nothing from this station at " + toLower(name) + ". Try another station or meal.");
}

// ---------- 1. Serving right now ----------
// [CONCEPT: Function (external)] ServingNowPage::label is a member function written outside the class body, using ServingNowPage::
string ServingNowPage::label(const ConsoleApp&) const {
    Meal meal = mealAt(Date::nowMinutes());
    if (meal == CLOSED) return "What's being served right now (closed)";
    return "What's being served right now (" + mealName(meal, Date::today().weekday() >= 5) + ")";
}

// [CONCEPT: Function (external)] ServingNowPage::show is a member function written outside the class body, using ServingNowPage::
void ServingNowPage::show(ConsoleApp& app) {
    Date today = Date::today();
    Meal meal = mealAt(Date::nowMinutes());
    if (meal == CLOSED) {
        app.heading("Closed right now");
        cout << "  The cafe is closed overnight. " << (today.weekday() >= 5 ? "Brunch" : "Breakfast")
             << " starts at 7 AM.\n";
        app.pause();
        return;
    }
    showMeal(app, today, meal, "all");
}

// ---------- 2. Pick a day and meal ----------
// [CONCEPT: Function (external)] PickDayPage::show is a member function written outside the class body, using PickDayPage::
void PickDayPage::show(ConsoleApp& app) {
    Date today = Date::today();
    app.heading("Pick a day");
    for (int i = 0; i < 7; i++) {
        string tag = i == 0 ? "  (today)" : i == 1 ? "  (tomorrow)" : "";
        cout << "   " << i + 1 << ". " << today.addDays(i).text() << tag << "\n";
    }
    cout << "   0. Back\n";
    int n = app.askNumber("\nWhich day? ", 0, 7);
    if (n <= 0) return;
    Date day = today.addDays(n - 1);
    Meal meal = askMeal(app, day);
    if (meal != CLOSED) showMeal(app, day, meal, "all");
}

// ---------- 3. Browse a station ----------
// [CONCEPT: Function (external)] StationPage::show is a member function written outside the class body, using StationPage::
void StationPage::show(ConsoleApp& app) {
    while (!app.inputEnded()) {
        app.heading("Stations");
        for (int i = 0; i < STATION_COUNT; i++)
            cout << "   " << i + 1 << ". " << STATIONS[i].name << "  (" << STATIONS[i].shortName << ")\n";
        cout << "   0. Back\n";
        int n = app.askNumber("\nWhich station? ", 0, STATION_COUNT);
        if (n <= 0) return;
        const Station& st = STATIONS[n - 1];

        Date today = Date::today();
        cout << "\n  " << st.name << ": show what it serves today at..."
             << "\n   1. " << (today.weekday() >= 5 ? "Brunch" : "Breakfast") << "\n   2. Lunch\n   3. Dinner\n"
             << "   4. Everything this station makes\n   0. Back\n";
        int m = app.askNumber("\nChoose: ", 0, 4);
        if (m <= 0) continue;
        if (m == 4) {
            vector<const MenuItem*> all;
            const vector<MenuItem>& items = app.menu.items();
            for (size_t i = 0; i < items.size(); i++)
                if (items[i].station == st.id) all.push_back(&items[i]);
            app.heading("Everything at " + st.name);
            app.dishList(all, "This station has no dishes in the menu yet.");
        } else {
            showMeal(app, today, (Meal)m, st.id);
        }
    }
}

// ---------- 4. Search ----------
// [CONCEPT: Function (external)] SearchPage::show is a member function written outside the class body, using SearchPage::
void SearchPage::show(ConsoleApp& app) {
    while (!app.inputEnded()) {
        app.heading("Search");
        cout << "  Type a dish or ingredient (try: rice, waffles, grits, pizza, chicken).\n"
             << "  Press Enter on an empty line to go back.\n";
        string text = app.ask("\nSearch: ");
        if (text.empty()) return;
        vector<const MenuItem*> found = app.menu.search(text);
        cout << "\n  " << found.size() << (found.size() == 1 ? " match" : " matches") << " for \"" << text << "\"\n";
        app.dishList(found, "Nothing on the menu matches \"" + text + "\".");
    }
}

// ---------- 5. Specials ----------
// [CONCEPT: Function (external)] SpecialsPage::show is a member function written outside the class body, using SpecialsPage::
void SpecialsPage::show(ConsoleApp& app) {
    while (!app.inputEnded()) {
        Date today = Date::today();
        Date monday = today.addDays(-today.weekday());
        app.heading("This week's daily specials");
        vector<const MenuItem*> list;
        for (int i = 0; i < 7; i++) {
            Date d = monday.addDays(i);
            const MenuItem* special = app.menu.specialFor(i);
            cout << "  " << (d == today ? ">" : " ") << " " << d.text() << "\n";
            if (special) {
                list.push_back(special);
                cout << "     " << list.size() << ". " << SPECIAL_NAMES[i] << ": " << special->name << "\n"
                     << "        " << stationName(special->station) << ", " << special->servedWords() << "\n";
            } else {
                cout << "        No special this day.\n";
            }
        }
        cout << "\n  > = today\n     0. Back\n";
        int n = app.askNumber("\nOpen a special (number): ", 0, (int)list.size());
        if (n <= 0) return;
        app.dishDetails(*list[n - 1]);
    }
}

// ---------- 6. Hours ----------
// [CONCEPT: Function (external)] HoursPage::show is a member function written outside the class body, using HoursPage::
void HoursPage::show(ConsoleApp& app) {
    app.heading("Dining hours");
    cout << "  Breakfast (Mon-Fri)   7:00 AM - 12:00 PM\n"
         << "  Brunch (Sat-Sun)      7:00 AM - 12:00 PM\n"
         << "  Lunch                12:00 PM -  5:00 PM\n"
         << "  Dinner                5:00 PM - 12:00 AM\n"
         << "  Closed overnight     12:00 AM -  7:00 AM\n";
    app.pause();
}

// ---------- 7. Settings ----------
// [CONCEPT: Function (external)] SettingsPage::label is a member function written outside the class body, using SettingsPage::
string SettingsPage::label(const ConsoleApp& app) const {
    // [CONCEPT: Getter] Uses the getter getShowCalories() to read the private showCalories_.
    return string("Settings (calories: ") + (app.getShowCalories() ? "on" : "off") + ")";
}

// [CONCEPT: Function (external)] SettingsPage::show is a member function written outside the class body, using SettingsPage::
void SettingsPage::show(ConsoleApp& app) {
    while (!app.inputEnded()) {
        app.heading("Settings");
        // [CONCEPT: Getter] Uses the getter getShowCalories() to read the private showCalories_.
        cout << "   1. Show calories: " << (app.getShowCalories() ? "ON" : "OFF") << "  (choose to switch)\n"
             << "   0. Back\n";
        int n = app.askNumber("\nChoose: ", 0, 1);
        if (n <= 0) return;
        // [CONCEPT: Setter] Flips calories on/off: reads the value with the getter, then changes it with the setter.
        // [CONCEPT: Getter] getShowCalories() reads the private value (used here together with the setter).
        app.setShowCalories(!app.getShowCalories());
        app.saveSettings();
    }
}

// ============================================================================
// main
// ============================================================================

// [CONCEPT: Function (non-member)] main() is a plain function that belongs to no class; the program starts here.
int main() {
#if defined(_WIN32)
    SetConsoleOutputCP(CP_UTF8);   // so names like "Jalapeño" print correctly
    SetConsoleCP(CP_UTF8);
#endif
    // [CONCEPT: Constructor] Creating the ConsoleApp calls ConsoleApp(), which also runs Menu's constructor for its menu member.
    ConsoleApp app;
    app.run();
    return 0;
}

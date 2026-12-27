// TUDO BEM?: everything that is said and learned comes from the text files in data/text
#pragma once
#include <string>
#include <vector>

namespace TB {
// the language of the explanations: German or English; the texts are in data/text and data/text/en
bool en();
void setEnglish(bool on);     // reads the texts again: only between two screens
inline const char* tr(const char* de, const char* english) { return en() ? english : de; }
// the player says "obrigado" or "obrigada": {masculine|feminine} in any text
bool fem();
void setFem(bool f);
std::string g(const std::string& s);

struct Answer {
  int pts = 3; std::string pt, de, mood, note;       // pt: tiles that hold several words are written with _
  bool reply = false; std::string rpt, rde;          // what the other one says to it
};
struct Item {
  enum Kind { INTRO, SAY, HEAR, MUMBLE, BUILD, CHOOSE, TIP } kind = SAY;
  std::string mood, pt, de;                          // SAY, HEAR, MUMBLE; TIP: pt is the title; INTRO: de is the text; BUILD, CHOOSE: de is the task
  std::string ask; std::vector<std::string> options; // HEAR: the question, the first option is right
  std::vector<Answer> ok;                            // BUILD: the sentences that work; CHOOSE: the choices
  std::vector<std::string> extra;                    // BUILD: tiles that belong to no solution
  std::vector<std::pair<std::string, std::string>> wrong;  // BUILD: a wrong word and what to say about it
};
struct Scene {
  std::string id, title, bg, who, goal, call; int station = 0;   // call: the sentence that sends the player there
  float vx = 0.5f, vy = 0.5f, zoom = 1; bool evening = false, finale = false;   // the part of the picture that is shown
  std::vector<std::string> needs, stickers; std::string unlock, recipe;
  std::vector<Item> items;
};
struct Person { std::string id, name; int col = 0; };      // col: where the person stands at the station, 0 left .. 2 right
struct Station { std::string title, bg, game, gameLabel, music, gameCall; std::vector<Person> people; std::vector<int> scenes; };
struct Recipe { std::string id, title, what, from, word, hilde; std::vector<std::pair<std::string, std::string>> parts; std::vector<std::string> steps; };
struct Level { std::string title, note; };
struct Ware { std::string id, one, many; bool fem = false; int price = 0; std::string de; };
struct Order { int level = 1; std::string who; std::vector<std::pair<int, int>> want; std::string pt, de; };   // want: ware, number
struct Thanks { std::string who, pt, de; bool good; };
struct Pair { int level = 1; std::string a, aDe, b, bDe, note; };
struct Thing { std::string id, pt, de; };                                              // in the kitchen, and the animals
struct Task { int level = 1; std::string pt, de; std::vector<int> want; };             // kitchen: things in order; safari: one animal
struct Verb { int level = 1; std::string inf, de, form[4]; };                          // eu, você, nós, vocês
struct Conj {                                                                          // the table of a verb
  int kind = 0; std::string inf, de, form[3][4], ger;                                  // kind 1: first page, 2: only "it"; today, yesterday, in the old days
  size_t stem(int t, int p) const;                                                     // so many bytes of the form are the stem
  bool regular(int t, int p) const;
};
struct Gap { int verb = 0, tense = 0, person = 0; std::string who, before, form, after, de; std::string whole() const { return before + form + after; } };
struct Verse { int level = 1; std::string lines[4], right, wrong[2], de; std::string spoken() const; };
struct Plan { int level = 1; std::string pt, de, note; int day = 0, part = -1; };
struct Sticker { std::string id, title, text; int station = 0; };
struct Word { std::string scene, pt, de, hint; int index = 0; };
struct Gloss { std::string de, base; };

namespace Content {
bool load(const std::string& dir);      // in the language that is set
extern std::vector<Scene> scenes;
extern std::vector<Ware> wares;
extern std::vector<Order> orders;
extern std::vector<Thanks> thanks;
extern std::vector<Pair> pairs;
extern std::vector<Level> earLevels, drumLevels, verseLevels, weekLevels;
extern std::vector<Station> stations;
extern std::vector<Recipe> recipes;
extern std::vector<Thing> things, animals;
extern std::vector<Task> tasks, clues;
extern std::vector<Verb> verbs;
extern std::vector<Conj> tables;
extern std::vector<Gap> gaps;
extern std::vector<Verse> verses;
extern std::vector<Plan> plans;
extern std::vector<Sticker> stickers;
extern std::vector<Word> words;
const Scene* scene(const std::string& id);
const Sticker* sticker(const std::string& id);
const Recipe* recipe(const std::string& id);
int stationOf(const std::string& sceneOrGame);        // -1 if unknown
std::string nameOf(const std::string& person);
bool properName(const std::string& tile);             // a tile that keeps its capital letters
const Gloss* gloss(const std::string& word);          // for a word form, nullptr if unknown
const Word* entryFor(const std::string& word);        // the entry of the notebook that stands for a word form ("filho" -> "o filho / a filha")
std::string recordingOf(const std::string& word);     // the text under which a word was recorded
}  // namespace Content

std::string shown(const std::string& s);             // "Dona_Lúcia" -> "Dona Lúcia"
std::string lower(const std::string& s);             // also for ã, É ...
std::string bare(const std::string& w);              // without punctuation around it
std::vector<std::string> wordsOf(const std::string& s);   // split at spaces, punctuation kept
std::string ptNumber(int n);                         // 0 .. 999 in Portuguese
}  // namespace TB

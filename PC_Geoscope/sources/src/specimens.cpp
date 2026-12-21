// GEOSCOPE: the specimens of the cabinet – 32 minerals with their properties for the field lab, 14 rocks,
// 8 volcanic and 5 deep-sea finds – each with a short fact in English and German
#include "game.h"

namespace GEO {
static const Rgb WHITE{246, 244, 238}, GREY{150, 150, 150}, DARK{40, 42, 40}, NONE{0, 0, 0};
#define NOUV 0, Rgb{0, 0, 0}

// formula, hardness min/max, streak (en, de, colour, harder than the plate), luster, cleavage, density, magnet, acid, uv, lens, level
static const MineralData M_QUARTZ{"SiO₂", 7, 7, "none – it scratches the plate", "keiner – es ritzt die Platte", WHITE, true, "vitreous", "Glasglanz",
  "none; shell-like (conchoidal) fracture", "keine; muscheliger Bruch", 2.65f, 0, 0, NOUV, "six-sided prisms with pointed ends", "sechsseitige Säulen mit spitzen Enden", 0};
static const MineralData M_ORTHO{"KAlSi₃O₈", 6, 6, "white", "weiß", WHITE, false, "vitreous", "Glasglanz",
  "two directions at 90°", "zwei Richtungen im 90°-Winkel", 2.56f, 0, 0, NOUV, "blocky pink crystals, often twinned", "klotzige rosa Kristalle, oft verzwillingt", 0};
static const MineralData M_LABRA{"(Ca,Na)Al(Al,Si)Si₂O₈", 6, 6.5f, "white", "weiß", WHITE, false, "vitreous", "Glasglanz",
  "two directions at about 86°", "zwei Richtungen im Winkel von etwa 86°", 2.7f, 0, 0, NOUV, "fine parallel stripes on the faces; a blue-green shimmer", "feine parallele Streifen auf den Flächen; ein blaugrüner Schimmer", 2};
static const MineralData M_MUSC{"KAl₂(AlSi₃O₁₀)(OH)₂", 2, 2.5f, "white", "weiß", WHITE, false, "pearly", "Perlmuttglanz",
  "one perfect – it peels into thin sheets", "eine vollkommene – lässt sich in dünne Blättchen spalten", 2.8f, 0, 0, NOUV, "thin, clear, elastic sheets", "dünne, klare, elastische Blättchen", 0};
static const MineralData M_BIOT{"K(Mg,Fe)₃AlSi₃O₁₀(OH)₂", 2.5f, 3, "white to grey", "weiß bis grau", Rgb{200, 196, 188}, false, "pearly to submetallic", "Perlmutt- bis Halbmetallglanz",
  "one perfect – it peels into thin sheets", "eine vollkommene – lässt sich in dünne Blättchen spalten", 3.1f, 0, 0, NOUV, "black, shiny, bendable flakes", "schwarze, glänzende, biegsame Blättchen", 0};
static const MineralData M_OLIV{"(Mg,Fe)₂SiO₄", 6.5f, 7, "none – it scratches the plate", "keiner – es ritzt die Platte", WHITE, true, "vitreous", "Glasglanz",
  "poor; conchoidal fracture", "schlecht; muscheliger Bruch", 3.3f, 0, 0, NOUV, "bottle-green glassy grains", "flaschengrüne, glasige Körner", 1};
static const MineralData M_AUG{"(Ca,Mg,Fe)₂Si₂O₆", 5.5f, 6, "greenish grey", "grünlich grau", Rgb{150, 160, 145}, false, "vitreous", "Glasglanz",
  "two directions at nearly 90° (87°)", "zwei Richtungen fast im rechten Winkel (87°)", 3.3f, 0, 0, NOUV, "dark green, stubby eight-sided prisms", "dunkelgrüne, gedrungene achtseitige Säulen", 1};
static const MineralData M_HORN{"Ca₂(Mg,Fe,Al)₅(Al,Si)₈O₂₂(OH)₂", 5, 6, "greenish grey", "grünlich grau", Rgb{150, 162, 150}, false, "vitreous", "Glasglanz",
  "two directions at 56° and 124°", "zwei Richtungen im Winkel von 56° und 124°", 3.2f, 0, 0, NOUV, "black, long six-sided prisms", "schwarze, lange sechsseitige Säulen", 1};
static const MineralData M_GARN{"Fe₃Al₂(SiO₄)₃", 6.5f, 7.5f, "none – it scratches the plate", "keiner – es ritzt die Platte", WHITE, true, "vitreous", "Glasglanz",
  "none", "keine", 4.2f, 0, 0, NOUV, "deep red crystals with twelve rhombic faces", "tiefrote Kristalle mit zwölf Rautenflächen", 1};
static const MineralData M_CALC{"CaCO₃", 3, 3, "white", "weiß", WHITE, false, "vitreous", "Glasglanz",
  "three directions, not at 90° – rhombohedra", "drei Richtungen, nicht rechtwinklig – Rhomboeder", 2.71f, 0, 2, 1, Rgb{255, 120, 150}, "clear rhombs that show lines behind them twice", "klare Rhomben, durch die man Linien doppelt sieht", 0};
static const MineralData M_DOLO{"CaMg(CO₃)₂", 3.5f, 4, "white", "weiß", WHITE, false, "vitreous to pearly", "Glas- bis Perlmuttglanz",
  "three directions, not at 90° – rhombohedra", "drei Richtungen, nicht rechtwinklig – Rhomboeder", 2.85f, 0, 1, NOUV, "pinkish crystals with curved, saddle-shaped faces", "rosa Kristalle mit gekrümmten, sattelförmigen Flächen", 2};
static const MineralData M_GYPS{"CaSO₄·2H₂O", 2, 2, "white", "weiß", WHITE, false, "vitreous to pearly", "Glas- bis Perlmuttglanz",
  "one perfect", "eine vollkommene", 2.3f, 0, 0, NOUV, "clear blades, some like a swallow's tail", "klare Klingen, manche wie ein Schwalbenschwanz", 0};
static const MineralData M_HALI{"NaCl", 2.5f, 2.5f, "white", "weiß", WHITE, false, "vitreous", "Glasglanz",
  "three directions at 90° – cubes", "drei Richtungen im rechten Winkel – Würfel", 2.17f, 0, 0, NOUV, "colourless cubes, some with stepped hollow faces", "farblose Würfel, manche mit treppenartig vertieften Flächen", 0};
static const MineralData M_FLUO{"CaF₂", 4, 4, "white", "weiß", WHITE, false, "vitreous", "Glasglanz",
  "four directions – octahedra", "vier Richtungen – Oktaeder", 3.18f, 0, 0, 1, Rgb{110, 150, 255}, "purple and green cubes", "violette und grüne Würfel", 0};
static const MineralData M_APAT{"Ca₅(PO₄)₃(F,Cl,OH)", 5, 5, "white", "weiß", WHITE, false, "vitreous", "Glasglanz",
  "poor", "schlecht", 3.2f, 0, 0, NOUV, "green-blue six-sided prisms", "grünblaue sechsseitige Säulen", 1};
static const MineralData M_TALC{"Mg₃Si₄O₁₀(OH)₂", 1, 1, "white", "weiß", WHITE, false, "pearly to greasy", "Perlmutt- bis Fettglanz",
  "one perfect", "eine vollkommene", 2.75f, 0, 0, NOUV, "pale green flakes that feel like soap", "blassgrüne Schuppen, die sich wie Seife anfühlen", 0};
static const MineralData M_CORU{"Al₂O₃", 9, 9, "none – it scratches the plate", "keiner – es ritzt die Platte", WHITE, true, "adamantine to vitreous", "Diamant- bis Glasglanz",
  "none (it parts along planes)", "keine (Absonderung nach Flächen)", 4.0f, 0, 0, NOUV, "barrel-shaped six-sided crystals", "tonnenförmige sechsseitige Kristalle", 3};
static const MineralData M_TOPA{"Al₂SiO₄(F,OH)₂", 8, 8, "none – it scratches the plate", "keiner – es ritzt die Platte", WHITE, true, "vitreous", "Glasglanz",
  "one perfect, across the prism", "eine vollkommene, quer zur Säule", 3.55f, 0, 0, NOUV, "clear golden prisms with lengthwise grooves", "klare goldene Säulen mit Längsrillen", 3};
static const MineralData M_PYRI{"FeS₂", 6, 6.5f, "greenish black", "grünlich schwarz", Rgb{40, 48, 38}, false, "metallic", "Metallglanz",
  "none", "keine", 5.0f, 0, 0, NOUV, "brassy cubes with fine grooves on the faces", "messinggelbe Würfel mit feinen Rillen auf den Flächen", 0};
static const MineralData M_GALE{"PbS", 2.5f, 2.5f, "lead grey", "bleigrau", Rgb{105, 108, 112}, false, "metallic", "Metallglanz",
  "three directions at 90° – cubes", "drei Richtungen im rechten Winkel – Würfel", 7.5f, 0, 0, NOUV, "bright silver-grey cubes", "hell glänzende silbergraue Würfel", 0};
static const MineralData M_MAGN{"Fe₃O₄", 5.5f, 6.5f, "black", "schwarz", Rgb{30, 30, 30}, false, "metallic", "Metallglanz",
  "none", "keine", 5.2f, 2, 0, NOUV, "black octahedra", "schwarze Oktaeder", 0};
static const MineralData M_HEMA{"Fe₂O₃", 5.5f, 6.5f, "reddish brown", "rotbraun", Rgb{140, 52, 40}, false, "metallic to earthy", "Metallglanz bis matt",
  "none", "keine", 5.3f, 0, 0, NOUV, "steel-grey plates and red, kidney-shaped lumps", "stahlgraue Tafeln und rote, nierenförmige Knollen", 1};
static const MineralData M_CHAL{"CuFeS₂", 3.5f, 4, "greenish black", "grünlich schwarz", Rgb{42, 50, 36}, false, "metallic", "Metallglanz",
  "poor", "schlecht", 4.2f, 0, 0, NOUV, "brass yellow with a blue-purple tarnish", "messinggelb mit blauviolettem Anlauf", 2};
static const MineralData M_SPHA{"ZnS", 3.5f, 4, "pale yellow-brown", "hell gelbbraun", Rgb{214, 190, 140}, false, "resinous", "Harzglanz",
  "six directions – dodecahedra", "sechs Richtungen – Dodekaeder", 4.0f, 0, 0, NOUV, "brown, resin-like crystals with many shiny faces", "braune, harzartige Kristalle mit vielen glänzenden Flächen", 2};
static const MineralData M_MALA{"Cu₂CO₃(OH)₂", 3.5f, 4, "light green", "hellgrün", Rgb{130, 200, 150}, false, "silky", "Seidenglanz",
  "poor", "schlecht", 4.0f, 0, 2, NOUV, "bands of light and dark green", "Bänder in hellem und dunklem Grün", 1};
static const MineralData M_AZUR{"Cu₃(CO₃)₂(OH)₂", 3.5f, 4, "light blue", "hellblau", Rgb{120, 160, 220}, false, "vitreous", "Glasglanz",
  "good", "gut", 3.8f, 0, 2, NOUV, "deep blue little crystals", "tiefblaue kleine Kristalle", 2};
static const MineralData M_GRAP{"C", 1, 2, "black grey", "schwarzgrau", Rgb{60, 62, 64}, false, "metallic to dull", "Metallglanz bis matt",
  "one perfect", "eine vollkommene", 2.2f, 0, 0, NOUV, "soft grey flakes that leave marks on the paper", "weiche graue Schuppen, die auf Papier abfärben", 1};
static const MineralData M_SULF{"S", 1.5f, 2.5f, "pale yellow", "hellgelb", Rgb{238, 224, 150}, false, "resinous", "Harzglanz",
  "poor", "schlecht", 2.07f, 0, 0, NOUV, "bright yellow crystals; a faint smell", "leuchtend gelbe Kristalle; ein leichter Geruch", 1};
static const MineralData M_BARI{"BaSO₄", 3, 3.5f, "white", "weiß", WHITE, false, "vitreous to pearly", "Glas- bis Perlmuttglanz",
  "three directions, two of them at 90°", "drei Richtungen, zwei davon im rechten Winkel", 4.5f, 0, 0, NOUV, "white flat crystals", "weiße, flache Kristalle", 2};
static const MineralData M_KYAN{"Al₂SiO₅", 4.5f, 7, "white", "weiß", WHITE, false, "vitreous to pearly", "Glas- bis Perlmuttglanz",
  "one perfect", "eine vollkommene", 3.6f, 0, 0, NOUV, "long blue blades", "lange blaue Klingen", 3};
static const MineralData M_TOUR{"Na(Fe,Mg)₃Al₆(BO₃)₃Si₆O₁₈(OH)₄", 7, 7.5f, "none – it scratches the plate", "keiner – es ritzt die Platte", WHITE, true, "vitreous", "Glasglanz",
  "none", "keine", 3.1f, 0, 0, NOUV, "black prisms with lengthwise grooves and a three-sided cross-section", "schwarze Säulen mit Längsrillen und dreiseitigem Querschnitt", 3};
static const MineralData M_BERY{"Be₃Al₂Si₆O₁₈", 7.5f, 8, "none – it scratches the plate", "keiner – es ritzt die Platte", WHITE, true, "vitreous", "Glasglanz",
  "poor", "schlecht", 2.7f, 0, 0, NOUV, "sea-blue six-sided prisms with flat ends", "meerblaue sechsseitige Säulen mit flachen Enden", 3};

static const std::vector<Spec> SPECS = {
  {"quartz", MINERAL, "Quartz", "Quarz", "The most common mineral of the continental crust. Squeeze a quartz crystal and it makes a voltage – that keeps quartz watches ticking.",
   "Das häufigste Mineral der Kontinentalkruste. Drückt man einen Quarzkristall, entsteht eine Spannung – davon ticken Quarzuhren.", &M_QUARTZ},
  {"orthoclase", MINERAL, "Orthoclase", "Orthoklas", "A potassium feldspar: the pink in many granites. It stands for 6 on the Mohs scale.",
   "Ein Kalifeldspat: das Rosa in vielen Graniten. Er steht für die 6 auf der Mohs-Skala.", &M_ORTHO},
  {"labradorite", MINERAL, "Plagioclase (labradorite)", "Plagioklas (Labradorit)", "Plagioclase is the most abundant mineral group of the Earth's crust. Labradorite's shimmer is light interfering in very thin layers inside the crystal.",
   "Plagioklas ist die häufigste Mineralgruppe der Erdkruste. Das Schimmern des Labradorits ist Licht, das in hauchdünnen Schichten im Kristall interferiert.", &M_LABRA},
  {"muscovite", MINERAL, "Muscovite", "Muskovit", "Light mica. Its sheets were once used as window panes ('Muscovy glass'); they are elastic and spring back when bent.",
   "Heller Glimmer. Seine Blättchen dienten früher als Fensterscheiben („Moskauer Glas“); sie sind elastisch und federn zurück.", &M_MUSC},
  {"biotite", MINERAL, "Biotite", "Biotit", "Dark mica – the black glitter in granite. Weathered biotite turns golden and has fooled many a gold seeker.",
   "Dunkler Glimmer – das schwarze Glitzern im Granit. Verwittert wird er goldgelb und hat schon manchen Goldsucher genarrt.", &M_BIOT},
  {"olivine", MINERAL, "Olivine", "Olivin", "The main mineral of the upper mantle. Lava brings it up in green nodules; as a gem it is called peridot.",
   "Das Hauptmineral des oberen Erdmantels. Lava bringt ihn in grünen Knollen nach oben; als Edelstein heißt er Peridot.", &M_OLIV},
  {"augite", MINERAL, "Augite (pyroxene)", "Augit (Pyroxen)", "A pyroxene of basalt and gabbro. Its two cleavages meet almost at right angles – that tells it apart from hornblende.",
   "Ein Pyroxen aus Basalt und Gabbro. Seine zwei Spaltflächen stehen fast rechtwinklig – daran erkennt man ihn gegenüber Hornblende.", &M_AUG},
  {"hornblende", MINERAL, "Hornblende (amphibole)", "Hornblende (Amphibol)", "An amphibole with water built into its crystal – a sign of wet magma, as in the andesite volcanoes above subduction zones.",
   "Ein Amphibol mit Wasser im Kristallgitter – ein Zeichen für wasserreiches Magma, wie bei den Andesitvulkanen über Subduktionszonen.", &M_HORN},
  {"garnet", MINERAL, "Garnet (almandine)", "Granat (Almandin)", "Grows in metamorphic rocks under high pressure. Its zoned composition records the pressure and temperature it grew at.",
   "Wächst in metamorphen Gesteinen unter hohem Druck. Seine zonierte Zusammensetzung hält Druck und Temperatur des Wachstums fest.", &M_GARN},
  {"calcite", MINERAL, "Calcite", "Calcit", "Builds limestone, marble and most shells. A clear calcite rhomb splits light into two beams: you see everything behind it twice.",
   "Baut Kalkstein, Marmor und die meisten Muschelschalen auf. Ein klarer Calcit spaltet Licht in zwei Strahlen: Man sieht alles dahinter doppelt.", &M_CALC},
  {"dolomite", MINERAL, "Dolomite", "Dolomit", "Fizzes in cold acid only when powdered. The Dolomites of the Alps are named after it – and after the geologist Déodat de Dolomieu.",
   "Braust in kalter Säure nur als Pulver. Die Dolomiten tragen seinen Namen – und den des Geologen Déodat de Dolomieu.", &M_DOLO},
  {"gypsum", MINERAL, "Gypsum", "Gips", "Soft enough to scratch with a fingernail. It forms when seawater evaporates; heated and mixed with water again, it is plaster.",
   "Mit dem Fingernagel ritzbar. Er entsteht, wenn Meerwasser verdunstet; gebrannt und wieder mit Wasser angerührt, wird er zu Gips für Putz und Abdrücke.", &M_GYPS},
  {"halite", MINERAL, "Halite (rock salt)", "Halit (Steinsalz)", "Rock salt: it dissolves in water and tastes salty. Thick salt layers creep upwards like slow glaciers and form salt domes.",
   "Steinsalz: Es löst sich in Wasser und schmeckt salzig. Mächtige Salzschichten kriechen wie langsame Gletscher nach oben und bilden Salzstöcke.", &M_HALI},
  {"fluorite", MINERAL, "Fluorite", "Fluorit (Flussspat)", "Gave fluorescence its name – under UV light it glows blue. It stands for 4 on the Mohs scale.",
   "Hat der Fluoreszenz den Namen gegeben – unter UV-Licht leuchtet er blau. Er steht für die 4 auf der Mohs-Skala.", &M_FLUO},
  {"apatite", MINERAL, "Apatite", "Apatit", "Teeth and bones are made of apatite. It is mined for phosphate fertiliser and stands for 5 on the Mohs scale.",
   "Zähne und Knochen bestehen aus Apatit. Er wird für Phosphatdünger abgebaut und steht für die 5 auf der Mohs-Skala.", &M_APAT},
  {"talc", MINERAL, "Talc", "Talk", "The softest mineral, 1 on the Mohs scale – it feels like soap. Soapstone and baby powder are talc.",
   "Das weichste Mineral, 1 auf der Mohs-Skala – es fühlt sich an wie Seife. Speckstein und Babypuder sind Talk.", &M_TALC},
  {"corundum", MINERAL, "Corundum", "Korund", "Only diamond is harder. Red corundum is ruby, every other colour sapphire.",
   "Nur Diamant ist härter. Roter Korund ist Rubin, jede andere Farbe Saphir.", &M_CORU},
  {"topaz", MINERAL, "Topaz", "Topas", "Grows from fluorine-rich gases in granite pegmatites. It stands for 8 on the Mohs scale.",
   "Wächst aus fluorreichen Gasen in Granitpegmatiten. Er steht für die 8 auf der Mohs-Skala.", &M_TOPA},
  {"pyrite", MINERAL, "Pyrite", "Pyrit", "Fool's gold: harder than gold, and its streak is black, not golden. Struck with steel it throws sparks – hence its name, from Greek 'fire'.",
   "Katzengold: härter als Gold, und sein Strich ist schwarz statt golden. Mit Stahl geschlagen sprüht er Funken – daher der Name, vom griechischen Wort für Feuer.", &M_PYRI},
  {"galena", MINERAL, "Galena", "Galenit (Bleiglanz)", "The main ore of lead – feel how heavy it is. It breaks into perfect little cubes.",
   "Das wichtigste Bleierz – spür, wie schwer es ist. Es zerbricht in perfekte kleine Würfel.", &M_GALE},
  {"magnetite", MINERAL, "Magnetite", "Magnetit", "Strongly magnetic: lodestones guided the first compasses. Magnetite in cooling lava freezes the direction of the Earth's magnetic field.",
   "Stark magnetisch: Magneteisenstein lenkte die ersten Kompasse. In erkaltender Lava friert Magnetit die Richtung des Erdmagnetfelds ein.", &M_MAGN},
  {"hematite", MINERAL, "Hematite", "Hämatit", "Black or silver, but always with a red streak – the name comes from the Greek for blood. Mars is red because of it.",
   "Schwarz oder silbern, aber immer mit rotem Strich – der Name kommt vom griechischen Wort für Blut. Der Mars ist seinetwegen rot.", &M_HEMA},
  {"chalcopyrite", MINERAL, "Chalcopyrite", "Chalkopyrit (Kupferkies)", "The most important copper ore. Softer and more yellow than pyrite: a steel file scratches it easily.",
   "Das wichtigste Kupfererz. Weicher und gelber als Pyrit: Eine Stahlfeile ritzt es mühelos.", &M_CHAL},
  {"sphalerite", MINERAL, "Sphalerite", "Sphalerit (Zinkblende)", "The main ore of zinc. The crystal is dark, yet its streak is pale – the German name means 'zinc blende', the deceiver.",
   "Das wichtigste Zinkerz. Der Kristall ist dunkel, sein Strich aber hell – daher „Blende“, die Täuschende.", &M_SPHA},
  {"malachite", MINERAL, "Malachite", "Malachit", "A green copper carbonate that fizzes in acid. Ground malachite was a painter's green for thousands of years.",
   "Ein grünes Kupferkarbonat, das in Säure braust. Gemahlen war Malachit jahrtausendelang ein Malergrün.", &M_MALA},
  {"azurite", MINERAL, "Azurite", "Azurit", "The deep blue copper carbonate. In moist air it slowly turns into green malachite.",
   "Das tiefblaue Kupferkarbonat. An feuchter Luft wandelt es sich langsam in grünen Malachit um.", &M_AZUR},
  {"graphite", MINERAL, "Graphite", "Graphit", "Pure carbon like diamond, yet one of the softest minerals: its layers slide over each other – that is why a pencil writes.",
   "Reiner Kohlenstoff wie Diamant und doch eines der weichsten Minerale: Seine Schichten gleiten aufeinander – deshalb schreibt ein Bleistift.", &M_GRAP},
  {"sulfur", MINERAL, "Sulfur", "Schwefel", "Crystallises from volcanic gases at fumaroles and melts at only 115 °C.",
   "Kristallisiert aus Vulkangasen an Fumarolen und schmilzt schon bei 115 °C.", &M_SULF},
  {"barite", MINERAL, "Barite", "Baryt (Schwerspat)", "Unusually heavy for a pale mineral, hence 'heavy spar'. Drilling mud and the barium meal for X-rays are made with it.",
   "Auffällig schwer für ein helles Mineral, daher „Schwerspat“. Bohrspülung und Röntgenkontrastbrei werden damit gemacht.", &M_BARI},
  {"kyanite", MINERAL, "Kyanite", "Disthen (Kyanit)", "It has two hardnesses: a knife scratches it along the blade but not across. It grows at high pressure, deep in mountain belts.",
   "Er hat zwei Härten: Ein Messer ritzt ihn längs, aber nicht quer – daher „Disthen“, zweifach stark. Er wächst bei hohem Druck tief in Gebirgen.", &M_KYAN},
  {"tourmaline", MINERAL, "Tourmaline (schorl)", "Turmalin (Schörl)", "Warmed up it becomes electrically charged and attracts ash – Dutch traders called it 'ash puller'.",
   "Erwärmt lädt er sich elektrisch auf und zieht Asche an – holländische Händler nannten ihn „Aschentrekker“.", &M_TOUR},
  {"beryl", MINERAL, "Beryl (aquamarine)", "Beryll (Aquamarin)", "Blue beryl is aquamarine, green beryl emerald. In pegmatites its crystals can grow many metres long.",
   "Blauer Beryll ist Aquamarin, grüner Smaragd. In Pegmatiten werden seine Kristalle viele Meter lang.", &M_BERY},
  // rocks: from the microscope and from Layer Cake
  {"granite", ROCK, "Granite", "Granit", "Magma that cooled slowly kilometres deep: quartz, feldspar and mica, all crystals visible to the eye.",
   "Magma, das kilometertief langsam erkaltet ist: Quarz, Feldspat und Glimmer, alle Kristalle mit bloßem Auge sichtbar.", nullptr},
  {"basalt", ROCK, "Basalt", "Basalt", "The rock of the ocean floor and of Hawaii and Iceland: lava that cooled fast, so its crystals are tiny.",
   "Das Gestein des Ozeanbodens, Hawaiis und Islands: Lava, die schnell erkaltete, daher sind ihre Kristalle winzig.", nullptr},
  {"gabbro", ROCK, "Gabbro", "Gabbro", "The same melt as basalt, but cooled slowly deep down – the lower ocean crust is made of it.",
   "Dieselbe Schmelze wie Basalt, aber tief unten langsam erkaltet – die untere Ozeankruste besteht daraus.", nullptr},
  {"peridotite", ROCK, "Peridotite", "Peridotit", "The rock of the Earth's mantle, mostly olivine. It melts a little under ridges and hotspots and feeds basalt volcanoes.",
   "Das Gestein des Erdmantels, vor allem Olivin. Unter Rücken und Hotspots schmilzt es ein wenig und speist Basaltvulkane.", nullptr},
  {"marble", ROCK, "Marble", "Marmor", "Limestone that was heated and squeezed until its calcite recrystallised – Michelangelo's David is Carrara marble.",
   "Kalkstein, der erhitzt und zusammengepresst wurde, bis sein Calcit umkristallisierte – Michelangelos David ist Carrara-Marmor.", nullptr},
  {"quartzite", ROCK, "Quartzite", "Quarzit", "Sandstone welded into one by heat and pressure; it breaks through the grains, not around them.",
   "Sandstein, durch Hitze und Druck zu einem Ganzen verschweißt; er bricht durch die Körner, nicht um sie herum.", nullptr},
  {"sandstone", ROCK, "Sandstone", "Sandstein", "Sand grains of rivers, beaches or deserts, cemented together. Its layers record currents and dunes.",
   "Sandkörner aus Flüssen, Stränden oder Wüsten, miteinander verkittet. Seine Schichten halten Strömungen und Dünen fest.", nullptr},
  {"schist", ROCK, "Mica schist", "Glimmerschiefer", "Mudstone cooked deep in a mountain belt: new mica grains line up and make it shiny and splittable.",
   "Tonstein, tief in einem Gebirge umgewandelt: Neue Glimmer richten sich aus und machen ihn glänzend und spaltbar.", nullptr},
  {"gneiss", ROCK, "Gneiss", "Gneis", "Hotter still than schist: light and dark minerals separate into bands. Some gneisses are four billion years old.",
   "Noch heißer als Schiefer: Helle und dunkle Minerale trennen sich in Bänder. Manche Gneise sind vier Milliarden Jahre alt.", nullptr},
  {"andesite", ROCK, "Andesite", "Andesit", "The lava of the volcanoes above subduction zones, named after the Andes: big crystals in a fine groundmass.",
   "Die Lava der Vulkane über Subduktionszonen, benannt nach den Anden: große Kristalle in einer feinen Grundmasse.", nullptr},
  {"limestone", ROCK, "Limestone", "Kalkstein", "Built of shells, corals and plankton skeletons in warm seas. It fizzes in acid.",
   "Aufgebaut aus Muscheln, Korallen und Planktonschalen in warmen Meeren. Er braust in Säure.", nullptr},
  {"shale", ROCK, "Shale", "Tonschiefer", "Mud that settled in quiet water and was pressed into thin layers – the most common sedimentary rock.",
   "Schlamm, der sich in ruhigem Wasser abgesetzt hat und zu dünnen Lagen gepresst wurde – das häufigste Sedimentgestein.", nullptr},
  {"conglomerate", ROCK, "Conglomerate", "Konglomerat", "Rounded pebbles of a fast river or a surf beach, cemented together; the roundness tells of a long journey.",
   "Gerundete Kiesel eines reißenden Flusses oder einer Brandung, miteinander verkittet; die Rundung erzählt von einer langen Reise.", nullptr},
  {"rhyolite", ROCK, "Rhyolite", "Rhyolith", "The volcanic twin of granite: silica-rich, sticky lava, often in flow bands. Its eruptions are the most explosive of all.",
   "Der vulkanische Zwilling des Granits: kieselsäurereiche, zähe Lava, oft mit Fließbändern. Seine Ausbrüche sind die explosivsten überhaupt.", nullptr},
  // volcanic
  {"pahoehoe", VOLCANIC, "Pāhoehoe", "Pāhoehoe-Lava", "Hot, runny basalt lava with a smooth, ropy skin – a Hawaiian word you can walk on barefoot, once it has cooled.",
   "Heiße, dünnflüssige Basaltlava mit glatter, seilartiger Haut – ein hawaiianisches Wort, über das man (erkaltet) barfuß laufen kann.", nullptr},
  {"aa", VOLCANIC, "ʻAʻā", "ʻAʻā-Lava", "The same basalt, a little cooler and stiffer: it tears into sharp, clinkery rubble. Hawaiian for 'stony, rough'.",
   "Derselbe Basalt, etwas kühler und zäher: Er zerreißt zu scharfkantigem Schutt. Hawaiianisch für „steinig, rau“.", nullptr},
  {"pumice", VOLCANIC, "Pumice", "Bims", "Magma foam frozen in an instant – so full of bubbles that it floats on water. Rafts of pumice have crossed whole oceans.",
   "Magmaschaum, im Nu erstarrt – so voller Blasen, dass er schwimmt. Bimsflöße sind über ganze Ozeane getrieben.", nullptr},
  {"obsidian", VOLCANIC, "Obsidian", "Obsidian", "Volcanic glass: rhyolite lava that cooled too fast to grow crystals. Its edges are sharper than a steel scalpel.",
   "Vulkanisches Glas: Rhyolithlava, die zu schnell erkaltete, um Kristalle zu bilden. Seine Kanten sind schärfer als ein Stahlskalpell.", nullptr},
  {"scoria", VOLCANIC, "Scoria", "Schlacke", "Bubbly basalt clots thrown out by Strombolian bursts; they pile up into cinder cones.",
   "Blasige Basaltfetzen aus strombolianischen Explosionen; sie türmen sich zu Schlackenkegeln.", nullptr},
  {"bomb", VOLCANIC, "Volcanic bomb", "Vulkanische Bombe", "A lump of lava larger than 64 mm, shaped while it spun through the air – this one has twisted ends.",
   "Ein Lavaklumpen größer als 64 mm, im Flug durch die Drehung geformt – dieser hat verdrillte Enden.", nullptr},
  {"peleshair", VOLCANIC, "Pele's hair", "Peles Haar", "Threads of glass that the wind spins from fountains of runny lava, named after the Hawaiian volcano goddess.",
   "Glasfäden, die der Wind aus Fontänen dünnflüssiger Lava spinnt, benannt nach der hawaiianischen Vulkangöttin.", nullptr},
  {"ignimbrite", VOLCANIC, "Ignimbrite", "Ignimbrit", "The deposit of a pyroclastic flow – a glowing avalanche of ash and pumice so hot that it welded itself together.",
   "Die Ablagerung eines pyroklastischen Stroms – einer glühenden Lawine aus Asche und Bims, so heiß, dass sie in sich verschweißte.", nullptr},
  // deep sea
  {"pillow", OCEAN, "Pillow basalt", "Kissenbasalt", "Lava erupting under water forms pillows: the skin quenches to glass at once while the inside flows on. Most of the ocean floor is built like this.",
   "Unter Wasser ausfließende Lava bildet Kissen: Die Haut erstarrt sofort zu Glas, während das Innere weiterfließt. So ist der größte Teil des Ozeanbodens aufgebaut.", nullptr},
  {"nodule", OCEAN, "Manganese nodule", "Manganknolle", "Grows a few millimetres per million years on the abyssal plains, layer by layer, rich in manganese, nickel, copper and cobalt.",
   "Wächst wenige Millimeter pro Million Jahre auf den Tiefseeebenen, Schicht um Schicht, reich an Mangan, Nickel, Kupfer und Kobalt.", nullptr},
  {"chimney", OCEAN, "Black smoker chimney", "Schornstein eines Schwarzen Rauchers", "Built by 350 °C hot vent water: metal sulfides precipitate as it meets the cold sea. Whole ecosystems live here without sunlight.",
   "Gebaut von 350 °C heißem Quellwasser: Metallsulfide fallen aus, wenn es auf das kalte Meer trifft. Hier leben ganze Ökosysteme ohne Sonnenlicht.", nullptr},
  {"hydrate", OCEAN, "Methane hydrate", "Methanhydrat", "'Burning ice': methane trapped in cages of water ice, stable only under high pressure and cold. Brought up, it fizzes and burns.",
   "„Brennendes Eis“: Methan, gefangen in Käfigen aus Wassereis, stabil nur bei hohem Druck und Kälte. Nach oben geholt, zischt und brennt es.", nullptr},
  {"ooze", OCEAN, "Foraminiferal ooze", "Foraminiferenschlamm", "A core of deep-sea mud made of the tiny shells of plankton. Their oxygen isotopes record the ice ages.",
   "Ein Bohrkern aus Tiefseeschlamm, gebildet aus winzigen Planktonschalen. Ihre Sauerstoffisotope erzählen von den Eiszeiten.", nullptr},
};

const std::vector<Spec>& specs() { return SPECS; }
const Spec* spec(const std::string& id) {
  for (auto& s : SPECS) if (id == s.id) return &s;
  return nullptr;
}
}  // namespace GEO

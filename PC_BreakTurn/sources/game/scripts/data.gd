class_name Data
# all aircraft. New nations: add them here, build the models with tools/plane.py and tools/cockpit.py
const NATIONS := ["de", "uk", "us", "jp", "ru"]
# v km/h, acc pull of the engine, turn and roll in degrees per second, hp, dmg per hit, rof shots per second, cool seconds of fire until the guns are too hot
const P := {
	"de": [
		{"id": "bf109", "name": "Messerschmitt Bf 109 G-6", "short": "Bf 109", "v": 640.0, "acc": 1.08, "turn": 47.0, "roll": 115.0, "hp": 100.0, "dmg": 9.5, "rof": 10.0, "cool": 5.0, "rk": 0, "snd": "inline", "gun": "mg",
			"de": "Der Standardjäger der Luftwaffe. Steigt sehr gut, wendet gut, hält aber wenig aus.", "en": "The Luftwaffe's standard fighter. Climbs very well, turns well, but cannot take much."},
		{"id": "fw190", "name": "Focke-Wulf Fw 190 A-8", "short": "Fw 190", "v": 655.0, "acc": 1.0, "turn": 40.0, "roll": 170.0, "hp": 128.0, "dmg": 13.5, "rof": 9.0, "cool": 4.5, "rk": 2, "snd": "radial", "gun": "cannon",
			"de": "Rollt schneller als alle anderen und schießt mit vier 20-mm-Kanonen. In engen Kurven unterlegen.", "en": "Rolls faster than anything else and fires four 20 mm cannon. Loses out in tight turns."},
		{"id": "bf110", "name": "Messerschmitt Bf 110 G-2", "short": "Bf 110", "v": 560.0, "acc": 0.8, "turn": 31.0, "roll": 75.0, "hp": 178.0, "dmg": 17.0, "rof": 8.0, "cool": 5.0, "rk": 4, "snd": "inline", "gun": "cannon",
			"de": "Schwerer Zerstörer und Jagdbomber. Träge, aber robust, mit Raketen und einem Heckschützen.", "en": "Heavy fighter-bomber. Sluggish but tough, with rockets and a rear gunner."},
		{"id": "me262", "name": "Messerschmitt Me 262 A-1a", "short": "Me 262", "v": 870.0, "acc": 0.72, "turn": 28.0, "roll": 95.0, "hp": 132.0, "dmg": 24.0, "rof": 7.0, "cool": 3.2, "rk": 12, "snd": "jet", "gun": "cannon",
			"de": "Der erste Düsenjäger im Einsatz. Rasend schnell, vier 30-mm-Kanonen, aber weite Kurven.", "en": "The first operational jet fighter. Blisteringly fast, four 30 mm cannon, but wide turns."},
		{"id": "me163", "name": "Messerschmitt Me 163 B Komet", "short": "Me 163", "v": 950.0, "acc": 1.7, "turn": 34.0, "roll": 120.0, "hp": 92.0, "dmg": 22.0, "rof": 7.0, "cool": 2.2, "rk": 0, "snd": "rocket", "gun": "cannon",
			"de": "Raketenjäger. Niemand steigt und beschleunigt so schnell. Zerbrechlich, die Kanonen überhitzen rasch.", "en": "Rocket fighter. Nothing climbs or accelerates like it. Fragile, and its cannon overheat quickly."}],
	"uk": [
		{"id": "spitfire", "name": "Supermarine Spitfire Mk IX", "short": "Spitfire", "v": 655.0, "acc": 1.05, "turn": 52.0, "roll": 118.0, "hp": 100.0, "dmg": 10.0, "rof": 10.0, "cool": 5.0, "rk": 0, "snd": "inline", "gun": "mg",
			"de": "Die Legende der Royal Air Force. Wendig, schnell und gutmütig: ideal für den Anfang.", "en": "The legend of the Royal Air Force. Agile, fast and forgiving: ideal to start with."},
		{"id": "hurricane", "name": "Hawker Hurricane Mk IIC", "short": "Hurricane", "v": 545.0, "acc": 0.88, "turn": 57.0, "roll": 98.0, "hp": 118.0, "dmg": 12.5, "rof": 9.0, "cool": 5.0, "rk": 0, "snd": "inline", "gun": "cannon",
			"de": "Langsam, aber keiner kurvt enger. Vier 20-mm-Kanonen und eine zähe Zelle.", "en": "Slow, but nothing turns tighter. Four 20 mm cannon and a sturdy airframe."},
		{"id": "typhoon", "name": "Hawker Typhoon Mk IB", "short": "Typhoon", "v": 663.0, "acc": 1.12, "turn": 38.0, "roll": 105.0, "hp": 138.0, "dmg": 13.5, "rof": 9.0, "cool": 5.0, "rk": 8, "snd": "radial", "gun": "cannon",
			"de": "Bulliger Jagdbomber mit 2200 PS, vier Kanonen und acht Raketen. Besser im Sturzflug als in der Kurve.", "en": "Brawny fighter-bomber with 2200 hp, four cannon and eight rockets. Better in a dive than in a turn."},
		{"id": "mosquito", "name": "de Havilland Mosquito FB Mk VI", "short": "Mosquito", "v": 610.0, "acc": 0.92, "turn": 34.0, "roll": 80.0, "hp": 158.0, "dmg": 16.5, "rof": 9.0, "cool": 5.5, "rk": 8, "snd": "inline", "gun": "cannon",
			"de": "Das Wunder aus Holz: zwei Motoren, gebündelte Feuerkraft im Bug und acht Raketen.", "en": "The wooden wonder: two engines, concentrated firepower in the nose and eight rockets."},
		{"id": "meteor", "name": "Gloster Meteor F Mk III", "short": "Meteor", "v": 790.0, "acc": 0.8, "turn": 30.0, "roll": 82.0, "hp": 142.0, "dmg": 14.5, "rof": 9.0, "cool": 5.0, "rk": 0, "snd": "jet", "gun": "cannon",
			"de": "Der einzige alliierte Düsenjäger im Einsatz. Sehr schnell und stabil, reagiert behäbig.", "en": "The only Allied jet in service. Very fast and stable, but ponderous on the controls."}],
	"us": [
		{"id": "p51d", "name": "North American P-51 D Mustang", "short": "P-51 Mustang", "v": 700.0, "acc": 1.02, "turn": 45.0, "roll": 122.0, "hp": 104.0, "dmg": 9.2, "rof": 11.0, "cool": 5.5, "rk": 0, "snd": "inline", "gun": "mg",
			"de": "Schnell, ausgewogen und mit bester Rundumsicht. Hält sein Tempo auch in der Kurve.", "en": "Fast, well balanced and with the best view all around. Keeps its speed in a turn."},
		{"id": "p47d", "name": "Republic P-47 D Thunderbolt", "short": "P-47 Thunderbolt", "v": 685.0, "acc": 0.92, "turn": 36.0, "roll": 108.0, "hp": 162.0, "dmg": 10.2, "rof": 14.0, "cool": 6.0, "rk": 10, "snd": "radial", "gun": "mg",
			"de": "Sieben Tonnen mit acht Maschinengewehren und zehn Raketen. Steckt mehr ein als jeder andere einmotorige Jäger.", "en": "Seven tons with eight machine guns and ten rockets. Takes more punishment than any other single-engined fighter."},
		{"id": "p38j", "name": "Lockheed P-38 J Lightning", "short": "P-38 Lightning", "v": 665.0, "acc": 1.12, "turn": 37.0, "roll": 82.0, "hp": 142.0, "dmg": 13.0, "rof": 11.0, "cool": 5.5, "rk": 0, "snd": "inline", "gun": "cannon",
			"de": "Zwei Motoren, zwei Leitwerksträger, alle Waffen im Bug. Steigt stark, rollt langsam.", "en": "Two engines, twin booms, all guns in the nose. Climbs strongly, rolls slowly."},
		{"id": "f4u", "name": "Vought F4U-1D Corsair", "short": "F4U Corsair", "v": 670.0, "acc": 1.08, "turn": 42.0, "roll": 138.0, "hp": 126.0, "dmg": 9.6, "rof": 12.0, "cool": 5.5, "rk": 8, "snd": "radial", "gun": "mg",
			"de": "Trägerjäger mit Knickflügeln. Schnell, rollfreudig und mit acht Raketen.", "en": "Carrier fighter with bent wings. Fast, quick to roll and armed with eight rockets."},
		{"id": "p40", "name": "Curtiss P-40 E Warhawk", "short": "P-40 Warhawk", "v": 560.0, "acc": 0.84, "turn": 49.0, "roll": 128.0, "hp": 122.0, "dmg": 9.4, "rof": 11.0, "cool": 5.0, "rk": 0, "snd": "inline", "gun": "mg",
			"de": "Haifischmaul und robuste Zelle. Langsam im Steigen, aber ein guter Kurvenkämpfer.", "en": "Shark mouth and a rugged airframe. A slow climber, but good in a turning fight."}],
	"jp": [
		{"id": "zero", "name": "Mitsubishi A6M5 Zero", "short": "Zero", "v": 565.0, "acc": 1.02, "turn": 62.0, "roll": 92.0, "hp": 68.0, "dmg": 13.0, "rof": 8.5, "cool": 4.5, "rk": 0, "snd": "radial", "gun": "cannon",
			"de": "Leicht wie eine Feder: Keiner kurvt enger. Dafür reichen wenige Treffer.", "en": "Light as a feather: nothing turns tighter. But a few hits are enough to bring it down."},
		{"id": "ki61", "name": "Kawasaki Ki-61-I Hien", "short": "Ki-61 Hien", "v": 590.0, "acc": 0.94, "turn": 51.0, "roll": 112.0, "hp": 98.0, "dmg": 10.8, "rof": 9.5, "cool": 5.0, "rk": 0, "snd": "inline", "gun": "mg",
			"de": "Schlanker Jäger mit Reihenmotor. Gut im Sturz und zugleich wendig.", "en": "Slender fighter with an inline engine. Good in a dive and agile as well."},
		{"id": "ki84", "name": "Nakajima Ki-84 Hayate", "short": "Ki-84 Hayate", "v": 660.0, "acc": 1.16, "turn": 50.0, "roll": 116.0, "hp": 102.0, "dmg": 11.6, "rof": 10.0, "cool": 4.8, "rk": 0, "snd": "radial", "gun": "cannon",
			"de": "Der beste Jäger des Heeres: schnell, stark im Steigen und wendig.", "en": "The best fighter of the army: fast, a strong climber and agile."},
		{"id": "n1k2", "name": "Kawanishi N1K2-J Shiden-Kai", "short": "Shiden-Kai", "v": 630.0, "acc": 1.05, "turn": 52.0, "roll": 126.0, "hp": 118.0, "dmg": 14.0, "rof": 9.0, "cool": 4.6, "rk": 0, "snd": "radial", "gun": "cannon",
			"de": "Vier 20-mm-Kanonen und Kampfklappen für enge Kurven. Zäher als seine Vorgänger.", "en": "Four 20 mm cannon and combat flaps for tight turns. Tougher than its predecessors."},
		{"id": "ki45", "name": "Kawasaki Ki-45 Toryu", "short": "Ki-45 Toryu", "v": 548.0, "acc": 0.86, "turn": 36.0, "roll": 80.0, "hp": 148.0, "dmg": 20.0, "rof": 6.5, "cool": 5.0, "rk": 0, "snd": "radial", "gun": "cannon",
			"de": "Schwerer zweimotoriger Jäger mit 37-mm-Kanone und Heckschützen. Wendiger, als er aussieht.", "en": "Heavy twin-engined fighter with a 37 mm cannon and a rear gunner. More agile than it looks."}],
	"ru": [
		{"id": "yak3", "name": "Yakovlev Yak-3", "short": "Yak-3", "v": 650.0, "acc": 1.14, "turn": 56.0, "roll": 138.0, "hp": 82.0, "dmg": 10.6, "rof": 9.5, "cool": 4.8, "rk": 0, "snd": "inline", "gun": "cannon",
			"de": "Klein, leicht und quirlig. Im Kurvenkampf kaum zu schlagen, aber dünnhäutig.", "en": "Small, light and lively. Hard to beat in a turning fight, but thin-skinned."},
		{"id": "la7", "name": "Lavochkin La-7", "short": "La-7", "v": 665.0, "acc": 1.18, "turn": 50.0, "roll": 132.0, "hp": 112.0, "dmg": 12.4, "rof": 9.5, "cool": 4.6, "rk": 0, "snd": "radial", "gun": "cannon",
			"de": "Bärenstarker Sternmotor, zwei Kanonen über der Haube. Schnell und angriffslustig.", "en": "Brute of a radial engine, two cannon above the cowling. Fast and aggressive."},
		{"id": "i16", "name": "Polikarpov I-16 Type 24", "short": "I-16", "v": 525.0, "acc": 0.92, "turn": 61.0, "roll": 165.0, "hp": 76.0, "dmg": 10.6, "rof": 10.0, "cool": 4.8, "rk": 4, "snd": "radial", "gun": "cannon",
			"de": "Fliegendes Fass mit offener Kanzel. Langsam, aber es rollt und kurvt wie wild.", "en": "A flying barrel with an open cockpit. Slow, but it rolls and turns like mad."},
		{"id": "mig3", "name": "Mikoyan-Gurevich MiG-3", "short": "MiG-3", "v": 675.0, "acc": 1.0, "turn": 40.0, "roll": 102.0, "hp": 92.0, "dmg": 9.0, "rof": 10.0, "cool": 5.0, "rk": 6, "snd": "inline", "gun": "mg",
			"de": "Lange Nase, hohes Tempo, leichte Bewaffnung. Für schnelle Angriffe gemacht.", "en": "Long nose, high speed, light guns. Made for quick passes."},
		{"id": "il2", "name": "Ilyushin Il-2 M Sturmovik", "short": "Il-2", "v": 485.0, "acc": 0.72, "turn": 38.0, "roll": 72.0, "hp": 212.0, "dmg": 17.0, "rof": 7.5, "cool": 5.5, "rk": 8, "snd": "inline", "gun": "cannon",
			"de": "Fliegender Panzer mit acht Raketen und einem Heckschützen. Langsam, aber fast unverwüstlich.", "en": "A flying tank with eight rockets and a rear gunner. Slow, but almost indestructible."}]}
const KMH := 0.215            # km/h to metres per second in the game
const SIZE := 1.5             # aircraft are drawn larger than life: easier to see, easier to hit
static var _meta := {}
static func meta(id: String) -> Dictionary:
	if not _meta.has(id): _meta[id] = JSON.parse_string(FileAccess.get_file_as_string("res://assets/models/%s.json" % id))
	return _meta[id]
static func nation(n: String) -> String:
	return {"de": G.T("Deutschland", "Germany"), "uk": G.T("Großbritannien", "United Kingdom"), "us": "USA", "jp": G.T("Japan", "Japan"), "ru": G.T("Sowjetunion", "Soviet Union")}[n]
static func nat_of(id: String) -> String:
	for n: String in P:
		for d: Dictionary in P[n]:
			if d.id == id: return n
	return "de"
static func nstep(n: String, x: int, not_this := "") -> String:      # next nation in the row
	var i := NATIONS.find(n)
	for k in 5:
		i = wrapi(i + (x if x != 0 else 1), 0, 5)
		if NATIONS[i] != not_this: break
	return NATIONS[i]
static func v3(a: Array) -> Vector3: return Vector3(-a[0], a[1], -a[2])      # file: +z forward; game: -z forward
# marks for the bars in the menu, 0 to 1
static func bars(d: Dictionary) -> Array:
	return [[G.T("Tempo", "Speed"), (d.v - 400) / 560.0], [G.T("Beschleunigung", "Acceleration"), (d.acc - 0.45) / 1.25], [G.T("Wendigkeit", "Turning"), (d.turn - 16) / 42.0], [G.T("Rollrate", "Roll rate"), (d.roll - 35) / 140.0], [G.T("Feuerkraft", "Firepower"), (d.dmg * d.rof - 30) / 145.0], [G.T("Standfestigkeit", "Toughness"), (d.hp - 45) / 140.0]]

// The skill builder. It counts the way the game does (src/server/skills.c), with
// the numbers that the server has read out of the game's own files.
"use strict";

const data = JSON.parse(document.getElementById("data").textContent);
const $ = id => document.getElementById(id);
const byId = new Map(data.skills.map(skill => [skill.id, skill]));
let spent = {};     // points per skill
let learned = new Set();    // names of techniques of the Force
let state = {};     // what follows from them

function element(tag, props, ...children) {
	const e = Object.assign(document.createElement(tag), props);
	e.append(...children);
	return e;
}
const fixed = n => (n / 1000).toFixed(3);
const signed = n => (n > 0 ? "+" : "") + n;

const species = () => data.species[$("species").value];
const cls = () => data.classes[$("class").value];
const master = () => cls().master && $("master").checked ? cls().master : null;

// compute_skills(): start value and ratio of a skill. '%' is applied last.
function basics(skill, withSpecies = true) {
	const sum = [0, 0], factor = [1000, 1000], set = [null, null];
	for (const mods of withSpecies ? [cls().skills, species().skills] : [cls().skills]) {
		const m = mods[skill.id];
		if (!m) continue;
		for (const [i, op, n] of [[0, m[0], m[1]], [1, m[2], m[3]]]) {
			if (op === "%") factor[i] = Math.trunc(factor[i] * n / 100);
			else if (op === "=") set[i] = n;
			else sum[i] += op === "-" ? -n : n;
		}
	}
	let [value, ratio] = sum.map((n, i) => set[i] ?? Math.trunc(n * factor[i] / 1000));
	const top = master();
	if (top && withSpecies) {
		if (top.better[skill.id]) ratio = Math.min(2000, Math.trunc(ratio * top.better[skill.id] / 100));
		if (top.set[skill.id]) { value = Math.max(value, top.set[skill.id][0]); ratio = top.set[skill.id][1]; }
	}
	return { value, ratio, cap: Math.min(skill.cap, cls().caps[skill.id] ?? 50000) };
}

function calculate() {
	state = {};
	for (const skill of data.skills) state[skill.id] = basics(skill);
	// A skill like Force Resistance switches others off for good
	for (const skill of data.skills)
		if (spent[skill.id]) for (const other of skill.stops)
			if (state[other].ratio || state[other].value) {
				Object.assign(state[other], { value: 0, ratio: 0, stopped: skill.name });
				delete spent[other];
			}
	for (const s of Object.values(state)) s.total = s.value;
	for (const skill of data.skills) {
		const n = spent[skill.id] || 0, s = state[skill.id];
		s.total += n * s.ratio;
		if (n) for (const [other, percent] of skill.raises)
			if (state[other]) state[other].total += n * Math.trunc(state[other].ratio * percent / 100);
	}
	for (const s of Object.values(state)) s.total = Math.max(0, Math.min(s.cap, s.total));
}

function change(id, by) {
	const step = Math.sign(by);
	for (let i = 0; i < Math.abs(by); i++) {
		const s = state[id], n = spent[id] || 0;
		if (step > 0 && (s.ratio <= 0 || s.total >= s.cap)) break;
		if (step < 0 && !n) break;
		spent[id] = n + step;
		if (!spent[id]) delete spent[id];
		calculate();
	}
}

// Techniques of the Force: the rules in lib/scpt/s_aux.lua
const canLearn = t => t.classes.includes(cls().name) && (!t.master || master());
const isFree = t => t.free.includes(cls().name);    // known from the start
const learnLevel = t => Math.floor((t.base + 1) / 2);
function cost(t) {
	if (isFree(t)) return 0;
	const points = 1 + Math.floor(t.base / 20);
	if (cls().name === "Jedi Temple Guard") return Math.floor((points * 3 + 1) / 2);
	return cls().name === "Adventurer" ? points * 2 : points;
}
const power = (t, level) => Math.max(1, Math.min(50, level - Math.floor(t.base / 2)));
const chosenTechniques = () => data.techniques.filter(t => (learned.has(t.name) || isFree(t)) && canLearn(t));

// A skill can only grow while it is below your level + 2, and every level gives
// a few points. The skill that needs the highest level decides.
function requirement() {
	const points = Object.values(spent).reduce((a, b) => a + b, 0) +
		chosenTechniques().reduce((sum, t) => sum + cost(t), 0);
	let level = 1 + Math.ceil(points / data.pointsPerLevel), because = null;
	if (master() && level < 20) { level = 20; because = $("master_label").innerText.trim(); }
	for (const [id, n] of Object.entries(spent)) {
		const s = state[id], needed = Math.floor((s.value + (n - 1) * s.ratio) / 1000) - 1;
		if (needed > level) { level = needed; because = byId.get(+id).name; }
	}
	for (const t of chosenTechniques())
		if (learnLevel(t) > level) { level = learnLevel(t); because = t.name; }
	return { points, level, because, left: (level - 1) * data.pointsPerLevel - points };
}

function showPoints() {
	const need = requirement(), bold = text => element("b", { textContent: text });
	const line = ["You have used ", bold(need.points), " skill point" + (need.points === 1 ? "" : "s") +
		". The level requirement is ", bold(need.level)];
	if (need.because) line.push(" due to ", bold(need.because));
	line.push(".");
	if (need.left) line.push(" You have ", bold(need.left), " skill point" + (need.left === 1 ? "" : "s") + " left.");
	if (need.level > data.maxLevel) line.push(" ", bold("The highest level in the game is " + data.maxLevel + "."));
	$("points").replaceChildren(...line);
}

function showInfo() {
	const stats = who => data.statNames.map((name, i) => name + ":" + signed(who.stats[i])).join(" ");
	const block = (who, title, line) => [
		element("h4", { textContent: who.name }), element("p", { textContent: who.text }),
		element("p", {}, title, element("br"), line)];
	const s = species(), c = cls();
	const rule = element("p", { className: "rule" },
		"If your species changes the amount or the ratio of a skill, the field has another colour: ",
		element("span", { className: "up", textContent: "increased (green)" }), ", unchanged (white), ",
		element("span", { className: "down", textContent: "decreased (khaki)" }), ".");
	if (master()) rule.append(element("br"), "The ratios are those of a Master. Points that you spend before " +
		"level 20 count a little less for: " +
		Object.keys(master().better).map(id => byId.get(+id).name).join(", ") + ".");
	$("info").replaceChildren(
		...block(s, "Stat changes from this species:",
			stats(s) + " HP:" + s.hp + " EXP%: " + s.exp + "% Infra=" + s.infra * 10 + "ft"),
		...block(c, "Stat changes from this class:", stats(c) + " HP:" + signed(c.hp) + " EXP%: +" + c.exp + "%"),
		rule);
	$("info").hidden = $("hide_info").checked;
}

function showSkills() {
	const usable = skill => state[skill.id].ratio > 0 || state[skill.id].value > 0 || state[skill.id].stopped;
	const rows = [element("tr", {}, element("th", { textContent: "Skill name" }),
		element("th", { textContent: "Amount" }),
		element("th", { colSpan: 2, textContent: "Ratio of increase per point invested" }))];
	data.skills.forEach((skill, i) => {
		// Groups and parents stay visible as long as one of their skills is usable
		let below = false;
		for (let j = i + 1; j < data.skills.length && data.skills[j].depth > skill.depth; j++)
			below = below || usable(data.skills[j]);
		if (!usable(skill) && !below) return;
		const name = "*".repeat(skill.depth) + (skill.depth ? " " : "") + skill.name;
		if (!skill.depth) rows.push(element("tr", { className: "space" }));
		const row = element("tr");
		if (skill.group || !usable(skill)) {
			row.className = "group";
			row.append(element("td", { colSpan: 4, textContent: name }));
			rows.push(row);
			return;
		}
		const s = state[skill.id], plain = basics(skill, false), n = spent[skill.id] || 0;
		const colour = (now, before) => now > before ? "up" : now < before ? "down" : "";
		const own = basics(skill);
		const amount = element("td", { className: "value " + colour(own.value, plain.value), textContent: fixed(s.total),
			title: "Click to choose the amount" });
		if (n) amount.append("(", element("b", { textContent: n }), ")");
		amount.onclick = () => {
			const wish = parseFloat(prompt(skill.name + ": enter the new value (0 to " + s.cap / 1000 + ")", s.cap / 1000));
			if (isNaN(wish)) return;
			change(skill.id, -(spent[skill.id] || 0));
			while (state[skill.id].total < wish * 1000 && state[skill.id].ratio > 0 &&
				state[skill.id].total < state[skill.id].cap) change(skill.id, 1);
			update();
		};
		const button = (label, by, title) => element("input", { type: "button", value: label, title,
			disabled: !s.ratio, onclick: () => { change(skill.id, by()); update(); } });
		row.append(element("td", { textContent: name }), amount,
			element("td", { className: colour(own.ratio, plain.ratio), textContent: fixed(s.ratio) }),
			element("td", {}, button("-", () => -1, "One point less"), button("+", () => 1, "One point more"),
				button("MIN", () => -1000, "Take all points back"), button("MAX", () => 1000, "As high as it goes"),
				button("+...", () => parseInt(prompt("How many skill points? Negative numbers take points back.", "10")) || 0,
					"Several points")));
		if (s.stopped) { row.className = "off"; row.title = "Switched off by " + s.stopped; }
		rows.push(row);
	});
	$("skills").replaceChildren(...rows);
}

function showTechniques() {
	const list = data.techniques.filter(canLearn), level = requirement().level;
	const rows = [element("tr", {}, ...["Technique", "Base level", "Skill points", "From level", "Power at level " + level]
		.map(text => element("th", { textContent: text })))];
	let tree = null;
	for (const t of list) {
		if (t.tree !== tree) {
			tree = t.tree;
			rows.push(element("tr", { className: "group" }, element("td", { colSpan: 5, textContent: tree })));
		}
		const box = element("input", { type: "checkbox", checked: learned.has(t.name) || isFree(t), disabled: isFree(t), onchange: () => {
			if (box.checked) learned.add(t.name); else learned.delete(t.name);
			update();
		} });
		rows.push(element("tr", {}, element("td", {}, element("label", {}, box, " " + t.name)),
			...[t.base, cost(t), learnLevel(t), level < learnLevel(t) ? "-" : power(t, level)].map(
				text => element("td", { className: "value", textContent: text }))));
	}
	$("techniques").replaceChildren(...rows);
	$("force").hidden = !list.length;
}

function showSummary() {
	const chosen = data.skills.filter(skill => spent[skill.id]);
	const table = element("table", {}, element("tr", {}, ...["skill", "spent", "total"].map(
		text => element("th", { textContent: text }))));
	for (const skill of chosen) table.append(element("tr", {}, element("td", { textContent: skill.name }),
		element("td", { textContent: spent[skill.id] }), element("td", { textContent: fixed(state[skill.id].total) })));
	const parts = chosen.length ? [table] : [];
	const known = chosenTechniques(), level = requirement().level;
	if (known.length) parts.push(element("h4", { textContent: "The Force (power at level " + level + ")" }));
	for (const t of known) parts.push(element("div", {}, t.name + " (" + power(t, level) + ")"));
	$("summary").replaceChildren(...parts);
	$("summary").hidden = !parts.length;
}

// The build is kept in the address, so that you can send it to somebody
function saveBuild() {
	const points = Object.entries(spent).map(([id, n]) => id + "." + n).join("-");
	const build = [species().name, cls().name + (master() ? "*" : ""), points];
	if (learned.size) build.push([...learned].join("~"));
	const address = build.map(encodeURIComponent).join("|");
	history.replaceState(null, "", location.pathname + "?b=" + address);
}

function loadBuild() {
	const parts = (new URLSearchParams(location.search).get("b") || "").split("|").map(part => {
		try { return decodeURIComponent(part); } catch { return part; }
	});
	const s = data.species.findIndex(x => x.name === parts[0]);
	const c = data.classes.findIndex(x => x.name === (parts[1] || "").replace("*", ""));
	if (s < 0 || c < 0 || !allowed(data.species[s], data.classes[c])) return;
	$("species").value = s;
	listClasses();
	$("class").value = c;
	$("master").checked = parts[1].endsWith("*");
	calculate();
	const wishes = (parts[2] || "").split("-").map(x => x.split(".").map(Number)).filter(x => state[x[0]] && x[1] > 0);
	for (const [id, n] of wishes) change(id, Math.min(n, 1000));
	learned = new Set((parts[3] || "").split("~").filter(name => data.techniques.some(t => t.name === name && canLearn(t))));
}

const allowed = (s, c) => (s.classes & c.bit) !== 0;

function listClasses() {
	const before = $("class").value;
	$("class").replaceChildren(...data.classes.map((c, i) => element("option", { value: i, textContent: c.name,
		disabled: !allowed(species(), c) })));
	const keep = data.classes[before] && allowed(species(), data.classes[before]);
	$("class").value = keep ? before : data.classes.findIndex(c => allowed(species(), c));
}

function update(save = true) {
	calculate();
	$("master_label").hidden = !cls().master;
	$("master_label").querySelector("span").textContent = cls().name + " Master";
	showPoints();
	showInfo();
	showSkills();
	showTechniques();
	showSummary();
	if (save) saveBuild();
}

function restart() {
	spent = {};
	learned = new Set();
	update();
}

$("species").append(...data.species.map((s, i) => element("option", { value: i, textContent: s.name })));
listClasses();
loadBuild();
update(false);
$("species").onchange = () => { listClasses(); restart(); };
$("class").onchange = () => { $("master").checked = false; restart(); };
$("master").onchange = restart;
$("reset").onclick = restart;
$("hide_info").onchange = showInfo;

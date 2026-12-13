"""Generate the PlantUML class diagrams in docs/uml/ from the real C++ headers (stdlib only).

Every class, member and relationship drawn comes from the headers:
  * classes, base lists (generalisation / realisation) and members are parsed from core/, infrastructure/ and
    presentation/ headers;
  * composition / aggregation / association come from data members: the trailing comment of a member
    ("// composition", "// aggregation", "// association") wins, otherwise an owned value / unique_ptr /
    optional is composition and a reference / raw pointer is association;
  * dependency comes from method signatures (a parameter or return type naming another drawn class that is
    not already related), only in diagrams that ask for it.
The script fails if a class or member named in DIAGRAMS below is missing from the headers, so a renamed class
cannot silently drop out of the documentation.

Usage:
  python tools/gen_uml.py            # write docs/uml/*.puml
  python tools/gen_uml.py --render   # also render .svg and .png through https://kroki.io (sends only the .puml)
"""
import re
import sys
import urllib.request
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "uml"
HEADER_DIRS = {
    "core": ROOT / "core" / "include",
    "infra": ROOT / "infrastructure" / "include",
    "app": ROOT / "presentation" / "app" / "include",
    "ui": ROOT / "presentation" / "raylib",
}


# ----------------------------------------------------------------------------------------------- parsing

@dataclass
class Member:
    name: str
    access: str
    is_function: bool
    text: str            # declaration without trailing comment / body
    comment: str         # trailing // comment on the declaration's last line
    pure: bool = False
    static: bool = False


@dataclass
class Klass:
    name: str
    layer: str
    path: Path
    line: int
    is_struct: bool
    bases: list = field(default_factory=list)  # (access, name)
    members: list = field(default_factory=list)

    @property
    def fields(self):
        return [m for m in self.members if not m.is_function]

    @property
    def methods(self):
        return [m for m in self.members if m.is_function]

    def is_interface(self):
        if self.fields:
            return False
        virt = [m for m in self.methods if not m.name.startswith("~")]
        return bool(virt) and (all(m.pure or "virtual" in m.text for m in virt)) and any(m.pure for m in virt) \
            or (re.match(r"I[A-Z]", self.name) is not None and not self.fields and bool(virt))

    def is_abstract(self):
        return any(m.pure for m in self.methods)


def blank_comments(text):
    """Replace comments by spaces (positions kept); return (code, {line_no: trailing comment text})."""
    out = list(text)
    comments = {}
    i, n, line = 0, len(text), 1
    in_str = None
    while i < n:
        c = text[i]
        if c == "\n":
            line += 1
            i += 1
            continue
        if in_str:
            if c == "\\":
                i += 2
                continue
            if c == in_str:
                in_str = None
            i += 1
            continue
        if c in "\"'":
            in_str = c
            i += 1
            continue
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            comments[line] = text[i + 2:j].strip()
            for k in range(i, j):
                out[k] = " "
            i = j
            continue
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            line += text.count("\n", i, j)
            i = j
            continue
        i += 1
    return "".join(out), comments


def match_brace(code, pos, open_ch="{", close_ch="}"):
    depth = 0
    for k in range(pos, len(code)):
        if code[k] == open_ch:
            depth += 1
        elif code[k] == close_ch:
            depth -= 1
            if depth == 0:
                return k
    raise ValueError("unbalanced braces")


def strip_templates(s):
    out, depth = [], 0
    for c in s:
        if c == "<":
            depth += 1
        elif c == ">":
            depth = max(0, depth - 1)
        elif depth == 0:
            out.append(c)
    return "".join(out)


CLASS_RE = re.compile(r"(?<![\w:])(class|struct)\s+([A-Z]\w*)(\s+final)?\s*(:[^{;]*)?\{")


def parse_body(klass, code, comments, start, end):
    access = "public" if klass.is_struct else "private"
    i, decl_start = start, start
    while i < end:
        c = code[i]
        if c == "{":
            close = match_brace(code, i)
            header = code[decl_start:i].strip()
            header, access = take_access(header, access)
            after = close + 1
            while after < end and code[after] in " \t\r\n":
                after += 1
            if re.match(r"(enum|class|struct|union)\b", header) or re.match(r"template\b", header) and \
                    re.search(r"\b(class|struct)\s+\w+\s*$", header):
                i = after + 1 if after < end and code[after] == ";" else close + 1
            elif "(" in strip_templates(header) or header.startswith("operator"):
                add_member(klass, header, access, comments, code, close)
                i = after + 1 if after < end and code[after] == ";" else close + 1
            else:  # data member with brace initialiser
                add_member(klass, header, access, comments, code, close)
                i = after + 1 if after < end and code[after] == ";" else close + 1
            decl_start = i
            continue
        if c == ";":
            header = code[decl_start:i].strip()
            header, access = take_access(header, access)
            if header and not re.match(r"(enum|using|friend|static_assert|typedef)\b", header):
                add_member(klass, header, access, comments, code, i)
            decl_start = i + 1
        i += 1
    # access labels at the very end (e.g. "private:" with nothing after) need no handling


def take_access(header, access):
    while True:
        m = re.match(r"(public|protected|private)\s*:(?!:)\s*", header)
        if not m:
            return header, access
        access = m.group(1)
        header = header[m.end():]


def add_member(klass, decl, access, comments, code, end_pos):
    decl = re.sub(r"\s+", " ", decl).strip()
    if not decl or decl.startswith("template"):
        decl = re.sub(r"^template\s*<[^>]*>\s*", "", decl)
        if not decl:
            return
    line = code.count("\n", 0, end_pos) + 1
    comment = comments.get(line, "")
    flat = strip_templates(decl)
    is_function = bool(re.search(r"(\w|operator\S*)\s*\(", flat))
    if is_function:
        name_m = re.search(r"(~?\w+|operator\s*\S+?)\s*\(", flat)
        name = name_m.group(1) if name_m else "?"
        pure = bool(re.search(r"=\s*0\s*$", decl))
        klass.members.append(Member(name, access, True, decl, comment, pure, decl.startswith("static")))
    else:
        core_decl = re.split(r"\s*=\s*|\{", decl)[0].strip()
        name_m = re.search(r"(\w+)\s*(\[[^\]]*\])?$", core_decl)
        if not name_m:
            return
        klass.members.append(Member(name_m.group(1), access, False, core_decl, comment,
                                    static=decl.startswith("static")))


def parse_headers():
    classes = {}
    for layer, root in HEADER_DIRS.items():
        for path in sorted(root.rglob("*.h")):
            text = path.read_text(encoding="utf-8")
            code, comments = blank_comments(text)
            pos = 0
            while True:
                m = CLASS_RE.search(code, pos)
                if not m:
                    break
                brace = m.end() - 1
                close = match_brace(code, brace)
                # nested types are parsed too but only top-level names are kept (see below)
                k = Klass(m.group(2), layer, path, code.count("\n", 0, m.start()) + 1, m.group(1) == "struct")
                if m.group(4):
                    for base in m.group(4)[1:].split(","):
                        b = base.strip().split()
                        acc = b[0] if b[0] in ("public", "protected", "private") else "public"
                        bname = b[-1].split("::")[-1]
                        bname = re.sub(r"<.*", "", bname)
                        k.bases.append((acc, bname))
                parse_body(k, code, comments, brace + 1, close)
                top_level = is_top_level(code, m.start())
                if top_level and k.name not in classes:
                    classes[k.name] = k
                pos = brace + 1
    return classes


def is_top_level(code, pos):
    """True if pos is inside namespaces only (not inside another class body)."""
    stack = []
    for mm in re.finditer(r"\bnamespace\s+[\w:]*\s*\{|\{|\}", code[:pos]):
        tok = mm.group(0)
        if tok == "}":
            if stack:
                stack.pop()
        elif tok.startswith("namespace"):
            stack.append("ns")
        else:
            stack.append("other")
    return all(s == "ns" for s in stack)


# ----------------------------------------------------------------------------------------- relationships

ARROW = {"composition": "*--", "aggregation": "o--", "association": "-->", "dependency": "..>"}


def referenced(type_text, names):
    return [n for n in re.findall(r"\b([A-Z]\w*)\b", type_text) if n in names]


def member_relations(k, names):
    rels = []
    for f in k.fields:
        if f.static:
            continue
        typ = f.text[: f.text.rfind(f.name)]
        targets = referenced(typ, names)
        if not targets:
            continue
        kind = None
        for word in ("composition", "aggregation", "association"):
            if word in f.comment.lower():
                kind = word
                break
        if kind is None:
            if "&" in typ or ("*" in typ and "unique_ptr" not in typ):
                kind = "association"
            else:
                kind = "composition"
        if "vector" in typ:
            mult = "1..*" if "1..*" in f.comment else "*"
        elif "optional" in typ or ("*" in typ and "unique_ptr" not in typ and "vector" not in typ):
            mult = "0..1"
        else:
            mult = "1"
        for t in dict.fromkeys(targets):
            if t != k.name:
                rels.append((k.name, t, kind, mult))
    return rels


def dependency_relations(k, names):
    rels = []
    for m in k.methods:
        if m.access != "public" or m.name.startswith("~"):
            continue
        for t in referenced(m.text, names):
            if t != k.name:
                rels.append((k.name, t, "dependency", ""))
    return rels


# ------------------------------------------------------------------------------------------------ output

def simplify_type(t):
    t = re.sub(r"\b(const|constexpr|virtual|static|inline|explicit|noexcept|override|final|mutable)\b", "", t)
    t = re.sub(r"\b\w+::", "", t)
    t = t.replace("&&", "").replace("&", "")
    return re.sub(r"\s+", " ", t).strip().replace(" *", "*").replace("< ", "<").replace(" >", ">")


def split_params(s):
    out, depth, cur = [], 0, ""
    for c in s:
        if c in "<([":
            depth += 1
        elif c in ">)]":
            depth -= 1
        if c == "," and depth == 0:
            out.append(cur)
            cur = ""
        else:
            cur += c
    if cur.strip():
        out.append(cur)
    return out


def format_method(m):
    text = m.text
    open_paren = text.find("(", text.find(m.name) if m.name in text else 0)
    close = match_brace(text, open_paren, "(", ")")
    params_raw = text[open_paren + 1:close]
    ret = simplify_type(text[: text.find(m.name)]) if m.name in text else ""
    params = []
    for p in split_params(params_raw):
        p = re.sub(r"=.*$", "", p).strip()
        p = re.sub(r"/\*.*?\*/", "", p).strip()
        if not p:
            continue
        mm = re.match(r"(.*?[\w>&*\]])\s+(\w+)$", p)
        params.append(simplify_type(mm.group(2) if mm else p) + " : " + simplify_type(mm.group(1)) if mm
                      else simplify_type(p))
    vis = {"public": "+", "protected": "#", "private": "-"}[m.access]
    mods = ("{abstract} " if m.pure else "") + ("{static} " if m.static else "")
    sig = f"{vis}{mods}{m.name}({', '.join(params)})"
    return sig + (f" : {ret}" if ret and ret not in ("void", "") else "")


def format_field(f):
    typ = f.text[: f.text.rfind(f.name)]
    vis = {"public": "+", "protected": "#", "private": "-"}[f.access]
    return f"{vis}{'{static} ' if f.static else ''}{f.name} : {simplify_type(typ)}"


def is_ctor_or_special(k, m):
    return (m.name in (k.name, "~" + k.name) or m.name.startswith("operator") or "= delete" in m.text
            or "= default" in m.text)


def class_block(k, spec, related_fields):
    kw = "interface" if k.is_interface() else ("abstract class" if k.is_abstract() else "class")
    stereo = " <<struct>>" if k.is_struct else ""
    lines = [f"{kw} {k.name}{stereo} {{"]
    members = spec if spec is not None else "auto"
    if members == "none":
        lines = [f"{kw} {k.name}{stereo}"]
        return lines
    if isinstance(members, (list, tuple)):
        for name in members:
            found = [m for m in k.members if m.name == name]
            if not found:
                sys.exit(f"gen_uml: {k.name}::{name} not found in {k.path.relative_to(ROOT)}")
            for m in found:
                lines.append("  " + (format_method(m) if m.is_function else format_field(m)))
    else:
        flds = [f for f in k.fields if f.name not in related_fields and not f.static][:6]
        meths = [m for m in k.methods if m.access != "private" and not is_ctor_or_special(k, m)]
        for f in flds:
            lines.append("  " + format_field(f))
        for m in meths[:9]:
            lines.append("  " + format_method(m))
        if len(meths) > 9:
            lines.append(f"  .. {len(meths) - 9} more ..")
    lines.append("}")
    return lines


HEADER = """@startuml
' GENERATED by tools/gen_uml.py from the C++ headers -- do not edit by hand.
skinparam classAttributeIconSize 0
skinparam shadowing false
skinparam linetype ortho
skinparam nodesep 40
skinparam ranksep 50
skinparam class {
  BackgroundColor #FDFDFD
  BorderColor #444444
  ArrowColor #333333
}
hide empty members
set separator none
scale max 4000 width
"""

LEGEND = """legend right
  Quan hệ (UML §7.2)
  --|>  kế thừa (generalization)
  ..|>  thực thi interface (realization)
  *--   hợp thành (composition)
  o--   tụ hợp (aggregation)
  -->   liên kết (association)
  ..>   phụ thuộc (dependency)
endlegend
"""

PACKAGE_TITLE = {"core": "Game.Core (game::core)", "infra": "Game.Infrastructure (game::infra)",
                 "app": "Presentation logic (game::app)", "ui": "Presentation raylib (game::ui)"}


def render_diagram(name, cfg, classes):
    names = set(cfg["classes"])
    for n in names:
        if n not in classes:
            sys.exit(f"gen_uml: class {n} (diagram {name}) not found in headers")
    members = cfg.get("members", {})
    rels = {}
    lines = [HEADER, f"title {cfg['title']}", ""]
    if cfg.get("direction"):
        lines.append(cfg["direction"])
    by_layer = {}
    for n in cfg["classes"]:
        by_layer.setdefault(classes[n].layer, []).append(n)
    related_fields = {}
    edges = []
    for n in cfg["classes"]:
        k = classes[n]
        for acc, base in k.bases:
            if base in names:
                bk = classes[base]
                arrow = "..|>" if bk.is_interface() else "--|>"
                label = " : <<private>>" if acc == "private" else ""
                edges.append(f"{n} {arrow} {base}{label}")
                rels[(n, base)] = "generalization"
        for src, dst, kind, mult in member_relations(k, names):
            if dst in cfg.get("hide_member_edges_to", ()):  # stated in the diagram title
                continue
            if rels.get((src, dst), "generalization") != "generalization":  # one member edge per pair; kept
                continue                                                     # next to inheritance (Decorator)
            rels[(src, dst)] = kind
            m = f' "{mult}"' if mult != "1" else ""
            edges.append(f"{src} {ARROW[kind]}{m} {dst}")
        related_fields[n] = {f.name for f in k.fields if referenced(f.text[: f.text.rfind(f.name)], names)}
    for n in cfg.get("dependencies", []):  # classes whose method signatures are drawn as dependencies
        if n not in names:
            sys.exit(f"gen_uml: dependency source {n} is not in diagram {name}")
        for src, dst, kind, _ in dependency_relations(classes[n], names):
            if (src, dst) not in rels and (dst, src) not in rels:
                rels[(src, dst)] = "dependency"
                edges.append(f"{src} ..> {dst}")
    for src, dst, kind in cfg.get("extra", []):
        if src not in names or dst not in names:
            sys.exit(f"gen_uml: extra relation {src}->{dst} names a class not in diagram {name}")
        if (src, dst) not in rels:
            rels[(src, dst)] = kind
            edges.append(f"{src} {ARROW[kind]} {dst}")
    for layer in ("core", "infra", "app", "ui"):
        if layer not in by_layer:
            continue
        lines.append(f'package "{PACKAGE_TITLE[layer]}" {{')
        for n in by_layer[layer]:
            lines += ["  " + l for l in class_block(classes[n], members.get(n, cfg.get("default_members")),
                                                    related_fields.get(n, set()))]
        lines.append("}")
    lines.append("")
    lines += edges
    for note in cfg.get("notes", []):
        lines.append(note)
    lines += ["", LEGEND, "@enduml", ""]
    return "\n".join(lines)


# --------------------------------------------------------------------------------------- diagram config

EFFECTS = ["DamageEffect", "BlockEffect", "PureDamageEffect", "ApplyStatusEffect", "DrawCardsEffect",
           "GainEnergyEffect", "HealEffect", "LifestealEffect", "LoseHpEffect"]

DIAGRAMS = {
    # The 18 classes of spec §7.1 and the relationships of §7.2, as built (plus the class each needs to be
    # read correctly: CardVersion, VictoryState/DefeatState, ICombatObserver).
    "class-diagram": {
        "title": "Sơ đồ lớp tổng quan — 18 lớp/interface của đặc tả §7.1 và 6 loại quan hệ §7.2",
        "classes": ["Combatant", "Player", "Enemy", "Card", "CardVersion", "ICardEffect", "DamageEffect",
                    "BlockEffect", "IEnemyAI", "CombatEngine", "DeckManager", "IBattleState", "PlayerTurnState",
                    "EnemyTurnState", "VictoryState", "DefeatState", "ICombatObserver", "StageNode", "RunSession",
                    "CardFactory", "SaveManager", "BattleHUDView"],
        "members": {
            "Combatant": ["name_", "currentHp_", "maxHp_", "block_", "takeDamage", "addBlock", "strength",
                          "startTurn", "onStartTurn"],
            "Player": ["energy_", "maxEnergy_", "gold_", "trySpendEnergy", "addCard", "addPotion"],
            "Enemy": ["id_", "nextIntent", "decideNextMove", "executeMove"],
            "Card": ["id_", "title_", "type_", "rarity_", "isUpgraded_", "cost", "upgrade", "play"],
            "CardVersion": ["cost_", "exhaust_", "effects"],
            "ICardEffect": ["execute"],
            "DamageEffect": ["execute"],
            "BlockEffect": ["execute"],
            "IEnemyAI": ["decideNextMove", "plannedMove", "executeMove"],
            "CombatEngine": ["turn_", "attach", "detach", "startBattle", "execute", "phase", "outcome"],
            "DeckManager": ["draw", "discard", "exhaust", "discardHand", "shuffle"],
            "IBattleState": ["phase", "enter", "handlePlayCard", "handleUsePotion", "endTurn"],
            "PlayerTurnState": "none", "EnemyTurnState": "none", "VictoryState": "none", "DefeatState": "none",
            "ICombatObserver": ["onHpChanged", "onTurnStarted", "onBattleEnded"],
            "StageNode": ["stageIndex_", "type_", "enemyIds_", "completed_"],
            "RunSession": ["currentStage_", "seed_", "currentHp", "gold", "completeCurrentStage", "toSnapshot"],
            "CardFactory": ["createCard"],
            "SaveManager": ["probe", "save", "load", "erase"],
            "BattleHUDView": ["onHpChanged", "onTurnStarted", "onBattleEnded", "busy"],
        },
        "dependencies": ["CardFactory", "SaveManager"],
        "extra": [("CardFactory", "CardVersion", "dependency"), ("CardFactory", "ICardEffect", "dependency")],
    },
    "core-combat": {
        "title": "Game.Core — chiến đấu: Combatant, thẻ bài (Strategy), AI quái (Strategy), trạng thái",
        "classes": ["Combatant", "Player", "Enemy", "StatusEffect", "StrengthStatus", "WeakStatus",
                    "VulnerableStatus", "Card", "CardVersion", "ICardEffect", *EFFECTS, "Relic", "Potion",
                    "IEnemyAI", "SequenceAI", "WeightedRandomAI", "PhasedAI", "EnemyMove", "Intent",
                    "ICombatContext", "IRandom", "Random"],
        "members": {**{e: "none" for e in EFFECTS if e not in ("DamageEffect", "BlockEffect")},
                    "StrengthStatus": "none", "WeakStatus": "none", "VulnerableStatus": "none",
                    "SequenceAI": "none", "WeightedRandomAI": "none", "Random": "none",
                    "Intent": "none", "EnemyMove": "none", "ICombatContext": "none",
                    "Combatant": ["name_", "currentHp_", "maxHp_", "block_", "takeDamage", "loseHp", "heal",
                                  "addBlock", "applyStatus", "startTurn", "onStartTurn"],
                    "Player": ["energy_", "maxEnergy_", "gold_", "trySpendEnergy", "trySpendGold", "addCard",
                               "addRelic", "addPotion", "onStartTurn"],
                    "Card": ["id_", "title_", "type_", "rarity_", "isUpgraded_", "cost", "requiresTarget",
                             "upgrade", "play"],
                    "DamageEffect": ["amount_", "hits_", "execute"], "BlockEffect": ["amount_", "execute"],
                    "StatusEffect": ["stacks_", "type", "outgoingMultiplier", "incomingMultiplier",
                                     "onEndOfOwnerTurn"]},
        "direction": "left to right direction",
    },
    "core-engine": {
        "title": "Game.Core — trọng tài trận đấu: State, Command, Observer",
        "classes": ["CombatEngine", "IBattleState", "PlayerTurnState", "EnemyTurnState", "VictoryState",
                    "DefeatState", "IBattleStateHost", "ICombatContext", "IBattleCommand", "PlayCardCommand",
                    "UsePotionCommand", "EndTurnCommand", "ICombatObserver", "DeckManager", "CombatRules",
                    "Player", "Enemy", "Card", "IRandom", "BattleHUDView"],
        "members": {"Player": "none", "Enemy": "none", "Card": "none", "IRandom": "none", "CombatRules": "none",
                    "ICombatContext": "none", "BattleHUDView": "none",
                    "PlayerTurnState": "none", "EnemyTurnState": "none", "VictoryState": "none",
                    "DefeatState": "none"},
    },
    "run-infra": {
        "title": "Tiến trình chuyến đi (Game.Core run/) và Game.Infrastructure (dữ liệu JSON, Factory, Save)\\n"
                 "(ẩn các liên kết tới IContentCatalog: mọi factory/service đều mượn catalog)",
        "hide_member_edges_to": ["IContentCatalog"],
        "classes": ["RunSession", "StageNode", "RunSnapshot", "DeckEntry", "Player", "RestSiteVisit",
                    "RewardService", "Shop", "ShopOffer", "CardOffer", "PotionOffer", "RelicOffer", "ShopGenerator",
                    "TreasureEvent", "IEventOption", "GoldOption", "RelicOption", "TreasureGenerator",
                    "ScoreCalculator", "IContentCatalog", "ICardFactory", "IRelicFactory", "IPotionFactory",
                    "CardDefinition", "ContentDatabase", "CardFactory", "RelicFactory", "PotionFactory",
                    "EnemyFactory", "EffectRegistry", "IEffectCreator", "AiRegistry", "IAiCreator", "RunFactory",
                    "RunBundle", "StageFactory", "ISaveRepository", "SaveManager", "SettingsStore", "GameSettings",
                    "GameServices"],
        "default_members": "none",
        "direction": "left to right direction",
        "members": {"RunSession": ["currentStage_", "canEnter", "completeCurrentStage", "recordVictory",
                                   "toSnapshot"],
                    "StageNode": ["stageIndex_", "type_", "completed_"],
                    "ShopOffer": ["price", "grantTo", "precheck"],
                    "Shop": ["buy", "removeCard"],
                    "IEventOption": ["label", "apply"],
                    "ISaveRepository": ["probe", "save", "load", "erase"],
                    "SaveManager": ["readSnapshot"],
                    "CardFactory": ["createCard"],
                    "IContentCatalog": ["card", "stage", "config"],
                    "IEffectCreator": ["create"], "IAiCreator": ["create"],
                    "RunFactory": ["newRun", "restore"]},
        "dependencies": ["ISaveRepository", "SaveManager", "RunFactory", "CardFactory", "RelicFactory", "PotionFactory",
                         "ShopGenerator", "TreasureGenerator", "RewardService", "ScoreCalculator"],
    },
    "presentation": {
        "title": "Presentation — scene stack (State), controller, Observer HUD, nguồn nhập liệu, widget (raylib)\\n"
                 "(ẩn cạnh hợp thành scene → các widget cho dễ đọc)",
        "hide_member_edges_to": ["Button", "Slider", "CardGrid", "OfferTile", "ChoiceCard", "SegmentedControl",
                                 "CardWidget"],
        "classes": ["Scene", "SceneNavigator", "SceneManager", "ISceneFactory", "SceneLoader", "UiScene",
                    "MainMenuScene", "MapScene", "BattleScene", "ResultScene", "RestSiteScene", "ShopScene",
                    "EventScene", "PauseScene", "DeckViewScene", "SettingsScene", "ErrorScene",
                    "MainMenuController", "MapController", "BattleController", "BattleInputController",
                    "BattleHUDView", "BattleHUDRenderer", "BattleSession", "RewardController", "RestSiteController",
                    "ShopController", "EventController", "PauseController", "SettingsController", "StageFlow",
                    "ActiveRun", "VisualEventQueue", "Widget", "Button", "Slider", "CardWidget", "CardGrid",
                    "OfferTile", "ChoiceCard", "SegmentedControl", "GameApp", "IInputSource", "RaylibInput",
                    "ScriptedInput", "CombatantView", "HeroView", "EnemyView", "BattleHandView", "BattleBackdrop",
                    "ResourceCache", "FontResource", "SoundResource", "TextureResource", "ICombatObserver",
                    "ISaveRepository"],
        "default_members": "none",
        "direction": "left to right direction",
        "members": {"Scene": ["onEnter", "onExit", "handleInput", "update", "draw", "isOverlay"],
                    "SceneNavigator": ["push", "pop", "replace", "resetTo", "quit"],
                    "ISceneFactory": ["create"],
                    "SceneManager": ["applyPending"],
                    "StageFlow": ["startRun", "finishBattle", "completeStage", "returnToMenu"],
                    "ISaveRepository": ["probe", "save", "load", "erase"],
                    "Widget": ["draw", "handle", "update"],
                    "IInputSource": ["poll", "frameSeconds", "quitRequested", "takeFullscreenToggle",
                                     "takeScreenshotRequest", "virtualCursor"],
                    "CombatantView": ["draw", "iconName", "bodyColor", "facing", "drawAura"]},
    },
}


def render_remote(puml_path):
    data = puml_path.read_bytes()
    for fmt in ("svg", "png"):
        req = urllib.request.Request(f"https://kroki.io/plantuml/{fmt}", data=data,
                                     headers={"Content-Type": "text/plain", "User-Agent": "gen_uml.py"})
        with urllib.request.urlopen(req, timeout=120) as resp:
            puml_path.with_suffix("." + fmt).write_bytes(resp.read())


def main():
    classes = parse_headers()
    OUT.mkdir(parents=True, exist_ok=True)
    for name, cfg in DIAGRAMS.items():
        path = OUT / f"{name}.puml"
        path.write_text(render_diagram(name, cfg, classes), encoding="utf-8", newline="\n")
        print(f"wrote {path.relative_to(ROOT)}")
        if "--render" in sys.argv:
            render_remote(path)
            print(f"rendered {path.with_suffix('.svg').relative_to(ROOT)} and .png")


if __name__ == "__main__":
    main()

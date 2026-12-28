"""Live fault injection: break one rule in a COPY of the sources, rebuild, and show that the tests notice.

    python tools/fault_injection.py --list
    python tools/fault_injection.py F5                 # one fault: diff, then the failing test's own output
    python tools/fault_injection.py --all              # every fault, summary table
    python tools/fault_injection.py --all --report docs/FAULT-INJECTION.md

The copy lives in build/fault-injection/; the repository's own sources are never modified.
"""
import argparse
import dataclasses
import pathlib
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT = pathlib.Path(__file__).resolve().parent.parent
WORK = ROOT / "build" / "fault-injection"
SRC = WORK / "src"
OUT = WORK / "out"
EXE = OUT / "bin" / "game_tests.exe"
INPUTS = ["CMakeLists.txt", "cmake", "core", "infrastructure", "presentation", "tests", "tools", "data", "third_party"]


@dataclasses.dataclass(frozen=True)
class Fault:
    id: str
    owner: str
    what: str
    file: str
    old: str
    new: str
    test: str  # the test written for this rule; it must be among the failures


FAULTS = [
    Fault("F1", "TV1", "HP ≤ 0: đòn mạnh hơn máu còn lại làm HP xuống số âm", "core/src/Combatant.cpp",
          "const int hpLost = std::min(currentHp_, damage - blocked);", "const int hpLost = damage - blocked;",
          "TakeDamage_HpFloorsAtZero_KilledFlag"),
    Fault("F2", "TV1", "Biên chuyển pha của Boss: `<=` thành `<`, nên đúng 75 HP không chuyển", "core/src/ai/PhasedAI.cpp",
          "self.currentHp() <= thresholdHp_", "self.currentHp() < thresholdHp_", "Phased_SwitchesAtThresholdInclusive"),
    Fault("F3", "TV1", "Gỡ bản sửa lỗi 3 (làm tròn số thực), kiểm chứng test hồi quy", "core/src/DamageCalculator.cpp",
          "std::floor(damage + kRoundingSlack)", "std::floor(damage + 0 * kRoundingSlack)",
          "Damage_DataMultipliersDoNotLoseAPointToBinaryRounding"),
    Fault("F4", "TV1", "Giáp đỡ đòn nhưng không bị trừ", "core/src/Combatant.cpp",
          "block_ -= blocked;", "block_ -= 0;", "TakeDamage_BlockFirst"),
    Fault("F5", "TV2", "Biên năng lượng: `>` thành `>=`, nên lá có giá đúng bằng năng lượng bị từ chối",
          "core/src/states/PlayerTurnState.cpp",
          "if (card.cost() > player.currentEnergy())", "if (card.cost() >= player.currentEnergy())",
          "ISO-TV2 PlayCard energy boundary: cost == energy is played, cost == energy + 1 is refused"),
    Fault("F6", "TV2", "Luật đi: cho vào tầng còn khóa phía sau", "core/src/run/RunSession.cpp",
          "return stageIndex == currentStage_ ? EnterResult::Ok", "return stageIndex >= currentStage_ ? EnterResult::Ok",
          "Map_EnterLockedOrCompletedRejected"),
    Fault("F7", "TV2", "Thiếu trường Save: tệp lưu không có `gold` vẫn được nhận", "infrastructure/src/save/SaveManager.cpp",
          'player.at("gold").integer()', "99", "Load_MissingField_Corrupt"),
    Fault("F8", "TV2", "Biên va chạm: thả bài đúng mép phải vẫn tính là trúng quái", "presentation/app/include/game/app/Geometry.h",
          "p.x < x + width", "p.x <= x + width",
          "BattleInputController hit-test boundary: the enemy's left and top edges count, its right and bottom edges do not"),
    Fault("F9", "TV2", "Gỡ bản sửa lỗi 1 (qua tầng hai lần), kiểm chứng test hồi quy", "presentation/app/src/StageFlow.cpp",
          "if (stageCompleted_) return;", "", "ShopController leave twice completes only the shop stage"),
]


def sync_sources():
    """Bring the copy to the repository's current state, touching only files that differ (keeps builds incremental)."""
    wanted = set()
    for name in INPUTS:
        top = ROOT / name
        for file in [top] if top.is_file() else top.rglob("*"):
            if not file.is_file() or "__pycache__" in file.parts:
                continue
            rel = file.relative_to(ROOT)
            wanted.add(rel)
            copy = SRC / rel
            if not copy.exists() or copy.read_bytes() != file.read_bytes():
                copy.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(file, copy)
    for copy in list(SRC.rglob("*")):
        if copy.is_file() and copy.relative_to(SRC) not in wanted:
            copy.unlink()


def build():
    if not (OUT / "build.ninja").exists():
        command = ["cmake", "-S", str(SRC), "-B", str(OUT), "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
                   "-DCMAKE_C_COMPILER=gcc", "-DCMAKE_CXX_COMPILER=g++", "-DGAME_BUILD_TOOLS=OFF"]
        for preset in ("debug", "release"):  # reuse a raylib that is already downloaded
            raylib = ROOT / "build" / preset / "_deps" / "raylib-src"
            if raylib.is_dir():
                command.append(f"-DFETCHCONTENT_SOURCE_DIR_RAYLIB={raylib.as_posix()}")
                break
        run_checked(command)
    run_checked(["cmake", "--build", str(OUT), "--target", "game_tests"])


def run_checked(command):
    result = subprocess.run(command, capture_output=True, text=True, encoding="utf-8", errors="replace")
    if result.returncode:
        sys.exit(f"command failed: {' '.join(command)}\n{result.stdout}{result.stderr}")


def run_tests(only=None):
    """(names of the failing cases, number of cases run), or None if the run hung or crashed before finishing."""
    report = WORK / "result.xml"
    report.unlink(missing_ok=True)
    command = [str(EXE), "-r=xml", f"-o={report}"] + ([name_filter(only)] if only else [])
    try:
        subprocess.run(command, capture_output=True, timeout=60)  # a healthy run takes a few seconds
        root = ET.parse(report).getroot()
    except (subprocess.TimeoutExpired, ET.ParseError, FileNotFoundError):
        return None
    totals = root.find("OverallResultsTestCases")
    failed = [case.get("name") for case in root.iter("TestCase")
              if case.find("OverallResultsAsserts") is not None
              and case.find("OverallResultsAsserts").get("test_case_success") == "false"]
    return failed, int(totals.get("successes")) + int(totals.get("failures"))


def name_filter(test):
    return "-tc=" + test.replace(",", "?")  # in a doctest filter a comma separates patterns


def inject(fault):
    path = SRC / fault.file
    text = path.read_bytes().decode("utf-8")
    if text.count(fault.old) != 1:
        sys.exit(f"{fault.id}: expected exactly one '{fault.old}' in {fault.file}; update FAULTS")
    path.write_bytes(text.replace(fault.old, fault.new).encode("utf-8"))


def check_baseline():
    sync_sources()
    build()
    result = run_tests()
    if result is None or result[0]:
        sys.exit("the unmodified code already fails; fix that first")
    total = result[1]
    print(f"Mã gốc: {total}/{total} ca đạt.\n", flush=True)
    return total


def demo(fault):
    check_baseline()
    print(f"{fault.id} ({fault.owner}): {fault.what}\n{fault.file}\n  - {fault.old}\n  + {fault.new}\n", flush=True)
    inject(fault)
    build()
    code = subprocess.run([str(EXE), name_filter(fault.test)]).returncode
    sync_sources()
    print("\n=> Test BẮT được lỗi." if code else "\n=> Test KHÔNG bắt được lỗi!")
    return code != 0


def run_all(report):
    total = check_baseline()
    rows, ok = [], True
    for fault in FAULTS:
        inject(fault)
        build()
        result = run_tests()
        if result:
            count = str(len(result[0]))
        else:  # the fault hangs or crashes some other test: judge by the designated one alone
            count = "không đếm được (bộ test treo hoặc sập)"
            result = run_tests(fault.test)
        sync_sources()
        caught = result is not None and fault.test in result[0]
        ok &= caught
        rows.append((fault, count, caught))
        print(f"{fault.id} {fault.owner} {'BẮT ĐƯỢC' if caught else 'LỌT'} - số ca đỏ: {count} - {fault.what}", flush=True)
    build()
    if report:
        write_report(pathlib.Path(report), total, rows)
    return ok


def write_report(path, total, rows):
    lines = [
        "# Tiêm lỗi (fault injection)", "",
        "Tệp này do `python tools/fault_injection.py --all --report docs/FAULT-INJECTION.md` sinh ra từ một lần chạy thật.",
        "Script cố ý phá một luật trong **bản sao** mã nguồn (`build/fault-injection/`), build lại rồi chạy toàn bộ test.", "",
        f"Mã gốc: **{total}/{total} ca đạt**. Kết quả: **{sum(c for _, _, c in rows)}/{len(rows)} lỗi bị bắt** bởi đúng ca viết cho luật đó.", "",
        "| Mã | Phần của | Lỗi cố ý | Tệp | Sửa thành | Ca phải bắt được | Bắt được? | Tổng số ca đỏ |",
        "|---|---|---|---|---|---|---|---|"]
    for fault, count, caught in rows:
        new = f"`{fault.new}`" if fault.new else "(xóa dòng)"
        lines.append(f"| {fault.id} | {fault.owner} | {fault.what} | `{fault.file}` | `{fault.old}` → {new} | "
                     f"`{fault.test}` | {'Có' if caught else 'KHÔNG'} | {count} |")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description="Inject one fault into a copy of the code and check the tests catch it.")
    parser.add_argument("fault", nargs="?", help="fault id, e.g. F5")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--report", help="with --all: write a Markdown report")
    args = parser.parse_args()
    if args.list:
        for fault in FAULTS:
            print(f"{fault.id}  {fault.owner}  {fault.what}")
        return 0
    if args.all:
        return 0 if run_all(args.report) else 1
    chosen = next((f for f in FAULTS if args.fault and f.id == args.fault.upper()), None)
    if not chosen:
        parser.error("give a fault id (see --list) or --all")
    return 0 if demo(chosen) else 1


if __name__ == "__main__":
    sys.exit(main())

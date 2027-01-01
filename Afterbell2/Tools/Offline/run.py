"""Builds the offline tests without CMake and runs them on all cores. For a Windows machine that has only a g++ (MSYS2 ucrt64).

    python Tools/Offline/run.py list                 the tests, one a line, as CMakeLists.txt names them
    python Tools/Offline/run.py build [-j 14]        compiles what is out of date
    python Tools/Offline/run.py test [-j 14] [word]  runs the tests whose name holds the word, or all, and names those that fail
"""
import concurrent.futures as pool
import json
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE)).replace("\\", "/")
OUT = ROOT + "/Build/Run"
GXX = os.environ.get("CXX") or ("C:/msys64/ucrt64/bin/g++.exe" if os.name == "nt" else "g++")
FLAGS = ["-O1", "-DNDEBUG", "-std=gnu++20", "-I" + ROOT + "/Source/AfterbellRules/Public", "-MMD"]
END = ".exe" if os.name == "nt" else ""
if os.name == "nt":
    os.environ["PATH"] = os.path.dirname(GXX) + os.pathsep + os.environ["PATH"]


def tests():
    """Reads the parts of the long tests out of CMakeLists.txt, so that they stand in one place only."""
    files = sorted(n[:-4] for n in os.listdir(HERE) if n.startswith("test_") and n.endswith(".cpp"))
    parts, names, loops = {}, [], []
    for line in open(HERE + "/CMakeLists.txt", encoding="utf-8"):
        line = line.strip()
        if re.match(r"(else)?if\(n STREQUAL", line):
            names = re.findall(r'STREQUAL "(\w+)"', line)
        elif line.startswith("else()"):
            names = []
        elif line.startswith("foreach(") and names:
            words = line[8:-1].split()
            loops.append((words[0], [str(i) for i in range(int(words[2]) + 1)] if words[1] == "RANGE" else words[1:]))
        elif line.startswith("endforeach") and loops:
            loops.pop()
        elif line.startswith("add_test(") and names:
            name, call = re.match(r"add_test\(NAME (\S+) COMMAND (.+)\)$", line).groups()
            rows = [(name, call)]
            for key, values in loops:
                rows = [(a.replace("${%s}" % key, v), b.replace("${%s}" % key, v)) for a, b in rows for v in values]
            for n in names:
                parts.setdefault(n, []).extend((a.replace("${n}", n), b.replace("${n}", n).split()[1:]) for a, b in rows)
    made = []
    for n in files:
        if n not in parts:
            with open("%s/%s.cpp" % (HERE, n), encoding="utf-8") as source:
                own = next((l for l in source if l.startswith("// parts: ")), None)
            parts[n] = [(n + "_" + p, [p]) for p in own[10:].split()] if own else [(n, [])]
        made += [(name, n, call) for name, call in parts[n]]
    return made


def stale(made, source):
    if not os.path.exists(made) or not os.path.exists(made[:-2] + ".d"):
        return True
    born = os.path.getmtime(made)
    with open(made[:-2] + ".d", encoding="utf-8") as note:
        needs = note.read().replace("\\\n", " ").split(": ", 1)[1].split()
    return any(not os.path.exists(p) or os.path.getmtime(p) > born for p in needs)


def run(line, **more):
    return subprocess.run(line, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace", **more)


def compile_one(job):
    source, made, flags = job
    done = run([GXX] + FLAGS + flags + ["-c", source, "-o", made])
    return source, done.returncode, done.stdout


def build(jobs):
    for folder in ("rules", "tests", "play"):
        os.makedirs("%s/%s" % (OUT, folder), exist_ok=True)
    rules, todo, start = ROOT + "/Source/AfterbellRules/Private", [], time.time()
    parts = [(rules + "/" + n, "%s/rules/%s.o" % (OUT, n[:-4]), ["-fno-exceptions", "-fno-rtti"]) for n in sorted(os.listdir(rules)) if n.endswith(".cpp") and not n.endswith("Module.cpp")]
    mains = [("%s/%s.cpp" % (HERE, n), "%s/tests/%s.o" % (OUT, n), ['-DAB_ROOT="%s"' % ROOT]) for n in sorted({t[1] for t in tests()})]
    todo = [job for job in parts + mains if stale(job[1], job[0])]
    bad = 0
    with pool.ThreadPoolExecutor(jobs) as work:
        for source, code, text in work.map(compile_one, todo):
            if code:
                bad += 1
                print(os.path.basename(source), text[:1500])
        print("%d of %d files compiled in %d s, %d refused" % (len(todo), len(parts + mains), time.time() - start, bad), flush=True)
        if bad:
            return 1
        with open(OUT + "/rules.txt", "w", encoding="utf-8") as note:
            note.write("\n".join(job[1] for job in parts))
        if todo:
            if os.path.exists(OUT + "/librules.a"):
                os.remove(OUT + "/librules.a")
            print(run([os.path.join(os.path.dirname(GXX), "ar"), "qcs", OUT + "/librules.a", "@" + OUT + "/rules.txt"]).stdout, end="")
        link = lambda job: (job[0], run([GXX, job[1], OUT + "/librules.a", "-s", "-Wl,--stack,8388608" if os.name == "nt" else "-lpthread", "-static", "-o", job[1][:-2] + END]))
        for source, done in work.map(link, [m for m in mains if todo]):
            if done.returncode:
                bad += 1
                print(os.path.basename(source), done.stdout[:800])
    print("linked after %d s, %d refused" % (time.time() - start, bad), flush=True)
    return 1 if bad else 0


def test(jobs, word, limit=480):
    """Runs until `limit` seconds are over and remembers what has passed, so that a second call goes on where this one stopped."""
    book, start = OUT + "/passed.json", time.time()
    passed = json.load(open(book)) if os.path.exists(book) else {}
    rows = [t for t in tests() if word in t[0]]
    seal = {t[1]: os.path.getmtime("%s/tests/%s%s" % (OUT, t[1], END)) for t in rows}
    todo = [t for t in rows if passed.get(t[0]) != seal[t[1]]]
    wrong, late = [], 0

    def one(t):
        if time.time() - start > limit:
            return t, None, "", 0
        began, place = time.time(), "%s/play/%s" % (OUT, t[0])
        os.makedirs(place, exist_ok=True)
        done = run(["%s/tests/%s%s" % (OUT, t[1], END)] + t[2], cwd=place)
        return t, done.returncode, done.stdout, time.time() - began

    slow = []
    with pool.ThreadPoolExecutor(jobs) as work:
        for t, code, text, took in work.map(one, todo):
            slow.append((took, t[0]))
            if code is None:
                late += 1
            elif code:
                wrong.append(t[0])
                print("FAILED %s (%s)\n%s" % (t[0], code, "\n".join([l for l in text.splitlines() if "FAIL" in l][:4] or text.splitlines()[-3:])), flush=True)
            else:
                passed[t[0]] = seal[t[1]]
    json.dump(passed, open(book, "w"))
    print("%d of %d passed, %d failed, %d not run yet, %d s. Slowest: %s" % (sum(passed.get(t[0]) == seal[t[1]] for t in rows), len(rows), len(wrong), late, time.time() - start, ", ".join("%s %d s" % (n, s) for s, n in sorted(slow, reverse=True)[:4])))
    return 1 if wrong or late else 0


if __name__ == "__main__":
    words = sys.argv[1:] or ["list"]
    cores = int(words[words.index("-j") + 1]) if "-j" in words else max(1, (os.cpu_count() or 2) - 2)
    rest = [w for i, w in enumerate(words[1:], 1) if w != "-j" and words[i - 1] != "-j"]
    if words[0] == "list":
        for name, program, call in tests():
            print(name, program, *call)
    elif words[0] == "build":
        sys.exit(build(cores))
    else:
        sys.exit(test(cores, rest[0] if rest else ""))

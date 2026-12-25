#!/usr/bin/env python3
"""Writes the lists of source files in the Keil project of a board, the same files as in its Makefile:
make_project.py <v7|v61> [--check]

Everything else in it stays as µVision has saved it. With --check: only compares."""
import os
import re
import subprocess
import sys

board = sys.argv[1]
boards = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../..")
here = os.path.abspath(os.path.join(boards, board, "keil"))
project = os.path.join(here, f"jetcu_{board}.uvprojx")
GROUPS = (("lib/mcu/", "Library: RT1064"), ("lib/update/", "Library: update"), ("lib/motor/", "Library: motor"),
          ("lib/power/", "Library: power"), ("lib/", "Library"), ("core/", "Engine"), ("app/", "ECU"),
          ("board/common/", "Boards"), ("board/" + board + "/", "Board " + {"v7": "V7", "v61": "V6.1"}[board]))


def groups(files):
    firmware = os.path.abspath(os.path.join(here, "../../.."))
    names = [os.path.basename(f) for f in files]
    if len(set(names)) != len(names):
        raise SystemExit("two files with the same name")
    lists = {}
    for f in files:
        path = os.path.abspath(os.path.join(here, "..", f))
        group = next(g for start, g in GROUPS if os.path.relpath(path, firmware).replace(os.sep, "/").startswith(start))
        lists.setdefault(group, []).append(os.path.relpath(path, here).replace(os.sep, "\\"))
    text = "<Groups>\n"
    for _, g in reversed(GROUPS):
        if g in lists:
            text += f"        <Group>\n          <GroupName>{g}</GroupName>\n          <Files>\n"
            for f in lists[g]:
                text += "            <File>\n              <FileName>" + f.split("\\")[-1] + "</FileName>\n              <FileType>1</FileType>\n" \
                        "              <FilePath>" + f + "</FilePath>\n            </File>\n"
            text += "          </Files>\n        </Group>\n"
    return text + "      </Groups>"


made = subprocess.run(["make", "-s", "-C", os.path.join(here, ".."), "sources"], capture_output=True, text=True, check=True).stdout
lists = {line.split()[0]: line.split()[1:] for line in made.splitlines()}
old = open(project, encoding="utf-8", newline="").read()
order = iter((lists["program"], lists["loader"]))              # the two targets
new, n = re.subn(r"<Groups>.*?</Groups>", lambda m: groups(next(order)), old, flags=re.S)
if n != 2:
    raise SystemExit("the project does not have two targets")
if "--check" in sys.argv:
    if new.split() != old.split():
        raise SystemExit(f"the file lists in jetcu_{board}.uvprojx are old: run make_project.py {board}")
elif new != old:
    open(project, "w", encoding="utf-8", newline="").write(new)

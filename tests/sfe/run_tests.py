#!/usr/bin/env python3
"""Plays the SFe compliance tests with Polyphone and measures the renderings (see README.md)."""

import argparse
import concurrent.futures
import json
import os
import re
import subprocess
import sys
import tarfile

DIRECTORY = os.path.dirname(os.path.abspath(__file__))

# Settings of the synth, whatever the ones of the user: effects off except for the groups testing them
# (the settings of a version before 2.0 are cleared)
SETTINGS = "[General]\nlast_version_installed=2.8.0\n\n[synth]\ngain=0\ncho_on={0}\ncho_level=50\nrev_on={0}\nrev_level=50\n"

# Messages of Polyphone in English: file that cannot be read, and errors of the versions that do not read the SFe files (the
# extension is refused, or the content)
NOT_LOADED = "Couldn't load file"
UNSUPPORTED = ("SFe files require Polyphone", "--help\" to show usage")

PASSED, DIFFERENT, FAILED, MANUAL = "passed", "known difference", "FAILED", "to check by hand"


def write_settings(output):
    for name, state in (("effects", "true"), ("dry", "false")):
        directory = os.path.join(output, "config_" + name, "polyphone")
        os.makedirs(directory, exist_ok=True)
        with open(os.path.join(directory, "Polyphone.conf"), "w") as file:
            file.write(SETTINGS.format(state))


def measure(files, *args):
    result = subprocess.run(["node", os.path.join(files, "measure.mjs"), *args], stdout=subprocess.PIPE, check=True)
    return json.loads(result.stdout)


def render(polyphone, files, group, output):
    """Exit code and messages of Polyphone, rendering the MIDI file of a group with its bank"""
    config = os.path.join(output, "config_" + ("effects" if group["effects"] else "dry"))
    environment = dict(os.environ, QT_QPA_PLATFORM="offscreen", XDG_CONFIG_HOME=config, LC_ALL="C.UTF-8", LANGUAGE="en")
    name = group["name"]
    wav = os.path.join(output, name + ".wav")
    if os.path.exists(wav):
        os.remove(wav)
    midi, bank = os.path.join(files, name + ".mid"), os.path.join(files, name + ".sf4")
    if os.path.basename(polyphone).startswith("render_midi"):
        command = [polyphone, midi, bank, wav] + (["effects"] if group["effects"] else [])
    else:
        command = [polyphone, "--render", midi, bank, "-d", output, "-o", name + ".wav"]
    result = subprocess.run(command, env=environment, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=600)
    return result.returncode, result.stdout.decode("utf-8", "replace")


def decode_reference(references, group, output):
    wav = os.path.join(output, group["name"] + ".wav")
    subprocess.run(["flac", "--silent", "--decode", "--force", "-o", wav,
                    os.path.join(references, group["name"] + "-reference.flac")], check=True)


def run_group(arguments, files, group, differences):
    """Lines (test, status, details) of a group, or None if the SFe files are not read at all"""
    def same(status, *details):
        return [(test["id"], status, list(details)) for test in group["tests"]]

    isRejected = group["expect"] != "load"
    if arguments.references:
        if isRejected:
            return []
        decode_reference(arguments.references, group, arguments.output)
    else:
        code, messages = render(arguments.polyphone, files, group, arguments.output)
        if any(message in messages for message in UNSUPPORTED):
            return None
        if isRejected:
            # Refused when it is read: another error, or a crash, is a failure
            return same(PASSED) if code > 0 and NOT_LOADED in messages else \
                same(FAILED, "the bank must be refused, exit code %d" % code)
        if code != 0:
            return same(FAILED, "exit code %d" % code, *messages.strip().splitlines())

    results = []
    for test in measure(files, "verify", os.path.join(arguments.output, group["name"] + ".wav"), str(group["number"])):
        patterns = differences.get(test["id"], [])
        unexpected = [line for line in test["failures"] if not any(re.search(pattern, line) for pattern in patterns)]
        if unexpected:
            status, details = FAILED, unexpected
        elif test["failures"]:
            status, details = DIFFERENT, test["failures"]
        else:
            status, details = PASSED if test["measured"] else MANUAL, []
        results.append((test["id"], status, test["lines"] if arguments.verbose else details))
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("polyphone", nargs="?", help="Polyphone executable, or render_midi of tests/synth_core (synth core alone)")
    parser.add_argument("output", help="working directory")
    parser.add_argument("--groups", help="numbers of the groups, such as 10,20 or 10-40 (all by default)")
    parser.add_argument("--references", help="directory of the reference renderings (.flac), measured instead of Polyphone")
    parser.add_argument("--verbose", action="store_true", help="print every measure")
    arguments = parser.parse_args()
    if (arguments.polyphone is None) == (arguments.references is None):
        parser.error("give either the executable or --references")

    # Files of the tests
    files = os.path.join(arguments.output, "files")
    os.makedirs(files, exist_ok=True)
    with tarfile.open(os.path.join(DIRECTORY, "sfe4-tests.tar.xz")) as archive:
        archive.extractall(files, filter="data")
    write_settings(arguments.output)

    groups = measure(files, "list")
    if arguments.groups:
        ranges = [[int(value) for value in part.split("-")] for part in arguments.groups.split(",")]
        groups = [group for group in groups if any(r[0] <= group["number"] <= r[-1] for r in ranges)]
    with open(os.path.join(DIRECTORY, "known_differences.json")) as file:
        differences = {} if arguments.references else json.load(file)["tests"]

    counts = {}
    with concurrent.futures.ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as executor:
        for group, results in zip(groups, executor.map(lambda g: run_group(arguments, files, g, differences), groups)):
            if results is None:
                print("This version does not read the SFe files: no test can be run")
                return 2
            groupCounts = {}
            for _, status, _ in results:
                groupCounts[status] = groupCounts.get(status, 0) + 1
                counts[status] = counts.get(status, 0) + 1
            print("%-32s %s" % (group["name"], ", ".join("%d %s" % (n, s) for s, n in groupCounts.items())))
            for test, status, details in results:
                if status == FAILED or arguments.verbose:
                    print("    %s %s" % (test, status))
                    for line in details:
                        print("        " + line)
    print("\nTotal: " + ", ".join("%d %s" % (n, s) for s, n in counts.items()))
    return 1 if FAILED in counts else 0


if __name__ == "__main__":
    sys.exit(main())

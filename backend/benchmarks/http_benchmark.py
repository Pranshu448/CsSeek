"""Run from the repository root after building the csseek:oha-bench image."""
import json
import subprocess
import tempfile
import time
from itertools import permutations
from pathlib import Path
from urllib.request import urlopen

TERMS = """dijkstra graph neural tree hash distributed consensus compiler cache
routing security matrix learning database algorithm parallel network quantum
memory scheduling optimization indexing binary sorting cryptography""".split()


def command(*args):
    return subprocess.check_output(args, text=True).strip()


def benchmark(workload, trial):
    cid = command("docker", "run", "--rm", "-d", "-p", "127.0.0.1::8080",
                  "csseek:oha-bench")
    try:
        base = "http://" + command("docker", "port", cid, "8080/tcp")

        def stats():
            with urlopen(base + "/api/stats", timeout=3) as response:
                return json.load(response)

        for _ in range(100):
            try:
                initial = stats()
                break
            except OSError:
                time.sleep(0.1)
        else:
            raise RuntimeError("Server did not become ready")
        if initial["total_docs"] != 20000:
            raise RuntimeError("Unexpected corpus size")

        with tempfile.TemporaryDirectory() as tmp:
            search = base + "/api/search?k=10&q="
            if workload == "mixed":
                urls = Path(tmp) / "urls.txt"
                urls.write_text("".join(f"{search}{a}+{b}\n"
                                        for a, b in permutations(TERMS, 2)))
                target = ["--urls-from-file", str(urls)]
            else:
                target = [search + "dijkstra+shortest+path"]

            def run(duration):
                return json.loads(command("oha", "--no-tui", "-w", "-c", "50",
                                          "-z", duration, "--output-format", "json", *target))

            warmup = run("3s")
            before = stats()
            result = run("15s")
            after = stats()
            for report in (warmup, result):
                if report["errorDistribution"] or set(report["statusCodeDistribution"]) != {"200"}:
                    raise RuntimeError(str(report))
            hits = after["cache_hits"] - before["cache_hits"]
            misses = after["cache_misses"] - before["cache_misses"]
            if hits + misses != result["statusCodeDistribution"]["200"]:
                raise RuntimeError("Cache lookups and responses differ")
            print(json.dumps(dict(workload=workload, trial=trial, hits=hits,
                                  misses=misses, oha=result)), flush=True)
    finally:
        command("docker", "stop", "-t", "1", cid)


if __name__ == "__main__":
    for trial in range(1, 4):
        for workload in ("mixed", "hot"):
            benchmark(workload, trial)

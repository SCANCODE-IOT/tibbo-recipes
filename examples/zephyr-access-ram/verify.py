"""Check recorded totals and replay a synthetic journal workload offline."""
import json
from pathlib import Path


def replay(run, confirmations):
    journal = dict.fromkeys(range(run["initial"]))
    written = full = deleted = 0
    for i in range(1, run["signals"] + 1):
        if len(journal) < run["capacity"]:
            journal[run["initial"] + i] = True
            written += 1
        else:
            full += 1
        if i in confirmations:
            del journal[next(iter(journal))]
            deleted += 1
    totals = (written, full, deleted, deleted, len(journal), 0)
    if totals != tuple(run[k] for k in ("written", "full", "deleted", "ack", "final", "dropped")):
        raise ValueError(f"unexpected journal balance: {totals}")
    print(run["image"], "stored", written, "full", full, "remaining", len(journal))


if __name__ == "__main__":
    offline, online = json.loads(Path(__file__).with_name("results.json").read_text("utf-8"))["runs"]
    replay(offline, set())
    # One possible schedule, not a reconstruction of packet timings.
    replay(online, set(range(6, 319, 6)) | {360})

"""Compare the event payloads from the two Windows DXGI readers in this project."""
import argparse
import csv
from collections import Counter
from itertools import zip_longest

PAYLOAD = ("thread_id", "event", "chain", "flags_or_hresult")


def compare(converted, native):
    """Return successful non-test Present counts by swap chain for one process."""
    chains = Counter()
    starts = {}
    for line, (a, b) in enumerate(zip_longest(converted, native), start=2):
        if a is None or b is None:
            raise ValueError(f"CSV length mismatch at line {line}")
        fields = tuple(int(a[k]) for k in PAYLOAD)
        if fields != tuple(int(b[k]) for k in PAYLOAD):
            raise ValueError(f"event payload mismatch at line {line}")
        tid, event, chain, value = fields
        if event == 178:
            if tid in starts:
                raise ValueError(f"unmatched earlier start on thread {tid} at line {line}")
            starts[tid] = (chain, value)
        elif event == 179:
            start = starts.pop(tid, None)
            if start is not None and value == 0 and not (start[1] & 1):
                chains[start[0]] += 1
        else:
            raise ValueError(f"unexpected event {event} at line {line}")
    return chains


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("converted")
    parser.add_argument("native")
    args = parser.parse_args()
    with open(args.converted, newline="", encoding="utf-8-sig") as a, open(
        args.native, newline="", encoding="utf-8-sig"
    ) as b:
        counts = compare(csv.DictReader(a), csv.DictReader(b))
    print(f"{sum(counts.values())} successful Presents across {len(counts)} swap chains")

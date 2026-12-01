import csv
from collections import Counter
from pathlib import Path
import unittest

from tools.verify_presents import compare

RESULTS = Path(__file__).resolve().parents[1] / "results"


def rows(name):
    with (RESULTS / name).open(encoding="utf-8", newline="") as stream:
        return list(csv.DictReader(stream))


def event(tid, event_id, chain=0, value=0):
    return dict(thread_id=tid, event=event_id, chain=chain, flags_or_hresult=value)


class ReaderTests(unittest.TestCase):
    def test_interleaved_threads_and_boundary_events(self):
        stream = [event(3, 179), event(1, 178, 15), event(2, 178, 21),
                  event(2, 179), event(1, 179), event(1, 178, 9)]
        self.assertEqual(compare(stream, stream), {15: 1, 21: 1})

    def test_test_presents_and_failed_calls(self):
        stream = [event(1, 178, 9, 1), event(1, 179), event(2, 178, 9),
                  event(2, 179, value=0x80004005)]
        self.assertEqual(compare(stream, stream), {})

    def test_missing_or_different_rows(self):
        start = event(1, 178, 3)
        with self.assertRaisesRegex(ValueError, "length"):
            compare([start], [])
        with self.assertRaisesRegex(ValueError, "payload"):
            compare([start], [event(1, 178, 4)])
        with self.assertRaisesRegex(ValueError, "unmatched"):
            compare([start, start], [start, start])


class ResultsTests(unittest.TestCase):
    def test_every_input_window_is_accounted_for_once(self):
        data = rows("native-windows.csv")
        receipts = rows("source-receipts.csv")
        self.assertEqual(len(data), len({(r["stage"], r["run"], r["view"]) for r in data}))
        self.assertEqual(Counter(r["stage"] for r in data),
                         {r["stage"]: int(r["windows"]) for r in receipts})
        for receipt in receipts:
            runs = {r["run"] for r in data if r["stage"] == receipt["stage"]}
            self.assertEqual(len(runs), int(receipt["runs"]))

    def test_frame_statistics(self):
        for r in rows("native-windows.csv"):
            with self.subTest(stage=r["stage"], run=r["run"], view=r["view"]):
                quantiles = [float(r[key]) for key in ("p50_ms", "p95_ms", "p99_ms", "longest_ms")]
                self.assertEqual(quantiles, sorted(quantiles))
                counts = [int(r[key]) for key in ("over250", "over100", "over50", "intervals")]
                self.assertEqual(counts, sorted(counts))
                self.assertGreater(float(r["seconds"]), 0)
                self.assertGreater(float(r["fps"]), 0)

    def test_native_clock_counts_match_converted_clock(self):
        trace = rows("trace-checks.csv")
        self.assertEqual({r["run"] for r in trace},
                         {r["run"] for r in rows("native-windows.csv") if r["stage"] == "10A"})
        for r in trace:
            self.assertEqual(r["successful_presents"], r["raw_clock_presents"])
            self.assertGreater(int(r["raw_clock_presents"]), 0)
            self.assertEqual(int(r["events_lost"]) + int(r["buffers_lost"]), 0)


if __name__ == "__main__":
    unittest.main()

#!/usr/bin/env python3
"""
Runs a fault injection scenario on the board A debug shell (USART2, ST-LINK virtual COM).

The board only executes single commands; this script owns the order and the waiting,
like an external test bench. Board output is shown and saved with PC timestamps.

Scenario file: one command per line, exactly what you would type in the shell.
    # comment              ignored
    sleep <seconds>        wait on the PC (board output keeps being logged)
    <anything else>        sent to the board, then its answer is awaited (1 s); ERR counts as an error

Usage (close MobaXterm first: only one program can open the COM port):
    pip install pyserial
    python fi_runner.py COM5 scenario_sensor.txt
    python fi_runner.py COM5 scenario_sensor.txt --log run1.log
"""
import argparse
import datetime
import queue
import sys
import threading
import time

import serial  # pyserial

BAUD = 115200
ANSWER_TIMEOUT_S = 1.0


def reader(port, lines, log, stop):
    """Collects board output line by line; prints and logs it with the PC time."""
    buf = b""
    while not stop.is_set():
        buf += port.read(port.in_waiting or 1)
        while b"\n" in buf:
            raw, buf = buf.split(b"\n", 1)
            # drop the VT100 erase sequence and CR the shell uses to redraw its prompt
            text = raw.decode("ascii", "replace").replace("\x1b[K", "").replace("\r", "")
            stamp = datetime.datetime.now().strftime("%H:%M:%S.%f")[:-3]
            out = f"{stamp}  {text}"
            print(out)
            log.write(out + "\n")
            log.flush()
            lines.put(text)


def wait_answer(lines, timeout):
    """
    Returns the first answer line within timeout. Lines that start with the prompt are skipped:
    they are the echo of the command or a watch line (the shell redraws the prompt before them).
    """
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        try:
            text = lines.get(timeout=end - time.monotonic())
        except queue.Empty:
            break
        if text.strip() and not text.startswith("aide> "):
            return text
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("port", help="COM port of the ST-LINK virtual COM, e.g. COM5")
    ap.add_argument("scenario", help="scenario file")
    ap.add_argument("--log", help="log file (default: <scenario>_<date>.log)")
    args = ap.parse_args()

    log_name = args.log or f"{args.scenario.rsplit('.', 1)[0]}_{datetime.datetime.now():%Y%m%d_%H%M%S}.log"
    with open(args.scenario, encoding="utf-8") as f:
        steps = [s.strip() for s in f if s.strip() and not s.strip().startswith("#")]

    errors = 0
    with serial.Serial(args.port, BAUD, timeout=0.05) as port, open(log_name, "w", encoding="utf-8") as log:
        lines, stop = queue.Queue(), threading.Event()
        threading.Thread(target=reader, args=(port, lines, log, stop), daemon=True).start()
        port.write(b"\r")                     # fresh prompt
        time.sleep(0.3)

        for step in steps:
            if step.split()[0].lower() == "sleep":
                time.sleep(float(step.split()[1]))
                continue
            while not lines.empty():          # forget output from before this command
                lines.get_nowait()
            port.write(step.encode("ascii") + b"\r")
            answer = wait_answer(lines, ANSWER_TIMEOUT_S)
            if answer is None:
                print(f"!! no OK/ERR answer to '{step}'", file=sys.stderr)
                errors += 1
            elif "ERR" in answer:
                print(f"!! '{step}' -> {answer}", file=sys.stderr)
                errors += 1

        time.sleep(0.5)                       # catch the last output
        stop.set()

    print(f"done, {errors} command error(s), log: {log_name}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())

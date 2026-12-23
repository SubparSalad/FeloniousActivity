"""Plays a program many times side by side, in a way that can be stopped.

Tools/balance-sweep.py and Tools/long-game.py play hundreds of games, one for each processor core
at a time. Three things used to go wrong when they were stopped:

  - Ctrl-C ended only the games being played. The ones still waiting were played anyway, so the
    script ran on for minutes.
  - A closed terminal window or `kill` ended the script without any tidying, so its scratch copies
    of Data/ stayed behind in /tmp.
  - `kill` left the games it was playing running.

With this module no new game starts once the script is stopping, the games being played are ended,
and every scratch folder is removed on the way out:

    import sidebyside

    sidebyside.stop_as_ctrl_c_does()          # once, before anything is played
    with sidebyside.pool() as pool:           # in place of ThreadPoolExecutor
        futures = [pool.submit(play, ...), ...]
    sidebyside.run([program, ...], env=...)   # in place of subprocess.run, inside play
"""

import concurrent.futures
import contextlib
import os
import signal
import subprocess
import threading

_lock = threading.Lock()
_stopping = threading.Event()
_running = set()


class Stopped(Exception):
    """The script is stopping, so this game was not played to its end."""


def stop_as_ctrl_c_does():
    """A closed terminal window (SIGHUP) and `kill` (SIGTERM) stop the script the way Ctrl-C does, tidying up included."""
    def stop_now(number, frame):
        raise KeyboardInterrupt

    for name in ("SIGHUP", "SIGTERM"):
        if hasattr(signal, name):
            signal.signal(getattr(signal, name), stop_now)


def stop():
    """From now on no game starts, and the ones being played are ended."""
    with _lock:
        _stopping.set()
        for process in _running:
            process.kill()


def run(command, env=None):
    """Plays one game and returns it as subprocess.run does, with what it printed as text. Raises Stopped if the script is stopping."""
    with _lock:     # so that stop() ends every game that was started, and none starts after it
        if _stopping.is_set():
            raise Stopped
        process = subprocess.Popen(command, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        _running.add(process)
    try:
        printed, errors = process.communicate()
    except BaseException:   # Ctrl-C while waiting for it
        process.kill()
        process.wait()
        raise
    finally:
        with _lock:
            _running.discard(process)
    if _stopping.is_set():
        raise Stopped
    return subprocess.CompletedProcess(command, process.returncode, printed, errors)


@contextlib.contextmanager
def pool():
    """A thread for each processor core. Left because of an error or Ctrl-C, it ends its games and starts none of the waiting ones."""
    threads = concurrent.futures.ThreadPoolExecutor(max_workers=max(1, os.cpu_count() or 1))
    try:
        yield threads
    except BaseException:
        stop()
        threads.shutdown(wait=True, cancel_futures=True)
        raise
    threads.shutdown()

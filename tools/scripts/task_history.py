"""
History of tasks.

`<tasks>/history.txt`: one line is one event, exactly 5 columns separated by `|`:

    # date|id|event|from|to
    2026-12-08|TAV-0001|start|backlog|in_progress

The file is append-only. Empty lines and lines starting with `#` are ignored when reading.
"""

import os
import re
from datetime import date, datetime
from pathlib import Path
from typing import NamedTuple

HISTORY_FILE = 'history.txt'
SEPARATOR = '|'
COLUMNS = ('date', 'id', 'event', 'from', 'to')
HEADER = '# ' + SEPARATOR.join(COLUMNS)
NO_STATUS = '-'

# event -> (allowed values of `from`, the only value of `to`)
EVENTS = {
    'create':  ((NO_STATUS,), 'backlog'),
    'start':   (('backlog',), 'in_progress'),
    'done':    (('in_progress',), 'done'),
    'cancel':  (('backlog', 'in_progress'), 'done'),
    'restart': (('done',), 'in_progress'),
}

_DATE_RE = re.compile(r'^\d{4}-\d{2}-\d{2}$')
_ID_RE = re.compile(r'^[A-Z]+-\d{4,}$')


class HistoryEvent(NamedTuple):
    date: str
    id: str
    event: str
    from_status: str
    to_status: str


def _today() -> str:
    return date.today().isoformat()


def _check(ev: HistoryEvent) -> None:
    """Raises ValueError if the event does not fit the format."""
    if not _DATE_RE.match(ev.date):
        raise ValueError(f"bad date '{ev.date}'")
    try:
        datetime.strptime(ev.date, '%Y-%m-%d')
    except ValueError:
        raise ValueError(f"bad date '{ev.date}'")
    if not _ID_RE.match(ev.id):
        raise ValueError(f"bad ID '{ev.id}'")
    if ev.event not in EVENTS:
        raise ValueError(f"unknown event '{ev.event}'")
    allowed_from, to_status = EVENTS[ev.event]
    if ev.from_status not in allowed_from or ev.to_status != to_status:
        raise ValueError(f"'{ev.event}' cannot go {ev.from_status} -> {ev.to_status}")


def parse_line(line: str) -> HistoryEvent:
    """One line of the file to an event. Raises ValueError for a bad line."""
    parts = line.split(SEPARATOR)
    if len(parts) != len(COLUMNS):
        raise ValueError(f'expected {len(COLUMNS)} columns, got {len(parts)}')
    ev = HistoryEvent(*parts)
    _check(ev)
    return ev


def format_line(ev: HistoryEvent) -> str:
    return SEPARATOR.join(ev)


def append(root: Path, task_id: str, event: str, from_status: str, to_status: str) -> None:
    """
    Adds one line to the end of the history. Creates the file with the header if needed.
    Raises ValueError for an event that does not fit the format, OSError if the write fails.
    """
    ev = HistoryEvent(_today(), task_id, event, from_status, to_status)
    _check(ev)

    path = root / HISTORY_FILE
    root.mkdir(parents=True, exist_ok=True)

    prefix = ''
    if path.exists() and path.stat().st_size > 0:
        # A file edited by hand may lack the last newline
        with open(path, 'rb') as f:
            f.seek(-1, os.SEEK_END)
            if f.read(1) != b'\n':
                prefix = '\n'
    else:
        prefix = HEADER + '\n'

    with open(path, 'a', encoding='utf-8', newline='\n') as f:
        f.write(f'{prefix}{format_line(ev)}\n')


def read(root: Path, task_id: str | None = None) -> tuple[list[HistoryEvent], list[str]]:
    """
    Events from the history in file order (only the events of `task_id` if it is given)
    and warnings about lines that were skipped. Never raises because of the file content.
    """
    path = root / HISTORY_FILE
    if not path.is_file():
        return [], []

    try:
        # utf-8-sig: an editor may put a BOM at the start of the file
        text = path.read_text(encoding='utf-8-sig')
    except (OSError, UnicodeDecodeError) as e:
        return [], [f'cannot read {HISTORY_FILE}: {e}']

    events, warnings = [], []
    for number, raw in enumerate(text.split('\n'), 1):
        line = raw.rstrip('\r')
        if not line.strip() or line.startswith('#'):
            continue
        try:
            ev = parse_line(line)
        except ValueError as e:
            warnings.append(f'{HISTORY_FILE}:{number}: bad line ({e})')
            continue
        if task_id is None or ev.id == task_id:
            events.append(ev)
    return events, warnings
